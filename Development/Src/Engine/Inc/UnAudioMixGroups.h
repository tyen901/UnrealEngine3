#pragma once

#if UE3_RETAIL_TD

struct FMixGroupInfo;

class FAudioMixGroupManager
{
public:
	virtual ~FAudioMixGroupManager() {}
	virtual UBOOL Init(const TArray<FMixGroupInfo>& MixGroups);
	virtual void Update(FLOAT RealDeltaTime);
	virtual INT FindGroup(FName GroupName) const;
	virtual void SetVolume(INT GroupIndex, FLOAT Volume, FLOAT FadeTime, UBOOL bCancelDuck);
	virtual FLOAT GetVolume(INT GroupIndex) const;
	virtual void SetPitch(INT GroupIndex, FLOAT Pitch, FLOAT FadeTime, UBOOL bCancelDuck);
	virtual FLOAT GetPitch(INT GroupIndex) const;
	virtual void SetLowPass(INT GroupIndex, FLOAT LowPass, FLOAT FadeTime, UBOOL bCancelDuck);
	virtual FLOAT GetLowPass(INT GroupIndex) const;
	virtual void DuckGroup(INT GroupIndex, FLOAT Level, FLOAT Duration, UBOOL bDebug);
	virtual void DuckSelected(const TArray<INT>& GroupIndices, FLOAT Level, FLOAT Duration, UBOOL bDebug);
	virtual void DuckUnselected(const TArray<INT>& GroupIndices, FLOAT Level, FLOAT Duration, UBOOL bDebug);

private:
	struct FMixGroup
	{
		FName GroupName;
		UBOOL bSloMo;
		FLOAT Volume;
		FLOAT VolumeDuck;
		FLOAT Pitch;
		FLOAT PitchSloMo;
		FLOAT LowPass;
		FLOAT LowPassDuck;
		UBOOL bDucking;
		FLOAT DuckTimeRemaining;
		FLOAT DuckLevel;
		FLOAT TargetVolume;
		FLOAT TargetPitch;
		FLOAT TargetLowPass;
		FLOAT VolumeRate;
		FLOAT PitchRate;
		FLOAT LowPassRate;

		explicit FMixGroup(const FMixGroupInfo& Info);
		void Update(FLOAT DeltaTime, FLOAT TimeDilation);
		void CancelDuck();
	};

	void DuckMatchingGroups(const TArray<INT>& GroupIndices, FLOAT Level, FLOAT Duration, UBOOL bDebug, UBOOL bSelected);

	static_assert(sizeof(FMixGroup) == 0x48);
	TArray<FMixGroup> Groups;
};

#endif
