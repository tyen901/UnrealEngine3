#include "UE3PhysX4Private.h"
#include "extensions/PxShapeExt.h"
#include <algorithm>
#include <cmath>
#include <new>
#include <vector>


namespace
{
    PxVec3 V(UE3PhysicsPoint P) { return PxVec3(P.X, P.Y, P.Z); }
    UE3PhysicsPoint P(const PxVec3& V) { return {V.x, V.y, V.z}; }
    PxTransform Pose(const UE3RigidPose& T) { return PxTransform(V(T.Position), PxQuat(T.QX, T.QY, T.QZ, T.QW)); }

    PxFilterData BodyFilterData(unsigned int Channel, unsigned int CollidesWith, unsigned int Flags)
    {
        return PxFilterData(0, Flags, PxU32(1) << Channel, CollidesWith);
    }

    PxFilterFlags BodyFilter(PxFilterObjectAttributes A0, PxFilterData D0, PxFilterObjectAttributes A1,
                             PxFilterData D1, PxPairFlags& PairFlags, const void* Constants, PxU32 ConstantSize)
    {
        const PxFilterFlags Filter = PxDefaultSimulationFilterShader(A0, D0, A1, D1, PairFlags, Constants, ConstantSize);
        if (Filter != PxFilterFlag::eDEFAULT)
            return Filter;
        const PxU32 Flags = D0.word1 | D1.word1;
        if (!(D0.word1 & D1.word1 & UE3_BODY_RESPONSE))
            PairFlags.clear(PxPairFlag::eSOLVE_CONTACT);
        if ((Flags & UE3_BODY_TERRAIN_UNDERNEATH) && (PairFlags & PxPairFlag::eSOLVE_CONTACT))
            PairFlags |= PxPairFlag::eMODIFY_CONTACTS;
        if ((Flags & UE3_BODY_CCD) && (PairFlags & PxPairFlag::eSOLVE_CONTACT))
            PairFlags |= PxPairFlag::eDETECT_CCD_CONTACT;
        if (Flags & UE3_BODY_NOTIFY)
        {
            PairFlags |= PxPairFlag::eNOTIFY_CONTACT_POINTS;
            if (Flags & UE3_BODY_THRESHOLD)
                PairFlags |= PxPairFlag::eNOTIFY_THRESHOLD_FORCE_FOUND | PxPairFlag::eNOTIFY_THRESHOLD_FORCE_PERSISTS;
            else
                PairFlags |= PxPairFlag::eNOTIFY_TOUCH_FOUND | PxPairFlag::eNOTIFY_TOUCH_PERSISTS;
        }
        return PxFilterFlag::eCALLBACK;
    }

    PxMaterial* MakeMaterial(UE3Physics* Physics, UE3BspMaterial Material, void* MaterialUser)
    {
        PxMaterial* Created = Physics->SDK->createMaterial(Material.Friction, Material.Friction, Material.Restitution);
        if (Created)
        {
            Created->setFrictionCombineMode(PxCombineMode::eMULTIPLY);
            Created->setRestitutionCombineMode(PxCombineMode::eMAX);
            Created->userData = MaterialUser;
        }
        return Created;
    }

    UE3RigidBody* AttachActor(UE3PhysicsScene* Scene, PxRigidActor* Rigid, void* User, unsigned int Flags)
    {
        UE3RigidBody* Actor = new (std::nothrow) UE3RigidBody{Scene, Rigid, User, Flags};
        if (!Actor)
        {
            Rigid->release();
            return nullptr;
        }
        Rigid->userData = Actor;
        Scene->Scene->addActor(*Rigid);
        ++Scene->ActiveBodies;
        return Actor;
    }

    void ReleaseGeometry(UE3CollisionGeometry* Geometry)
    {
        if (Geometry->TriangleMesh)
            Geometry->TriangleMesh->release();
        if (Geometry->HeightField)
            Geometry->HeightField->release();
        for (PxMaterial* Material : Geometry->HeightFieldMaterials)
            Material->release();
        for (PxConvexMesh* Hull : Geometry->Hulls)
            Hull->release();
        delete Geometry;
    }

    void CollectGeometry(UE3Physics* Physics)
    {
        UE3CollisionGeometry** Link = &Physics->RetiredGeometry;
        while (UE3CollisionGeometry* Geometry = *Link)
        {
            bool Referenced = Geometry->TriangleMesh && Geometry->TriangleMesh->getReferenceCount() > 1;
            Referenced |= Geometry->HeightField && Geometry->HeightField->getReferenceCount() > 1;
            for (PxConvexMesh* Hull : Geometry->Hulls)
                Referenced |= Hull->getReferenceCount() > 1;
            if (Referenced)
                Link = &Geometry->Next;
            else
            {
                *Link = Geometry->Next;
                ReleaseGeometry(Geometry);
            }
        }
    }

    PxBoundedData PointData(UE3PointSpan Points, std::vector<PxVec3>& Converted)
    {
        Converted.clear();
        Converted.reserve(Points.Count);
        for (unsigned int I = 0; I < Points.Count; ++I)
            Converted.emplace_back(Points.Data[I].X, Points.Data[I].Y, Points.Data[I].Z);
        PxBoundedData Data;
        Data.data = Converted.data();
        Data.count = Points.Count;
        Data.stride = sizeof(PxVec3);
        return Data;
    }

    PxConvexMesh* CookConvex(UE3Physics* Physics, UE3PointSpan Points, std::vector<PxVec3>& Vertices)
    {
        PxConvexMeshDesc Desc;
        Desc.points = PointData(Points, Vertices);
        Desc.flags = PxConvexFlag::eCOMPUTE_CONVEX;
        return Physics->Cooking->createConvexMesh(Desc, Physics->SDK->getPhysicsInsertionCallback());
    }
}

UE3Physics* UE3PhysicsCreate(UE3PhysicsReport Report, unsigned int WorkerCount)
{
    if (!Report)
        return nullptr;

    UE3Physics* State = new (std::nothrow) UE3Physics(Report);
    if (!State)
        return nullptr;

    State->Foundation = PxCreateFoundation(PX_PHYSICS_VERSION, State->Allocator, *State);
    if (State->Foundation)
        State->SDK = PxCreatePhysics(PX_PHYSICS_VERSION, *State->Foundation, PxTolerancesScale());
    if (State->SDK)
        State->Extensions = PxInitExtensions(*State->SDK, nullptr);
    if (State->Extensions)
        State->Cooking = PxCreateCooking(PX_PHYSICS_VERSION, *State->Foundation, PxCookingParams(State->SDK->getTolerancesScale()));
    if (State->Cooking)
    {
        PxSetFilterOps(PxFilterOp::PX_FILTEROP_OR, PxFilterOp::PX_FILTEROP_OR, PxFilterOp::PX_FILTEROP_SWAP_AND);
        PxSetFilterBool(true);
        State->Dispatcher = PxDefaultCpuDispatcherCreate(WorkerCount);
    }
    if (!State->Dispatcher)
    {
        UE3PhysicsRelease(State);
        return nullptr;
    }
    return State;
}

int UE3PhysicsRelease(UE3Physics* State)
{
    CollectGeometry(State);
    if (State->LiveGeometry)
        return 0;
    if (State->Dispatcher)
        State->Dispatcher->release();
    if (State->Cooking)
        State->Cooking->release();
    if (State->Extensions)
        PxCloseExtensions();
    if (State->SDK)
        State->SDK->release();
    if (State->Foundation)
        State->Foundation->release();
    delete State;
    return 1;
}

