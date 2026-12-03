#include "UE3PhysX4Pulley.h"
#include <extensions/PxConstraintExt.h>
#include <new>

namespace
{
    struct PulleyData
    {
        PxTransform BodyFrame[2];
        PxVec3 Pivot[2];
        PxConstraintInvMassScale Mass;
        PxReal RestLength, Ratio;
        bool Rigid;
    };

    PxTransform WorldFrame(const PxRigidActor* Actor, const PxTransform& LocalFrame)
    {
        return Actor ? Actor->getGlobalPose() * LocalFrame : LocalFrame;
    }

    void SetRow(Px1DConstraint& Row, const PxVec3& Linear0, const PxVec3& Linear1,
                const PxVec3& Offset0, const PxVec3& Offset1, PxReal Error, bool Bilateral)
    {
        Row.linear0 = Linear0;
        Row.linear1 = Linear1;
        Row.angular0 = Offset0.cross(Linear0);
        Row.angular1 = Offset1.cross(Linear1);
        Row.geometricError = Error;
        Row.velocityTarget = 0.0f;
        Row.minImpulse = Bilateral ? -PX_MAX_REAL : 0.0f;
        Row.maxImpulse = PX_MAX_REAL;
        Row.flags = Px1DConstraintFlag::eOUTPUT_FORCE;
        Row.solveHint = Bilateral ? PxConstraintSolveHint::eEQUALITY : PxConstraintSolveHint::eINEQUALITY;
        if (!Bilateral && Error > 0.0f)
            Row.flags |= Px1DConstraintFlag::eKEEPBIAS;
    }

    PxU32 PreparePulley(Px1DConstraint* Rows, PxVec3& Body0Offset, PxU32 MaxRows,
                        PxConstraintInvMassScale& Mass, const void* ConstantBlock,
                        const PxTransform& Body0, const PxTransform& Body1, bool, PxVec3& Anchor0, PxVec3& Anchor1)
    {
        const PulleyData& D = *static_cast<const PulleyData*>(ConstantBlock);
        Anchor0 = Body0.transform(D.BodyFrame[0].p);
        Anchor1 = Body1.transform(D.BodyFrame[1].p);
        const PxVec3 Offset0 = Anchor0 - Body0.p, Offset1 = Anchor1 - Body1.p;
        Body0Offset = Offset0;
        Mass = D.Mass;
        PxVec3 Segment0 = Anchor0 - D.Pivot[0], Segment1 = Anchor1 - D.Pivot[1];

        // A zero maximum forces each nonzero-weight endpoint to its pivot; the length gradient is singular there.
        if (D.RestLength == 0.0f)
        {
            const PxU32 Count = D.Ratio > 0.0f ? 6 : 3;
            PX_ASSERT(MaxRows >= Count);
            if (MaxRows < Count)
                return 0;
            const PxVec3 Zero(0.0f);
            for (PxU32 Axis = 0; Axis < 3; ++Axis)
            {
                PxVec3 Normal(0.0f);
                Normal[Axis] = 1.0f;
                SetRow(Rows[Axis], Normal, Zero, Offset0, Offset1, Segment0[Axis], true);
                if (D.Ratio > 0.0f)
                    SetRow(Rows[Axis + 3], Zero, -Normal, Offset0, Offset1, Segment1[Axis], true);
            }
            return Count;
        }

        PX_ASSERT(MaxRows >= 1);
        if (!MaxRows)
            return 0;
        const PxReal Length0 = Segment0.normalize(), Length1 = Segment1.normalize();
        // PhysX subtracts body 1's Jacobian; a positive unilateral impulse must pull both endpoints inward.
        SetRow(Rows[0], -Segment0, D.Ratio * Segment1, Offset0, Offset1,
               D.RestLength - (Length0 + D.Ratio * Length1), D.Rigid);
        return 1;
    }

    void VisualizePulley(PxConstraintVisualizer& Visualizer, const void* ConstantBlock,
                        const PxTransform& Body0, const PxTransform& Body1, PxU32 Flags)
    {
        const PulleyData& D = *static_cast<const PulleyData*>(ConstantBlock);
        const PxTransform Frame0 = Body0 * D.BodyFrame[0], Frame1 = Body1 * D.BodyFrame[1];
        if (Flags & PxConstraintVisualizationFlag::eLOCAL_FRAMES)
            Visualizer.visualizeJointFrames(Frame0, Frame1);
        if (Flags & PxConstraintVisualizationFlag::eLIMITS)
        {
            const PxReal Length = (Frame0.p - D.Pivot[0]).magnitude() + D.Ratio * (Frame1.p - D.Pivot[1]).magnitude();
            const PxU32 Color = Length > D.RestLength ? 0xff0000 : 0x00ff00;
            Visualizer.visualizeLine(Frame0.p, D.Pivot[0], Color);
            Visualizer.visualizeLine(D.Pivot[0], D.Pivot[1], Color);
            Visualizer.visualizeLine(D.Pivot[1], Frame1.p, Color);
        }
    }

    const PxConstraintShaderTable PulleyShaders =
        {PreparePulley, nullptr, VisualizePulley, PxConstraintFlag::Enum(0)};

