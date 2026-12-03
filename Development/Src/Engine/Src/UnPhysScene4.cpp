#if UE3_GENERIC_EDITOR
#include "EnginePrivate.h"
#include "EnginePhysicsClasses.h"
#include "../PhysX4/UE3PhysX4.h"

#include "UnPhysWorld.inl"

namespace
{
	UE3Physics* Physics = NULL;
	DWORD PhysicsDebugFlags = UE3_DEBUG_NONE;

	struct FPhysicsDebugOutput
	{
		ULineBatchComponent* Batcher;
		TArray<ULineBatchComponent::FLine> Lines;
	};

	void __cdecl DrawPhysicsDebugPoint(void* Context, UE3PhysicsPoint Position, unsigned int Color)
	{
		FPhysicsDebugOutput& Output = *static_cast<FPhysicsDebugOutput*>(Context);
		const FVector Point = FVector(Position.X, Position.Y, Position.Z) * P2UScale;
		DrawWireStar(Output.Batcher, Point, 2.f, FColor(Color), SDPG_World);
	}

	void __cdecl AppendPhysicsDebugLine(void* Context, UE3PhysicsPoint Start, UE3PhysicsPoint End, unsigned int Color)
	{
		FPhysicsDebugOutput& Output = *static_cast<FPhysicsDebugOutput*>(Context);
		new(Output.Lines) ULineBatchComponent::FLine(
			FVector(Start.X, Start.Y, Start.Z) * P2UScale,
			FVector(End.X, End.Y, End.Z) * P2UScale,
			FColor(Color), 0.f, 0.f, SDPG_World);
	}

	class FPhysX4Scene : public FRBPhysScene
	{
	public:
		UE3PhysicsScene* Handle;
		DOUBLE Remainder;

		explicit FPhysX4Scene(UE3PhysicsScene* InHandle)
			: Handle(InHandle), Remainder(0)
		{
			NumSubSteps = 0;
		}
	};

	TArray<FPhysX4Scene*> LiveScenes;

	void __cdecl ReportPhysicsError(int Code, const char* Message, const char* File, int Line)
	{
		debugf(TEXT("PhysX [%d] %s(%d): %s"), Code, ANSI_TO_TCHAR(File), Line, ANSI_TO_TCHAR(Message));
	}

	FVector ToUnrealVector(const UE3PhysicsPoint& Vector)
	{
		return FVector(Vector.X, Vector.Y, Vector.Z);
	}

	void MakeCollisionInfo(const URB_BodyInstance* Body, FRigidBodyCollisionInfo& Info)
	{
		Info.Component = Body ? Body->OwnerComponent : NULL;
		Info.Actor = Info.Component ? Info.Component->GetOwner() : NULL;
		Info.BodyIndex = Info.Component ? Body->BodyIndex : INDEX_NONE;
	}

	void __cdecl ReportRigidContact(void* User, const UE3Contact& Contact)
	{
		FPhysX4Scene& Scene = *static_cast<FPhysX4Scene*>(User);
		URB_BodyInstance* Bodies[] = {
			static_cast<URB_BodyInstance*>(Contact.BodyUser[0]),
			static_cast<URB_BodyInstance*>(Contact.BodyUser[1])
		};
		const FVector NormalForce = ToUnrealVector(Contact.NormalForce);
		TArray<FRigidBodyContactInfo>* ContactInfos;
		FLOAT NormalSign = 1.0f;
		const INT Pusher = Bodies[0] && Bodies[1] ?
			(Bodies[0]->bPushBody ? 0 : (Bodies[1]->bPushBody ? 1 : INDEX_NONE)) : INDEX_NONE;
		if(Pusher != INDEX_NONE)
		{
			const INT Pushed = 1 - Pusher;
			if(Contact.BodyFlags[Pushed] & (UE3_BODY_STATIC | UE3_BODY_KINEMATIC))
			{
				return;
			}
			FPushNotifyInfo& Push = *new(Scene.PendingPushNotifies) FPushNotifyInfo();
			FRigidBodyCollisionInfo PusherInfo;
			MakeCollisionInfo(Bodies[Pusher], PusherInfo);
			Push.Pusher = CastChecked<APawn>(PusherInfo.Actor);
			MakeCollisionInfo(Bodies[Pushed], Push.PushedInfo);
			ContactInfos = &Push.ContactInfos;
			if(Pusher == 1)
			{
				NormalSign = -1.0f;
			}
		}
		else
		{
			if(NormalForce.SizeSquared() < KINDA_SMALL_NUMBER &&
				(Contact.BodyFlags[0] & Contact.BodyFlags[1] & UE3_BODY_RESPONSE))
			{
				return;
			}
			FCollisionNotifyInfo& Notify = *new(Scene.PendingCollisionNotifies) FCollisionNotifyInfo();
			Notify.bCallEvent0 = (Contact.BodyFlags[0] & UE3_BODY_NOTIFY) != 0;
			Notify.bCallEvent1 = (Contact.BodyFlags[1] & UE3_BODY_NOTIFY) != 0;
			MakeCollisionInfo(Bodies[0], Notify.Info0);
			MakeCollisionInfo(Bodies[1], Notify.Info1);
			Notify.RigidCollisionData.TotalNormalForceVector = NormalForce;
			Notify.RigidCollisionData.TotalFrictionForceVector = ToUnrealVector(Contact.FrictionForce);
			ContactInfos = &Notify.RigidCollisionData.ContactInfos;
		}

		for(UINT Index = 0; Index < Contact.Count; ++Index)
		{
			const UE3ContactPoint& Point = Contact.Points[Index];
			new(*ContactInfos) FRigidBodyContactInfo(
				ToUnrealVector(Point.Position) * P2UScale,
				ToUnrealVector(Point.Normal) * NormalSign,
				-Point.Separation * P2UScale,
				ToUnrealVector(Point.Velocity[0]) * P2UScale,
				ToUnrealVector(Point.Velocity[1]) * P2UScale,
				static_cast<UPhysicalMaterial*>(Point.MaterialUser[0]),
				static_cast<UPhysicalMaterial*>(Point.MaterialUser[1]));
		}
	}
}

