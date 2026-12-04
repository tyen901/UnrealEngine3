class Scene extends Object
	native(Scene);

enum ESceneDepthPriorityGroup
{
	SDPG_UnrealEdBackground,
	SDPG_World,
	SDPG_Intermediate,
	SDPG_Foreground,
	SDPG_UnrealEdForeground,
	SDPG_PostProcess
};

enum EDetailMode
{
	DM_Low,
	DM_Medium,
	DM_High
};

const SDPG_NumBits = 3;