UE3PhysicsScene* UE3SceneCreate(UE3Physics* State, float X, float Y, float Z)
{
    PxSceneDesc Desc(State->SDK->getTolerancesScale());
    Desc.gravity = PxVec3(X, Y, Z);
    Desc.cpuDispatcher = State->Dispatcher;
    UE3PhysicsScene* Handle = new (std::nothrow) UE3PhysicsScene{};
    if (!Handle)
        return nullptr;
    Desc.filterShader = BodyFilter;
    Desc.filterCallback = Handle;
    Desc.solverType = PxSolverType::ePGS;
    Desc.frictionType = PxFrictionType::ePATCH;
    Desc.flags |= PxSceneFlag::eENABLE_CCD;
    Desc.simulationEventCallback = Handle;
    Desc.contactModifyCallback = Handle;
    Handle->Owner = State;
    Handle->Scene = State->SDK->createScene(Desc);
    if (!Handle->Scene)
    {
        delete Handle;
        return nullptr;
    }
    return Handle;
}

PxFilterFlags UE3PhysicsScene::pairFound(PxU32, PxFilterObjectAttributes, PxFilterData, const PxActor* First, const PxShape*,
    PxFilterObjectAttributes, PxFilterData, const PxActor* Second, const PxShape*, PxPairFlags&)
{
    return IgnoredPairs.count(UE3ActorPair(First, Second)) ? PxFilterFlag::eSUPPRESS : PxFilterFlag::eDEFAULT;
}

bool UE3SetRigidBodyPairIgnored(UE3RigidBody* First, UE3RigidBody* Second, bool Ignored)
{
    UE3PhysicsScene* Scene = First->Owner;
    if (First == Second || Scene != Second->Owner || !UE3SceneWait(Scene) ||
        First->Actor->getScene() != Scene->Scene || Second->Actor->getScene() != Scene->Scene)
        return false;

    const UE3ActorPair Pair(First->Actor, Second->Actor);
    const bool Changed = Ignored ? Scene->IgnoredPairs.insert(Pair).second : Scene->IgnoredPairs.erase(Pair) != 0;
    if (Changed)
        Scene->Scene->resetFiltering(*First->Actor);
    return true;
}

void UE3SceneSetGravity(UE3PhysicsScene* Handle, float X, float Y, float Z)
{
    Handle->Scene->setGravity(PxVec3(X, Y, Z));
}

int UE3SceneSimulate(UE3PhysicsScene* Handle, float Step)
{
    if (Handle->Pending || !PxIsFinite(Step) || Step <= 0.0f)
        return 0;
    Handle->LastStep = Step;
    Handle->Scene->simulate(Step);
    Handle->Pending = true;
    return 1;
}

int UE3SceneWait(UE3PhysicsScene* Handle)
{
    if (!Handle->Pending)
        return 1;
    PxU32 Error = 0;
    const bool Fetched = Handle->Scene->fetchResults(true, &Error);
    if (Fetched)
    {
        Handle->Pending = false;
        Handle->HasDebugFrame = Error == 0 && Handle->DebugFlags != UE3_DEBUG_NONE;
    }
    return Fetched && Error == 0;
}

bool UE3SceneSetDebugFlags(UE3PhysicsScene* Handle, unsigned int Flags)
{
    if (!UE3SceneWait(Handle))
        return false;
    if (Handle->DebugFlags == Flags)
        return true;

    typedef PxVisualizationParameter P;
    struct FMode { UE3PhysicsDebugFlag Flag; P::Enum Parameter; float Scale; };
    static const FMode Modes[] =
    {
        { UE3_DEBUG_WORLD_AXES, P::eWORLD_AXES, 1.f },
        { UE3_DEBUG_BODY_AXES, P::eBODY_AXES, 1.f },
        { UE3_DEBUG_BODY_MASS_AXES, P::eBODY_MASS_AXES, 1.f },
        { UE3_DEBUG_CONTACT_POINT, P::eCONTACT_POINT, 1.f },
        { UE3_DEBUG_CONTACT_NORMAL, P::eCONTACT_NORMAL, 1.f },
        { UE3_DEBUG_CONTACT_ERROR, P::eCONTACT_ERROR, 100.f },
        { UE3_DEBUG_CONTACT_FORCE, P::eCONTACT_FORCE, 1.f },
        { UE3_DEBUG_JOINT_LIMITS, P::eJOINT_LIMITS, 1.f },
        { UE3_DEBUG_JOINT_LOCAL_AXES, P::eJOINT_LOCAL_FRAMES, 1.f },
        { UE3_DEBUG_COLLISION_AABBS, P::eCOLLISION_AABBS, 1.f },
        { UE3_DEBUG_COLLISION_SHAPES, P::eCOLLISION_SHAPES, 1.f },
        { UE3_DEBUG_COLLISION_AXES, P::eCOLLISION_AXES, 1.f },
        { UE3_DEBUG_COLLISION_COMPOUNDS, P::eCOLLISION_COMPOUNDS, 1.f },
        { UE3_DEBUG_COLLISION_FNORMALS, P::eCOLLISION_FNORMALS, 1.f },
        { UE3_DEBUG_COLLISION_EDGES, P::eCOLLISION_EDGES, 1.f },
        { UE3_DEBUG_COLLISION_STATIC, P::eCOLLISION_STATIC, 1.f },
        { UE3_DEBUG_COLLISION_DYNAMIC, P::eCOLLISION_DYNAMIC, 1.f },
        { UE3_DEBUG_BODY_LINEAR_VELOCITY, P::eBODY_LIN_VELOCITY, 1.f },
        { UE3_DEBUG_BODY_ANGULAR_VELOCITY, P::eBODY_ANG_VELOCITY, 1.f },
        { UE3_DEBUG_ACTOR_AXES, P::eACTOR_AXES, 1.f }
    };
    unsigned int Supported = UE3_DEBUG_NONE;
    for (const FMode& Mode : Modes)
        Supported |= Mode.Flag;
    if (Flags & ~Supported)
        return false;

    for (const FMode& Mode : Modes)
        if ((Handle->DebugFlags ^ Flags) & Mode.Flag)
            if (!Handle->Scene->setVisualizationParameter(Mode.Parameter, (Flags & Mode.Flag) ? Mode.Scale : 0.f))
                return false;
    if (!Handle->Scene->setVisualizationParameter(P::eSCALE, Flags == UE3_DEBUG_NONE ? 0.f : 1.f))
        return false;

    Handle->DebugFlags = Flags;
    // The SDK retains its previous render buffer until the next completed step.
    Handle->HasDebugFrame = false;
    return true;
}

static unsigned int DebugColor(PxU32 Color)
{
    // The contact visualizer also emits RGB literals, without an alpha byte.
    return (Color & 0xff000000u) ? Color : (Color | 0xff000000u);
}

static void VisitDebugBuffer(const PxRenderBuffer& Buffer, UE3DebugPointSink PointSink,
    UE3DebugLineSink LineSink, void* User)
{
    const PxDebugPoint* Points = Buffer.getPoints();
    for (PxU32 Index = 0; Index < Buffer.getNbPoints(); ++Index)
        PointSink(User, P(Points[Index].pos), DebugColor(Points[Index].color));

    const PxDebugLine* Lines = Buffer.getLines();
    for (PxU32 Index = 0; Index < Buffer.getNbLines(); ++Index)
        LineSink(User, P(Lines[Index].pos0), P(Lines[Index].pos1), DebugColor(Lines[Index].color0));

    const PxDebugTriangle* Triangles = Buffer.getTriangles();
    for (PxU32 Index = 0; Index < Buffer.getNbTriangles(); ++Index)
    {
        const PxDebugTriangle& Triangle = Triangles[Index];
        LineSink(User, P(Triangle.pos0), P(Triangle.pos1), DebugColor(Triangle.color0));
        LineSink(User, P(Triangle.pos1), P(Triangle.pos2), DebugColor(Triangle.color1));
        LineSink(User, P(Triangle.pos2), P(Triangle.pos0), DebugColor(Triangle.color2));
    }
}

