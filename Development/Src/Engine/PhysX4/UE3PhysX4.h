#pragma once

#ifdef UE3_PHYSX4_EXPORTS
#define UE3_PHYSX4_API __declspec(dllexport)
#else
#define UE3_PHYSX4_API __declspec(dllimport)
#endif

struct UE3Physics;
struct UE3PhysicsScene;
struct UE3CollisionGeometry;
struct UE3RigidBody;
typedef void (__cdecl *UE3PhysicsReport)(int Code, const char* Message, const char* File, int Line);

struct UE3PhysicsPoint { float X, Y, Z; };
enum UE3PhysicsDebugFlag : unsigned int
{
    UE3_DEBUG_NONE = 0,
    UE3_DEBUG_WORLD_AXES = 1u << 0,
    UE3_DEBUG_BODY_AXES = 1u << 1,
    UE3_DEBUG_BODY_MASS_AXES = 1u << 2,
    UE3_DEBUG_CONTACT_POINT = 1u << 3,
    UE3_DEBUG_CONTACT_NORMAL = 1u << 4,
    UE3_DEBUG_CONTACT_ERROR = 1u << 5,
    UE3_DEBUG_CONTACT_FORCE = 1u << 6,
    UE3_DEBUG_JOINT_LIMITS = 1u << 7,
    UE3_DEBUG_JOINT_LOCAL_AXES = 1u << 8,
    UE3_DEBUG_COLLISION_AABBS = 1u << 9,
    UE3_DEBUG_COLLISION_SHAPES = 1u << 10,
    UE3_DEBUG_COLLISION_AXES = 1u << 11,
    UE3_DEBUG_COLLISION_COMPOUNDS = 1u << 12,
    UE3_DEBUG_COLLISION_FNORMALS = 1u << 13,
    UE3_DEBUG_COLLISION_EDGES = 1u << 14,
    UE3_DEBUG_COLLISION_STATIC = 1u << 15,
    UE3_DEBUG_COLLISION_DYNAMIC = 1u << 16,
    UE3_DEBUG_BODY_LINEAR_VELOCITY = 1u << 17,
    UE3_DEBUG_BODY_ANGULAR_VELOCITY = 1u << 18,
    UE3_DEBUG_ACTOR_AXES = 1u << 19
};
typedef void (__cdecl *UE3DebugPointSink)(void* User, UE3PhysicsPoint Position, unsigned int Color);
typedef void (__cdecl *UE3DebugLineSink)(void* User, UE3PhysicsPoint Start, UE3PhysicsPoint End, unsigned int Color);
struct UE3PhysicsRotation
{
    float X, Y, Z, W;
};
struct UE3PointSpan { const UE3PhysicsPoint* Data; unsigned int Count; };
struct UE3BspMaterial { float Friction, Restitution; };
struct UE3TerrainSample
{
    short Height;
    bool Hole, ShareZerothVertex;
    unsigned char Material;
};
enum { UE3_HEIGHTFIELD_MATERIAL_CAPACITY = 127 };
struct UE3HeightFieldMaterial { UE3BspMaterial Material; void* User; };
struct UE3HeightFieldHit
{
    UE3PhysicsPoint Position, Normal;
    float Distance;
    void* MaterialUser;
};
struct UE3TerrainScales { float Height, Row, Column; };
struct UE3RigidPose
{
    UE3PhysicsPoint Position;
    float QX, QY, QZ, QW;
};
enum UE3ShapeKind { UE3_SHAPE_SPHERE, UE3_SHAPE_BOX, UE3_SHAPE_CAPSULE, UE3_SHAPE_CONVEX };
struct UE3RigidState
{
    UE3RigidPose Pose;
    UE3PhysicsPoint LinearVelocity, AngularVelocity, CenterOfMass, PointVelocity;
    float Mass;
    unsigned int Flags;
};
struct UE3RigidShape
{
    UE3ShapeKind Kind;
    UE3RigidPose Pose;
    UE3PhysicsPoint Dimensions;
    UE3PointSpan Hull;
};
enum UE3RigidFlags
{
    UE3_BODY_STATIC = 1 << 0,
    UE3_BODY_KINEMATIC = 1 << 1,
    UE3_BODY_COLLISION = 1 << 2,
    UE3_BODY_RESPONSE = 1 << 3,
    UE3_BODY_NOTIFY = 1 << 4,
    UE3_BODY_THRESHOLD = 1 << 5,
    UE3_BODY_CCD = 1 << 6,
    UE3_BODY_TERRAIN_UNDERNEATH = 1 << 7
};
struct UE3RigidDesc
{
    UE3RigidPose Pose;
    UE3PhysicsPoint Velocity, CenterOfMassOffset;
    void* User;
    void* MaterialUser;
    UE3BspMaterial Material;
    float Density, MassScale, LinearDamping, AngularDamping, SleepEnergy, ContactThreshold;
    unsigned int Channel, CollidesWith, Dominance, Flags;
};
struct UE3ContactPoint
{
    UE3PhysicsPoint Position, Normal, Velocity[2];
    void* MaterialUser[2];
    float Separation;
};
struct UE3Contact
{
    void* BodyUser[2];
    unsigned int BodyFlags[2];
    const UE3ContactPoint* Points;
    unsigned int Count;
    UE3PhysicsPoint NormalForce, FrictionForce;
};
typedef void (__cdecl *UE3ContactSink)(void* User, const UE3Contact& Contact);
enum UE3TetraResult { UE3_TETRA_CREATED, UE3_TETRA_EMPTY_SURFACE, UE3_TETRA_FAILED };
typedef void (__cdecl *UE3IndexedMeshSink)(void* Context, const UE3PhysicsPoint* Points, unsigned int PointCount,
    const unsigned int* Indices, unsigned int IndexCount);
