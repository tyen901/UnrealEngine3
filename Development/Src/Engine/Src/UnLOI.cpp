#include "EnginePrivate.h"
#include "EngineMaterialClasses.h"
#include "LevelUtils.h"
#include "UnCoreNative.h"
#include "UnLOI.h"

class UTdLOIRenderingComponent : public UPrimitiveComponent
{
public:
	DECLARE_BASE_CLASS(UTdLOIRenderingComponent, UPrimitiveComponent, 0, CASTCLASS_None, Engine)
	DECLARE_SERIALIZER_AND_DTOR(UTdLOIRenderingComponent)
	enum { IsIntrinsic = 0 };
#if !CHECK_PUREVIRTUALS
	static void InternalConstructor(void* Mem) { new (static_cast<EInternal*>(Mem)) UTdLOIRenderingComponent; }
#endif

	UTexture2D* Sprite;
	BITFIELD bIsScreenSizeScaled:1;
	FLOAT ScreenSize;
	AStaticMeshActor* ActualOwner;

	virtual FPrimitiveSceneProxy* CreateSceneProxy() override;
	virtual void UpdateBounds() override;
	virtual UBOOL ShouldRecreateProxyOnUpdateTransform() const override { return TRUE; }
};

IMPLEMENT_CLASS(UTdLOIAddOnObject);
IMPLEMENT_CLASS(UTdLOIGroupManager);
IMPLEMENT_CLASS(UTdLOIRenderingComponent);

static_assert(sizeof(UTdLOIAddOnObject) == 0x9c);
static_assert(offsetof(UTdLOIAddOnObject, PlayerRef) == 0x40);
static_assert(offsetof(UTdLOIAddOnObject, CachedLocation) == 0x54);
static_assert(offsetof(UTdLOIAddOnObject, ActivationAngle) == 0x6c);
static_assert(offsetof(UTdLOIAddOnObject, LOIMaterialInstances) == 0x70);
static_assert(offsetof(UTdLOIAddOnObject, ActualLOILevel) == 0x80);
static_assert(offsetof(UTdLOIAddOnObject, FadeInSpeed) == 0x90);
static_assert(offsetof(UTdLOIAddOnObject, MinDuration) == 0x98);
static_assert(sizeof(UTdLOIGroupManager) == 0x78);
static_assert(offsetof(UTdLOIGroupManager, GroupMap) == 0x3c);
static_assert(offsetof(UEngine, LOIGroupManager) == 0x3a8);
static_assert(sizeof(UTdLOIRenderingComponent) == 0x1d0);
static_assert(offsetof(UTdLOIRenderingComponent, Sprite) == 0x1bc);
static_assert(offsetof(UTdLOIRenderingComponent, ScreenSize) == 0x1c4);
static_assert(offsetof(UTdLOIRenderingComponent, ActualOwner) == 0x1c8);

UTdLOIGroupManager* UEngine::GetLOIGroupManager()
{
	if (!LOIGroupManager)
	{
		LOIGroupManager = ConstructObject<UTdLOIGroupManager>(UTdLOIGroupManager::StaticClass(), GetTransientPackage());
	}
	return LOIGroupManager;
}

void UTdLOIGroupManager::RegisterMember(FName Group, UTdLOIAddOnObject* Member)
{
	GroupMap.AddUnique(Group, Member);
}

void UTdLOIGroupManager::ActivateGroup(FName Group)
{
	TArray<UTdLOIAddOnObject*> Members;
	GroupMap.MultiFind(Group, Members);
	for (INT Index = 0; Index < Members.Num(); ++Index)
	{
		UTdLOIAddOnObject* Member = Members(Index);
		Member->ProcessEvent(Member->FindFunctionChecked(ENGINE_ActivateThisLOIObject), NULL);
	}
}