bool UE3SceneVisitDebugBuffer(UE3PhysicsScene* Handle, UE3DebugPointSink PointSink,
    UE3DebugLineSink LineSink, void* User)
{
    if (!UE3SceneWait(Handle))
        return false;
    if (Handle->HasDebugFrame)
        VisitDebugBuffer(Handle->Scene->getRenderBuffer(), PointSink, LineSink, User);
    return true;
}

int UE3SceneRelease(UE3PhysicsScene* Handle)
{
    if (!UE3SceneDrainRetired(Handle) || Handle->ActiveBodies || !Handle->Joints.empty())
        return 0;
    Handle->Scene->release();
    CollectGeometry(Handle->Owner);
    delete Handle;
    return 1;
}

int UE3CookHullData(UE3Physics* Physics, UE3PointSpan Points, UE3IndexedMeshSink Sink, void* Context)
{
    std::vector<PxVec3> Vertices;
    PxConvexMesh* Mesh = CookConvex(Physics, Points, Vertices);
    if (!Mesh)
        return 0;
    std::vector<UE3PhysicsPoint> Output;
    std::vector<unsigned int> Triangles;
    const PxVec3* HullVertices = Mesh->getVertices();
    const PxU8* HullIndices = Mesh->getIndexBuffer();
    Output.reserve(Mesh->getNbVertices());
    for (PxU32 I = 0; I < Mesh->getNbVertices(); ++I)
    {
        const PxVec3& V = HullVertices[I];
        Output.push_back({V.x, V.y, V.z});
    }
    for (PxU32 I = 0; I < Mesh->getNbPolygons(); ++I)
    {
        PxHullPolygon Face;
        if (!Mesh->getPolygonData(I, Face))
        {
            Mesh->release();
            return 0;
        }
        const PxU8* Indices = HullIndices + Face.mIndexBase;
        const PxVec3 Normal(Face.mPlane[0], Face.mPlane[1], Face.mPlane[2]);
        const PxVec3 A = HullVertices[Indices[0]];
        for (PxU32 J = 2; J < Face.mNbVerts; ++J)
        {
            const unsigned int V1 = Indices[J - 1];
            const unsigned int V2 = Indices[J];
            const bool Outward = (HullVertices[V1] - A).cross(HullVertices[V2] - A).dot(Normal) > 0;
            Triangles.insert(Triangles.end(), {Indices[0], Outward ? V1 : V2, Outward ? V2 : V1});
        }
    }
    Mesh->release();
    if (Triangles.empty())
        return 0;
    Sink(Context, Output.data(), static_cast<unsigned int>(Output.size()), Triangles.data(),
         static_cast<unsigned int>(Triangles.size()));
    return 1;
}

namespace
{
    template<typename Index>
    PxTriangleMesh* CookTriangles(UE3Physics& Physics, UE3PointSpan Points, const Index* Indices,
        unsigned int TriangleCount, PxMeshFlags Flags)
    {
        PxTriangleMeshDesc Desc;
        std::vector<PxVec3> Vertices;
        Desc.points = PointData(Points, Vertices);
        Desc.triangles.data = Indices;
        Desc.triangles.count = TriangleCount;
        Desc.triangles.stride = sizeof(Index) * 3;
        Desc.flags = Flags;
        return Desc.isValid() ? Physics.Cooking->createTriangleMesh(Desc, Physics.SDK->getPhysicsInsertionCallback()) : nullptr;
    }

    UE3CollisionGeometry* OwnTriangles(UE3Physics& Physics, PxTriangleMesh* Mesh)
    {
        if (!Mesh)
            return nullptr;
        UE3CollisionGeometry* Geometry = new (std::nothrow) UE3CollisionGeometry{&Physics};
        if (Geometry)
            Geometry->TriangleMesh = Mesh;
        else
            Mesh->release();
        return Geometry;
    }

    PxMeshFlags StaticMeshFlags(bool FlipNormals)
    {
        PxMeshFlags Flags = PxMeshFlag::e16_BIT_INDICES;
        if (FlipNormals)
            Flags |= PxMeshFlag::eFLIPNORMALS;
        return Flags;
    }
}

UE3CollisionGeometry* UE3BspCookTriangles(UE3PhysicsScene* Scene, UE3PointSpan Points,
    const unsigned int* Indices, unsigned int TriangleCount)
{
    UE3Physics& Physics = *Scene->Owner;
    return OwnTriangles(Physics, CookTriangles(Physics, Points, Indices, TriangleCount, PxMeshFlags()));
}

UE3CollisionGeometry* UE3CookStaticMeshTriangles(UE3PhysicsScene* Scene, UE3PointSpan Points,
    const unsigned short* Indices, unsigned int TriangleCount, bool FlipNormals)
{
    UE3Physics& Physics = *Scene->Owner;
    return OwnTriangles(Physics, CookTriangles(Physics, Points, Indices, TriangleCount, StaticMeshFlags(FlipNormals)));
}

bool UE3RefreshStaticMeshTriangles(UE3CollisionGeometry* Geometry, UE3PointSpan Points,
    const unsigned short* Indices, unsigned int TriangleCount, bool FlipNormals)
{
    if (!Geometry->TriangleMesh || !Geometry->Hulls.empty())
        return false;
    std::vector<PxShape*> Shapes;
    Shapes.reserve(Geometry->AttachedBodies.size());
    for (UE3RigidBody* Body : Geometry->AttachedBodies)
    {
        if (!UE3SceneWait(Body->Owner) || Body->Actor->getNbShapes() != 1)
            return false;
        PxShape* Shape;
        Body->Actor->getShapes(&Shape, 1);
        Shapes.push_back(Shape);
    }

    PxTriangleMesh* Mesh = CookTriangles(*Geometry->Owner, Points, Indices, TriangleCount, StaticMeshFlags(FlipNormals));
    if (!Mesh)
        return false;
    const PxTriangleMeshGeometry Replacement(Mesh);
    for (PxShape* Shape : Shapes)
        Shape->setGeometry(Replacement);
    Geometry->TriangleMesh->release();
    Geometry->TriangleMesh = Mesh;
    return true;
}

UE3CollisionGeometry* UE3CookConvexGeometry(UE3PhysicsScene* Scene, const UE3PointSpan* Hulls,
    unsigned int HullCount)
{
    UE3CollisionGeometry* Geometry = new (std::nothrow) UE3CollisionGeometry{Scene->Owner};
    if (!Geometry)
        return nullptr;
    std::vector<PxVec3> Vertices;
    for (unsigned int I = 0; I < HullCount; ++I)
    {
        PxConvexMesh* Hull = CookConvex(Scene->Owner, Hulls[I], Vertices);
        if (!Hull)
        {
            ReleaseGeometry(Geometry);
            return nullptr;
        }
        Geometry->Hulls.push_back(Hull);
    }
    return Geometry;
}

