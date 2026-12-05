#pragma once

#include "UnrealEdNames.h"

#define ENABLE_DECLARECLASS_MACRO 1
#include "UnObjBas.h"
#undef ENABLE_DECLARECLASS_MACRO

struct CurveEdPresetBase_eventGenerateCurveData_Parms
{
    TArray<FLOAT> RequiredKeyInTimes;
    TArray<struct FPresetGeneratedPoint> GeneratedPoints;
    UBOOL ReturnValue;
    CurveEdPresetBase_eventGenerateCurveData_Parms(EEventParm)
    {
    }
};
struct CurveEdPresetBase_eventFetchRequiredKeyInTimes_Parms
{
    TArray<FLOAT> RequiredKeyInTimes;
    UBOOL ReturnValue;
    CurveEdPresetBase_eventFetchRequiredKeyInTimes_Parms(EEventParm)
    {
    }
};
struct CurveEdPresetBase_eventCheckAreSettingsValid_Parms
{
    UBOOL bIsSaving;
    UBOOL ReturnValue;
    CurveEdPresetBase_eventCheckAreSettingsValid_Parms(EEventParm)
    {
    }
};
struct CurveEdPresetBase_eventFetchDisplayName_Parms
{
    FString OutName;
    CurveEdPresetBase_eventFetchDisplayName_Parms(EEventParm)
    {
    }
};
class UCurveEdPresetBase : public UObject
{
public:

    UBOOL eventGenerateCurveData(TArray<FLOAT>& RequiredKeyInTimes,TArray<struct FPresetGeneratedPoint>& GeneratedPoints)
    {
        CurveEdPresetBase_eventGenerateCurveData_Parms Parms(EC_EventParm);
        Parms.ReturnValue=FALSE;
        Parms.RequiredKeyInTimes=RequiredKeyInTimes;
        Parms.GeneratedPoints=GeneratedPoints;
        ProcessEvent(FindFunctionChecked(UNREALED_GenerateCurveData),&Parms);
        RequiredKeyInTimes=Parms.RequiredKeyInTimes;
        GeneratedPoints=Parms.GeneratedPoints;
        return Parms.ReturnValue;
    }
    UBOOL eventFetchRequiredKeyInTimes(TArray<FLOAT>& RequiredKeyInTimes)
    {
        CurveEdPresetBase_eventFetchRequiredKeyInTimes_Parms Parms(EC_EventParm);
        Parms.ReturnValue=FALSE;
        Parms.RequiredKeyInTimes=RequiredKeyInTimes;
        ProcessEvent(FindFunctionChecked(UNREALED_FetchRequiredKeyInTimes),&Parms);
        RequiredKeyInTimes=Parms.RequiredKeyInTimes;
        return Parms.ReturnValue;
    }
    UBOOL eventCheckAreSettingsValid(UBOOL bIsSaving)
    {
        CurveEdPresetBase_eventCheckAreSettingsValid_Parms Parms(EC_EventParm);
        Parms.ReturnValue=FALSE;
        Parms.bIsSaving=bIsSaving ? FIRST_BITFIELD : FALSE;
        ProcessEvent(FindFunctionChecked(UNREALED_CheckAreSettingsValid),&Parms);
        return Parms.ReturnValue;
    }
    void eventFetchDisplayName(FString& OutName)
    {
        CurveEdPresetBase_eventFetchDisplayName_Parms Parms(EC_EventParm);
        Parms.OutName=OutName;
        ProcessEvent(FindFunctionChecked(UNREALED_FetchDisplayName),&Parms);
        OutName=Parms.OutName;
    }
    DECLARE_ABSTRACT_CLASS(UCurveEdPresetBase,UObject,0,UnrealEd)
    NO_DEFAULT_CONSTRUCTOR(UCurveEdPresetBase)
};

class UCurveEdPreset_CosWave : public UCurveEdPresetBase
{
public:
    FLOAT Frequency;
    FLOAT Scale;
    FLOAT Offset;

    DECLARE_CLASS(UCurveEdPreset_CosWave,UCurveEdPresetBase,0,UnrealEd)
    NO_DEFAULT_CONSTRUCTOR(UCurveEdPreset_CosWave)
};

class UCurveEdPreset_LinearDecay : public UCurveEdPresetBase
{
public:
    FLOAT StartDecay;
    FLOAT StartValue;
    FLOAT EndDecay;
    FLOAT EndValue;

    DECLARE_CLASS(UCurveEdPreset_LinearDecay,UCurveEdPresetBase,0,UnrealEd)
    NO_DEFAULT_CONSTRUCTOR(UCurveEdPreset_LinearDecay)
};

class UCurveEdPreset_Nothing : public UCurveEdPresetBase
{
public:

    DECLARE_CLASS(UCurveEdPreset_Nothing,UCurveEdPresetBase,0,UnrealEd)
    NO_DEFAULT_CONSTRUCTOR(UCurveEdPreset_Nothing)
};

class UCurveEdPreset_SineWave : public UCurveEdPresetBase
{
public:
    FLOAT Frequency;
    FLOAT Scale;
    FLOAT Offset;

    DECLARE_CLASS(UCurveEdPreset_SineWave,UCurveEdPresetBase,0,UnrealEd)
    NO_DEFAULT_CONSTRUCTOR(UCurveEdPreset_SineWave)
};

class UCurveEdPreset_UserSet : public UCurveEdPresetBase
{
public:
    class UCurveEdPresetCurve* UserCurve;

    DECLARE_CLASS(UCurveEdPreset_UserSet,UCurveEdPresetBase,0,UnrealEd)
    NO_DEFAULT_CONSTRUCTOR(UCurveEdPreset_UserSet)
};