void UTdLOIGroupManager::RemoveMember(UTdLOIAddOnObject* Member)
{
	for (TMultiMap<FName,UTdLOIAddOnObject*>::TIterator It(GroupMap); It; ++It)
	{
		if (It.Value() == Member)
		{
			It.RemoveCurrent();
		}
	}
}

void UTdLOIAddOnObject::RegisterLOIGroups(const TArray<FName>& LOIGroups)
{
	UTdLOIGroupManager* Manager = GEngine->GetLOIGroupManager();
	for (INT Index = 0; Index < LOIGroups.Num(); ++Index)
	{
		Manager->RegisterMember(LOIGroups(Index), this);
	}
}

void UTdLOIAddOnObject::ActivateLOIGroups(const TArray<FName>& LOIGroups)
{
	UTdLOIGroupManager* Manager = GEngine->GetLOIGroupManager();
	for (INT Index = 0; Index < LOIGroups.Num(); ++Index)
	{
		Manager->ActivateGroup(LOIGroups(Index));
	}
}

void UTdLOIAddOnObject::BeginDestroy()
{
	if (!HasAnyFlags(RF_ClassDefaultObject))
	{
		GEngine->GetLOIGroupManager()->RemoveMember(this);
	}
	Super::BeginDestroy();
}

UBOOL UTdLOIAddOnObject::IsTickable() const
{
	return !HasAnyFlags(RF_Unreachable | RF_AsyncLoading);
}

void UTdLOIAddOnObject::UpdateLOIProximity()
{
	if (!PlayerRef->bCanSeeLOI || !PlayerRef->Pawn)
	{
		return;
	}

	const FVector ToPlayer = PlayerRef->Pawn->Location - CachedLocation;
	if (ActivationAngle > 0.f)
	{
		const FVector PlayerDirection = bUse2DDistance ? ToPlayer.SafeNormal2D() : ToPlayer.SafeNormal();
		const FVector Direction = bUse2DDistance ? CachedDirection.SafeNormal2D() : CachedDirection.SafeNormal();
		const FLOAT Facing = PlayerDirection.X * Direction.X +
			(PlayerDirection.Y * Direction.Y + PlayerDirection.Z * Direction.Z);
		if (Facing < ActivationAngle)
		{
			return;
		}
	}

	FLOAT PlayerDistanceSquared = Square(ToPlayer.Y);
	if (!bUse2DDistance)
	{
		PlayerDistanceSquared += Square(ToPlayer.Z);
	}
	PlayerDistanceSquared += Square(ToPlayer.X);
	if (PlayerDistanceSquared < DistanceSquared)
	{
		ProximityTimer -= 2.f * PlayerRef->WorldInfo->DeltaSeconds;
		if (ProximityTimer <= 0.f)
		{
			ProcessEvent(FindFunctionChecked(ENGINE_ActivateLOI), NULL);
		}
	}
}

void UTdLOIAddOnObject::ApplyLOIStrength()
{
	static const FName StrengthParameter(TEXT("LOI_Strength"));
	for (INT Index = 0; Index < LOIMaterialInstances.Num(); ++Index)
	{
		LOIMaterialInstances(Index)->SetScalarParameterValue(StrengthParameter, ActualLOILevel);
	}
}

void UTdLOIAddOnObject::Tick(FLOAT DeltaTime)
{
	if (!bIsKismetActivated)
	{
		UpdateLOIProximity();
		if (!bIsActivated)
		{
			LookAtTimer = Min(LookAtDelay, LookAtTimer + DeltaTime);
			ProximityTimer = Min(ProximityDelay, ProximityTimer + DeltaTime);
			return;
		}

		LOILevelTimer -= DeltaTime;
		LookAtTimer = 0.f;
		ProximityTimer = 0.f;
	}

	if (LOILevel > ActualLOILevel)
	{
		ActualLOILevel = Min(LOILevel, ActualLOILevel + FadeInSpeed * DeltaTime);
	}
	else if (LOILevel < ActualLOILevel)
	{
		ActualLOILevel = Max(LOILevel, ActualLOILevel - FadeOutSpeed * DeltaTime);
	}
	else
	{
		ActualLOILevel = LOILevel;
	}

	LOILevel = LOILevelTimer > 0.f ? 1.f : 0.f;
	if (ActualLOILevel <= 0.f)
	{
		ActualLOILevel = 0.f;
		bIsActivated = FALSE;
	}
	ApplyLOIStrength();
}