static UE3CollisionGeometry* CookHeightField(UE3PhysicsScene* Scene, const UE3TerrainSample* Samples,
    unsigned int Rows, unsigned int Columns, const UE3TerrainScales& Scales,
    const UE3HeightFieldMaterial* Materials, unsigned int MaterialCount)
{
    if (MaterialCount > UE3_HEIGHTFIELD_MATERIAL_CAPACITY)
        return nullptr;
    const bool Landscape = MaterialCount != 0;
    const bool ReverseRows = Scales.Row < 0.0f;
    const bool ReverseColumns = Scales.Column < 0.0f;
    std::vector<PxHeightFieldSample> Converted(std::size_t(Rows) * Columns);
    for (unsigned int Row = 0; Row < Rows; ++Row)
    {
        const unsigned int SourceRow = ReverseRows ? Rows - Row - 1 : Row;
        for (unsigned int Column = 0; Column < Columns; ++Column)
        {
            const unsigned int SourceColumn = ReverseColumns ? Columns - Column - 1 : Column;
            PxHeightFieldSample& Sample = Converted[std::size_t(Row) * Columns + Column];
            Sample.height = Samples[std::size_t(SourceRow) * Columns + SourceColumn].Height;
            if (Row + 1 < Rows && Column + 1 < Columns)
            {
                // The marker and tessellation belong to the cell, not the reflected corner sample.
                const unsigned int CellRow = ReverseRows ? SourceRow - 1 : SourceRow;
                const unsigned int CellColumn = ReverseColumns ? SourceColumn - 1 : SourceColumn;
                const UE3TerrainSample& Cell = Samples[std::size_t(CellRow) * Columns + CellColumn];
                if (Landscape && !Cell.Hole && Cell.Material >= MaterialCount)
                    return nullptr;
                const PxU8 Material = Cell.Hole ? PxHeightFieldMaterial::eHOLE : Landscape ? Cell.Material : 0;
                Sample.materialIndex0 = Material;
                Sample.materialIndex1 = Material;
                if (Cell.ShareZerothVertex != (ReverseRows != ReverseColumns))
                    Sample.setTessFlag();
            }
        }
    }
    PxHeightFieldDesc Desc;
    Desc.nbRows = Rows;
    Desc.nbColumns = Columns;
    Desc.samples.data = Converted.data();
    Desc.samples.stride = sizeof(PxHeightFieldSample);
    Desc.flags = PxHeightFieldFlag::eNO_BOUNDARY_EDGES | PxHeightFieldFlag::eUE3_LEGACY_CONTACT;
    if (Landscape)
        Desc.flags |= PxHeightFieldFlag::eUE3_LANDSCAPE_DEPTH;
    UE3Physics& Physics = *Scene->Owner;
    PxHeightField* HeightField = Desc.isValid()
        ? Physics.Cooking->createHeightField(Desc, Physics.SDK->getPhysicsInsertionCallback()) : nullptr;
    if (!HeightField)
        return nullptr;
    UE3CollisionGeometry* Geometry = new (std::nothrow) UE3CollisionGeometry{&Physics};
    if (!Geometry)
    {
        HeightField->release();
        return nullptr;
    }
    Geometry->HeightField = HeightField;
    for (unsigned int Index = 0; Index < MaterialCount; ++Index)
    {
        const UE3HeightFieldMaterial& Entry = Materials[Index];
        PxMaterial* Material = MakeMaterial(&Physics, Entry.Material, Entry.User);
        if (!Material)
        {
            ReleaseGeometry(Geometry);
            return nullptr;
        }
        Geometry->HeightFieldMaterials.push_back(Material);
    }
    Geometry->TerrainScales = Scales;
    Geometry->TerrainOffset = PxVec3(ReverseRows ? (Rows - 1) * Scales.Row : 0.0f, 0.0f,
        ReverseColumns ? (Columns - 1) * Scales.Column : 0.0f);
    return Geometry;
}

UE3CollisionGeometry* UE3CookTerrainHeightField(UE3PhysicsScene* Scene, const UE3TerrainSample* Samples,
    unsigned int Rows, unsigned int Columns, const UE3TerrainScales& Scales)
{
    return CookHeightField(Scene, Samples, Rows, Columns, Scales, nullptr, 0);
}

UE3CollisionGeometry* UE3CookLandscapeHeightField(UE3PhysicsScene* Scene, const UE3TerrainSample* Samples,
    unsigned int Rows, unsigned int Columns, const UE3TerrainScales& Scales,
    const UE3HeightFieldMaterial* Materials, unsigned int MaterialCount)
{
    return Materials && MaterialCount ? CookHeightField(Scene, Samples, Rows, Columns, Scales, Materials, MaterialCount) : nullptr;
}

static const PxShape* GetHeightFieldShape(const UE3RigidBody* Body)
{
    PxShape* Shape = nullptr;
    if (!Body || !Body->Geometry || !Body->Geometry->HeightField ||
        Body->Actor->getShapes(&Shape, 1) != 1 || Shape->getGeometryType() != PxGeometryType::eHEIGHTFIELD)
        return nullptr;
    return Shape;
}

bool UE3HeightFieldLineCheck(const UE3RigidBody* Body, UE3PhysicsPoint Origin, UE3PhysicsPoint Direction,
    float Distance, UE3PhysicsPoint Extent, bool AnyHit, bool FetchMaterial, UE3HeightFieldHit& Hit)
{
    const PxShape* Shape = GetHeightFieldShape(Body);
    if (!Shape)
        return false;

    Hit.MaterialUser = nullptr;
    if (V(Extent).isZero())
    {
        PxRaycastHit Result;
        PxHitFlags Flags = PxHitFlag::ePOSITION | PxHitFlag::eNORMAL;
        if (AnyHit)
            Flags |= PxHitFlag::eMESH_ANY;
        if (FetchMaterial)
            Flags |= PxHitFlag::eFACE_INDEX;
        if (!PxShapeExt::raycast(*Shape, *Body->Actor, V(Origin), V(Direction), Distance, Flags, 1, &Result))
            return false;
        Hit.Position = P(Result.position);
        Hit.Normal = P(Result.normal);
        Hit.Distance = Result.distance;
        if (FetchMaterial)
            if (PxMaterial* Material = Shape->getMaterialFromInternalFaceIndex(Result.faceIndex))
                Hit.MaterialUser = Material->userData;
        return true;
    }

    PxSweepHit Result;
    if (!PxShapeExt::sweep(*Shape, *Body->Actor, V(Direction), Distance, PxBoxGeometry(V(Extent)), PxTransform(V(Origin)),
        Result, PxHitFlag::ePOSITION | PxHitFlag::eNORMAL))
        return false;
    Hit.Position = P(Result.position);
    Hit.Normal = P(Result.normal);
    Hit.Distance = Result.distance;
    return true;
}

bool UE3HeightFieldPointCheck(const UE3RigidBody* Body, UE3PhysicsPoint Location, UE3PhysicsPoint Extent)
{
    const PxShape* Shape = GetHeightFieldShape(Body);
    return Shape && PxShapeExt::overlap(*Shape, *Body->Actor, PxBoxGeometry(V(Extent)), PxTransform(V(Location)));
}

bool UE3TerrainScalesMatch(const UE3CollisionGeometry* Geometry, const UE3TerrainScales& Scales)
{
    const UE3TerrainScales& Current = Geometry->TerrainScales;
    return Current.Height == Scales.Height && Current.Row == Scales.Row && Current.Column == Scales.Column;
}

