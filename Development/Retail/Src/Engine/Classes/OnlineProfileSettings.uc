class OnlineProfileSettings extends Object
	native
	dependson(Settings);

enum EOnlineProfilePropertyOwner
{
	OPPO_None,
	OPPO_OnlineService,
	OPPO_Game
};

enum EProfileSettingID
{
	PSI_Unknown,
	PSI_ControllerVibration,
	PSI_YInversion,
	PSI_GamerCred,
	PSI_GamerRep,
	PSI_VoiceMuted,
	PSI_VoiceThruSpeakers,
	PSI_VoiceVolume,
	PSI_GamerPictureKey,
	PSI_GamerMotto,
	PSI_GamerTitlesPlayed,
	PSI_GamerAchievementsEarned,
	PSI_GameDifficulty,
	PSI_ControllerSensitivity,
	PSI_PreferredColor1,
	PSI_PreferredColor2,
	PSI_AutoAim,
	PSI_AutoCenter,
	PSI_MovementControl,
	PSI_RaceTransmission,
	PSI_RaceCameraLocation,
	PSI_RaceBrakeControl,
	PSI_RaceAcceleratorControl,
	PSI_GameCredEarned,
	PSI_GameAchievementsEarned,
	PSI_EndLiveIds,
	PSI_ProfileVersionNum,
	PSI_ProfileSaveCount
};

enum EOnlineProfileAsyncState
{
	OPAS_None,
	OPAS_Read,
	OPAS_Write
};

enum EProfileDifficultyOptions
{
	PDO_Normal,
	PDO_Easy,
	PDO_Hard
};

enum EProfileControllerSensitivityOptions
{
	PCSO_Medium,
	PCSO_Low,
	PCSO_High
};

enum EProfilePreferredColorOptions
{
	PPCO_None,
	PPCO_Black,
	PPCO_White,
	PPCO_Yellow,
	PPCO_Orange,
	PPCO_Pink,
	PPCO_Red,
	PPCO_Purple,
	PPCO_Blue,
	PPCO_Green,
	PPCO_Brown,
	PPCO_Silver
};

enum EProfileAutoAimOptions
{
	PAAO_Off,
	PAAO_On
};

enum EProfileAutoCenterOptions
{
	PACO_Off,
	PACO_On
};

enum EProfileMovementControlOptions
{
	PMCO_L_Thumbstick,
	PMCO_R_Thumbstick
};

enum EProfileRaceTransmissionOptions
{
	PRTO_Auto,
	PRTO_Manual
};

enum EProfileRaceCameraLocationOptions
{
	PRCLO_Behind,
	PRCLO_Front,
	PRCLO_Inside
};

enum EProfileRaceBrakeControlOptions
{
	PRBCO_Trigger,
	PRBCO_Button
};

enum EProfileRaceAcceleratorControlOptions
{
	PRACO_Trigger,
	PRACO_Button
};

enum EProfileYInversionOptions
{
	PYIO_Off,
	PYIO_On
};

enum EProfileXInversionOptions
{
	PXIO_Off,
	PXIO_On
};

enum EProfileControllerVibrationToggleOptions
{
	PCVTO_Off,
	PCVTO_IgnoreThis,
	PCVTO_IgnoreThis2,
	PCVTO_On
};

enum EProfileVoiceThruSpeakersOptions
{
	PVTSO_Off,
	PVTSO_On,
	PVTSO_Both
};

struct native OnlineProfileSetting
{
	var EOnlineProfilePropertyOwner Owner;
	var Settings.SettingsProperty ProfileSetting;
};

var const int VersionNumber;
var array<int> ProfileSettingIds;
var array<OnlineProfileSetting> ProfileSettings;
var array<OnlineProfileSetting> DefaultSettings;
var const array<Settings.IdToStringMapping> OwnerMappings;
var array<Settings.SettingsPropertyPropertyMetaData> ProfileMappings;
var const EOnlineProfileAsyncState AsyncState;

