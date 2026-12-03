#pragma once

#include "EngineUserInterfaceClasses.h"
#include "EnginePhysicsClasses.h"
#include "EngineAnimClasses.h"
#include "GameFrameworkAnimClasses.h"

#if SUPPORTS_PRAGMA_PACK
#pragma pack(push, 4)
#endif

#define ENABLE_DECLARECLASS_MACRO 1
#include "UnObjBas.h"
#undef ENABLE_DECLARECLASS_MACRO

struct FBreakableParticleSystem
{
	UParticleSystem* Emitter;
	FVector Offset;
};

struct FBreakableStep
{
	FLOAT DamageThreshold;
	TArrayNoInit<FBreakableParticleSystem> ParticleEmitters;
	UStaticMesh* BreakMesh;
	BYTE Physics;
	USoundCue* BreakSound;
};

class AGameBreakableActor : public AKActor
{
	DECLARE_CLASS(AGameBreakableActor, AKActor, 0, GameFramework)

public:
	TArrayNoInit<UClass*> DamageTypes;
	FVector ImpactDirection;
	FVector ImpactLocation;
	BITFIELD bDestroyed : 1;
	BITFIELD bParticlesAcceptLights : 1;
	BITFIELD bParticlesAcceptDynamicLights : 1;
	SCRIPT_ALIGN;
	TArrayNoInit<FBreakableStep> BreakableSteps;
	INT CurrentBreakableStep;
	FLightingChannelContainer ParticleLightingChannels;

	virtual FVector GetOffsetToWorld(FVector Offset);
	virtual void SetParticlesLighting(AEmitter* Emit);

	DECLARE_FUNCTION(execGetOffsetToWorld);
	DECLARE_FUNCTION(execSetParticlesLighting);
};

class AGameHUD : public AHUD
{
	DECLARE_ABSTRACT_CLASS(AGameHUD, AHUD, CLASS_Transient | CLASS_Config, GameFramework)

public:
	FLOAT TotalTitleDrawTime;
	FLOAT TotalTitleFadeTime;
	FLOAT TitleDrawStartTime;
	FStringNoInit ChapterTitleString;
	FStringNoInit ActTitleString;
};

class AGamePawn : public APawn
{
	DECLARE_ABSTRACT_CLASS(AGamePawn, APawn, CLASS_Config, GameFramework)
};

class AGamePlayerController : public APlayerController
{
	DECLARE_ABSTRACT_CLASS(AGamePlayerController, APlayerController, CLASS_Config, GameFramework)

public:
	virtual void GetChapterStrings(INT Chapter, FString& ChapterName, FString& ActName);
	DECLARE_FUNCTION(execGetChapterStrings);
};

class UGamePlayerInput : public UPlayerInput
{
	DECLARE_CLASS(UGamePlayerInput, UPlayerInput, CLASS_Transient | CLASS_Config, GameFramework)
	DECLARE_WITHIN(AGamePlayerController)
};

class AGameProjectile : public AProjectile
{
	DECLARE_ABSTRACT_CLASS(AGameProjectile, AProjectile, 0, GameFramework)
};

class UGameTypes : public UObject
{
	DECLARE_CLASS(UGameTypes, UObject, 0, GameFramework)
};

class AGameVehicle : public ASVehicle
{
	DECLARE_ABSTRACT_CLASS(AGameVehicle, ASVehicle, CLASS_Config, GameFramework)
};

class AGameWeapon : public AWeapon
{
	DECLARE_ABSTRACT_CLASS(AGameWeapon, AWeapon, CLASS_Config, GameFramework)
};

#undef DECLARE_CLASS
#undef DECLARE_CASTED_CLASS
#undef DECLARE_ABSTRACT_CLASS
#undef DECLARE_ABSTRACT_CASTED_CLASS

#if SUPPORTS_PRAGMA_PACK
#pragma pack(pop)
#endif