UE3RigidBody* UE3AttachFixedGeometry(UE3PhysicsScene* Scene, UE3CollisionGeometry* Geometry,
    const UE3RigidDesc& Desc)
{
    PxTransform Transform = ToPxTransform(Desc.Pose);
    if (Geometry->HeightField)
        Transform.p += Transform.rotate(Geometry->TerrainOffset);
    const bool Static = (Desc.Flags & UE3_BODY_STATIC) != 0;
    if (Scene->Owner != Geometry->Owner || (!Static && (!(Desc.Flags & UE3_BODY_KINEMATIC) || Geometry->TriangleMesh || Geometry->HeightField)) ||
        Desc.Channel >= 32 || !Transform.isValid() || !UE3SceneWait(Scene))
        return nullptr;
    PxPhysics* SDK = Scene->Owner->SDK;
    PxMaterial* BodyMaterial = MakeMaterial(Scene->Owner, Desc.Material, Desc.MaterialUser);
    if (!BodyMaterial)
        return nullptr;
    PxRigidActor* Rigid = Static ? static_cast<PxRigidActor*>(SDK->createRigidStatic(Transform))
                                : static_cast<PxRigidActor*>(SDK->createRigidDynamic(Transform));
    bool Created = Rigid != nullptr;
    const auto AddShape = [&](const PxGeometry& Shape, PxMaterial* const* Materials, PxU16 MaterialCount)
    {
        PxShapeFlags Flags = PxShapeFlag::eVISUALIZATION;
        if (Desc.Flags & UE3_BODY_COLLISION)
            Flags |= PxShapeFlag::eSCENE_QUERY_SHAPE | PxShapeFlag::eSIMULATION_SHAPE;
        PxShape* Instance = PxRigidActorExt::createExclusiveShape(*Rigid, Shape, Materials, MaterialCount, Flags);
        if (!Instance)
            return false;
        Instance->setSimulationFilterData(BodyFilterData(Desc.Channel, Desc.CollidesWith, Desc.Flags));
        return true;
    };
    if (Created && Geometry->TriangleMesh)
        Created = AddShape(PxTriangleMeshGeometry(Geometry->TriangleMesh), &BodyMaterial, 1);
    if (Created && Geometry->HeightField)
    {
        const UE3TerrainScales& Scales = Geometry->TerrainScales;
        const PxHeightFieldGeometry Field(Geometry->HeightField, PxMeshGeometryFlags(), Scales.Height,
                                          PxAbs(Scales.Row), PxAbs(Scales.Column));
        const auto& Materials = Geometry->HeightFieldMaterials;
        Created = Field.isValid() && (Materials.empty() ? AddShape(Field, &BodyMaterial, 1) :
            AddShape(Field, Materials.data(), static_cast<PxU16>(Materials.size())));
    }
    for (PxConvexMesh* Hull : Geometry->Hulls)
        if (Created)
            Created = AddShape(PxConvexMeshGeometry(Hull), &BodyMaterial, 1);
    BodyMaterial->release();
    if (Created)
    {
        if (PxRigidDynamic* Moving = Rigid->is<PxRigidDynamic>())
        {
            Created = PxRigidBodyExt::updateMassAndInertia(*Moving, Desc.Density, nullptr, true);
            if (Created)
            {
                Moving->setRigidBodyFlag(PxRigidBodyFlag::eKINEMATIC, true);
                Moving->setSolverIterationCounts(8);
            }
        }
    }
    if (Created)
    {
        UE3RigidBody* Body = AttachActor(Scene, Rigid, Desc.User, Desc.Flags);
        if (Body)
        {
            Body->Geometry = Geometry;
            Geometry->AttachedBodies.push_back(Body);
        }
        return Body;
    }
    if (Rigid)
        Rigid->release();
    return nullptr;
}

UE3RigidBody* UE3BspAttach(UE3PhysicsScene* Scene, UE3CollisionGeometry* Geometry,
    UE3BspMaterial Material, unsigned int Channel, void* MaterialUser)
{
    UE3RigidDesc Desc = {};
    Desc.Pose.QW = 1.0f;
    Desc.Material = Material;
    Desc.MaterialUser = MaterialUser;
    Desc.Channel = Channel;
    Desc.Flags = UE3_BODY_STATIC | UE3_BODY_COLLISION | UE3_BODY_RESPONSE;
    return UE3AttachFixedGeometry(Scene, Geometry, Desc);
}

int UE3RigidBodyDetach(UE3RigidBody* Actor, const UE3PhysicsScene* ExpectedScene)
{
    UE3PhysicsScene* Scene = Actor->Owner;
    if (ExpectedScene && ExpectedScene != Scene)
        return 0;
    if (!UE3SceneWait(Scene))
        return -1;
    RetireJointEndpoints(*Actor);
    Scene->Scene->removeActor(*Actor->Actor);
    for (auto It = Scene->IgnoredPairs.begin(); It != Scene->IgnoredPairs.end();)
    {
        if (It->First == Actor->Actor || It->Second == Actor->Actor)
            It = Scene->IgnoredPairs.erase(It);
        else
            ++It;
    }
    if (Actor->Geometry)
    {
        auto& Bodies = Actor->Geometry->AttachedBodies;
        Bodies.erase(std::find(Bodies.begin(), Bodies.end(), Actor));
        Actor->Geometry = nullptr;
    }
    Actor->User = nullptr;
    --Scene->ActiveBodies;
    Actor->Next = Scene->RetiredActors;
    Scene->RetiredActors = Actor;
    return 1;
}

void UE3RetireCollisionGeometry(UE3CollisionGeometry* Geometry)
{
    Geometry->Next = Geometry->Owner->RetiredGeometry;
    Geometry->Owner->RetiredGeometry = Geometry;
}

int UE3SceneDrainRetired(UE3PhysicsScene* Scene)
{
    if (!UE3SceneWait(Scene))
        return 0;
    while (UE3RigidBody* Actor = Scene->RetiredActors)
    {
        Scene->RetiredActors = Actor->Next;
        Actor->Actor->release();
        delete Actor;
    }
    CollectGeometry(Scene->Owner);
    return 1;
}

void UE3SceneSetContactSink(UE3PhysicsScene* Scene, UE3ContactSink Sink, void* User)
{
    Scene->ContactSink = Sink;
    Scene->ContactUser = User;
}

UE3RigidBody* UE3RigidBodyCreate(UE3PhysicsScene* Scene, const UE3RigidDesc& Desc,
    const UE3RigidShape* Shapes, unsigned int ShapeCount)
{
    const PxTransform Global = Pose(Desc.Pose);
    if (!Global.isValid() || Desc.Channel >= 32 || Desc.Dominance >= 32 || !UE3SceneWait(Scene))
        return nullptr;
    PxPhysics& SDK = *Scene->Owner->SDK;
    PxRigidActor* Actor = Desc.Flags & UE3_BODY_STATIC
        ? static_cast<PxRigidActor*>(SDK.createRigidStatic(Global))
        : static_cast<PxRigidActor*>(SDK.createRigidDynamic(Global));
    if (!Actor)
        return nullptr;

    PxMaterial* Material = MakeMaterial(Scene->Owner, Desc.Material, Desc.MaterialUser);
    if (!Material)
    {
        Actor->release();
        return nullptr;
    }

    for (unsigned int Index = 0; Index < ShapeCount; ++Index)
    {
        const UE3RigidShape& Source = Shapes[Index];
        const auto Add = [&](const PxGeometry& Geometry)
        {
            PxShapeFlags ShapeFlags = PxShapeFlag::eVISUALIZATION;
            if (Desc.Flags & UE3_BODY_COLLISION)
                ShapeFlags |= PxShapeFlag::eSCENE_QUERY_SHAPE | PxShapeFlag::eSIMULATION_SHAPE;
            PxShape* Shape = PxRigidActorExt::createExclusiveShape(*Actor, Geometry, *Material, ShapeFlags);
            if (!Shape)
                return false;
            Shape->setLocalPose(Pose(Source.Pose));
            Shape->setSimulationFilterData(BodyFilterData(Desc.Channel, Desc.CollidesWith, Desc.Flags));
            return true;
        };
        bool Added = false;
        switch (Source.Kind)
        {
        case UE3_SHAPE_SPHERE:
            Added = Add(PxSphereGeometry(Source.Dimensions.X));
            break;
        case UE3_SHAPE_BOX:
            Added = Add(PxBoxGeometry(V(Source.Dimensions)));
            break;
        case UE3_SHAPE_CAPSULE:
            Added = Add(PxCapsuleGeometry(Source.Dimensions.X, Source.Dimensions.Y));
            break;
        case UE3_SHAPE_CONVEX:
            {
                std::vector<PxVec3> Vertices;
                if (PxConvexMesh* Mesh = CookConvex(Scene->Owner, Source.Hull, Vertices))
                {
                    Added = Add(PxConvexMeshGeometry(Mesh));
                    Mesh->release();
                }
            }
            break;
        }
        if (!Added)
        {
            Material->release();
            Actor->release();
            return nullptr;
        }
    }
    Material->release();
    Actor->setDominanceGroup(static_cast<PxDominanceGroup>(Desc.Dominance));
    PxRigidDynamic* Body = Actor->is<PxRigidDynamic>();
    if (Body)
    {
        Body->setLinearDamping(Desc.LinearDamping);
        Body->setAngularDamping(Desc.AngularDamping);
        Body->setSleepThreshold(Desc.SleepEnergy);
        Body->setSolverIterationCounts(8);
        if (ShapeCount)
        {
            if (!PxRigidBodyExt::updateMassAndInertia(*Body, Desc.Density, nullptr, true))
            {
                Actor->release();
                return nullptr;
            }
            const float Mass = Body->getMass();
            const float Adjusted = std::pow(Mass, 0.75f) * Desc.MassScale;
            Body->setMassSpaceInertiaTensor(Body->getMassSpaceInertiaTensor() * (Adjusted / Mass));
            Body->setMass(Adjusted);
            PxTransform Center = Body->getCMassLocalPose();
            Center.p += V(Desc.CenterOfMassOffset);
            Body->setCMassLocalPose(Center);
        }
        if (Desc.Flags & UE3_BODY_THRESHOLD)
            Body->setContactReportThreshold(Desc.ContactThreshold);
        if (Desc.Flags & UE3_BODY_KINEMATIC)
            Body->setRigidBodyFlag(PxRigidBodyFlag::eKINEMATIC, true);
        else if (Desc.Flags & UE3_BODY_CCD)
            Body->setRigidBodyFlag(PxRigidBodyFlag::eENABLE_CCD, true);
    }
    UE3RigidBody* Handle = AttachActor(Scene, Actor, Desc.User, Desc.Flags);
    if (Handle && Body && !(Desc.Flags & UE3_BODY_KINEMATIC))
    {
        if (V(Desc.Velocity).magnitudeSquared() != 0)
            Body->setLinearVelocity(V(Desc.Velocity));
        else
            Body->putToSleep();
    }
    return Handle;
}

