#include "EnginePrivate.h"
#include "EngineMaterialClasses.h"
#include "UnCoreNative.h"
#include "UnLOI.h"

IMPLEMENT_CLASS(UTdLOIAddOnObject);
IMPLEMENT_CLASS(UTdLOIGroupManager);

static_assert(sizeof(UTdLOIAddOnObject) == 0x9c);
static_assert(STRUCT_OFFSET(UTdLOIAddOnObject, PlayerRef) == 0x40);
static_assert(STRUCT_OFFSET(UTdLOIAddOnObject, CachedLocation) == 0x54);
static_assert(STRUCT_OFFSET(UTdLOIAddOnObject, ActivationAngle) == 0x6c);
static_assert(STRUCT_OFFSET(UTdLOIAddOnObject, LOIMaterialInstances) == 0x70);
static_assert(STRUCT_OFFSET(UTdLOIAddOnObject, ActualLOILevel) == 0x80);
static_assert(STRUCT_OFFSET(UTdLOIAddOnObject, FadeInSpeed) == 0x90);
static_assert(STRUCT_OFFSET(UTdLOIAddOnObject, MinDuration) == 0x98);
static_assert(sizeof(UTdLOIGroupManager) == 0x78);
static_assert(STRUCT_OFFSET(UTdLOIGroupManager, GroupMap) == 0x3c);
static_assert(STRUCT_OFFSET(UEngine, LOIGroupManager) == 0x3a8);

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
UClass* StaticClassTdLOIGroupManager()
{
	return UTdLOIGroupManager::StaticClass();
}
}