void UTdLOIAddOnObject::execRegisterLOIGroups(FFrame& Stack, RESULT_DECL)
{
	P_GET_TARRAY(FName, LOIGroups);
	P_FINISH;
	RegisterLOIGroups(LOIGroups);
}

void UTdLOIAddOnObject::execActivateLOIGroups(FFrame& Stack, RESULT_DECL)
{
	P_GET_TARRAY(FName, LOIGroups);
	P_FINISH;
	ActivateLOIGroups(LOIGroups);
}

namespace
{
	const Native* FindTdLOIAddOnObjectNative(const TCHAR* Name)
	{
		static const struct
		{
			const TCHAR* Name;
			Native Function;
		} Entries[] =
		{
			{ TEXT("intUTdLOIAddOnObjectexecActivateLOIGroups"), static_cast<Native>(&UTdLOIAddOnObject::execActivateLOIGroups) },
			{ TEXT("intUTdLOIAddOnObjectexecRegisterLOIGroups"), static_cast<Native>(&UTdLOIAddOnObject::execRegisterLOIGroups) },
		};
		for (const auto& Entry : Entries)
		{
			if (appStrcmp(Name, Entry.Name) == 0)
			{
				return &Entry.Function;
			}
		}
		return NULL;
	}
}

void InitializeRetailTdLOIAddOnObjectRegistrant(INT& Lookup)
{
	UTdLOIAddOnObject::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindTdLOIAddOnObjectNative);
}

namespace UE3::RetailEngine
{
UClass* StaticClassTdLOIRenderingComponent()
{
	return UTdLOIRenderingComponent::StaticClass();
}

UClass* StaticClassTdLOIGroupManager()
{
	return UTdLOIGroupManager::StaticClass();
}
}

namespace
{
	constexpr FLOAT LOIIconHeight = 100.f;
	constexpr FLOAT LOIRadiusBandHeight = 50.f;
	constexpr INT LOISegments = 8;
	constexpr INT LOIHalfTurn = 32768;
	constexpr INT LOIFullTurn = 2 * LOIHalfTurn;
	constexpr FLOAT LOIAngleUnitsPerDegree = LOIFullTurn / 720.f;

	class FTdLOISceneProxy : public FPrimitiveSceneProxy
	{
	public:
		explicit FTdLOISceneProxy(UTdLOIRenderingComponent* Component)
			: FPrimitiveSceneProxy(Component)
			, ScreenSize(Component->ScreenSize)
			, Texture(Component->Sprite ? Component->Sprite->Resource : NULL)
			, Color(255, 255, 255)
			, LevelColor(255, 255, 255)
			, PropertyColor(255, 255, 255)
			, Actor(Cast<AStaticMeshActor>(Component->GetOwner()))
			, bIsScreenSizeScaled(Component->bIsScreenSizeScaled)
		{
			const AActor* Owner = Component->GetOwner();
			const FLOAT SpriteScale = Component->Scale * (Owner ? Owner->DrawScale : 1.f);
			Width = Component->Sprite ? Component->Sprite->GetSurfaceWidth() * SpriteScale : 0.f;
			Height = Component->Sprite ? Component->Sprite->GetSurfaceHeight() * SpriteScale : 0.f;
			if (Owner)
			{
				const UBOOL bOwnerSelected = Owner->IsSelected();
				if (bOwnerSelected)
				{
					Color = FColor(128, 230, 128);
				}
				if (Owner->bLockLocation)
				{
					Color = FColor(255, 0, 0);
				}
				if (ULevelStreaming* LevelStreaming = FLevelUtils::FindStreamingLevel(Owner->GetLevel()))
				{
					LevelColor = bOwnerSelected ? Color : LevelStreaming->DrawColor;
				}
			}
			GEngine->GetPropertyColorationColor(Component, PropertyColor);
		}