native function bool GetProfileSettingId(name ProfileSettingName, out int ProfileSettingId);

native function name GetProfileSettingName(int ProfileSettingId);

native function string GetProfileSettingColumnHeader(int ProfileSettingId);

native function bool IsProfileSettingIdMapped(int ProfileSettingId);

native function bool GetProfileSettingValue(int ProfileSettingId, out string Value);

native function name GetProfileSettingValueName(int ProfileSettingId);

native function bool GetProfileSettingValues(int ProfileSettingId, out array<name> Values);

native function bool GetProfileSettingValueByName(name ProfileSettingName, out string Value);

native function bool SetProfileSettingValueByName(name ProfileSettingName, out string NewValue);

native function bool SetProfileSettingValue(int ProfileSettingId, out string NewValue);

native function bool GetProfileSettingValueId(int ProfileSettingId, out int ValueId);

native function bool GetProfileSettingValueInt(int ProfileSettingId, out int Value);

native function bool GetProfileSettingValueFloat(int ProfileSettingId, out float Value);

native function bool SetProfileSettingValueId(int ProfileSettingId, int Value);

native function bool SetProfileSettingValueInt(int ProfileSettingId, int Value);

native function bool SetProfileSettingValueFloat(int ProfileSettingId, float Value);

native event SetToDefaults();

event ScriptSetToDefaults();

native function AppendVersionToReadIds();

native function AppendVersionToSettings();

native function int GetVersionNumber();

native function SetDefaultVersionNumber();

native function bool GetProfileSettingMappingType(int ProfileId, out byte OutType);

native function bool GetProfileSettingRange(int ProfileId, out float OutMinValue, out float OutMaxValue, out float RangeIncrement, out byte bFormatAsInt);

native function bool SetRangedProfileSettingValue(int ProfileId, float NewValue);

native function bool GetRangedProfileSettingValue(int ProfileId, out float OutValue);

event bool IsProfileSettingEnabled(name FieldName, int Index)
{
	return true;
}

