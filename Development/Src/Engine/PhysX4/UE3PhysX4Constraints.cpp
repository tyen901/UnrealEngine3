#include "UE3PhysX4Private.h"
#include "UE3PhysX4Pulley.h"
#include <algorithm>
#include <new>

struct UE3Joint
{
    UE3PhysicsScene* Owner;
    PxConstraint* Native;
    PxD6Joint* D6;
    bool IsD6;
    PxRigidDynamic* Proxy;
    void* User;
    UE3RigidBody* Endpoints[2] = {nullptr, nullptr};
    UE3JointBreakSink OnInvalidated = nullptr;
    UE3BoneSpringDriveParams SpringParams = {};
    bool SpringLinear = false, SpringAngular = false;
};

namespace
{
    PxD6Motion::Enum Motion(UE3D6Motion Axis)
    {
        switch (Axis)
        {
        case UE3_D6_FREE: return PxD6Motion::eFREE;
        case UE3_D6_LIMITED: return PxD6Motion::eLIMITED;
        default: return PxD6Motion::eLOCKED;
        }
    }

    PxJointLinearLimit DistanceLimit(const UE3D6Limit& Limit, const PxTolerancesScale& Tolerances)
    {
        return Limit.Soft ? PxJointLinearLimit(Limit.Extent, PxSpring(Limit.Stiffness, Limit.Damping))
                          : PxJointLinearLimit(Tolerances, Limit.Extent);
    }

    bool AngularLimits(PxD6Joint& Joint, const UE3D6AngularLimits& Limits)
    {
        const UE3D6Limit& Twist = Limits.TwistLimit;
        PxJointAngularLimitPair TwistLimit = Joint.getTwistLimit();
        if (Limits.Twist == UE3_D6_LIMITED)
        {
            TwistLimit = Twist.Soft ? PxJointAngularLimitPair(-Twist.Extent, Twist.Extent, PxSpring(Twist.Stiffness, Twist.Damping))
                                    : PxJointAngularLimitPair(-Twist.Extent, Twist.Extent);
            if (!TwistLimit.isValid())
                return false;
        }

        const bool LimitY = Limits.SwingY == UE3_D6_LIMITED;
        const bool LimitZ = Limits.SwingZ == UE3_D6_LIMITED;
        PxJointLimitCone Cone = Joint.getSwingLimit();
        if (LimitY || LimitZ)
        {
            const UE3D6Limit& Source = LimitY ? Limits.SwingYLimit : Limits.SwingZLimit;
            if (LimitY && LimitZ && (Limits.SwingZLimit.Soft != Source.Soft ||
                Limits.SwingZLimit.Stiffness != Source.Stiffness || Limits.SwingZLimit.Damping != Source.Damping))
                return false;
            const float Y = LimitY ? Limits.SwingYLimit.Extent : Cone.yAngle;
            const float Z = LimitZ ? Limits.SwingZLimit.Extent : Cone.zAngle;
            Cone = Source.Soft ? PxJointLimitCone(Y, Z, PxSpring(Source.Stiffness, Source.Damping))
                               : PxJointLimitCone(Y, Z);
            if (!Cone.isValid())
                return false;
        }
        if (Limits.Twist == UE3_D6_LIMITED)
            Joint.setTwistLimit(TwistLimit);
        if (LimitY || LimitZ)
            Joint.setSwingLimit(Cone);
        Joint.setMotion(PxD6Axis::eTWIST, Motion(Limits.Twist));
        Joint.setMotion(PxD6Axis::eSWING1, Motion(Limits.SwingY));
        Joint.setMotion(PxD6Axis::eSWING2, Motion(Limits.SwingZ));
        return true;
    }

    bool Broken(const PxD6Joint& Joint) { return Joint.getConstraintFlags().isSet(PxConstraintFlag::eBROKEN); }