namespace
{
	void SetEditorPhysicsVisualization(DWORD Flags)
	{
		for (INT Index = 0; Index < LiveScenes.Num(); ++Index)
		{
			FPhysX4Scene* Scene = LiveScenes(Index);
			WaitRBPhysScene(Scene);
			if (!UE3SceneSetDebugFlags(Scene->Handle, Flags))
			{
				appErrorf(TEXT("PhysX failed to set scene visualization flags."));
			}
		}
		PhysicsDebugFlags = Flags;
	}
}

UBOOL ToggleEditorPhysicsVisualization(DWORD Flag)
{
	SetEditorPhysicsVisualization(PhysicsDebugFlags ^ Flag);
	return (PhysicsDebugFlags & Flag) != 0;
}

void ClearEditorPhysicsVisualization()
{
	SetEditorPhysicsVisualization(UE3_DEBUG_NONE);
}

void AddEditorPhysicsDebugLines(FRBPhysScene* Scene, ULineBatchComponent* LineBatcher)
{
	if (!LineBatcher || PhysicsDebugFlags == UE3_DEBUG_NONE)
	{
		return;
	}

	FPhysicsDebugOutput Output;
	Output.Batcher = LineBatcher;
	if (!UE3SceneVisitDebugBuffer(GetEditorPhysicsScene(Scene), DrawPhysicsDebugPoint, AppendPhysicsDebugLine, &Output))
	{
		appErrorf(TEXT("PhysX could not read scene visualization results."));
	}
	if (Output.Lines.Num() > 0)
	{
		LineBatcher->DrawLines(Output.Lines);
	}
}

UE3PhysicsScene* GetEditorPhysicsScene(FRBPhysScene* Scene)
{
	return static_cast<FPhysX4Scene*>(Scene)->Handle;
}

void InitGameRBPhys()
{
	if (!Physics)
	{
		Physics = UE3PhysicsCreate(ReportPhysicsError, Max<INT>(1, static_cast<INT>(GNumHardwareThreads) - 1));
		if (!Physics)
		{
			appErrorf(TEXT("PhysX could not initialize the Win32 physics SDK, cooking and CPU dispatcher."));
		}
	}
}

UE3Physics* GetEditorPhysics()
{
	InitGameRBPhys();
	return Physics;
}

namespace
{
	void ForgetContactMaterial(TArray<FRigidBodyContactInfo>& Contacts, UPhysicalMaterial* PhysMat)
	{
		for(INT Point = 0; Point < Contacts.Num(); ++Point)
		{
			for(INT Slot = 0; Slot < 2; ++Slot)
			{
				if(Contacts(Point).PhysMaterial[Slot] == PhysMat)
				{
					Contacts(Point).PhysMaterial[Slot] = NULL;
				}
			}
		}
	}
}

void ForgetEditorPhysicalMaterial(UPhysicalMaterial* PhysMat)
{
	if(!Physics)
	{
		return;
	}
	UE3ClearMaterialUser(Physics, PhysMat);
	for(INT Index = 0; Index < LiveScenes.Num(); ++Index)
	{
		FPhysX4Scene& Scene = *LiveScenes(Index);
		for(INT Pair = 0; Pair < Scene.PendingCollisionNotifies.Num(); ++Pair)
		{
			ForgetContactMaterial(Scene.PendingCollisionNotifies(Pair).RigidCollisionData.ContactInfos, PhysMat);
		}
		for(INT Pair = 0; Pair < Scene.PendingPushNotifies.Num(); ++Pair)
		{
			ForgetContactMaterial(Scene.PendingPushNotifies(Pair).ContactInfos, PhysMat);
		}
	}
}

