/*=============================================================================
    UnPhys.cpp: Simple physics and occlusion testing for editor
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "UnModel.h"

#include "CollisionHit.h"
#include "VectorMath.h"

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>

namespace UE3::Engine::BspCollision
{
using Core::Vector;

constexpr std::int32_t NoIndex = -1;
constexpr std::uint32_t ReverseHullPlane = 0x40000000;
constexpr std::uint8_t NotCsgMask = 0x21;
constexpr std::size_t MaxHullPlanes = 64;
constexpr unsigned BothXSigns = 3u;
constexpr unsigned BothYSigns = BothXSigns << 2;
constexpr unsigned BothZSigns = BothXSigns << 4;
constexpr float BspSearchInflation = 1.1f;
constexpr double HullBoundsEpsilon = 0.1;
constexpr float EdgeDotTolerance = 0.001f;
constexpr float ParallelPlanesToleranceSquared = 0x1.0c6f7cp-20f;
constexpr float NormalizeToleranceSquared = 1e-8f;

inline Vector Scale(Vector V, float S)
{
    return {V.X * S, V.Y * S, V.Z * S};
}

inline Vector Cross(Vector A, Vector B)
{
    return {A.Y * B.Z - A.Z * B.Y, A.Z * B.X - A.X * B.Z, A.X * B.Y - A.Y * B.X};
}

inline float DotZYX(Vector A, Vector B)
{
    return (A.Z * B.Z + A.Y * B.Y) + A.X * B.X;
}

inline bool IsCsg(const FBspNode& Node)
{
    return Node.NumVertices && !(Node.NodeFlags & NotCsgMask);
}

inline float PlaneDistance(FBspPlane P, Vector At)
{
    return DotZYX(P.Normal, At) - P.Distance;
}

inline float PushOut(FBspPlane P, Vector Extent, float Inflate)
{
    const long double X = std::abs((static_cast<long double>(Extent.X) * Inflate) * P.Normal.X);
    const long double Y = std::abs((static_cast<long double>(Extent.Y) * Inflate) * P.Normal.Y);
    const long double Z = std::abs((static_cast<long double>(Extent.Z) * Inflate) * P.Normal.Z);
    return static_cast<float>(Inflate == BspSearchInflation ? (Y + X) + Z : (Y + Z) + X);
}

inline FBspPlane PointTraversalPlane(FBspPlane P)
{
    const float Squared = DotZYX(P.Normal, P.Normal);
    const auto Unit = Squared > NormalizeToleranceSquared
        ? Scale(P.Normal, Core::ReciprocalSquareRoot(Squared)) : Vector{};
    return {Unit, DotZYX(Scale(P.Normal, P.Distance), Unit)};
}

inline unsigned HullSigns(Vector V)
{
    const auto Axis = [](float Value) { return Value < 0.0f ? 1u : Value > 0.0f ? 2u : 0u; };
    return Axis(V.X) | (Axis(V.Y) << 2) | (Axis(V.Z) << 4);
}

inline void IntersectPlanes(FBspPlane A, FBspPlane B, Vector& Point, Vector& Direction)
{
    Direction = Cross(A.Normal, B.Normal);
    const float Squared = (Direction.X * Direction.X + Direction.Y * Direction.Y) + Direction.Z * Direction.Z;
    if (Squared < ParallelPlanesToleranceSquared)
    {
        Point = Direction = {};
        return;
    }
    Point = Scale(Scale(Cross(B.Normal, Direction), A.Distance) +
        Scale(Cross(Direction, A.Normal), B.Distance), 1.0f / Squared);
    if (Squared > NormalizeToleranceSquared)
        Direction = Scale(Direction, Core::ReciprocalSquareRoot(Squared));
}

bool ClipEdge(FBspPlane A, FBspPlane B, Vector Axis, auto&& Clip)
{
    if (!(DotZYX(Cross(Axis, A.Normal), Cross(Axis, B.Normal)) > EdgeDotTolerance))
        return true;
    Vector PointOnEdge, Direction;
    IntersectPlanes(A, B, PointOnEdge, Direction);
    Vector Normal = Cross(Axis, Direction);
    Normal = Scale(Normal, Core::ReciprocalSquareRoot(DotZYX(Normal, Normal)));
    if (DotZYX(A.Normal, Normal) < 0.0f)
        Normal = Scale(Normal, -1.0f);
    return Clip({Normal, DotZYX(PointOnEdge, Normal)}, NoIndex);
}

bool VisitLeafPlanes(const UModel& Model, std::size_t Offset, auto&& Clip)
{
    struct Hull { FBspPlane Plane; unsigned Signs; };
    std::array<Hull, MaxHullPlanes> Hulls;
    std::size_t Count = 0;
    while (Count != Hulls.size() && Model.LeafHulls.at(Offset + Count) != std::uint32_t(NoIndex))
    {
        const auto TaggedIndex = Model.LeafHulls.at(Offset + Count);
        const auto Index = TaggedIndex & ~ReverseHullPlane;
        auto Plane = Model.Nodes.at(Index).Plane;
        if (TaggedIndex & ReverseHullPlane)
            Plane = {Vector{} - Plane.Normal, 0.0f - Plane.Distance};
        if (!Clip(Plane, static_cast<std::int32_t>(Index)))
            return false;
        Hulls[Count++] = {Plane, HullSigns(Plane.Normal)};
    }

    const auto Bound = [&](std::size_t Axis) { return std::bit_cast<float>(Model.LeafHulls.at(Offset + Count + 1 + Axis)); };
    if (!Clip({{0, 0, -1}, static_cast<float>(HullBoundsEpsilon - Bound(2))}, NoIndex) ||
        !Clip({{0, 0, 1}, static_cast<float>(Bound(5) + HullBoundsEpsilon)}, NoIndex) ||
        !Clip({{-1, 0, 0}, static_cast<float>(HullBoundsEpsilon - Bound(0))}, NoIndex) ||
        !Clip({{1, 0, 0}, static_cast<float>(Bound(3) - HullBoundsEpsilon)}, NoIndex) ||
        !Clip({{0, -1, 0}, static_cast<float>(HullBoundsEpsilon - Bound(1))}, NoIndex) ||
        !Clip({{0, 1, 0}, static_cast<float>(Bound(4) - HullBoundsEpsilon)}, NoIndex))
        return false;

    for (std::size_t I = 0; I < Count; ++I)
        for (std::size_t J = 0; J < I; ++J)
        {
            const auto& A = Hulls[I];
            const auto& B = Hulls[J];
            const unsigned Signs = A.Signs | B.Signs;
            if (((Signs & BothXSigns) == BothXSigns && !ClipEdge(A.Plane, B.Plane, {1, 0, 0}, Clip)) ||
                ((Signs & BothYSigns) == BothYSigns && !ClipEdge(A.Plane, B.Plane, {0, 1, 0}, Clip)) ||
                ((Signs & BothZSigns) == BothZSigns && !ClipEdge(A.Plane, B.Plane, {0, 0, 1}, Clip)))
                return false;
        }
    return true;
}

}

namespace UE3::Engine
{
namespace
{
using namespace BspCollision;
constexpr float PushOutInflation = 1.02f;

class FBoxPointCheckInfo
{
public:
    FBoxPointCheckInfo(const UModel& Model, CollisionHit& Hit, Vector Point, Vector Extent)
        : Model(Model), Hit(Hit), Point(Point), Extent(Extent)
    {
    }

    bool Visit(std::int32_t Parent, std::int32_t Index, bool Outside)
    {
        bool Clear = true;
        while (Index != NoIndex)
        {
            const auto& Node = Model.Nodes.at(Index);
            const float Push = PushOut(Node.Plane, Extent, BspSearchInflation);
            const float Dist = PlaneDistance(Node.Plane, Point);
            const bool Csg = IsCsg(Node);
            if (Dist > -Push && !Visit(Index, Node.iFront, Outside || Csg))
                Clear = false;
            Parent = Index;
            Index = Node.iBack;
            Outside = Outside && !Csg;
            if (Dist > Push)
                return Clear;
        }
        if (!Outside && Model.Nodes.at(Parent).iCollisionBound != NoIndex)
            return !VisitLeafPlanes(Model, Model.Nodes.at(Parent).iCollisionBound,
                [&](FBspPlane Plane, std::int32_t Item) { return Clip(Plane, Item); }) && Clear;
        return Clear;
    }

private:
    bool Clip(FBspPlane Plane, std::int32_t Item)
    {
        const float Push = PushOut(Plane, Extent, 1.0f);
        const float Dist = PlaneDistance(Plane, Point);
        if (Dist > 0.0f && Dist < BestDist && Dist < Push)
        {
            BestDist = Dist;
            Hit.Location = Point + Scale(Scale(Plane.Normal, PushOutInflation), Push - Dist);
            Hit.Normal = Plane.Normal;
            Hit.Item = Item;
            Hit.Time = 0.0f;
        }
        return Dist < Push;
    }

    const UModel& Model;
    CollisionHit& Hit;
    Vector Point;
    Vector Extent;
    float BestDist = 100000.0f;
};
}

bool UModel::PointCheck(CollisionHit& Hit, Core::Vector Location, Vector Extent) const
{
    Hit.Normal = {};
    Hit.Location = Location;
    Hit.Actor = nullptr;
    Hit.Time = 0.0f;
    if (Nodes.empty())
        return !RootOutside;

    if (Extent != Vector{})
        return !FBoxPointCheckInfo(*this, Hit, Location, Extent).Visit(0, 0, RootOutside);

    bool Outside = RootOutside;
    for (std::int32_t Index = 0;;)
    {
        const auto& Node = Nodes.at(Index);
        const bool Front = PlaneDistance(PointTraversalPlane(Node.Plane), Location) > 0.0f;
        if (IsCsg(Node))
            Outside = Front;
        const auto Next = Front ? Node.iFront : Node.iBack;
        if (Next == NoIndex)
        {
            Hit.Item = Index * 2 + Front;
            return !Outside;
        }
        Index = Next;
    }
}
}

namespace UE3::Engine
{
namespace
{
using namespace BspCollision;
constexpr float PlaneTolerance = 0.001f;
constexpr float ParallelSweepTolerance = 0.00001f;
constexpr float RayPullBack = 0.5f;
constexpr float SweepPullBackFraction = 0.1f;
constexpr float MinimumSweepPullBack = 0.1f;
constexpr std::uint32_t TraceVisible = 0x1000;
constexpr std::uint32_t TraceMaterial = 0x800;
constexpr std::uint8_t NotVisibilityBlocking = 0x4;

float ClipTime(float Time)
{
    return Time >= 0.0f ? std::min(Time, 1.0f) : 0.0f;
}

bool CsgForRay(const FBspNode& Node, std::uint8_t Extra)
{
    return Node.NumVertices && !(Node.NodeFlags & (NotCsgMask | Extra));
}

bool TracePoint(const UModel& Model, CollisionHit& Hit, std::int32_t Index, std::int32_t HitNode,
    Vector Start, Vector End, bool Outside, std::uint8_t Extra)
{
    while (Index != NoIndex)
    {
        const auto& Node = Model.Nodes.at(Index);
        const float A = PlaneDistance(Node.Plane, Start), B = PlaneDistance(Node.Plane, End);
        const bool Csg = CsgForRay(Node, Extra);
        if (A > -PlaneTolerance && B > -PlaneTolerance)
        {
            Outside = Outside || Csg;
            Index = Node.iFront;
        }
        else if (A < PlaneTolerance && B < PlaneTolerance)
        {
            Outside = Outside && !Csg;
            Index = Node.iBack;
        }
        else
        {
            const Vector Middle = Start + Scale(Start - End, A / (B - A));
            const bool FrontFirst = A > 0.0f;
            if (TracePoint(Model, Hit, FrontFirst ? Node.iFront : Node.iBack, HitNode,
                Start, Middle, FrontFirst ? (Outside || Csg) : (Outside && !Csg), Extra))
                return true;
            Outside = FrontFirst ? (Outside && !Csg) : (Outside || Csg);
            HitNode = Index;
            Index = FrontFirst ? Node.iBack : Node.iFront;
            Start = Middle;
        }
    }
    if (Outside)
        return false;
    Hit.Location = Start;
    Hit.Normal = Model.Nodes.at(HitNode).Plane.Normal;
    Hit.Item = HitNode;
    return true;
}

std::int32_t ClipCoplanars(const UModel& Model, std::int32_t Index, Vector At)
{
    for (; Index != NoIndex; Index = Model.Nodes.at(Index).iPlane)
    {
        const auto& Node = Model.Nodes.at(Index);
        if (!Node.NumVertices)
            continue;
        const auto Vertex = [&](std::size_t Index) { return Model.Points.at(Model.Verts.at(Node.iVertPool + Index).pVertex); };
        auto Previous = Vertex(Node.NumVertices - 1);
        const auto Normal = Model.Surfs.at(Node.iSurf).Plane.Normal;
        float Last = 0.0f;
        std::size_t I = 0;
        for (; I < Node.NumVertices; ++I)
        {
            const Vector P = Vertex(I);
            const Vector EdgeNormal = Cross(Normal, P - Previous);
            const float Next = PlaneDistance({EdgeNormal, DotZYX(P, EdgeNormal)}, At);
            if ((Next < 0 && Last > 0) || (Next > 0 && Last < 0))
                break;
            Previous = P;
            Last = Next;
        }
        if (I == Node.NumVertices)
            return Index;
    }
    return NoIndex;
}

class FBoxLineCheckInfo
{
public:
    FBoxLineCheckInfo(const UModel& Model, CollisionHit& Hit, Vector Start, Vector End, Vector Extent)
        : Model(Model), Hit(Hit), Start(Start), End(End), Extent(Extent)
    {
    }

    void Visit(std::int32_t Parent, std::int32_t Index, bool Outside)
    {
        while (Index != NoIndex)
        {
            const auto& Node = Model.Nodes.at(Index);
            const float D0 = PlaneDistance(Node.Plane, Start), D1 = PlaneDistance(Node.Plane, End);
            const float Push = PushOut(Node.Plane, Extent, BspSearchInflation);
            const bool UseBack = D0 <= Push || D1 <= Push;
            const bool UseFront = D0 >= -Push || D1 >= -Push;
            const bool FrontFirst = D0 >= D1;
            const bool Csg = IsCsg(Node);
            const bool FrontOutside = Outside || Csg, BackOutside = Outside && !Csg;
            if (FrontFirst ? UseFront : UseBack)
                Visit(Index, FrontFirst ? Node.iFront : Node.iBack, FrontFirst ? FrontOutside : BackOutside);
            if (!(FrontFirst ? UseBack : UseFront))
                return;
            Parent = Index;
            Index = FrontFirst ? Node.iBack : Node.iFront;
            Outside = FrontFirst ? BackOutside : FrontOutside;
        }
        const auto& Node = Model.Nodes.at(Parent);
        if (Outside || Node.iCollisionBound == NoIndex)
            return;
        Enter = -1.0f;
        Leave = Hit.Time;
        ImpactNormal = {};
        if (VisitLeafPlanes(Model, Node.iCollisionBound, [&](FBspPlane Plane, int) { return Clip(Plane); }) &&
            Enter > -1.0f && Enter < Leave && Leave > 0.0f)
        {
            Hit.Time = Enter;
            Hit.Normal = ImpactNormal;
            Hit.Actor = nullptr;
            DidHit = true;
        }
    }

    bool DidHit = false;

private:
    bool Clip(FBspPlane Plane)
    {
        const float Push = PushOut(Plane, Extent, 1.0f);
        const float D0 = PlaneDistance(Plane, Start), D1 = PlaneDistance(Plane, End);
        float AdjD0 = D0 - Push;
        if (D0 > D1 && AdjD0 >= -Push && AdjD0 < 0.0f)
            AdjD0 = 0.0f;
        const float Delta = D0 - D1;
        const float T = AdjD0 / Delta;
        if (Delta < -ParallelSweepTolerance)
        {
            if (T < Leave)
                Leave = T;
        }
        else if (Delta > ParallelSweepTolerance)
        {
            if (T > Enter)
            {
                Enter = T;
                ImpactNormal = Plane.Normal;
            }
        }
        else if (D0 > Push && D1 > Push)
            return false;
        return Enter < Leave;
    }

    const UModel& Model;
    CollisionHit& Hit;
    Vector Start, End, Extent;
    float Enter, Leave;
    Vector ImpactNormal;
};
}

bool UModel::LineCheck(CollisionHit& Hit, Core::Vector Start, Core::Vector End, Core::Vector Extent,
    std::uint32_t TraceFlags) const
{
    using namespace BspCollision;
    if (Nodes.empty())
        return !RootOutside;

    const auto Delta = End - Start;
    if (Extent == Vector{})
    {
        const auto Extra = (TraceFlags & TraceVisible) ? NotVisibilityBlocking : std::uint8_t{0};
        if (!TracePoint(*this, Hit, 0, 0, Start, End, RootOutside, Extra))
            return false;
        const float Squared = DotZYX(Delta, Delta);
        const float Time = DotZYX(Hit.Location - Start, Delta) / Squared;
        Hit.Time = ClipTime(static_cast<float>(Time - RayPullBack / std::sqrt(static_cast<long double>(Squared))));
        Hit.Location = Start + Scale(Delta, Hit.Time);
        Hit.Actor = nullptr;
        if (TraceFlags & TraceMaterial)
        {
            Hit.Item = ClipCoplanars(*this, Hit.Item, Hit.Location);
            Hit.Material = nullptr;
        }
        if (DotZYX(Vector{} - Delta, Hit.Normal) < 0.0f)
            Hit.Normal = Vector{} - Hit.Normal;
        return true;
    }

    Hit.Time = 2.0f;
    FBoxLineCheckInfo Trace(*this, Hit, Start, End, Extent);
    Trace.Visit(0, 0, RootOutside);
    if (!Trace.DidHit)
        return false;
    const long double X = Delta.X, Y = Delta.Y, Z = Delta.Z;
    const float Distance = static_cast<float>(std::sqrt((X * X + Y * Y) + Z * Z));
    const float InverseDistance = 1.0f / Distance;
    const float PullBack = std::min(std::max(SweepPullBackFraction, InverseDistance * MinimumSweepPullBack), InverseDistance);
    Hit.Time = ClipTime(Hit.Time - PullBack);
    Hit.Location = Start + Scale(Delta, Hit.Time);
    return Hit.Time != 1.0f;
}
}