    void ReleaseNative(UE3Joint* Handle)
    {
        auto& Queue = Handle->Owner->BrokenJoints;
        Queue.erase(std::remove(Queue.begin(), Queue.end(), Handle), Queue.end());
        for (UE3RigidBody*& End : Handle->Endpoints)
        {
            if (!End)
                continue;
            auto& Attached = End->AttachedJoints;
            Attached.erase(std::find(Attached.begin(), Attached.end(), Handle));
            End = nullptr;
        }
        if (Handle->D6)
            Handle->D6->release();
        else if (Handle->Native)
            Handle->Native->release();
        Handle->D6 = nullptr;
        Handle->Native = nullptr;
        if (Handle->Proxy)
        {
            Handle->Proxy->release();
            Handle->Proxy = nullptr;
        }
    }

    void DestroyJoint(UE3Joint* Joint)
    {
        ReleaseNative(Joint);
        auto& Joints = Joint->Owner->Joints;
        Joints.erase(std::find(Joints.begin(), Joints.end(), Joint));
        delete Joint;
    }

    void InvalidateOwnedJoint(UE3Joint* Joint)
    {
        const auto Sink = Joint->OnInvalidated;
        void* User = Joint->User;
        DestroyJoint(Joint);
        Sink(User);
    }

    PxTransform PendingOrCurrent(const PxRigidDynamic& Proxy)
    {
        PxTransform Target;
        return Proxy.getKinematicTarget(Target) ? Target : Proxy.getGlobalPose();
    }

    UE3RigidPose BridgePose(const PxTransform& Pose)
    {
        return {{Pose.p.x, Pose.p.y, Pose.p.z}, Pose.q.x, Pose.q.y, Pose.q.z, Pose.q.w};
    }

    struct JointActors
    {
        UE3PhysicsScene* Scene;
        PxRigidActor* First;
        PxRigidActor* Second;
        PxRigidDynamic* Proxy;
    };

    enum class JointProxy { None, First, Second };

    bool PrepareJoint(const UE3RigidBody* First, const UE3RigidBody* Second, JointProxy Proxy, JointActors& Actors,
        const PxTransform* ProxyPose = nullptr)
    {
        if (First == Second || (First && Second && First->Owner != Second->Owner))
            return false;
        Actors.Scene = First ? First->Owner : Second->Owner;
        if (!UE3SceneWait(Actors.Scene))
            return false;
        Actors.First = First ? First->Actor : nullptr;
        Actors.Second = Second ? Second->Actor : nullptr;
        Actors.Proxy = nullptr;
        if (Proxy != JointProxy::None)
        {
            PxRigidActor*& Slot = Proxy == JointProxy::First ? Actors.First : Actors.Second;
            const PxTransform Start = ProxyPose ? *ProxyPose : Slot ? Slot->getGlobalPose() : PxTransform(PxIdentity);
            if (!Start.isValid())
                return false;
            Actors.Proxy = Actors.Scene->Owner->SDK->createRigidDynamic(Start);
            if (!Actors.Proxy)
                return false;
            Actors.Proxy->setRigidBodyFlag(PxRigidBodyFlag::eKINEMATIC, true);
            Actors.Scene->Scene->addActor(*Actors.Proxy);
            Slot = Actors.Proxy;
        }
        return true;
    }

    void ApplyJointDominance(UE3Joint& Handle)
    {
        if (!Handle.Native)
            return;
        PxRigidActor *First, *Second;
        Handle.Native->getActors(First, Second);
        // World is not a dominance participant. For two actors use the same matrix as contacts.
        const PxDominanceGroupPair Scale = First && Second ?
            Handle.Owner->Scene->getDominanceGroupPair(First->getDominanceGroup(), Second->getDominanceGroup()) :
            PxDominanceGroupPair(1, 1);
        if (PxD6Joint* D6 = Handle.D6)
        {
            D6->setInvMassScale0(Scale.dominance0);
            D6->setInvInertiaScale0(Scale.dominance0);
            D6->setInvMassScale1(Scale.dominance1);
            D6->setInvInertiaScale1(Scale.dominance1);
        }
        else
        {
            SetNativePulleyDominance(*Handle.Native, Scale);
        }
    }

