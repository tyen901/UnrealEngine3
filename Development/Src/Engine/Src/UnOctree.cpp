/*=============================================================================
	UnOctree.cpp: Octree implementation
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#if defined(UE3_RETAIL_RECONSTRUCTION)

#include "UnOctree.h"

#include "ActorMovement.h"
#include "PrimitiveCollision.h"
#include "WorldActorMovement.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <unordered_map>
#include <unordered_set>

namespace UE3::Engine
{
namespace
{
using Core::Vector;

constexpr float HalfWorldMax = 262144.0f;
constexpr float MinChildExtent = 100.0f;
constexpr std::size_t MaxPrimitivesPerNode = 10;
constexpr std::size_t MaxNodesPerPrimitive = 1000;
constexpr std::uint32_t TraceStopAtAnyHit = 0x200;
constexpr std::uint32_t TraceSingleResult = 0x400;
constexpr std::uint32_t TraceShadowCast = 0x100;
constexpr float MaxFloat = std::numeric_limits<float>::max();
constexpr std::array<int, 3> AxisBits{4, 2, 1};
constexpr std::array<float Vector::*, 3> Axes{&Vector::X, &Vector::Y, &Vector::Z};

struct FOctreeBox
{
    Vector Min, Max;

    static FOctreeBox FromBounds(const PrimitiveBounds& Bounds)
    {
        return {Bounds.Origin - Bounds.BoxExtent, Bounds.Origin + Bounds.BoxExtent};
    }

    bool Contains(const FOctreeBox& Other) const
    {
        return Min.X <= Other.Min.X && Min.Y <= Other.Min.Y && Min.Z <= Other.Min.Z &&
            Max.X >= Other.Max.X && Max.Y >= Other.Max.Y && Max.Z >= Other.Max.Z;
    }

    bool Intersects(const FOctreeBox& Other) const
    {
        return Min.X <= Other.Max.X && Min.Y <= Other.Max.Y && Min.Z <= Other.Max.Z &&
            Max.X >= Other.Min.X && Max.Y >= Other.Min.Y && Max.Z >= Other.Min.Z;
    }
};

struct FOctreeTraceSegment
{
    Vector Start, Direction, Reciprocal, Extent;

    bool LineBoxIntersect(Vector Origin, Vector HalfSize) const
    {
        const auto Local = Start - Origin;
        const auto Half = HalfSize + Extent;
        float Enter = 0.0f, Exit = 1.0f;
        for (const auto Axis : Axes)
        {
            const float Offset = Local.*Axis;
            if (Direction.*Axis == 0.0f)
            {
                if (std::abs(Offset) > Half.*Axis)
                    return false;
                continue;
            }

            const float Inv = Reciprocal.*Axis;
            if (Axis == &Vector::X)
            {
                const float Center = 0.0f - Offset * Inv;
                const float Span = static_cast<float>(static_cast<long double>(std::abs(Inv)) * Half.*Axis);
                Enter = std::max(Enter, Center - Span);
                Exit = std::min(Exit, Span + Center);
            }
            else
            {
                const auto Center = -(static_cast<long double>(Inv) * Offset);
                const auto Span = static_cast<long double>(std::abs(Inv)) * Half.*Axis;
                const auto Near = Center - Span;
                if (Near > Enter)
                    Enter = static_cast<float>(Near);
                Exit = std::min(Exit, static_cast<float>(Span + Center));
            }
            if (Enter > Exit)
                return false;
        }
        return true;
    }
};

struct FOctreeNodeBounds
{
    Vector Center{};
    float Extent = HalfWorldMax;

    FOctreeBox Bounds() const
    {
        const Vector Half{Extent, Extent, Extent};
        return {Center - Half, Center + Half};
    }

    FOctreeNodeBounds Child(int Index) const
    {
        const float Half = Extent * 0.5f;
        return {Center + Vector{(Index & 4) ? Half : -Half, (Index & 2) ? Half : -Half,
            (Index & 1) ? Half : -Half}, Half};
    }

    bool HitsChild(const FOctreeBox& Query, int Index) const
    {
        return ((Index & 4) ? Query.Max.X > Center.X : Query.Min.X <= Center.X) &&
            ((Index & 2) ? Query.Max.Y > Center.Y : Query.Min.Y <= Center.Y) &&
            ((Index & 1) ? Query.Max.Z > Center.Z : Query.Min.Z <= Center.Z);
    }

    int FindChild(const FOctreeBox& Query) const
    {
        if ((Query.Min.X <= Center.X && Query.Max.X > Center.X) ||
            (Query.Min.Y <= Center.Y && Query.Max.Y > Center.Y) ||
            (Query.Min.Z <= Center.Z && Query.Max.Z > Center.Z))
            return -1;
        return (Query.Min.X > Center.X ? 4 : 0) | (Query.Min.Y > Center.Y ? 2 : 0) |
            (Query.Min.Z > Center.Z ? 1 : 0);
    }
};
}

struct FPrimitiveOctree::FStorage
{
    struct FOctreeNode;
    struct Entry
    {
        UPrimitiveComponent* Primitive;
        std::vector<FOctreeNode*> Membership;
        bool SingleNode = false;
    };
    struct LineQuery
    {
        WorldPlacement& World;
        ActorMovement* Source;
        FOctreeTraceSegment Trace;
        Vector End;
        std::uint32_t Flags;
        std::unordered_set<const UPrimitiveComponent*> Visited;
        std::vector<CollisionHit> Hits;
        std::size_t NearestRay = 0;

        bool WantsSingle() const { return (Flags & TraceSingleResult) != 0; }
        bool StopsAtFirst() const { return (Flags & TraceStopAtAnyHit) != 0; }

        bool Test(UPrimitiveComponent& Part)
        {
            auto* Other = Part.Owner;
            if (!Visited.insert(&Part).second || !Other || Other == Source ||
                !(Trace.Extent == Vector{} ? Part.BlockZeroExtent : Part.BlockNonZeroExtent) ||
                !Part.ShouldCollide() || !Trace.LineBoxIntersect(Part.Bounds.Origin, Part.Bounds.BoxExtent))
                return false;

            const auto IsOwnedBy = [](const ActorMovement* A, const ActorMovement* B)
            {
                for (; A; A = A->Owner)
                    if (A == B)
                        return true;
                return false;
            };
            if (IsOwnedBy(Source, Other) || IsOwnedBy(Other, Source) ||
                !World.ShouldTrace(*Other, Part, Source, Flags))
                return false;

            CollisionHit Hit{.Time = 0.0f};
            if (!World.ComponentLineCheck(Part, Hit, Trace.Start, End, Trace.Extent, Flags))
                return false;

            if (Hits.empty() || Hit.Time < Hits[NearestRay].Time)
                NearestRay = Hits.size();
            Hits.push_back(Hit);
            return StopsAtFirst();
        }
    };

    struct FOctreeNode
    {
        std::vector<Entry*> Primitives;
        std::unique_ptr<FOctreeNode[]> Children;

        void StoreActor(FStorage& Hash, FOctreeNodeBounds Area, Entry& Item)
        {
            if (Children || Primitives.size() < MaxPrimitivesPerNode || Area.Extent * 0.5f <= MinChildExtent)
            {
                Primitives.push_back(&Item);
                Item.Membership.push_back(this);
                return;
            }

            Children = std::make_unique<FOctreeNode[]>(8);
            auto Previous = std::move(Primitives);
            Primitives.clear();
            Previous.push_back(&Item);
            for (auto* Old : Previous)
            {
                const auto At = std::find(Old->Membership.begin(), Old->Membership.end(), this);
                if (At != Old->Membership.end())
                {
                    *At = Old->Membership.back();
                    Old->Membership.pop_back();
                }
                if (Old->SingleNode)
                    SingleNodeFilter(Hash, Area, *Old);
                else if (!MultiNodeFilter(Hash, Area, *Old) &&
                    std::ranges::find(Hash.Failed, Old) == Hash.Failed.end())
                    Hash.Failed.push_back(Old);
            }
        }

        void SingleNodeFilter(FStorage& Hash, FOctreeNodeBounds Area, Entry& Item)
        {
            const int Child = Area.FindChild(FOctreeBox::FromBounds(Item.Primitive->Bounds));
            if (Children && Child >= 0)
                Children[Child].SingleNodeFilter(Hash, Area.Child(Child), Item);
            else
                StoreActor(Hash, Area, Item);
        }

        bool MultiNodeFilter(FStorage& Hash, FOctreeNodeBounds Area, Entry& Item)
        {
            const auto Bounds = FOctreeBox::FromBounds(Item.Primitive->Bounds);
            if (!Children || Bounds.Contains(Area.Bounds()))
            {
                if (Item.Membership.size() >= MaxNodesPerPrimitive)
                    return false;
                StoreActor(Hash, Area, Item);
                return true;
            }

            for (int Child = 7; Child >= 0; --Child)
                if (Area.HitsChild(Bounds, Child) && !Children[Child].MultiNodeFilter(Hash, Area.Child(Child), Item))
                    return false;
            return true;
        }

        void ActorNonZeroExtentLineCheck(FOctreeNodeBounds Area, const FOctreeBox& Bounds, LineQuery& Query)
        {
            for (const auto* Item : Primitives)
                if (Query.Test(*Item->Primitive))
                    return;
            if (!Children)
                return;

            for (int Index = 7; Index >= 0; --Index)
            {
                if (!Area.HitsChild(Bounds, Index))
                    continue;
                const auto Child = Area.Child(Index);
                const Vector Half{Child.Extent, Child.Extent, Child.Extent};
                if (!Query.Trace.LineBoxIntersect(Child.Center, Half))
                    continue;
                Children[Index].ActorNonZeroExtentLineCheck(Child, Bounds, Query);
                if (Query.StopsAtFirst() && !Query.Hits.empty())
                    return;
            }
        }

        void ActorZeroExtentLineCheck(FOctreeNodeBounds Area, Vector Enter, Vector Exit, Vector RayOrigin, int MirrorMask,
            int ParallelMask, LineQuery& Query)
        {
            const float Last = Query.WantsSingle() && !Query.Hits.empty() ?
                Query.Hits[Query.NearestRay].Time : 1.0f;
            if (Exit.X < 0.0f || Exit.Y < 0.0f || Exit.Z < 0.0f ||
                Enter.X > Last || Enter.Y > Last || Enter.Z > Last)
                return;

            for (const auto* Item : Primitives)
                if (Query.Test(*Item->Primitive))
                    return;
            if (!Children)
                return;

            Vector Middle;
            const float First = std::max({Enter.X, Enter.Y, Enter.Z});
            int Index = 0;
            for (std::size_t Dim = 0; Dim != Axes.size(); ++Dim)
            {
                const auto Axis = Axes[Dim];
                const int Bit = AxisBits[Dim];
                Middle.*Axis = (ParallelMask & Bit) ?
                    (RayOrigin.*Axis < Area.Center.*Axis ? MaxFloat : -MaxFloat) :
                    (Enter.*Axis + Exit.*Axis) * 0.5f;
                if (Middle.*Axis < First)
                    Index |= Bit;
            }

            while (Index < 8)
            {
                const int Physical = Index ^ MirrorMask;
                Vector Lower, Upper;
                for (std::size_t Dim = 0; Dim != Axes.size(); ++Dim)
                {
                    const auto Axis = Axes[Dim];
                    const bool High = (Index & AxisBits[Dim]) != 0;
                    Lower.*Axis = High ? Middle.*Axis : Enter.*Axis;
                    Upper.*Axis = High ? Exit.*Axis : Middle.*Axis;
                }
                Children[Physical].ActorZeroExtentLineCheck(Area.Child(Physical), Lower, Upper, RayOrigin, MirrorMask,
                    ParallelMask, Query);

                const int Axis = Upper.X < Upper.Y && Upper.X < Upper.Z ? 4 : Upper.Y < Upper.Z ? 2 : 1;
                Index = (Index & Axis) ? 8 : Index | Axis;
            }
        }

        template<typename Visit>
        void Query(FOctreeNodeBounds Area, const FOctreeBox& Bounds, Visit& Test)
        {
            for (auto* Item : Primitives)
                if (Test(*Item->Primitive))
                    return;
            if (Children)
                for (int Child = 7; Child >= 0; --Child)
                    if (Area.HitsChild(Bounds, Child))
                        Children[Child].Query(Area.Child(Child), Bounds, Test);
        }
    };

    FOctreeNode RootNode;
    std::unordered_map<UPrimitiveComponent*, Entry> Entries;
    std::vector<Entry*> Failed;

    static void Remove(Entry& Item)
    {
        for (auto* FOctreeNode : Item.Membership)
        {
            auto& List = FOctreeNode->Primitives;
            const auto At = std::find(List.begin(), List.end(), &Item);
            *At = List.back();
            List.pop_back();
        }
        Item.Membership.clear();
    }

    void Add(Entry& Item, bool BegunPlayAndNotAssociatingLevel)
    {
        auto& Primitive = *Item.Primitive;
        if (!FOctreeNodeBounds{}.Bounds().Intersects(FOctreeBox::FromBounds(Primitive.Bounds)))
        {
            if (Primitive.Owner)
                Primitive.Owner->ComponentOutsideWorld = true;
            return;
        }

        Failed.clear();
        Item.SingleNode = BegunPlayAndNotAssociatingLevel && (!Primitive.Owner || !Primitive.Owner->Static);
        const auto Single = [&](Entry& FailedItem)
        {
            Remove(FailedItem);
            FailedItem.SingleNode = true;
            RootNode.SingleNodeFilter(*this, {}, FailedItem);
        };
        if (Item.SingleNode)
            RootNode.SingleNodeFilter(*this, {}, Item);
        else if (!RootNode.MultiNodeFilter(*this, {}, Item))
            Single(Item);
        for (std::size_t Index = 0; Index < Failed.size(); ++Index)
            Single(*Failed[Index]);
    }
};

FPrimitiveOctree::FPrimitiveOctree() : Storage(std::make_unique<FStorage>()) {}
FPrimitiveOctree::~FPrimitiveOctree() = default;

void FPrimitiveOctree::AddPrimitive(UPrimitiveComponent& Primitive, bool BegunPlayAndNotAssociatingLevel)
{
    const auto [At, Added] = Storage->Entries.try_emplace(&Primitive, FStorage::Entry{&Primitive, {}});
    if (!Added)
        FStorage::Remove(At->second);
    Storage->Add(At->second, BegunPlayAndNotAssociatingLevel);
}

void FPrimitiveOctree::RemovePrimitive(UPrimitiveComponent& Primitive)
{
    const auto At = Storage->Entries.find(&Primitive);
    if (At == Storage->Entries.end())
        return;
    FStorage::Remove(At->second);
    Storage->Entries.erase(At);
}

std::vector<CollisionHit> FPrimitiveOctree::ActorLineCheck(WorldPlacement& World, ActorMovement* Source,
    Vector Start, Vector End, Vector Extent, std::uint32_t TraceFlags)
{
    const bool ZeroExtent = Extent == Vector{};
    if (ZeroExtent && (TraceFlags & TraceShadowCast))
        throw std::logic_error("Actor shadow trace requires the source light");

    const Vector Direction = End - Start;
    const Vector Reciprocal{1.0f / Direction.X, 1.0f / Direction.Y, 1.0f / Direction.Z};
    FStorage::LineQuery Query{World, Source, {Start, Direction, Reciprocal, Extent}, End, TraceFlags, {}, {}};
    if (ZeroExtent)
    {
        int MirrorMask = 0, ParallelMask = 0;
        Vector RayOrigin = Start;
        Vector Enter, Exit;
        for (std::size_t Dim = 0; Dim != Axes.size(); ++Dim)
        {
            const auto Axis = Axes[Dim];
            const int Bit = AxisBits[Dim];
            if (Direction.*Axis < 0.0f)
            {
                MirrorMask |= Bit;
                RayOrigin.*Axis = 0.0f - RayOrigin.*Axis;
            }

            const float Lower = -HalfWorldMax - RayOrigin.*Axis;
            const float Upper = HalfWorldMax - RayOrigin.*Axis;
            if (Direction.*Axis == 0.0f)
            {
                ParallelMask |= Bit;
                Enter.*Axis = Lower > 0.0f ? MaxFloat : -MaxFloat;
                Exit.*Axis = Upper > 0.0f ? MaxFloat : -MaxFloat;
            }
            else
            {
                Enter.*Axis = Lower * std::abs(Reciprocal.*Axis);
                Exit.*Axis = Upper * std::abs(Reciprocal.*Axis);
            }
        }
        if (std::max({Enter.X, Enter.Y, Enter.Z}) < std::max({Exit.X, Exit.Y, Exit.Z}))
            Storage->RootNode.ActorZeroExtentLineCheck({}, Enter, Exit, RayOrigin, MirrorMask, ParallelMask, Query);
    }
    else
    {
        const Vector Min{std::min(Start.X, End.X), std::min(Start.Y, End.Y), std::min(Start.Z, End.Z)};
        const Vector Max{std::max(Start.X, End.X), std::max(Start.Y, End.Y), std::max(Start.Z, End.Z)};
        Storage->RootNode.ActorNonZeroExtentLineCheck({}, {Min - Extent, Max + Extent}, Query);
    }

    if (Query.WantsSingle() && !Query.Hits.empty())
    {
        if (ZeroExtent)
            return {Query.Hits[Query.NearestRay]};
        const auto Nearest = std::min_element(Query.Hits.rbegin(), Query.Hits.rend(),
            [](const CollisionHit& A, const CollisionHit& B) { return A.Time < B.Time; });
        return {*Nearest};
    }

    std::ranges::reverse(Query.Hits);
    return std::move(Query.Hits);
}

std::vector<CollisionHit> FPrimitiveOctree::ActorPointCheck(WorldPlacement& World, Vector Location,
    Vector Extent, std::uint32_t TraceFlags)
{
    const FOctreeBox Bounds{Location - Extent, Location + Extent};
    const bool ZeroExtent = Extent == Vector{};
    std::vector<CollisionHit> Hits;
    std::unordered_set<const UPrimitiveComponent*> Visited;
    auto Test = [&](UPrimitiveComponent& Part)
    {
        if (!Visited.insert(&Part).second || !Part.Owner ||
            !Bounds.Intersects(FOctreeBox::FromBounds(Part.Bounds)) ||
            !(ZeroExtent ? Part.BlockZeroExtent : Part.BlockNonZeroExtent) ||
            !Part.ShouldCollide() || !World.ShouldTrace(*Part.Owner, Part, nullptr, TraceFlags))
            return false;

        CollisionHit Hit;
        if (!World.ComponentPointCheck(Part, Hit, Location, Extent, TraceFlags))
            return false;

        Hits.push_back(Hit);
        return (TraceFlags & TraceStopAtAnyHit) != 0;
    };
    Storage->RootNode.Query({}, Bounds, Test);
    std::ranges::reverse(Hits);
    return Hits;
}

std::vector<CollisionHit> FPrimitiveOctree::ActorEncroachmentCheck(WorldActorMovement& World,
    ActorMovement& Actor, Vector Adjust, std::uint32_t TraceFlags)
{
    const auto& Collision = *Actor.CollisionComponent;
    auto Bounds = FOctreeBox::FromBounds(Collision.Bounds);
    Bounds.Min = Bounds.Min + Adjust;
    Bounds.Max = Bounds.Max + Adjust;

    std::vector<CollisionHit> Hits;
    std::unordered_set<const UPrimitiveComponent*> Visited;
    std::unordered_set<const ActorMovement*> HitOwners;
    auto Test = [&](UPrimitiveComponent& Part)
    {
        auto* Other = Part.Owner;
        if (!Other || HitOwners.contains(Other) || !Visited.insert(&Part).second ||
            !Bounds.Intersects(FOctreeBox::FromBounds(Part.Bounds)) || !Part.ShouldCollide())
            return false;
        for (auto* Owner = Other; Owner; Owner = Owner->Owner)
            if (Owner == &Actor)
                return false;
        if (!World.ShouldTrace(*Other, Part, &Actor, TraceFlags) ||
            (Actor.Physics == ActorPhysics::Interpolating && Other->WorldGeometry))
            return false;

        CollisionHit Hit;
        if (World.IsOverlapping(Actor, *Other, &Hit, &Part, Adjust))
        {
            Hit.Actor = Other;
            Hits.push_back(Hit);
            HitOwners.insert(Other);
        }
        return false;
    };
    Storage->RootNode.Query({}, Bounds, Test);
    std::ranges::reverse(Hits);
    return Hits;
}
}

#else

#include "EnginePrivate.h"
#include "UnOctreeQueries.h"

#include <cfloat>

namespace
{
constexpr FLOAT MinChildExtent = 100.0f;
constexpr INT MaxNodesPerPrimitive = 1000;
constexpr INT OctantAxisBits[] = { CHILDXMAX, CHILDYMAX, CHILDZMAX };
}

const FOctreeNodeBounds FPrimitiveOctree::RootNodeBounds(FVector(0, 0, 0), HALF_WORLD_MAX);

FOctreeNode::FOctreeNode()
    : Children(NULL)
{
}

FOctreeNode::~FOctreeNode()
{
    if (Children)
    {
        delete[] Children;
        Children = NULL;
    }
}

void FOctreeNode::RemoveAllPrimitives(FPrimitiveOctree* Octree)
{
    while (Primitives.Num() != 0)
    {
        UPrimitiveComponent* Primitive = Primitives(0);
        if (Primitive->OctreeNodes.Num() > 0)
        {
            Octree->RemovePrimitive(Primitive);
        }
        else
        {
            Primitives.RemoveItemSwap(Primitive);
        }
    }

    if (Children)
    {
        for (INT ChildIndex = 0; ChildIndex < 8; ++ChildIndex)
        {
            Children[ChildIndex].RemoveAllPrimitives(Octree);
        }
    }
}

FPrimitiveOctree::FPrimitiveOctree()
    : bShowOctree(FALSE)
{
    RootNode = new FOctreeNode;
}

FPrimitiveOctree::~FPrimitiveOctree()
{
    RootNode->RemoveAllPrimitives(this);
    delete RootNode;
}

void FOctreeNode::SingleNodeFilter(UPrimitiveComponent* Primitive, FPrimitiveOctree* Octree,
    const FOctreeNodeBounds& Bounds)
{
    if (Children)
    {
        const INT ChildIndex = FindChild(Bounds, Primitive->Bounds.GetBox());
        if (ChildIndex != INDEX_NONE)
        {
            Children[ChildIndex].SingleNodeFilter(Primitive, Octree, FOctreeNodeBounds(Bounds, ChildIndex));
            return;
        }
    }
    StoreActor(Primitive, Octree, Bounds);
}

UBOOL FOctreeNode::MultiNodeFilter(UPrimitiveComponent* Primitive, FPrimitiveOctree* Octree,
    const FOctreeNodeBounds& Bounds)
{
    const FBox PrimitiveBox = Primitive->Bounds.GetBox();
    if (!Children || Bounds.IsInsideBox(PrimitiveBox))
    {
        if (Primitive->OctreeNodes.Num() >= MaxNodesPerPrimitive)
        {
            return FALSE;
        }
        StoreActor(Primitive, Octree, Bounds);
        return TRUE;
    }

    INT ChildIndices[8];
    const INT NumChildren = FindChildren(Bounds, PrimitiveBox, ChildIndices);
    for (INT Index = 0; Index < NumChildren; ++Index)
    {
        const INT ChildIndex = ChildIndices[Index];
        if (!Children[ChildIndex].MultiNodeFilter(Primitive, Octree, FOctreeNodeBounds(Bounds, ChildIndex)))
        {
            return FALSE;
        }
    }
    return TRUE;
}

void FOctreeNode::StoreActor(UPrimitiveComponent* Primitive, FPrimitiveOctree* Octree,
    const FOctreeNodeBounds& Bounds)
{
    if (Primitives.Num() >= MaxPrimitives && !Children && 0.5f * Bounds.Extent > MinChildExtent)
    {
        Children = new FOctreeNode[8];

        TArray<UPrimitiveComponent*> PendingPrimitives(Primitives);
        PendingPrimitives.AddItem(Primitive);
        Primitives.Empty();

        for (INT Index = 0; Index < PendingPrimitives.Num(); ++Index)
        {
            UPrimitiveComponent* Pending = PendingPrimitives(Index);
            Pending->OctreeNodes.RemoveSingleItemSwap(this);
            if (Pending->bWasSNFiltered)
            {
                SingleNodeFilter(Pending, Octree, Bounds);
            }
            else if (!MultiNodeFilter(Pending, Octree, Bounds))
            {
                Octree->FailedPrims.AddUniqueItem(Pending);
            }
        }
    }
    else
    {
        Primitives.AddItem(Primitive);
        Primitive->OctreeNodes.AddItem(this);
    }
}

void FPrimitiveOctree::AddPrimitive(UPrimitiveComponent* Primitive)
{
    if (Primitive->OctreeNodes.Num() > 0)
    {
        RemovePrimitive(Primitive);
    }

    const FBox Box = Primitive->Bounds.GetBox();
    AActor* Owner = Primitive->GetOwner();
    if (Box.Max.X < -HALF_WORLD_MAX || Box.Min.X > HALF_WORLD_MAX ||
        Box.Max.Y < -HALF_WORLD_MAX || Box.Min.Y > HALF_WORLD_MAX ||
        Box.Max.Z < -HALF_WORLD_MAX || Box.Min.Z > HALF_WORLD_MAX)
    {
        if (Owner)
        {
            Owner->bComponentOutsideWorld = TRUE;
        }
        return;
    }

    FailedPrims.Empty();
    if (GWorld->HasBegunPlayAndNotAssociatingLevel() && (!Owner || !Owner->IsStatic()))
    {
        Primitive->bWasSNFiltered = TRUE;
        RootNode->SingleNodeFilter(Primitive, this, RootNodeBounds);
    }
    else
    {
        Primitive->bWasSNFiltered = FALSE;
        if (!RootNode->MultiNodeFilter(Primitive, this, RootNodeBounds))
        {
            RemovePrimitive(Primitive);
            Primitive->bWasSNFiltered = TRUE;
            RootNode->SingleNodeFilter(Primitive, this, RootNodeBounds);
        }
    }

    for (INT Index = 0; Index < FailedPrims.Num(); ++Index)
    {
        UPrimitiveComponent* Failed = FailedPrims(Index);
        RemovePrimitive(Failed);
        Failed->bWasSNFiltered = TRUE;
        RootNode->SingleNodeFilter(Failed, this, RootNodeBounds);
    }
}

void FPrimitiveOctree::RemovePrimitive(UPrimitiveComponent* Primitive)
{
    for (INT Index = 0; Index < Primitive->OctreeNodes.Num(); ++Index)
    {
        Primitive->OctreeNodes(Index)->Primitives.RemoveItemSwap(Primitive);
    }
    Primitive->OctreeNodes.Empty();
}

namespace
{
FLOAT SignedRayLimit(FLOAT Distance)
{
    return Distance > 0.0f ? FLT_MAX : -FLT_MAX;
}

UBOOL LineBoxIntersect(const FVector& Center, const FVector& HalfSize, const FPrimitiveOctree& Octree)
{
    const FVector Local = Octree.ChkStart - Center;
    FLOAT Enter = 0.0f;
    FLOAT Exit = 1.0f;
    for (INT Axis = 0; Axis < 3; ++Axis)
    {
        if (Octree.ChkDir[Axis] == 0.0f)
        {
            if (!(Abs(Local[Axis]) <= HalfSize[Axis]))
            {
                return FALSE;
            }
            continue;
        }

        const FLOAT Reciprocal = Octree.ChkOneOverDir[Axis];
        if (Axis == 0)
        {
            const FLOAT Shift = -0.0f - Local[Axis] * Reciprocal;
            const FLOAT Span = static_cast<FLOAT>(static_cast<long double>(Abs(Reciprocal)) * HalfSize[Axis]);
            const FLOAT Near = Shift - Span;
            const FLOAT Far = Shift + Span;
            if (Near > Enter)
            {
                Enter = Near;
            }
            if (Far < Exit)
            {
                Exit = Far;
            }
        }
        else
        {
            const long double Shift = -(static_cast<long double>(Reciprocal) * Local[Axis]);
            const long double Span = static_cast<long double>(Abs(Reciprocal)) * HalfSize[Axis];
            const long double Near = Shift - Span;
            if (Near > Enter)
            {
                Enter = static_cast<FLOAT>(Near);
            }
            const FLOAT Far = static_cast<FLOAT>(Shift + Span);
            if (Far < Exit)
            {
                Exit = Far;
            }
        }
        if (!(Enter <= Exit))
        {
            return FALSE;
        }
    }
    return TRUE;
}
}

UBOOL FPrimitiveOctree::CheckLinePrimitive(UPrimitiveComponent* Primitive)
{
    if (Primitive->Tag == UPrimitiveComponent::CurrentTag)
    {
        return FALSE;
    }
    Primitive->Tag = UPrimitiveComponent::CurrentTag;

    AActor* Owner = Primitive->GetOwner();
    if (!Owner)
    {
        return FALSE;
    }

    if (bChkExtentIsZero)
    {
        if (ChkTraceFlags & TRACE_ShadowCast)
        {
            if (!Primitive->CastShadow || !Primitive->HasStaticShadowing() ||
                !ChkLight->AffectsPrimitive(Primitive, TRUE))
            {
                return FALSE;
            }
        }
        else if (!Primitive->BlockZeroExtent || !Primitive->ShouldCollide())
        {
            return FALSE;
        }
    }

    if (!LineBoxIntersect(Primitive->Bounds.Origin, Primitive->Bounds.BoxExtent + ChkExtent, *this) ||
        (!bChkExtentIsZero && !Primitive->BlockNonZeroExtent) ||
        Owner == ChkActor ||
        (!bChkExtentIsZero && !Primitive->ShouldCollide()) ||
        (ChkActor && ChkActor->IsOwnedBy(Owner)) || Owner->IsOwnedBy(ChkActor) ||
        !Owner->ShouldTrace(Primitive, ChkActor, ChkTraceFlags))
    {
        return FALSE;
    }

    FCheckResult Hit(0);
    if (Primitive->LineCheck(Hit, ChkEnd, ChkStart, ChkExtent, ChkTraceFlags))
    {
        return FALSE;
    }

    FCheckResult* Result = new(*ChkMem) FCheckResult(Hit);
    Result->GetNext() = ChkResult;
    ChkResult = Result;
    if (bChkExtentIsZero && (!ChkFirstResult || Result->Time < ChkFirstResult->Time))
    {
        ChkFirstResult = Result;
    }
    return ChkTraceFlags & TRACE_StopAtAnyHit;
}

void FOctreeNode::ActorZeroExtentLineCheck(FPrimitiveOctree* Octree,
    FLOAT T0X, FLOAT T0Y, FLOAT T0Z, FLOAT T1X, FLOAT T1Y, FLOAT T1Z, const FOctreeNodeBounds& Bounds)
{
    const FLOAT Limit = (Octree->ChkTraceFlags & TRACE_SingleResult) && Octree->ChkFirstResult
        ? Octree->ChkFirstResult->Time : 1.0f;
    if (T1X < 0.0f || T1Y < 0.0f || T1Z < 0.0f || T0X > Limit || T0Y > Limit || T0Z > Limit)
    {
        return;
    }

    for (INT Index = 0; Index < Primitives.Num(); ++Index)
    {
        if (Octree->CheckLinePrimitive(Primitives(Index)))
        {
            return;
        }
    }
    if (!Children)
    {
        return;
    }

    const FVector Enter(T0X, T0Y, T0Z), Exit(T1X, T1Y, T1Z);
    const FLOAT First = Enter.GetMax();
    FVector Mid;
    INT Index = 0;
    for (INT Axis = 0; Axis < 3; ++Axis)
    {
        const INT Bit = OctantAxisBits[Axis];
        Mid[Axis] = Octree->ParallelAxis & Bit
            ? SignedRayLimit(Bounds.Center[Axis] - Octree->RayOrigin[Axis])
            : 0.5f * (Enter[Axis] + Exit[Axis]);
        if (Mid[Axis] < First)
        {
            Index |= Bit;
        }
    }

    while (Index < 8)
    {
        const INT ChildIndex = Index ^ Octree->NodeTransform;
        FVector From, To;
        for (INT Axis = 0; Axis < 3; ++Axis)
        {
            const UBOOL High = Index & OctantAxisBits[Axis];
            From[Axis] = High ? Mid[Axis] : Enter[Axis];
            To[Axis] = High ? Exit[Axis] : Mid[Axis];
        }
        Children[ChildIndex].ActorZeroExtentLineCheck(Octree, From.X, From.Y, From.Z, To.X, To.Y, To.Z,
            FOctreeNodeBounds(Bounds, ChildIndex));

        const INT ExitBit = To.X < To.Y && To.X < To.Z ? CHILDXMAX : To.Y < To.Z ? CHILDYMAX : CHILDZMAX;
        if (Index & ExitBit)
        {
            return;
        }
        Index |= ExitBit;
    }
}

void FOctreeNode::ActorNonZeroExtentLineCheck(FPrimitiveOctree* Octree, const FOctreeNodeBounds& Bounds)
{
    for (INT Index = 0; Index < Primitives.Num(); ++Index)
    {
        if (Octree->CheckLinePrimitive(Primitives(Index)))
        {
            return;
        }
    }
    if (!Children)
    {
        return;
    }

    INT ChildIndices[8];
    const INT NumChildren = FindChildren(Bounds, Octree->ChkBox, ChildIndices);
    for (INT Index = 0; Index < NumChildren; ++Index)
    {
        const INT ChildIndex = ChildIndices[Index];
        const FOctreeNodeBounds ChildBounds(Bounds, ChildIndex);
        const FVector HalfSize(ChildBounds.Extent, ChildBounds.Extent, ChildBounds.Extent);
        if (LineBoxIntersect(ChildBounds.Center, HalfSize + Octree->ChkExtent, *Octree))
        {
            Children[ChildIndex].ActorNonZeroExtentLineCheck(Octree, ChildBounds);
            if (Octree->ChkResult && (Octree->ChkTraceFlags & TRACE_StopAtAnyHit))
            {
                return;
            }
        }
    }
}

FCheckResult* FPrimitiveOctree::ActorLineCheck(FMemStack& Mem, const FVector& End, const FVector& Start,
    const FVector& Extent, DWORD TraceFlags, AActor* SourceActor, ULightComponent* SourceLight)
{
    ++UPrimitiveComponent::CurrentTag;
    ChkResult = NULL;
    ChkFirstResult = NULL;
    ChkMem = &Mem;
    ChkEnd = End;
    ChkStart = Start;
    ChkExtent = Extent;
    ChkTraceFlags = TraceFlags;
    ChkActor = SourceActor;
    ChkLight = SourceLight;
    ChkDir = End - Start;
    ChkOneOverDir = FVector(1.0f / ChkDir.X, 1.0f / ChkDir.Y, 1.0f / ChkDir.Z);
    bChkExtentIsZero = Extent.IsZero();

    if (bChkExtentIsZero)
    {
        RayOrigin = Start;
        NodeTransform = 0;
        ParallelAxis = 0;

        FVector Enter, Exit;
        for (INT Axis = 0; Axis < 3; ++Axis)
        {
            if (ChkDir[Axis] < 0.0f)
            {
                NodeTransform |= OctantAxisBits[Axis];
                RayOrigin[Axis] = 0.0f - RayOrigin[Axis];
            }
            const FLOAT Low = -RootNodeBounds.Extent - RayOrigin[Axis];
            const FLOAT High = RootNodeBounds.Extent - RayOrigin[Axis];
            if (ChkDir[Axis] == 0.0f)
            {
                ParallelAxis |= OctantAxisBits[Axis];
                Enter[Axis] = SignedRayLimit(Low);
                Exit[Axis] = SignedRayLimit(High);
            }
            else
            {
                const FLOAT Reciprocal = Abs(ChkOneOverDir[Axis]);
                Enter[Axis] = Low * Reciprocal;
                Exit[Axis] = High * Reciprocal;
            }
        }

        if (Enter.GetMax() < Exit.GetMax())
        {
            RootNode->ActorZeroExtentLineCheck(this, Enter.X, Enter.Y, Enter.Z, Exit.X, Exit.Y, Exit.Z,
                RootNodeBounds);
        }
        if (TraceFlags & TRACE_SingleResult)
        {
            ChkResult = ChkFirstResult;
            if (ChkResult)
            {
                ChkResult->GetNext() = NULL;
            }
        }
    }
    else
    {
        ChkBox = FBox(0);
        ChkBox += Start;
        ChkBox += End;
        ChkBox.Min -= Extent;
        ChkBox.Max += Extent;
        RootNode->ActorNonZeroExtentLineCheck(this, RootNodeBounds);
    }

    return ChkResult && (TraceFlags & TRACE_SingleResult) ? FindFirstResult(ChkResult, TraceFlags) : ChkResult;
}

void FOctreeNode::ActorPointCheck(FPrimitiveOctree* Octree, const FOctreeNodeBounds& Bounds)
{
    for (INT Index = 0; Index < Primitives.Num(); ++Index)
    {
        UPrimitiveComponent* Primitive = Primitives(Index);
        if (Primitive->Tag == UPrimitiveComponent::CurrentTag)
        {
            continue;
        }
        Primitive->Tag = UPrimitiveComponent::CurrentTag;

        AActor* Owner = Primitive->GetOwner();
        if (!Owner || !Primitive->Bounds.GetBox().Intersect(Octree->ChkBox) ||
            !(Octree->bChkExtentIsZero ? Primitive->BlockZeroExtent : Primitive->BlockNonZeroExtent) ||
            !Primitive->ShouldCollide() || !Owner->ShouldTrace(Primitive, NULL, Octree->ChkTraceFlags))
        {
            continue;
        }

        FCheckResult Hit(1.0f);
        if (!Primitive->PointCheck(Hit, Octree->ChkStart, Octree->ChkExtent, Octree->ChkTraceFlags))
        {
            FCheckResult* Result = new(*Octree->ChkMem) FCheckResult(Hit);
            Result->GetNext() = Octree->ChkResult;
            Octree->ChkResult = Result;
            if (Octree->ChkTraceFlags & TRACE_StopAtAnyHit)
            {
                return;
            }
        }
    }
    if (Children)
    {
        INT ChildIndices[8];
        const INT NumChildren = FindChildren(Bounds, Octree->ChkBox, ChildIndices);
        for (INT Index = 0; Index < NumChildren; ++Index)
        {
            const INT ChildIndex = ChildIndices[Index];
            Children[ChildIndex].ActorPointCheck(Octree, FOctreeNodeBounds(Bounds, ChildIndex));
        }
    }
}

FCheckResult* FPrimitiveOctree::ActorPointCheck(FMemStack& Mem, const FVector& Location,
    const FVector& Extent, DWORD TraceFlags)
{
    ++UPrimitiveComponent::CurrentTag;
    ChkResult = NULL;
    ChkMem = &Mem;
    ChkStart = Location;
    ChkExtent = Extent;
    bChkExtentIsZero = Extent.IsZero();
    ChkTraceFlags = TraceFlags;
    ChkBox = FBox(Location - Extent, Location + Extent);
    RootNode->ActorPointCheck(this, RootNodeBounds);
    return ChkResult;
}

void FOctreeNode::ActorEncroachmentCheck(FPrimitiveOctree* Octree, const FOctreeNodeBounds& Bounds)
{
    for (INT Index = 0; Index < Primitives.Num(); ++Index)
    {
        UPrimitiveComponent* Primitive = Primitives(Index);
        AActor* Owner = Primitive->GetOwner();
        if (Primitive->Tag == UPrimitiveComponent::CurrentTag || !Owner ||
            (Owner->OverlapTag == UPrimitiveComponent::CurrentTag && !GIsEditor))
        {
            continue;
        }
        Primitive->Tag = UPrimitiveComponent::CurrentTag;

        if (!Primitive->Bounds.GetBox().Intersect(Octree->ChkBox) || !Primitive->ShouldCollide() ||
            Owner->IsBasedOn(Octree->ChkActor) ||
            !Owner->ShouldTrace(Primitive, Octree->ChkActor, Octree->ChkTraceFlags) ||
            (Octree->ChkActor->Physics == PHYS_Interpolating && Owner->bWorldGeometry))
        {
            continue;
        }

        FCheckResult Hit(1.0f);
        if (Octree->ChkActor->AActor::IsOverlapping(Owner, &Hit, Primitive))
        {
            Hit.Actor = Owner;
            FCheckResult* Result = new(*Octree->ChkMem) FCheckResult(Hit);
            Result->GetNext() = Octree->ChkResult;
            Octree->ChkResult = Result;
            Owner->OverlapTag = UPrimitiveComponent::CurrentTag;
        }
    }

    if (Children)
    {
        INT ChildIndices[8];
        const INT NumChildren = FindChildren(Bounds, Octree->ChkBox, ChildIndices);
        for (INT Index = 0; Index < NumChildren; ++Index)
        {
            const INT ChildIndex = ChildIndices[Index];
            Children[ChildIndex].ActorEncroachmentCheck(Octree, FOctreeNodeBounds(Bounds, ChildIndex));
        }
    }
}

FCheckResult* FPrimitiveOctree::ActorEncroachmentCheck(FMemStack& Mem, AActor* Actor, FVector Location,
    FRotator Rotation, DWORD TraceFlags)
{
    ChkResult = NULL;
    UPrimitiveComponent* const Collision = Actor->CollisionComponent;
    if (!Collision)
    {
        return ChkResult;
    }

    ++UPrimitiveComponent::CurrentTag;
    if (!Collision->IsValidComponent())
    {
        return ChkResult;
    }

    ChkMem = &Mem;
    ChkTraceFlags = TraceFlags;
    ChkActor = Actor;
    Exchange(Location, Actor->Location);
    Exchange(Rotation, Actor->Rotation);

    if (Collision->IsAttached())
    {
        ChkBox = Collision->Bounds.GetBox();
        if (ChkBox.IsValid)
        {
            AActor::OverlapAdjust = Actor->Location - Location;
            ChkBox.Min += AActor::OverlapAdjust;
            ChkBox.Max += AActor::OverlapAdjust;
            RootNode->ActorEncroachmentCheck(this, RootNodeBounds);
            AActor::OverlapAdjust = FVector(0, 0, 0);
        }
    }

    Exchange(Location, Actor->Location);
    Exchange(Rotation, Actor->Rotation);
    return ChkResult;
}

#endif