		virtual void DrawDynamicElements(FPrimitiveDrawInterface* PDI, const FSceneView* View, UINT DPGIndex, DWORD) override
		{
			if (!Actor || !Actor->bLOIObject)
			{
				return;
			}
			if (GetViewRelevance(View).GetDPG(DPGIndex) && Texture)
			{
				FLOAT ViewWidth = Width;
				FLOAT ViewHeight = Height;
				if (bIsScreenSizeScaled && View->ProjectionMatrix.M[3][3] != 1.f)
				{
					const FLOAT Zoom = Min(View->ProjectionMatrix.M[0][0], View->ProjectionMatrix.M[1][1]);
					const FLOAT Radius = View->WorldToScreen(Origin).W * (ScreenSize / Zoom);
					if (Radius < 1.f)
					{
						ViewWidth *= Radius;
						ViewHeight *= Radius;
					}
				}
				PDI->DrawSprite(Origin + FVector(0.f, 0.f, LOIIconHeight), ViewWidth, ViewHeight, Texture,
					Color, DPGIndex, 0.f, Texture->GetSizeX(), 0.f, Texture->GetSizeY());
			}

			if (Actor->IsSelected())
			{
				if (Actor->LOIAngle > 0.f && !Actor->LOIUse2DDistance)
				{
					DrawActivationCone(PDI, DPGIndex);
				}
				else
				{
					DrawActivationBand(PDI, DPGIndex);
				}
			}
		}

		virtual FPrimitiveViewRelevance GetViewRelevance(const FSceneView* View) override
		{
			const UBOOL bShowSprites = (View->Family->ShowFlags & SHOW_Sprites) ? TRUE : FALSE;
			FPrimitiveViewRelevance Result;
			Result.bStaticRelevance = TRUE;
			Result.bDynamicRelevance = TRUE;
			Result.SetDPG(GetDepthPriorityGroup(View), bShowSprites);
			Result.bWorldDPG = bShowSprites;
			Result.bShadowRelevance = IsShadowCast(View);
			return Result;
		}

		virtual void OnTransformChanged() override { Origin = LocalToWorld.GetOrigin(); }
		virtual DWORD GetMemoryFootprint() const override { return sizeof(*this) + GetAllocatedSize(); }
		DWORD GetAllocatedSize() const { return FPrimitiveSceneProxy::GetAllocatedSize(); }

	private:
		void DrawActivationCone(FPrimitiveDrawInterface* PDI, BYTE DPGIndex) const
		{
			const FVector Base = Actor->Location + Actor->LOIOffset;
			const FVector Direction = Actor->LOIDirection.SafeNormal();
			FVector Axis;
			if (Direction.X != 0.f)
			{
				Axis = FVector(-Direction.Z / Direction.X, 0.f, 1.f);
			}
			else if (Direction.Y != 0.f)
			{
				Axis = FVector(0.f, -Direction.Z / Direction.Y, 1.f);
			}
			else
			{
				Axis = FVector(0.f, 1.f, -Direction.Y / Direction.Z);
			}
			Axis.Normalize();

			const FLOAT Distance = Actor->LOIDistance;
			const FLinearColor LineColor(Color);
			const FVector Center = Base + Direction * Distance;
			const FVector Edge = Direction.RotateAngleAxis(appTrunc(Actor->LOIAngle * LOIAngleUnitsPerDegree), Axis);
			const INT Step = LOIFullTurn / LOISegments;

			PDI->DrawLine(Base, Center, LineColor, DPGIndex);
			FVector Previous = Base + Edge;
			for (INT Index = 1; Index <= LOISegments; ++Index)
			{
				const FVector Next = Base + Edge.RotateAngleAxis(Index * Step, Direction) * Distance;
				PDI->DrawLine(Base, Previous, LineColor, DPGIndex);
				PDI->DrawLine(Previous, Next, LineColor, DPGIndex);
				PDI->DrawLine(Previous, Center, LineColor, DPGIndex);
				PDI->DrawLine(Next, Center, LineColor, DPGIndex);
				PDI->DrawLine(Next, Base, LineColor, DPGIndex);
				Previous = Next;
			}
			PDI->DrawLine(Previous, Base + Edge.RotateAngleAxis((LOISegments + 1) * Step, Direction) * Distance,
				LineColor, DPGIndex);
		}