    void AttachJoint(UE3Joint& Handle, UE3RigidBody* First, UE3RigidBody* Second)
    {
        PxRigidActor* Actor0;
        PxRigidActor* Actor1;
        Handle.Native->getActors(Actor0, Actor1);
        Handle.Endpoints[0] = First && First->Actor == Actor1 ? First : nullptr;
        Handle.Endpoints[1] = Second && Second->Actor == Actor0 ? Second : nullptr;
        for (UE3RigidBody* End : Handle.Endpoints)
            if (End)
                End->AttachedJoints.push_back(&Handle);
        ApplyJointDominance(Handle);
        Handle.Owner->Joints.push_back(&Handle);
    }

    PxD6JointDrive JointDrive(const UE3D6Drive& D)
    {
        return PxD6JointDrive(D.Position ? D.Spring : 0, D.Velocity ? D.Damping : 0,
                             D.Limit > 0 ? D.Limit : PX_MAX_REAL, false);
    }
}

static UE3Joint* CreateD6(UE3RigidBody* First, UE3RigidBody* Second, const UE3D6Desc& Desc,
    JointProxy Proxy, const PxTransform* ProxyPose = nullptr)
{
    const PxTransform Local0 = ToPxTransform(Desc.Frame[0]), Local1 = ToPxTransform(Desc.Frame[1]);
    if (!Local0.isValid() || !Local1.isValid())
        return nullptr;
    JointActors Actors;
    if (!PrepareJoint(First, Second, Proxy, Actors, ProxyPose))
        return nullptr;

    PxPhysics& SDK = *Actors.Scene->Owner->SDK;
    // UE3 defines the drives and limits in the second body's frame; PxD6 uses actor zero's frame.
    PxD6Joint* Joint = PxD6JointCreate(SDK, Actors.Second, Local1, Actors.First, Local0);
    UE3Joint* Handle = Joint ? new (std::nothrow) UE3Joint{Actors.Scene, Joint->getConstraint(), Joint, true, Actors.Proxy, Desc.User} : nullptr;
    if (!Handle)
    {
        if (Joint)
            Joint->release();
        if (Actors.Proxy)
            Actors.Proxy->release();
        return nullptr;
    }

    const bool Limited = Desc.Translation[0] == UE3_D6_LIMITED ||
        Desc.Translation[1] == UE3_D6_LIMITED || Desc.Translation[2] == UE3_D6_LIMITED;
    const PxJointLinearLimit Linear = DistanceLimit(Desc.LinearLimit, SDK.getTolerancesScale());
    if (!AngularLimits(*Joint, Desc.Angular) || (Limited && !Linear.isValid()))
    {
        ReleaseNative(Handle);
        delete Handle;
        return nullptr;
    }
    if (Limited)
        Joint->setDistanceLimit(Linear);
    for (unsigned int Axis = 0; Axis < 3; ++Axis)
        Joint->setMotion(static_cast<PxD6Axis::Enum>(Axis), Motion(Desc.Translation[Axis]));
    Joint->setBreakForce(Desc.BreakForce, Desc.BreakTorque);
    Joint->setConstraintFlag(PxConstraintFlag::eCOLLISION_ENABLED, true);
    Joint->setConstraintFlag(PxConstraintFlag::eVISUALIZATION, Desc.Visualize);
    Joint->setConstraintFlag(PxConstraintFlag::eDRIVE_LIMITS_ARE_FORCES, true);
    if (Desc.Project)
    {
        Joint->setProjectionLinearTolerance(Desc.ProjectionDistance);
        Joint->setProjectionAngularTolerance(Desc.ProjectionAngle);
        Joint->setConstraintFlag(PxConstraintFlag::ePROJECTION, true);
    }
    AttachJoint(*Handle, First, Second);
    return Handle;
}