void UE3PhysicsScene::onContactModify(PxContactModifyPair* Pairs, PxU32 Count)
{
    for (PxU32 I = 0; I < Count; ++I)
    {
        PxContactModifyPair& Pair = Pairs[I];
        const PxU32 FieldIndex = Pair.shape[0]->getGeometryType() == PxGeometryType::eHEIGHTFIELD ? 0 : 1;
        const PxU32 OtherIndex = FieldIndex ^ 1;
        PxHeightFieldGeometry Field;
        if (!(Pair.shape[FieldIndex]->getSimulationFilterData().word1 & UE3_BODY_TERRAIN_UNDERNEATH) ||
            !Pair.shape[FieldIndex]->getHeightFieldGeometry(Field) ||
            !(Field.heightField->getFlags() & PxHeightFieldFlag::eUE3_LEGACY_CONTACT))
            continue;
        const PxBounds3 Bounds = PxGeometryQuery::getWorldBounds(Pair.shape[OtherIndex]->getGeometry().any(),
            Pair.transform[OtherIndex], 1.0f);
        for (PxU32 Point = 0; Point < Pair.contacts.size(); ++Point)
        {
            const PxU32 Face = Pair.contacts.getInternalFaceIndex1(Point);
            if (Face == PXC_CONTACT_NO_FACE_INDEX)
                continue;
            PxTriangle Triangle;
            PxMeshQuery::getTriangle(Field, Pair.transform[FieldIndex], Face, Triangle);
            if (Bounds.maximum.z < PxMin(PxMin(Triangle.verts[0].z, Triangle.verts[1].z), Triangle.verts[2].z))
                Pair.contacts.ignore(Point);
        }
    }
}

void UE3PhysicsScene::onContact(const PxContactPairHeader& Header, const PxContactPair* Pairs, PxU32 Count)
{
    if (!ContactSink || (Header.flags & (PxContactPairHeaderFlag::eREMOVED_ACTOR_0 | PxContactPairHeaderFlag::eREMOVED_ACTOR_1)))
        return;
    const UE3RigidBody* B0 = static_cast<const UE3RigidBody*>(Header.actors[0]->userData);
    const UE3RigidBody* B1 = static_cast<const UE3RigidBody*>(Header.actors[1]->userData);
    if (!B0 || !B1)
        return;
    const auto GetVelocity = [](const PxActor* Actor, const PxVec3& Position)
    {
        const PxRigidBody* Body = Actor->is<PxRigidBody>();
        return Body ? PxRigidBodyExt::getVelocityAtPos(*Body, Position) : PxVec3(PxZero);
    };
    std::vector<UE3ContactPoint> Contacts;
    PxVec3 NormalForce(PxZero), FrictionForce(PxZero);
    for (PxU32 I = 0; I < Count; ++I)
    {
        const PxContactPair& Pair = Pairs[I];
        if (Pair.flags & (PxContactPairFlag::eREMOVED_SHAPE_0 | PxContactPairFlag::eREMOVED_SHAPE_1))
            continue;
        if (!Pair.contactCount)
            continue;
        const float Order = (Pair.flags & PxContactPairFlag::eINTERNAL_CONTACTS_ARE_FLIPPED) ? -1.0f : 1.0f;
        const PxContactPatch* Patches = reinterpret_cast<const PxContactPatch*>(Pair.contactPatches);
        FrictionForce += Patches->solvedFrictionImpulse * (Order / LastStep);
        std::vector<PxContactPairPoint> Buffer(Pair.contactCount);
        const PxU32 Points = Pair.extractContacts(Buffer.data(), Pair.contactCount);
        PxMaterial* Materials[2] = {nullptr, nullptr};
        Pair.shapes[0]->getMaterials(&Materials[0], 1);
        Pair.shapes[1]->getMaterials(&Materials[1], 1);
        for (PxU32 N = 0; N < Points; ++N)
        {
            const PxContactPairPoint& Pt = Buffer[N];
            NormalForce += Pt.impulse * (Order / LastStep);
            Contacts.push_back({P(Pt.position), P(Pt.normal * Order),
                {P(GetVelocity(Header.actors[0], Pt.position)), P(GetVelocity(Header.actors[1], Pt.position))},
                {Materials[0] ? Materials[0]->userData : nullptr, Materials[1] ? Materials[1]->userData : nullptr},
                Pt.separation});
        }
    }
    if (Contacts.empty())
        return;
    const UE3Contact Contact = {{B0->User, B1->User}, {B0->Flags, B1->Flags}, Contacts.data(),
        static_cast<unsigned int>(Contacts.size()), P(NormalForce), P(FrictionForce)};
    ContactSink(ContactUser, Contact);
}

int UE3RigidBodyRead(UE3RigidBody* Body, UE3PhysicsPoint At, UE3RigidState& State)
{
    if (!UE3SceneWait(Body->Owner))
        return 0;
    const PxTransform Transform = Body->Actor->getGlobalPose();
    State = {};
    State.Pose = {P(Transform.p), Transform.q.x, Transform.q.y, Transform.q.z, Transform.q.w};
    State.Flags = Body->Flags;
    State.CenterOfMass = P(Transform.p);
    if (const PxRigidBody* Dynamic = Body->Actor->is<PxRigidBody>())
    {
        State.LinearVelocity = P(Dynamic->getLinearVelocity());
        State.AngularVelocity = P(Dynamic->getAngularVelocity());
        State.CenterOfMass = P(Transform.transform(Dynamic->getCMassLocalPose().p));
        State.PointVelocity = P(PxRigidBodyExt::getVelocityAtPos(*Dynamic, V(At)));
        State.Mass = Dynamic->getMass();
    }
    return 1;
}

