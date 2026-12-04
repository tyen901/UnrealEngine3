#ifndef _UNLOI_H_
#define _UNLOI_H_

class UTdLOIAddOnObject : public UObject, public FTickableObject
{
public:
	DECLARE_ABSTRACT_CLASS(UTdLOIAddOnObject,UObject,CLASS_Config,Engine)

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
	DECLARE_CLASS(UTdLOIGroupManager,UObject,0,Engine)

	TMultiMap<FName,UTdLOIAddOnObject*> GroupMap;

	void RegisterMember(FName Group, UTdLOIAddOnObject* Member);
	void ActivateGroup(FName Group);
	void RemoveMember(UTdLOIAddOnObject* Member);
};

#endif