UE3Joint* UE3D6Create(UE3RigidBody* First, UE3RigidBody* Second, const UE3D6Desc& Desc)
{
    return CreateD6(First, Second, Desc, Desc.MakeKinematicFirst ? JointProxy::First : JointProxy::None);
}

UE3Joint* UE3GrabCreate(UE3RigidBody* Body, UE3PhysicsPoint Anchor, const UE3GrabDesc& Desc,
    UE3PhysicsPoint& BodyOrigin)
{
    const PxVec3 Point = ToPxVector(Anchor);
    if (!UE3RigidBodyIsDynamic(Body) || !Point.isFinite() || !Desc.OnInvalidated || !UE3SceneWait(Body->Owner))
        return nullptr;

    const PxTransform Global = Body->Actor->getGlobalPose();
    const PxTransform Proxy(Point, Global.q);

    // NxD6 takes its X axis from localAxis and its Y axis from localNormal, defaulting to Z and X.
    const PxVec3 Axis(0.0f, 0.0f, 1.0f), Normal(1.0f, 0.0f, 0.0f);
    const PxQuat DefaultBasis(PxMat33(Axis, Normal, Axis.cross(Normal)));
    const PxQuat LocalBasis = Desc.ConstrainRotation ? Global.q.getConjugate() * DefaultBasis : DefaultBasis;

    UE3D6Desc JointDesc = {};
    JointDesc.Frame[0] = BridgePose(PxTransform(PxVec3(PxZero), LocalBasis));
    JointDesc.Frame[1] = BridgePose(PxTransform(Global.transformInv(Point), LocalBasis));
    for (auto& AxisMotion : JointDesc.Translation)
        AxisMotion = UE3_D6_FREE;
    JointDesc.Angular.Twist = JointDesc.Angular.SwingY = JointDesc.Angular.SwingZ = UE3_D6_FREE;
    JointDesc.BreakForce = JointDesc.BreakTorque = PX_MAX_REAL;
    JointDesc.Visualize = true;
    JointDesc.User = Desc.User;
    UE3Joint* Joint = CreateD6(nullptr, Body, JointDesc, JointProxy::First, &Proxy);
    if (!Joint)
        return nullptr;

    UE3D6Drives Drives = {};
    Drives.Target.QW = 1.0f;
    const PxVec3 LinearStiffness = ToPxVector(Desc.LinearStiffness);
    const PxVec3 LinearDamping = ToPxVector(Desc.LinearDamping);
    // Nx position springs also damp relative velocity; the grab has a zero velocity target.
    for (unsigned int AxisIndex = 0; AxisIndex < 3; ++AxisIndex)
        Drives.Linear[AxisIndex] = {LinearStiffness[AxisIndex], LinearDamping[AxisIndex], PX_MAX_REAL, true, true};
    if (Desc.ConstrainRotation)
        Drives.Twist = Drives.Swing = {Desc.AngularStiffness, Desc.AngularDamping, PX_MAX_REAL, true, true};
    if (!UE3D6SetDrives(Joint, Drives))
    {
        UE3JointDestroy(Joint);
        return nullptr;
    }

    Joint->OnInvalidated = Desc.OnInvalidated;
    BodyOrigin = {Global.p.x, Global.p.y, Global.p.z};
    return Joint;
}

bool UE3GrabSetPosition(UE3Joint* Joint, UE3PhysicsPoint Position, float MoveTolerance)
{
    const PxVec3 Next = ToPxVector(Position);
    if (!Next.isFinite() || !UE3SceneWait(Joint->Owner) || !Joint->Proxy)
        return false;
    PxTransform Target = PendingOrCurrent(*Joint->Proxy);
    if ((Next - Target.p).magnitudeSquared() > MoveTolerance * MoveTolerance)
    {
        Target.p = Next;
        Joint->Proxy->setKinematicTarget(Target);
    }
    return true;
}