		void DrawActivationBand(FPrimitiveDrawInterface* PDI, BYTE DPGIndex) const
		{
			const FVector Base = Actor->Location + Actor->LOIOffset;
			const FVector HeightOffset(0.f, 0.f, LOIRadiusBandHeight);
			const FVector Vertical(0.f, 0.f, 1.f);
			INT HalfAngle = Actor->LOIAngle > 0.f ? appTrunc(Actor->LOIAngle * LOIAngleUnitsPerDegree) : LOIHalfTurn;
			FVector Direction(Actor->LOIDirection.X, Actor->LOIDirection.Y, 0.f);
			Direction.Normalize();
			if (Direction.SizeSquared() < SMALL_NUMBER || (Direction | Vertical) > 0.99999f)
			{
				Direction = FVector(1.f, 0.f, 0.f);
				HalfAngle = LOIHalfTurn;
			}

			const FLinearColor LineColor(FColor(150, 250, 50));
			const INT Step = 2 * (HalfAngle / LOISegments);
			const FLOAT Distance = Actor->LOIDistance;
			FVector Previous = Base + Direction.RotateAngleAxis(-HalfAngle, Vertical) * Distance;
			if (HalfAngle < LOIHalfTurn)
			{
				PDI->DrawLine(Base, Previous, LineColor, DPGIndex);
				PDI->DrawLine(Base + HeightOffset, Previous + HeightOffset, LineColor, DPGIndex);
			}
			for (INT Index = 0; Index <= LOISegments; ++Index)
			{
				const FVector Next = Base + Direction.RotateAngleAxis(Index * Step - HalfAngle, Vertical) * Distance;
				PDI->DrawLine(Next, Next + HeightOffset, LineColor, DPGIndex);
				PDI->DrawLine(Previous, Next, LineColor, DPGIndex);
				PDI->DrawLine(Previous + HeightOffset, Next + HeightOffset, LineColor, DPGIndex);
				Previous = Next;
			}
			if (HalfAngle < LOIHalfTurn)
			{
				PDI->DrawLine(Base, Previous, LineColor, DPGIndex);
				PDI->DrawLine(Base + HeightOffset, Previous + HeightOffset, LineColor, DPGIndex);
			}
		}

		FVector Origin;
		FLOAT Width;
		FLOAT Height;
		const FLOAT ScreenSize;
		const FTexture* Texture;
		FColor Color;
		FColor LevelColor;
		FColor PropertyColor;
		const AStaticMeshActor* Actor;
		const BITFIELD bIsScreenSizeScaled:1;
	};
}

FPrimitiveSceneProxy* UTdLOIRenderingComponent::CreateSceneProxy()
{
	return new FTdLOISceneProxy(this);
}

void UTdLOIRenderingComponent::UpdateBounds()
{
	const FLOAT Extent = Sprite ? (FLOAT)Max(Sprite->SizeX, Sprite->SizeY) : 1.f;
	Bounds = FBoxSphereBounds(GetOrigin(), FVector(Extent, Extent, Extent), appSqrt(3.f * Square(Extent)));
}