namespace
{
    template<class Apply> void VisitShapes(PxRigidActor& Actor, Apply&& Func)
    {
        std::vector<PxShape*> Shapes(Actor.getNbShapes());
        const PxU32 Count = Actor.getShapes(Shapes.data(), static_cast<PxU32>(Shapes.size()));
        for (PxU32 Index = 0; Index < Count; ++Index)
            Func(*Shapes[Index]);
    }

    bool SetBodyFlags(UE3RigidBody& Body, unsigned int NewFlags)
    {
        const unsigned int Changed = Body.Flags ^ NewFlags;
        if (!Changed)
            return false;
        Body.Flags = NewFlags;
        VisitShapes(*Body.Actor, [&](PxShape& Shape)
        {
            PxFilterData Filter = Shape.getSimulationFilterData();
            Filter.word1 = NewFlags;
            Shape.setSimulationFilterData(Filter);
            if (Changed & UE3_BODY_COLLISION)
            {
                Shape.setFlag(PxShapeFlag::eSIMULATION_SHAPE, (NewFlags & UE3_BODY_COLLISION) != 0);
                Shape.setFlag(PxShapeFlag::eSCENE_QUERY_SHAPE, (NewFlags & UE3_BODY_COLLISION) != 0);
            }
        });
        return true;
    }

    void RefreshFlags(UE3RigidBody& Body, unsigned int Bit, bool Enabled)
    {
        if (SetBodyFlags(Body, Enabled ? Body.Flags | Bit : Body.Flags & ~Bit))
            Body.Owner->Scene->resetFiltering(*Body.Actor);
    }
}

namespace
{
    PxRigidDynamic* SimulatedBody(UE3RigidBody* Handle)
    {
        return UE3RigidBodyIsKinematic(Handle) ? nullptr : Handle->Actor->is<PxRigidDynamic>();
    }

    bool ApplyForce(UE3RigidBody* Handle, UE3PhysicsPoint Force, const UE3PhysicsPoint* Position, PxForceMode::Enum Mode)
    {
        PxRigidDynamic* Body = SimulatedBody(Handle);
        const PxVec3 Value = ToPxVector(Force);
        if (!Body || !Value.isFinite() || (Position && !ToPxVector(*Position).isFinite()) || !UE3SceneWait(Handle->Owner))
            return false;
        if (Position)
        {
            // The SDK's point-force helper accepts force or momentum, but not a velocity change.
            const bool VelocityChange = Mode == PxForceMode::eVELOCITY_CHANGE;
            const PxVec3 Load = VelocityChange ? Value * Body->getMass() : Value;
            PxRigidBodyExt::addForceAtPos(*Body, Load, ToPxVector(*Position), VelocityChange ? PxForceMode::eIMPULSE : Mode);
        }
        else
        {
            Body->addForce(Value, Mode);
        }
        Body->wakeUp();
        return true;
    }
}

bool UE3RigidBodySetLinearVelocity(UE3RigidBody* Handle, UE3PhysicsPoint Velocity, bool Additive)
{
    PxRigidDynamic* Body = SimulatedBody(Handle);
    if (!Body || !UE3SceneWait(Handle->Owner))
        return false;
    const PxVec3 NewVelocity = ToPxVector(Velocity) + (Additive ? Body->getLinearVelocity() : PxVec3(PxZero));
    if (!NewVelocity.isFinite())
        return false;
    Body->setLinearVelocity(NewVelocity);
    return true;
}

bool UE3RigidBodySetAngularVelocity(UE3RigidBody* Handle, UE3PhysicsPoint Velocity,
    bool Additive, const UE3PhysicsPoint* RotationCenter)
{
    PxRigidDynamic* Body = SimulatedBody(Handle);
    if (!Body || !UE3SceneWait(Handle->Owner))
        return false;
    const PxVec3 Turn = ToPxVector(Velocity);
    const PxVec3 NewAngular = Turn + (Additive ? Body->getAngularVelocity() : PxVec3(PxZero));
    if (!NewAngular.isFinite())
        return false;
    if (RotationCenter)
    {
        const PxVec3 CenterOfMass = Body->getGlobalPose().transform(Body->getCMassLocalPose().p);
        PxVec3 NewLinear = Turn.cross(CenterOfMass - ToPxVector(*RotationCenter));
        if (Additive)
            NewLinear += Body->getLinearVelocity();
        if (!NewLinear.isFinite())
            return false;
        Body->setLinearVelocity(NewLinear);
    }
    Body->setAngularVelocity(NewAngular);
    return true;
}

bool UE3RigidBodyAddForce(UE3RigidBody* Handle, UE3PhysicsPoint Force, const UE3PhysicsPoint* Position)
{
    return ApplyForce(Handle, Force, Position, PxForceMode::eFORCE);
}

bool UE3RigidBodyAddTorque(UE3RigidBody* Handle, UE3PhysicsPoint Torque)
{
    PxRigidDynamic* Body = SimulatedBody(Handle);
    const PxVec3 Value = ToPxVector(Torque);
    if (!Body || !Value.isFinite() || !UE3SceneWait(Handle->Owner))
        return false;
    Body->addTorque(Value, PxForceMode::eFORCE);
    Body->wakeUp();
    return true;
}

bool UE3RigidBodyAddImpulse(UE3RigidBody* Handle, UE3PhysicsPoint Impulse,
    const UE3PhysicsPoint* Position, bool VelocityChange)
{
    return ApplyForce(Handle, Impulse, Position, VelocityChange ? PxForceMode::eVELOCITY_CHANGE : PxForceMode::eIMPULSE);
}

bool UE3RigidBodySetAwake(UE3RigidBody* Handle, bool Awake)
{
    if (!UE3SceneWait(Handle->Owner))
        return false;
    PxRigidDynamic* Body = Handle->Actor->is<PxRigidDynamic>();
    if (Body && !UE3RigidBodyIsKinematic(Handle))
    {
        if (Awake)
            Body->wakeUp();
        else
            Body->putToSleep();
    }
    return true;
}

bool UE3RigidBodyGetAwake(UE3RigidBody* Handle, bool& Awake)
{
    if (!UE3SceneWait(Handle->Owner))
        return false;
    const PxRigidDynamic* Body = Handle->Actor->is<PxRigidDynamic>();
    Awake = Body && !Body->isSleeping();
    return true;
}

bool DifferentPose(const PxTransform& A, const PxTransform& B, float MatrixTolerance)
{
    const auto Different = [MatrixTolerance](const PxVec3& U, const PxVec3& V)
    {
        const PxVec3 D = (U - V).abs();
        return PxMax(D.x, PxMax(D.y, D.z)) > MatrixTolerance;
    };
    const PxMat33 BasisA(A.q), BasisB(B.q);
    return Different(A.p, B.p) || Different(BasisA[0], BasisB[0]) ||
           Different(BasisA[1], BasisB[1]) || Different(BasisA[2], BasisB[2]);
}

void UpdateKinematicPose(PxRigidDynamic& Body, const PxTransform& Pose, bool Teleport, float MatrixTolerance)
{
    const PxTransform Current = Body.getGlobalPose();
    PxTransform Pending;
    const bool HasPending = Body.getKinematicTarget(Pending);
    if (Teleport && DifferentPose(Current, Pose, MatrixTolerance))
    {
        Body.setGlobalPose(Pose);
        Body.setKinematicTarget(Pose);
    }
    else if (DifferentPose(HasPending ? Pending : Current, Pose, MatrixTolerance))
    {
        Body.setKinematicTarget(Pose);
    }
}