bool UE3GrabSetRotation(UE3Joint* Joint, UE3PhysicsRotation Rotation, float DotTolerance)
{
    const PxQuat Next(Rotation.X, Rotation.Y, Rotation.Z, Rotation.W);
    if (!Next.isUnit() || !UE3SceneWait(Joint->Owner) || !Joint->Proxy)
        return false;
    PxTransform Target = PendingOrCurrent(*Joint->Proxy);
    if (PxAbs(Next.dot(Target.q)) < 1.0f - DotTolerance)
    {
        Target.q = Next;
        Joint->Proxy->setKinematicTarget(Target);
    }
    return true;
}

bool UE3GrabGetRotation(UE3Joint* Joint, UE3PhysicsRotation& Rotation)
{
    if (!UE3SceneWait(Joint->Owner) || !Joint->Proxy)
        return false;
    const PxQuat Q = Joint->Proxy->getGlobalPose().q;
    Rotation = {Q.x, Q.y, Q.z, Q.w};
    return true;
}

UE3Joint* UE3BoneSpringCreate(UE3RigidBody* Body, UE3RigidBody* Base,
    const UE3RigidPose* ProxyStart, void* User, UE3JointBreakSink OnInvalidated)
{
    if (!UE3RigidBodyIsDynamic(Body) || !OnInvalidated)
        return nullptr;
    const PxTransform Start = ProxyStart ? ToPxTransform(*ProxyStart) : PxTransform(PxIdentity);
    UE3D6Desc Desc = {};
    Desc.Frame[0].QW = Desc.Frame[1].QW = 1.0f;
    for (auto& Motion : Desc.Translation)
        Motion = UE3_D6_FREE;
    Desc.Angular.Twist = Desc.Angular.SwingY = Desc.Angular.SwingZ = UE3_D6_FREE;
    Desc.BreakForce = Desc.BreakTorque = PX_MAX_REAL;
    Desc.Visualize = true;
    Desc.User = User;
    UE3Joint* Joint = CreateD6(Body, ProxyStart ? nullptr : Base, Desc,
        ProxyStart ? JointProxy::Second : JointProxy::None, &Start);
    if (Joint)
    {
        Joint->D6->setConstraintFlag(PxConstraintFlag::eCOLLISION_ENABLED, false);
        Joint->OnInvalidated = OnInvalidated;
    }
    return Joint;
}

static bool ApplyBoneSpringDrives(UE3Joint* Joint, const UE3BoneSpringDriveParams& Params, bool Linear, bool Angular)
{
    UE3D6Drives Drives = {};
    Drives.Target.QW = 1.0f;
    Drives.UseSlerp = true;
    for (UE3D6Drive& Axis : Drives.Linear)
        Axis = {Params.LinearSpring, Params.LinearDamping, PX_MAX_REAL, Linear, Linear};
    Drives.Slerp = {Params.AngularSpring, Params.AngularDamping, PX_MAX_REAL, Angular, Angular};
    if (!UE3D6SetDrives(Joint, Drives))
        return false;
    Joint->SpringParams = Params;
    Joint->SpringLinear = Linear;
    Joint->SpringAngular = Angular;
    return true;
}

bool UE3BoneSpringEnableDrives(UE3Joint* Joint, bool Linear, bool Angular)
{
    // The stock setter only adds drive types while the joint exists.
    return ApplyBoneSpringDrives(Joint, Joint->SpringParams, Joint->SpringLinear || Linear, Joint->SpringAngular || Angular);
}

bool UE3BoneSpringSetParams(UE3Joint* Joint, const UE3BoneSpringDriveParams& Params)
{
    return ApplyBoneSpringDrives(Joint, Params, Joint->SpringLinear, Joint->SpringAngular);
}

bool UE3BoneSpringSetTarget(UE3Joint* Handle, const UE3RigidPose& Target, bool Teleport, float MatrixTolerance)
{
    const PxTransform Pose = ToPxTransform(Target);
    if (!Pose.isValid() || !UE3SceneWait(Handle->Owner) || !Handle->D6)
        return false;
    if (Handle->Proxy)
    {
        UpdateKinematicPose(*Handle->Proxy, Pose, Teleport, MatrixTolerance);
    }
    else
    {
        PxD6Joint& Joint = *Handle->D6;
        if (DifferentPose(Joint.getLocalPose(PxJointActorIndex::eACTOR0), Pose, 0.0f))
        {
            Joint.setLocalPose(PxJointActorIndex::eACTOR0, Pose);
            Joint.setDrivePosition(PxTransform(PxIdentity));
        }
    }
    return true;
}