defaultproperties
{
	VersionNumber=-1
	OwnerMappings(0)=(Id=0,Name='None')
	OwnerMappings(1)=(Id=1,Name='Online Service Setting')
	OwnerMappings(2)=(Id=2,Name='Game Setting')
	ProfileMappings(0)=(Id=1,Name='Controller Vibration',ColumnHeaderText="",MappingType=PVMT_IdMapped,ValueMappings=((Id=0,Name='Off'),(Id=3,Name='On')),MinVal=0.0,MaxVal=0.0,RangeIncrement=0.0)
	ProfileMappings(1)=(Id=2,Name='Invert Y',ColumnHeaderText="",MappingType=PVMT_IdMapped,ValueMappings=((Id=0,Name='Off'),(Id=1,Name='On')),MinVal=0.0,MaxVal=0.0,RangeIncrement=0.0)
	ProfileMappings(2)=(Id=5,Name='Mute Voice',ColumnHeaderText="",MappingType=PVMT_IdMapped,ValueMappings=((Id=0,Name='No'),(Id=1,Name='Yes')),MinVal=0.0,MaxVal=0.0,RangeIncrement=0.0)
	ProfileMappings(3)=(Id=6,Name='Voice Via Speakers',ColumnHeaderText="",MappingType=PVMT_IdMapped,ValueMappings=((Id=0,Name='Off'),(Id=1,Name='On'),(Id=2,Name='Both')),MinVal=0.0,MaxVal=0.0,RangeIncrement=0.0)
	ProfileMappings(4)=(Id=7,Name='Voice Volume',ColumnHeaderText="",MappingType=PVMT_RawValue,MinVal=0.0,MaxVal=0.0,RangeIncrement=0.0)
	ProfileMappings(5)=(Id=12,Name='Difficulty Level',ColumnHeaderText="",MappingType=PVMT_IdMapped,ValueMappings=((Id=0,Name='Normal'),(Id=1,Name='Easy'),(Id=2,Name='Hard')),MinVal=0.0,MaxVal=0.0,RangeIncrement=0.0)
	ProfileMappings(6)=(Id=13,Name='Controller Sensitivity',ColumnHeaderText="",MappingType=PVMT_IdMapped,ValueMappings=((Id=0,Name='Medium'),(Id=1,Name='Low'),(Id=2,Name='High')),MinVal=0.0,MaxVal=0.0,RangeIncrement=0.0)
	ProfileMappings(7)=(Id=14,Name='First Preferred Color',ColumnHeaderText="",MappingType=PVMT_IdMapped,ValueMappings=((Id=0,Name='None'),(Id=1,Name='Black'),(Id=2,Name='White'),(Id=3,Name='Yellow'),(Id=4,Name='Orange'),(Id=5,Name='Pink'),(Id=6,Name='Red'),(Id=7,Name='Purple'),(Id=8,Name='Blue'),(Id=9,Name='Green'),(Id=10,Name='Brown'),(Id=11,Name='Silver')),MinVal=0.0,MaxVal=0.0,RangeIncrement=0.0)
	ProfileMappings(8)=(Id=15,Name='Second Preferred Color',ColumnHeaderText="",MappingType=PVMT_IdMapped,ValueMappings=((Id=0,Name='None'),(Id=1,Name='Black'),(Id=2,Name='White'),(Id=3,Name='Yellow'),(Id=4,Name='Orange'),(Id=5,Name='Pink'),(Id=6,Name='Red'),(Id=7,Name='Purple'),(Id=8,Name='Blue'),(Id=9,Name='Green'),(Id=10,Name='Brown'),(Id=11,Name='Silver')),MinVal=0.0,MaxVal=0.0,RangeIncrement=0.0)
	ProfileMappings(9)=(Id=16,Name='Auto Aim',ColumnHeaderText="",MappingType=PVMT_IdMapped,ValueMappings=((Id=0,Name='Off'),(Id=1,Name='On')),MinVal=0.0,MaxVal=0.0,RangeIncrement=0.0)
	ProfileMappings(10)=(Id=17,Name='Auto Center',ColumnHeaderText="",MappingType=PVMT_IdMapped,ValueMappings=((Id=0,Name='Off'),(Id=1,Name='On')),MinVal=0.0,MaxVal=0.0,RangeIncrement=0.0)
	ProfileMappings(11)=(Id=18,Name='Movement Control',ColumnHeaderText="",MappingType=PVMT_IdMapped,ValueMappings=((Id=0,Name='Left Thumbstick'),(Id=1,Name='Right Thumbstick')),MinVal=0.0,MaxVal=0.0,RangeIncrement=0.0)
	ProfileMappings(12)=(Id=19,Name='Transmission Preference',ColumnHeaderText="",MappingType=PVMT_IdMapped,ValueMappings=((Id=0,Name='Auto'),(Id=1,Name='Manual')),MinVal=0.0,MaxVal=0.0,RangeIncrement=0.0)
	ProfileMappings(13)=(Id=20,Name='Race Camera Preference',ColumnHeaderText="",MappingType=PVMT_IdMapped,ValueMappings=((Id=0,Name='Behind'),(Id=1,Name='Front'),(Id=2,Name='Inside')),MinVal=0.0,MaxVal=0.0,RangeIncrement=0.0)
	ProfileMappings(14)=(Id=21,Name='Brake Preference',ColumnHeaderText="",MappingType=PVMT_IdMapped,ValueMappings=((Id=0,Name='Trigger'),(Id=1,Name='Button')),MinVal=0.0,MaxVal=0.0,RangeIncrement=0.0)
	ProfileMappings(15)=(Id=22,Name='Accelerator Preference',ColumnHeaderText="",MappingType=PVMT_IdMapped,ValueMappings=((Id=0,Name='Trigger'),(Id=1,Name='Button')),MinVal=0.0,MaxVal=0.0,RangeIncrement=0.0)
}