static void SetBodyPose(UE3RigidBody* Handle, const PxTransform& Pose, float MatrixTolerance)
{
    if (UE3RigidBodyIsKinematic(Handle))
        UpdateKinematicPose(*Handle->Actor->is<PxRigidDynamic>(), Pose, true, MatrixTolerance);
    else if (DifferentPose(Handle->Actor->getGlobalPose(), Pose, MatrixTolerance))
        Handle->Actor->setGlobalPose(Pose);
}

bool UE3RigidBodySetPose(UE3RigidBody* Handle, const UE3PhysicsPoint* Position, const UE3PhysicsRotation* Rotation)
{
    if (!UE3SceneWait(Handle->Owner))
        return false;
    PxTransform Pose = Handle->Actor->getGlobalPose();
    if (Position)
        Pose.p = ToPxVector(*Position);
    if (Rotation)
        Pose.q = PxQuat(Rotation->X, Rotation->Y, Rotation->Z, Rotation->W);
    if (!Pose.isValid())
        return false;
    SetBodyPose(Handle, Pose, 0.0f);
    return true;
}

bool UE3RigidBodyTranslate(UE3RigidBody* Handle, UE3PhysicsPoint Delta)
{
    if (!UE3SceneWait(Handle->Owner))
        return false;
    PxTransform Pose = Handle->Actor->getGlobalPose();
    Pose.p += ToPxVector(Delta);
    if (!Pose.p.isFinite())
        return false;
    SetBodyPose(Handle, Pose, 0.0f);
    return true;
}

bool UE3RigidBodyTeleport(UE3RigidBody* Handle, const UE3RigidPose& Pose, float MatrixTolerance)
{
    const PxTransform Next = ToPxTransform(Pose);
    if (!UE3RigidBodyIsDynamic(Handle) || !Next.isValid() || !UE3SceneWait(Handle->Owner))
        return false;
    SetBodyPose(Handle, Next, MatrixTolerance);
    return true;
}

bool UE3RigidBodyIsDynamic(const UE3RigidBody* Handle)
{
    return !(Handle->Flags & UE3_BODY_STATIC);
}

bool UE3RigidBodyIsKinematic(const UE3RigidBody* Handle)
{
    return (Handle->Flags & (UE3_BODY_STATIC | UE3_BODY_KINEMATIC)) == UE3_BODY_KINEMATIC;
}

bool UE3RigidBodyMoveKinematic(UE3RigidBody* Handle, const UE3RigidPose& Target, float MatrixTolerance)
{
    if (!UE3RigidBodyIsKinematic(Handle))
        return false;
    PxRigidDynamic* Body = Handle->Actor->is<PxRigidDynamic>();
    const PxTransform Next = ToPxTransform(Target);
    if (!Next.isValid() || !UE3SceneWait(Handle->Owner))
        return false;

    UpdateKinematicPose(*Body, Next, false, MatrixTolerance);
    return true;
}

int UE3RigidBodySetFixed(UE3RigidBody* Body, int Fixed)
{
    if (!UE3SceneWait(Body->Owner))
        return 0;
    if (PxRigidDynamic* Dynamic = Body->Actor->is<PxRigidDynamic>())
    {
        if (Fixed)
            Dynamic->setRigidBodyFlag(PxRigidBodyFlag::eENABLE_CCD, false);
        Dynamic->setRigidBodyFlag(PxRigidBodyFlag::eKINEMATIC, Fixed != 0);
        if (!Fixed && (Body->Flags & UE3_BODY_CCD))
            Dynamic->setRigidBodyFlag(PxRigidBodyFlag::eENABLE_CCD, true);
        RefreshFlags(*Body, UE3_BODY_KINEMATIC, Fixed != 0);
    }
    return 1;
}

int UE3RigidBodySetCollision(UE3RigidBody* Body, int Collision)
{
    if (!UE3SceneWait(Body->Owner))
        return 0;
    RefreshFlags(*Body, UE3_BODY_COLLISION, Collision != 0);
    return 1;
}

int UE3RigidBodySetResponse(UE3RigidBody* Body, int Response)
{
    if (!UE3SceneWait(Body->Owner))
        return 0;
    RefreshFlags(*Body, UE3_BODY_RESPONSE, Response != 0);
    return 1;
}

bool UE3RigidBodySetCollisionChannels(UE3RigidBody* Body, unsigned int Channel, unsigned int CollidesWith)
{
    if (Channel >= 32 || !UE3SceneWait(Body->Owner))
        return false;
    VisitShapes(*Body->Actor, [&](PxShape& Shape)
    {
        PxFilterData Current = Shape.getSimulationFilterData();
        const PxFilterData Mask = BodyFilterData(Channel, CollidesWith, Body->Flags);
        if (Current.word2 != Mask.word2 || Current.word3 != Mask.word3)
        {
            Current.word2 = Mask.word2;
            Current.word3 = Mask.word3;
            Shape.setSimulationFilterData(Current);
        }
    });
    return true;
}

bool UE3RigidBodySetNotify(UE3RigidBody* Body, bool Notify)
{
    if (!UE3SceneWait(Body->Owner))
        return false;
    // An explicit notification toggle selects the ordinary group, not the force-threshold group.
    const unsigned int Flags = Body->Flags & ~(UE3_BODY_NOTIFY | UE3_BODY_THRESHOLD);
    SetBodyFlags(*Body, Notify ? Flags | UE3_BODY_NOTIFY : Flags);
    return true;
}

bool UE3RigidBodySetDominance(UE3RigidBody* Body, unsigned int Group)
{
    PxRigidDynamic* Actor = SimulatedBody(Body);
    if (!Actor || Group >= 32 || !UE3SceneWait(Body->Owner))
        return false;
    if (Actor->getDominanceGroup() != Group)
    {
        Actor->setDominanceGroup(static_cast<PxDominanceGroup>(Group));
        RefreshJointDominance(*Body);
    }
    return true;
}

int UE3RigidBodySetThreshold(UE3RigidBody* Body, float Threshold)
{
    if (!UE3SceneWait(Body->Owner))
        return 0;
    if (PxRigidDynamic* Dynamic = Body->Actor->is<PxRigidDynamic>())
    {
        Dynamic->setContactReportThreshold(Threshold < 0 ? PX_MAX_REAL : Threshold);
        const unsigned int Flags = Body->Flags & ~UE3_BODY_THRESHOLD;
        SetBodyFlags(*Body, Threshold >= 0 && (Flags & UE3_BODY_NOTIFY) ? Flags | UE3_BODY_THRESHOLD : Flags);
    }
    return 1;
}

int UE3RigidBodySetMaterial(UE3RigidBody* Body, UE3BspMaterial Material, void* User,
    float LinearDamping, float AngularDamping)
{
    if (!UE3SceneWait(Body->Owner))
        return 0;
    PxMaterial* Updated = MakeMaterial(Body->Owner->Owner, Material, User);
    if (!Updated)
        return 0;
    VisitShapes(*Body->Actor, [&](PxShape& Shape) { Shape.setMaterials(&Updated, 1); });
    Updated->release();
    if (PxRigidDynamic* Dynamic = Body->Actor->is<PxRigidDynamic>())
    {
        Dynamic->setLinearDamping(LinearDamping);
        Dynamic->setAngularDamping(AngularDamping);
    }
    return 1;
}

void UE3ClearMaterialUser(UE3Physics* Physics, const void* User)
{
    // Contact sinks run from fetchResults on the UE3 thread; solver workers do not read userData.
    PxPhysics& SDK = *Physics->SDK;
    std::vector<PxMaterial*> Materials(SDK.getNbMaterials());
    const PxU32 Count = SDK.getMaterials(Materials.data(), static_cast<PxU32>(Materials.size()));
    for (PxU32 Index = 0; Index < Count; ++Index)
        if (Materials[Index]->userData == User)
            Materials[Index]->userData = nullptr;
}
