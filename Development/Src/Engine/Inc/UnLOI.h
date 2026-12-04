#ifndef _UNLOI_H_
#define _UNLOI_H_

class UTdLOIAddOnObject : public UObject, public FTickableObject
{
public:
	DECLARE_BASE_CLASS(UTdLOIAddOnObject, UObject, CLASS_Config | CLASS_Abstract, CASTCLASS_None, Engine)
	DECLARE_SERIALIZER_AND_DTOR(UTdLOIAddOnObject)
	enum { IsIntrinsic = 0 };
#if !CHECK_PUREVIRTUALS
	static void InternalConstructor(void* Mem) { new (static_cast<EInternal*>(Mem)) UTdLOIAddOnObject; }
#endif

	static const TCHAR* StaticConfigName() { return TEXT("LOI"); }

	APlayerController* PlayerRef;
	FLOAT LookAtDelay;
	FLOAT ProximityDelay;
	FLOAT DistanceSquared;
	BITFIELD bUse2DDistance:1;
	BITFIELD bIsKismetActivated:1;
	BITFIELD bIsActivated:1;
	FVector CachedLocation;
	FVector CachedDirection;
	FLOAT ActivationAngle;
	TArrayNoInit<UMaterialInstanceConstant*> LOIMaterialInstances;
	FLOAT LOILevel;
	FLOAT ActualLOILevel;
	FLOAT LOILevelTimer;
	FLOAT LookAtTimer;
	FLOAT ProximityTimer;
	FLOAT FadeInSpeed;
	FLOAT FadeOutSpeed;
	FLOAT MinDuration;

	virtual void BeginDestroy();
	virtual void Tick(FLOAT DeltaTime);
	virtual UBOOL IsTickable() const;
	virtual void RegisterLOIGroups(const TArray<FName>& LOIGroups);
	virtual void ActivateLOIGroups(const TArray<FName>& LOIGroups);

	DECLARE_FUNCTION(execRegisterLOIGroups);
	DECLARE_FUNCTION(execActivateLOIGroups);

private:
	void UpdateLOIProximity();
	void ApplyLOIStrength();
};

class UTdLOIGroupManager : public UObject
{
public:
	DECLARE_BASE_CLASS(UTdLOIGroupManager, UObject, 0, CASTCLASS_None, Engine)
	DECLARE_SERIALIZER_AND_DTOR(UTdLOIGroupManager)
	enum { IsIntrinsic = 0 };
	static void InternalConstructor(void* Mem) { new (static_cast<EInternal*>(Mem)) UTdLOIGroupManager; }

	TMultiMap<FName,UTdLOIAddOnObject*> GroupMap;

	void RegisterMember(FName Group, UTdLOIAddOnObject* Member);
	void ActivateGroup(FName Group);
	void RemoveMember(UTdLOIAddOnObject* Member);
};

#endif