UE3Joint* UE3PulleyCreate(UE3RigidBody* First, UE3RigidBody* Second, const UE3PulleyDesc& Desc)
{
    JointActors Actors;
    if (!PrepareJoint(First, Second, Desc.MakeKinematicFirst ? JointProxy::First : JointProxy::None, Actors))
        return nullptr;

    PxConstraint* Native = CreateNativePulley(*Actors.Scene->Owner->SDK, Actors.First, Actors.Second, Desc);
    UE3Joint* Handle = Native ? new (std::nothrow) UE3Joint{Actors.Scene, Native, nullptr, false, Actors.Proxy, Desc.User} : nullptr;
    if (!Handle)
    {
        if (Native)
            Native->release();
        if (Actors.Proxy)
            Actors.Proxy->release();
        return nullptr;
    }

    Native->setBreakForce(Desc.BreakForce, Desc.BreakTorque);
    Native->setFlag(PxConstraintFlag::eCOLLISION_ENABLED, true);
    Native->setFlag(PxConstraintFlag::eVISUALIZATION, Desc.Visualize);
    AttachJoint(*Handle, First, Second);
    return Handle;
}

bool UE3JointHasProxy(const UE3Joint* Joint)
{
    return Joint->Proxy != nullptr;
}

bool UE3JointIsD6(const UE3Joint* Joint)
{
    return Joint->IsD6;
}

bool UE3JointBelongsToScene(const UE3Joint* Joint, const UE3PhysicsScene* Scene)
{
    return Joint->Owner == Scene;
}

bool UE3JointDestroy(UE3Joint* Joint)
{
    if (!UE3SceneWait(Joint->Owner))
        return false;
    DestroyJoint(Joint);
    return true;
}

void RefreshJointDominance(const UE3RigidBody& Body)
{
    for (UE3Joint* Joint : Body.AttachedJoints)
        ApplyJointDominance(*Joint);
}

void RetireJointEndpoints(UE3RigidBody& Body)
{
    while (!Body.AttachedJoints.empty())
    {
        UE3Joint* Joint = Body.AttachedJoints.back();
        if (Joint->OnInvalidated)
            InvalidateOwnedJoint(Joint);
        else
            ReleaseNative(Joint);
    }
}

bool UE3JointSetCollision(UE3Joint* Handle, bool Enabled)
{
    if (!UE3SceneWait(Handle->Owner))
        return false;
    if (Handle->Native)
        Handle->Native->setFlag(PxConstraintFlag::eCOLLISION_ENABLED, Enabled);
    return true;
}

bool UE3D6SetDrives(UE3Joint* Handle, const UE3D6Drives& Drives)
{
    if (!Handle->IsD6 || !UE3SceneWait(Handle->Owner))
        return false;
    if (!Handle->D6 || Broken(*Handle->D6))
        return true;
    PxD6Joint& Joint = *Handle->D6;
    const PxTransform Target = ToPxTransform(Drives.Target);
    if (!Target.isValid())
        return false;
    for (unsigned int Axis = 0; Axis < 3; ++Axis)
        if (!JointDrive(Drives.Linear[Axis]).isValid())
            return false;
    const bool UseSlerp = Drives.UseSlerp &&
        Joint.getMotion(PxD6Axis::eTWIST) != PxD6Motion::eLOCKED &&
        Joint.getMotion(PxD6Axis::eSWING1) != PxD6Motion::eLOCKED &&
        Joint.getMotion(PxD6Axis::eSWING2) != PxD6Motion::eLOCKED;
    const PxD6JointDrive Disabled;
    const PxD6JointDrive Swing = UseSlerp ? Disabled : JointDrive(Drives.Swing);
    const PxD6JointDrive Twist = UseSlerp ? Disabled : JointDrive(Drives.Twist);
    const PxD6JointDrive Slerp = UseSlerp ? JointDrive(Drives.Slerp) : Disabled;
    if (!Swing.isValid() || !Twist.isValid() || !Slerp.isValid())
        return false;
    for (unsigned int Axis = 0; Axis < 3; ++Axis)
        Joint.setDrive(static_cast<PxD6Drive::Enum>(Axis), JointDrive(Drives.Linear[Axis]));
    Joint.setDrive(PxD6Drive::eSWING, Swing);
    Joint.setDrive(PxD6Drive::eTWIST, Twist);
    Joint.setDrive(PxD6Drive::eSLERP, Slerp);
    Joint.setDrivePosition(Target);
    Joint.setDriveVelocity(ToPxVector(Drives.LinearVelocity), ToPxVector(Drives.AngularVelocity));
    return true;
}