    class PulleyConnector final : public PxConstraintConnector
    {
    public:
        PulleyConnector(PxRigidActor* const* Actors, const PxTransform* Frames, const PxVec3* Pivots,
                        PxReal Rest, PxReal Ratio, bool Rigid)
            : Local{Frames[0], Frames[1]}
        {
            Data.Pivot[0] = Pivots[0];
            Data.Pivot[1] = Pivots[1];
            Data.RestLength = Rest;
            Data.Ratio = Ratio;
            Data.Mass = PxConstraintInvMassScale(1.0f, 1.0f, 1.0f, 1.0f);
            Data.Rigid = Rigid;
            UpdateBodyFrame(0, Actors[0]);
            UpdateBodyFrame(1, Actors[1]);
        }

        void* prepareData() override { return &Data; }
        const void* getConstantBlock() const override { return &Data; }
        PxConstraintSolverPrep getPrep() const override { return PreparePulley; }
        void onConstraintRelease() override { delete this; }
        PxBase* getSerializable() override { return nullptr; }
        void* getExternalReference(PxU32& Type) override
        {
            Type = PxConstraintExtIDs::eNEXT_FREE_ID;
            return this;
        }
        bool updatePvdProperties(pvdsdk::PvdDataStream&, const PxConstraint*, PxPvdUpdateType::Enum) const override
        {
            return false;
        }
        void onComShift(PxU32 Index) override
        {
            PxRigidActor* Actors[2];
            Native->getActors(Actors[0], Actors[1]);
            UpdateBodyFrame(Index, Actors[Index]);
            Native->markDirty();
        }
        void onOriginShift(const PxVec3& Shift) override
        {
            PxRigidActor* Actors[2];
            Native->getActors(Actors[0], Actors[1]);
            for (PxU32 Index = 0; Index < 2; ++Index)
            {
                Data.Pivot[Index] -= Shift;
                if (!Actors[Index])
                    Local[Index].p -= Shift;
                UpdateBodyFrame(Index, Actors[Index]);
            }
            Native->markDirty();
        }
        PxVec3 GetAnchor(const PxConstraint& Constraint) const
        {
            PxRigidActor* Actors[2];
            Constraint.getActors(Actors[0], Actors[1]);
            return WorldFrame(Actors[0], Local[0]).p;
        }

        void SetDominance(const PxDominanceGroupPair& Scale)
        {
            Data.Mass = PxConstraintInvMassScale(Scale.dominance0, Scale.dominance0, Scale.dominance1, Scale.dominance1);
            Native->markDirty();
        }

        PxConstraint* Native = nullptr;

    private:
        void UpdateBodyFrame(PxU32 Index, PxRigidActor* Actor)
        {
            const PxRigidBody* Body = Actor ? Actor->is<PxRigidBody>() : nullptr;
            Data.BodyFrame[Index] = Body ? Body->getCMassLocalPose().transformInv(Local[Index]) : Local[Index];
        }

        PxTransform Local[2];
        PulleyData Data;
    };
}

PxConstraint* CreateNativePulley(PxPhysics& SDK, PxRigidActor* First, PxRigidActor* Second, const UE3PulleyDesc& Desc)
{
    PxRigidActor* Actors[2] = {Second, First};
    PxTransform Frames[2] = {ToPxTransform(Desc.Frame[1]), ToPxTransform(Desc.Frame[0])};
    const PxVec3 Pivots[2] = {ToPxVector(Desc.Pivot[1]), ToPxVector(Desc.Pivot[0])};
    if (!Frames[0].isValid() || !Frames[1].isValid() || !Pivots[0].isFinite() || !Pivots[1].isFinite() ||
        !PxIsFinite(Desc.Ratio) || Desc.Ratio < 0.0f)
        return nullptr;

    // InitConstraint measures the rest length in UE3's body order, before the solver uses the reversed slots.
    PxReal Rest = 0.0f;
    for (PxU32 Slot = 0; Slot < 2; ++Slot)
    {
        PxRigidActor* Actor = Actors[Slot];
        if (Actor)
        {
            const PxTransform World = WorldFrame(Actor, Frames[Slot]);
            Rest += (World.p - Pivots[Slot]).magnitude() * (Slot == 0 ? Desc.Ratio : 1.0f);
            if (Actor->is<PxRigidStatic>())
            {
                Frames[Slot] = World;
                Actors[Slot] = nullptr;
            }
        }
    }
    if (!PxIsFinite(Rest) || (!Actors[0] && !Actors[1]))
        return nullptr;

    auto* Connector = new (std::nothrow) PulleyConnector(Actors, Frames, Pivots, Rest, Desc.Ratio, Desc.MaintainMinDistance);
    if (!Connector)
        return nullptr;
    PxConstraint* Native = SDK.createConstraint(Actors[0], Actors[1], *Connector, PulleyShaders, sizeof(PulleyData));
    if (!Native)
    {
        delete Connector;
        return nullptr;
    }
    Connector->Native = Native;
    return Native;
}

PxVec3 GetNativePulleyAnchor(PxConstraint& Constraint)
{
    PxU32 Type;
    const auto* Connector = static_cast<const PulleyConnector*>(Constraint.getExternalReference(Type));
    return Connector->GetAnchor(Constraint);
}

void SetNativePulleyDominance(PxConstraint& Constraint, const PxDominanceGroupPair& Scale)
{
    PxU32 Type;
    auto* Connector = static_cast<PulleyConnector*>(Constraint.getExternalReference(Type));
    Connector->SetDominance(Scale);
}