typedef UE3IndexedMeshSink UE3TetraSink;

extern "C"
{
    UE3_PHYSX4_API UE3TetraResult UE3Tetrahedralize(const UE3PhysicsPoint* Points, unsigned int PointCount,
        const unsigned int* Indices, unsigned int IndexCount, unsigned int Subdivision,
        unsigned int SimplifySubdivision, int GenerateIsoSurface, UE3IndexedMeshSink Sink, void* Context);
    UE3_PHYSX4_API UE3Physics* UE3PhysicsCreate(UE3PhysicsReport Report, unsigned int WorkerCount);
    UE3_PHYSX4_API int UE3PhysicsRelease(UE3Physics* Physics);
    UE3_PHYSX4_API UE3PhysicsScene* UE3SceneCreate(UE3Physics* Physics, float X, float Y, float Z);
    UE3_PHYSX4_API void UE3SceneSetContactSink(UE3PhysicsScene* Scene, UE3ContactSink Sink, void* User);
    UE3_PHYSX4_API UE3RigidBody* UE3RigidBodyCreate(UE3PhysicsScene* Scene, const UE3RigidDesc& Desc,
        const UE3RigidShape* Shapes, unsigned int ShapeCount);
    UE3_PHYSX4_API int UE3RigidBodyRead(UE3RigidBody* Body, UE3PhysicsPoint At, UE3RigidState& State);
    UE3_PHYSX4_API bool UE3SetRigidBodyPairIgnored(UE3RigidBody* First, UE3RigidBody* Second, bool Ignored);
    UE3_PHYSX4_API bool UE3RigidBodySetLinearVelocity(UE3RigidBody* Body, UE3PhysicsPoint Velocity, bool Additive);
    UE3_PHYSX4_API bool UE3RigidBodySetAngularVelocity(UE3RigidBody* Body, UE3PhysicsPoint Velocity,
        bool Additive, const UE3PhysicsPoint* RotationCenter);
    UE3_PHYSX4_API bool UE3RigidBodyAddForce(UE3RigidBody* Body, UE3PhysicsPoint Force, const UE3PhysicsPoint* Position);
    UE3_PHYSX4_API bool UE3RigidBodyAddTorque(UE3RigidBody* Body, UE3PhysicsPoint Torque);
    UE3_PHYSX4_API bool UE3RigidBodyAddImpulse(UE3RigidBody* Body, UE3PhysicsPoint Impulse,
        const UE3PhysicsPoint* Position, bool VelocityChange);
    UE3_PHYSX4_API bool UE3RigidBodySetAwake(UE3RigidBody* Body, bool Awake);
    UE3_PHYSX4_API bool UE3RigidBodyGetAwake(UE3RigidBody* Body, bool& Awake);
    UE3_PHYSX4_API bool UE3RigidBodySetPose(UE3RigidBody* Body, const UE3PhysicsPoint* Position,
        const UE3PhysicsRotation* Rotation);
    UE3_PHYSX4_API bool UE3RigidBodyTranslate(UE3RigidBody* Body, UE3PhysicsPoint Delta);
    UE3_PHYSX4_API bool UE3RigidBodyTeleport(UE3RigidBody* Body, const UE3RigidPose& Pose, float MatrixTolerance);
    UE3_PHYSX4_API bool UE3RigidBodyIsDynamic(const UE3RigidBody* Body);
    UE3_PHYSX4_API bool UE3RigidBodyIsKinematic(const UE3RigidBody* Body);
    UE3_PHYSX4_API bool UE3RigidBodyMoveKinematic(UE3RigidBody* Body, const UE3RigidPose& Target, float MatrixTolerance);
    UE3_PHYSX4_API int UE3RigidBodySetFixed(UE3RigidBody* Body, int Fixed);
    UE3_PHYSX4_API int UE3RigidBodySetCollision(UE3RigidBody* Body, int Collision);
    UE3_PHYSX4_API int UE3RigidBodySetResponse(UE3RigidBody* Body, int Response);
    UE3_PHYSX4_API bool UE3RigidBodySetCollisionChannels(UE3RigidBody* Body, unsigned int Channel, unsigned int CollidesWith);
    UE3_PHYSX4_API bool UE3RigidBodySetNotify(UE3RigidBody* Body, bool Notify);
    UE3_PHYSX4_API bool UE3RigidBodySetDominance(UE3RigidBody* Body, unsigned int Group);
    UE3_PHYSX4_API int UE3RigidBodySetThreshold(UE3RigidBody* Body, float Threshold);
    UE3_PHYSX4_API int UE3RigidBodySetMaterial(UE3RigidBody* Body, UE3BspMaterial Material, void* User,
        float LinearDamping, float AngularDamping);
    UE3_PHYSX4_API void UE3ClearMaterialUser(UE3Physics* Physics, const void* User);
    UE3_PHYSX4_API void UE3SceneSetGravity(UE3PhysicsScene* Scene, float X, float Y, float Z);
    UE3_PHYSX4_API int UE3SceneSimulate(UE3PhysicsScene* Scene, float Step);
    UE3_PHYSX4_API int UE3SceneWait(UE3PhysicsScene* Scene);
    UE3_PHYSX4_API bool UE3SceneSetDebugFlags(UE3PhysicsScene* Scene, unsigned int Flags);
    UE3_PHYSX4_API bool UE3SceneVisitDebugBuffer(UE3PhysicsScene* Scene, UE3DebugPointSink PointSink,
        UE3DebugLineSink LineSink, void* User);
    UE3_PHYSX4_API int UE3CookHullData(UE3Physics* Physics, UE3PointSpan Points, UE3IndexedMeshSink Sink, void* Context);
    UE3_PHYSX4_API UE3CollisionGeometry* UE3BspCookTriangles(UE3PhysicsScene* Scene, UE3PointSpan Points,
        const unsigned int* Indices, unsigned int TriangleCount);
    UE3_PHYSX4_API UE3CollisionGeometry* UE3CookStaticMeshTriangles(UE3PhysicsScene* Scene, UE3PointSpan Points,
        const unsigned short* Indices, unsigned int TriangleCount, bool FlipNormals);
    UE3_PHYSX4_API bool UE3RefreshStaticMeshTriangles(UE3CollisionGeometry* Geometry, UE3PointSpan Points,
        const unsigned short* Indices, unsigned int TriangleCount, bool FlipNormals);
    UE3_PHYSX4_API UE3CollisionGeometry* UE3CookTerrainHeightField(UE3PhysicsScene* Scene, const UE3TerrainSample* Samples,
        unsigned int Rows, unsigned int Columns, const UE3TerrainScales& Scales);
    UE3_PHYSX4_API UE3CollisionGeometry* UE3CookLandscapeHeightField(UE3PhysicsScene* Scene, const UE3TerrainSample* Samples,
        unsigned int Rows, unsigned int Columns, const UE3TerrainScales& Scales,
        const UE3HeightFieldMaterial* Materials, unsigned int MaterialCount);
    UE3_PHYSX4_API bool UE3HeightFieldLineCheck(const UE3RigidBody* Body, UE3PhysicsPoint Origin,
        UE3PhysicsPoint Direction, float Distance, UE3PhysicsPoint Extent, bool AnyHit, bool FetchMaterial, UE3HeightFieldHit& Hit);
    UE3_PHYSX4_API bool UE3HeightFieldPointCheck(const UE3RigidBody* Body, UE3PhysicsPoint Location, UE3PhysicsPoint Extent);
    UE3_PHYSX4_API bool UE3TerrainScalesMatch(const UE3CollisionGeometry* Geometry, const UE3TerrainScales& Scales);
    UE3_PHYSX4_API UE3RigidBody* UE3AttachFixedGeometry(UE3PhysicsScene* Scene, UE3CollisionGeometry* Geometry,
        const UE3RigidDesc& Desc);
    UE3_PHYSX4_API UE3CollisionGeometry* UE3CookConvexGeometry(UE3PhysicsScene* Scene, const UE3PointSpan* Hulls,
        unsigned int HullCount);
    UE3_PHYSX4_API UE3RigidBody* UE3BspAttach(UE3PhysicsScene* Scene, UE3CollisionGeometry* Geometry,
        UE3BspMaterial Material, unsigned int Channel, void* MaterialUser);
    // 1 removed, 0 different scene, -1 simulation results could not be fetched.
    UE3_PHYSX4_API int UE3RigidBodyDetach(UE3RigidBody* Actor, const UE3PhysicsScene* ExpectedScene);
    UE3_PHYSX4_API void UE3RetireCollisionGeometry(UE3CollisionGeometry* Geometry);
    UE3_PHYSX4_API int UE3SceneDrainRetired(UE3PhysicsScene* Scene);
    UE3_PHYSX4_API int UE3SceneRelease(UE3PhysicsScene* Scene);
}