void DestroyGameRBPhys()
{
	if (Physics)
	{
		if (LiveScenes.Num())
		{
			appErrorf(TEXT("PhysX shutdown with %d live physics scenes."), LiveScenes.Num());
			return;
		}
		if (!UE3PhysicsRelease(Physics))
		{
			appErrorf(TEXT("PhysX shutdown with retained collision geometry."));
			return;
		}
		Physics = NULL;
	}
	PhysicsDebugFlags = UE3_DEBUG_NONE;
}

FRBPhysScene* CreateRBPhysScene(const FVector& Gravity)
{
	const FVector Scaled = Gravity * U2PScale;
	UE3PhysicsScene* Handle = UE3SceneCreate(GetEditorPhysics(), Scaled.X, Scaled.Y, Scaled.Z);
	if (!Handle)
	{
		appErrorf(TEXT("PhysX could not create the rigid body scene."));
		return NULL;
	}
	if (!UE3SceneSetDebugFlags(Handle, PhysicsDebugFlags))
	{
		UE3SceneRelease(Handle);
		appErrorf(TEXT("PhysX failed to initialize scene visualization flags."));
		return NULL;
	}
	FPhysX4Scene* Scene = new FPhysX4Scene(Handle);
	LiveScenes.AddItem(Scene);
	UE3SceneSetContactSink(Handle, ReportRigidContact, Scene);
	return Scene;
}

void WaitRBPhysScene(FRBPhysScene* Scene)
{
	FPhysX4Scene* State = static_cast<FPhysX4Scene*>(Scene);
	if (!UE3SceneWait(State->Handle))
	{
		appErrorf(TEXT("PhysX failed to fetch scene simulation results."));
	}
	State->CompartmentsRunning = FALSE;
}

void WaitPhysCompartments(FRBPhysScene* Scene)
{
	if (Scene->CompartmentsRunning)
	{
		WaitRBPhysScene(Scene);
	}
}

void DestroyRBPhysScene(FRBPhysScene* Scene)
{
	if (Scene)
	{
		FPhysX4Scene* State = static_cast<FPhysX4Scene*>(Scene);
		WaitRBPhysScene(State);
		if (!UE3SceneRelease(State->Handle))
		{
			appErrorf(TEXT("PhysX scene shutdown with physics actors or constraints still attached."));
			return;
		}
		LiveScenes.RemoveItem(State);
		delete State;
	}
}

void FRBPhysScene::SetGravity(const FVector& Gravity)
{
	const FVector Scaled = Gravity * U2PScale;
	WaitRBPhysScene(this);
	UE3SceneSetGravity(static_cast<FPhysX4Scene*>(this)->Handle, Scaled.X, Scaled.Y, Scaled.Z);
}

void TickRBPhysScene(FRBPhysScene* Scene, FLOAT DeltaTime)
{
	FPhysX4Scene* State = static_cast<FPhysX4Scene*>(Scene);
	const AWorldInfo* Info = GWorld->GetWorldInfo();
	const FPhysXSceneProperties& Properties = Info->PhysicsProperties;
	const FLOAT Delta = Info->bPhysicsIgnoreDeltaTime ? 0.033f * Info->TimeDilation : Min(DeltaTime, Info->MaxPhysicsDeltaTime);
	const INT MaxSteps = Min(Properties.PrimaryScene.MaxSubSteps, Info->MaxPhysicsSubsteps);
	FLOAT Step = Properties.PrimaryScene.TimeStep;
	WaitRBPhysScene(State);
	State->PendingCollisionNotifies.Empty();
	State->PendingPushNotifies.Empty();
	State->NumSubSteps = 0;
	if (Delta <= 0.f || MaxSteps <= 0 || Step <= 0.f)
	{
		return;
	}
	if (Properties.PrimaryScene.bFixedTimeStep)
	{
		Step *= Info->TimeDilation;
		if (Step <= 0.f)
		{
			return;
		}
	}
	else
	{
		const INT Count = Clamp<INT>(appCeil(Delta / Step), 1, MaxSteps);
		Step = Clamp(Delta / Count, 0.0025f, Step);
	}
	// NxScene::setTiming accumulated fractions of a step. PxScene::simulate
	// takes one explicit step, and requires fetchResults before the next.
	State->Remainder += Delta;
	while (State->NumSubSteps < MaxSteps && State->Remainder >= Step)
	{
		WaitRBPhysScene(State);
		if (!UE3SceneSimulate(State->Handle, Step))
		{
			appErrorf(TEXT("PhysX failed to start scene simulation."));
			return;
		}
		State->Remainder -= Step;
		++State->NumSubSteps;
		State->CompartmentsRunning = TRUE;
	}
}

#endif