bool UE3D6SetAngularLimits(UE3Joint* Handle, const UE3D6AngularLimits& Limits)
{
    return Handle->IsD6 && UE3SceneWait(Handle->Owner) && (!Handle->D6 || Broken(*Handle->D6) || AngularLimits(*Handle->D6, Limits));
}

bool UE3D6SetDistanceLimit(UE3Joint* Handle, float Limit)
{
    if (!Handle->IsD6 || !UE3SceneWait(Handle->Owner))
        return false;
    if (!Handle->D6 || Broken(*Handle->D6))
        return true;
    PxJointLinearLimit Current = Handle->D6->getDistanceLimit();
    Current.value = Limit;
    if (!Current.isValid())
        return false;
    Handle->D6->setDistanceLimit(Current);
    return true;
}

bool UE3JointMoveProxy(UE3Joint* Handle, const UE3RigidPose& Pose)
{
    if (!UE3SceneWait(Handle->Owner))
        return false;
    if (!Handle->Proxy)
        return true;
    const PxTransform NewPose = ToPxTransform(Pose);
    if (!NewPose.isValid())
        return false;
    Handle->Proxy->setKinematicTarget(NewPose);
    return true;
}

bool UE3JointGetAnchor(UE3Joint* Handle, UE3PhysicsPoint& Anchor)
{
    if (!UE3SceneWait(Handle->Owner) || !Handle->Native)
        return false;
    PxVec3 Position;
    if (const PxD6Joint* Joint = Handle->D6)
    {
        PxRigidActor* SecondActor;
        PxRigidActor* FirstActor;
        Joint->getActors(SecondActor, FirstActor);
        const PxTransform Frame = Joint->getLocalPose(PxJointActorIndex::eACTOR0);
        Position = SecondActor ? SecondActor->getGlobalPose().transform(Frame.p) : Frame.p;
    }
    else
    {
        Position = GetNativePulleyAnchor(*Handle->Native);
    }
    Anchor = {Position.x, Position.y, Position.z};
    return true;
}

void UE3PhysicsScene::onConstraintBreak(PxConstraintInfo* Constraints, PxU32 Count)
{
    for (PxU32 Index = 0; Index < Count; ++Index)
    {
        const PxConstraint* Broken = Constraints[Index].constraint;
        const auto It = std::find_if(Joints.begin(), Joints.end(), [Broken](const UE3Joint* Handle)
        {
            return Handle->Native == Broken;
        });
        if (It != Joints.end())
            BrokenJoints.push_back(*It);
    }
}

void UE3SceneDispatchJointBreaks(UE3PhysicsScene* Scene, UE3JointBreakSink Sink)
{
    while (!Scene->BrokenJoints.empty())
    {
        UE3Joint* Handle = Scene->BrokenJoints.front();
        Scene->BrokenJoints.pop_front();
        if (Handle->OnInvalidated)
            InvalidateOwnedJoint(Handle);
        else
            Sink(Handle->User);
    }
}
