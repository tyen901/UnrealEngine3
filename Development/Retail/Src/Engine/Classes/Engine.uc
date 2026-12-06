class Engine extends Subsystem
	abstract
	transient
	native
	config(Engine);

enum ETransitionType
{
	TT_None,
	TT_Paused,
	TT_Loading,
	TT_Saving,
	TT_Connecting,
	TT_Precaching
};

struct native DropNoteInfo
{
	var Vector Location;
	var Rotator Rotation;
	var string Comment;

	structdefaultproperties
	{
		Location=(X=0.0000000,Y=0.0000000,Z=0.0000000)
		Rotation=(Pitch=0,Yaw=0,Roll=0)
		Comment=""
	}
};

var private Font TinyFont;
var globalconfig string TinyFontName;
var private Font SmallFont;
var globalconfig string SmallFontName;
var private Font MediumFont;
var globalconfig string MediumFontName;
var private Font LargeFont;
var globalconfig string LargeFontName;
var private Font SubtitleFont;
var globalconfig string SubtitleFontName;
var private array<Font> AdditionalFonts;
var globalconfig array<string> AdditionalFontNames;
var Class<Console> ConsoleClass;
var globalconfig string ConsoleClassName;
var Class<GameViewportClient> GameViewportClientClass;
var globalconfig string GameViewportClientClassName;
var Class<DataStoreClient> DataStoreClientClass;
var globalconfig string DataStoreClientClassName;
var Class<LocalPlayer> LocalPlayerClass;
var config string LocalPlayerClassName;
var Material DefaultMaterial;
var globalconfig string DefaultMaterialName;
var Material WireframeMaterial;
var globalconfig string WireframeMaterialName;
var Material EmissiveTexturedMaterial;
var globalconfig string EmissiveTexturedMaterialName;
var Material GeomMaterial;
var globalconfig string GeomMaterialName;
var Material DefaultFogVolumeMaterial;
var globalconfig string DefaultFogVolumeMaterialName;
var Material TickMaterial;
var globalconfig string TickMaterialName;
var Material CrossMaterial;
var globalconfig string CrossMaterialName;
var Material LevelColorationLitMaterial;
var globalconfig string LevelColorationLitMaterialName;
var Material LevelColorationUnlitMaterial;
var globalconfig string LevelColorationUnlitMaterialName;
var Material RemoveSurfaceMaterial;
var globalconfig string RemoveSurfaceMaterialName;
var globalconfig array<Color> LightComplexityColors;
var globalconfig array<Color> ShaderComplexityColors;
var globalconfig bool bUsePixelShaderComplexity;
var globalconfig bool bUseAdditiveComplexity;
var config bool bCaptureCharacterLighting;
var(Settings) config bool bUseSound;
var(Settings) config bool bUseTextureStreaming;
var(Settings) config bool bUseBackgroundLevelStreaming;
var(Settings) config bool bSubtitlesEnabled;
var(Settings) config bool bSubtitlesForcedOff;
var(Settings) config bool bForceStaticTerrain;
var bool bKeepLighting;
var config bool bForceCPUSkinning;
var config bool bUsePostProcessEffects;
var config bool bOnScreenKismetWarnings;
var config bool bEnableKismetLogging;
var config bool bAllowMatureLanguage;
var config bool bEnableVSMShadows;
var config bool bEnableBranchingPCFShadows;
var config bool bAllowBetterModulatedShadows;
var config bool bRenderTerrainCollisionAsOverlay;
var config bool bDisablePhysXHardwareSupport;
var config bool bPauseOnLossOfFocus;
var const globalconfig bool bEnableColorClear;
var globalconfig float MaxPixelShaderAdditiveComplexityCount;
var globalconfig float MaxPixelShaderOpaqueComplexityCount;
var globalconfig float MaxVertexShaderComplexityCount;
var globalconfig float MinTextureDensity;
var globalconfig float IdealTextureDensity;
var globalconfig float MaxTextureDensity;
var globalconfig float MinLightmapTextureDensity;
var globalconfig float IdealLightmapTextureDensity;
var globalconfig float MaxLightmapTextureDensity;
var Material EditorBrushMaterial;
var globalconfig string EditorBrushMaterialName;
var PhysicalMaterial DefaultPhysMaterial;
var globalconfig string DefaultPhysMaterialName;
var Material TerrainErrorMaterial;
var globalconfig string TerrainErrorMaterialName;
var globalconfig int TerrainMaterialMaxTextureCount;
var globalconfig int TerrainTessellationCheckCount;
var globalconfig float TerrainTessellationCheckDistance;
var Class<OnlineSubsystem> OnlineSubsystemClass;
var globalconfig string DefaultOnlineSubsystemName;
var PostProcessChain DefaultPostProcess;
var config string DefaultPostProcessName;
var PostProcessChain ThumbnailSkeletalMeshPostProcess;
var config string ThumbnailSkeletalMeshPostProcessName;
var PostProcessChain ThumbnailParticleSystemPostProcess;
var config string ThumbnailParticleSystemPostProcessName;
var PostProcessChain ThumbnailMaterialPostProcess;
var config string ThumbnailMaterialPostProcessName;
var PostProcessChain DefaultUIScenePostProcess;
var config string DefaultUIScenePostProcessName;
var Material DefaultUICaretMaterial;
var globalconfig string DefaultUICaretMaterialName;
var Material SceneCaptureReflectActorMaterial;
var globalconfig string SceneCaptureReflectActorMaterialName;
var Material SceneCaptureCubeActorMaterial;
var globalconfig string SceneCaptureCubeActorMaterialName;
var Texture2D RandomAngleTexture;
var globalconfig string RandomAngleTextureName;
var Texture2D RandomNormalTexture;
var globalconfig string RandomNormalTextureName;
var(Settings) config float TimeBetweenPurgingPendingKillObjects;
var const Client Client;
var init array<LocalPlayer> GamePlayers;
var const GameViewportClient GameViewport;
var init array<string> DeferredCommands;
var int TickCycles;
var int GameCycles;
var int ClientCycles;
var const DebugManager DebugManager;
var native Pointer RemoteControlExec;
var(Colors) Color C_WorldBox;
var(Colors) Color C_BrushWire;
var(Colors) Color C_AddWire;
var(Colors) Color C_SubtractWire;
var(Colors) Color C_SemiSolidWire;
var(Colors) Color C_NonSolidWire;
var(Colors) Color C_WireBackground;
var(Colors) Color C_ScaleBoxHi;
var(Colors) Color C_VolumeCollision;
var(Colors) Color C_BSPCollision;
var(Colors) Color C_OrthoBackground;
var(Colors) Color C_Volume;
var(Settings) float StreamingDistanceFactor;
var const config string ScoutClassName;
var Engine.ETransitionType TransitionType;
var string TransitionDescription;
var string TransitionGameType;
var config float MeshLODRange;
var config float ShadowFilterRadius;
var config float DepthBias;
var config float ModShadowFadeDistanceExponent;
var config float CameraRotationThreshold;
var config float CameraTranslationThreshold;
var config float PrimitiveProbablyVisibleTime;
var config float PercentUnoccludedRequeries;
var config float ShadowVolumeLightRadiusThreshold;
var config float ShadowVolumePrimitiveScreenSpacePercentageThreshold;
var config int MaxParticleResize;
var config int MaxParticleResizeWarn;
var Material TerrainCollisionMaterial;
var globalconfig string TerrainCollisionMaterialName;
var config int BeginUPTryCount;
var transient array<DropNoteInfo> PendingDroppedNotes;
var globalconfig string DynamicCoverMeshComponentName;
var globalconfig float NetClientTicksPerSecond;
var private native const transient TdLOIGroupManager LOIGroupManager;

native static final function WorldInfo GetCurrentWorldInfo();

native static final function Font GetTinyFont();

native static final function Font GetSmallFont();

native static final function Font GetMediumFont();

native static final function Font GetLargeFont();

native static final function Font GetAdditionalFont(int AdditionalFontIndex);

native static final function bool IsSplitScreen();

native static final function AudioDevice GetAudioDevice();

native static final function string GetLastMovieName();

native static final function bool PlayLoadMapMovie();

native static final function StopMovie(bool bDelayStopUntilGameHasRendered);

native static final function RemoveAllOverlays();

native static final function AddOverlay(Font Font, string Text, float X, float Y, float ScaleX, float ScaleY, bool bIsCentered, optional out LinearColor TextColor);

native static final function AddOverlayWrapped(Font Font, string Text, float X, float Y, float ScaleX, float ScaleY, float WrapWidth, optional out LinearColor TextColor);

event DispatchExternalUIChange(bool bIsOpening);

defaultproperties
{
	TinyFontName="UI_Fonts_Final.Helvetica_Small_Normal"
	SmallFontName="EngineFonts.SmallFont"
	MediumFontName="UI_Fonts_Final.Helvetica_Small_Normal"
	LargeFontName="EngineFonts.LargeFont"
	SubtitleFontName="UI_Fonts_Final.Helvetica_Small_Bold"
	ConsoleClassName="TdGame.TdConsole"
	GameViewportClientClassName="TdGame.TdGameViewportClient"
	DataStoreClientClassName="Engine.DataStoreClient"
	LocalPlayerClassName="Engine.LocalPlayer"
	DefaultMaterialName="EngineMaterials.DefaultMaterial"
	WireframeMaterialName="EngineMaterials.WireframeMaterial"
	EmissiveTexturedMaterialName="EngineMaterials.EmissiveTexturedMaterial"
	GeomMaterialName="EngineMaterials.GeomMaterial"
	DefaultFogVolumeMaterialName="EngineMaterials.FogVolumeMaterial"
	TickMaterialName="EditorMaterials.Tick_Mat"
	CrossMaterialName="EditorMaterials.Cross_Mat"
	LevelColorationLitMaterialName="EngineMaterials.LevelColorationLitMaterial"
	LevelColorationUnlitMaterialName="EngineMaterials.LevelColorationUnlitMaterial"
	RemoveSurfaceMaterialName="EngineMaterials.RemoveSurfaceMaterial"
	LightComplexityColors=((B=0,G=0,R=0,A=1),(B=0,G=255,R=0,A=1),(B=0,G=191,R=63,A=1),(B=0,G=127,R=127,A=1),(B=0,G=63,R=191,A=1),(B=0,G=0,R=255,A=1))
	ShaderComplexityColors=((B=100,G=255,R=0,A=1),(B=0,G=255,R=0,A=1),(B=0,G=191,R=63,A=1),(B=0,G=127,R=127,A=1),(B=0,G=63,R=191,A=1),(B=0,G=0,R=255,A=1))
	bUsePixelShaderComplexity=true
	bUseAdditiveComplexity=true
	bCaptureCharacterLighting=true
	bUseSound=true
	bUseTextureStreaming=true
	bUseBackgroundLevelStreaming=true
	bSubtitlesEnabled=true
	bOnScreenKismetWarnings=true
	bEnableVSMShadows=true
	bAllowBetterModulatedShadows=true
	bDisablePhysXHardwareSupport=true
	MaxPixelShaderAdditiveComplexityCount=300.0
	MaxPixelShaderOpaqueComplexityCount=100.0
	MaxVertexShaderComplexityCount=100.0
	IdealTextureDensity=13.0
	MaxTextureDensity=55.0
	MinLightmapTextureDensity=0.001
	IdealLightmapTextureDensity=0.05
	MaxLightmapTextureDensity=2.5
	EditorBrushMaterialName="EngineMaterials.EditorBrushMaterial"
	DefaultPhysMaterialName="EngineMaterials.DefaultPhysicalMaterial"
	TerrainErrorMaterialName="EngineMaterials.MaterialError_Mat"
	TerrainMaterialMaxTextureCount=16
	TerrainTessellationCheckCount=6
	TerrainTessellationCheckDistance=4096.0
	DefaultOnlineSubsystemName="Tp.TpSystem"
	DefaultPostProcessName="FX_PostProcess.FX_PostProcess"
	ThumbnailSkeletalMeshPostProcessName="EngineMaterials.DefaultThumbnailPostProcess"
	ThumbnailParticleSystemPostProcessName="EngineMaterials.DefaultThumbnailPostProcess"
	ThumbnailMaterialPostProcessName="EngineMaterials.DefaultThumbnailPostProcess"
	DefaultUIScenePostProcessName="FX_PostProcess.FX_PostProcessUI"
	DefaultUICaretMaterialName="EngineMaterials.BlinkingCaret"
	SceneCaptureReflectActorMaterialName="EngineMaterials.ScreenMaterial"
	SceneCaptureCubeActorMaterialName="EngineMaterials.CubeMaterial"
	RandomAngleTextureName="EngineMaterials.RandomAngles"
	RandomNormalTextureName="EngineMaterials.RandomNormal"
	TimeBetweenPurgingPendingKillObjects=60.0
	C_WorldBox=(B=40,G=0,R=0,A=255)
	C_BrushWire=(B=0,G=0,R=192,A=255)
	C_AddWire=(B=255,G=127,R=127,A=255)
	C_SubtractWire=(B=63,G=192,R=255,A=255)
	C_SemiSolidWire=(B=0,G=255,R=127,A=255)
	C_NonSolidWire=(B=32,G=192,R=63,A=255)
	C_WireBackground=(B=0,G=0,R=0,A=255)
	C_ScaleBoxHi=(B=157,G=149,R=223,A=255)
	C_VolumeCollision=(B=157,G=223,R=149,A=255)
	C_BSPCollision=(B=223,G=157,R=149,A=255)
	C_OrthoBackground=(B=163,G=163,R=163,A=255)
	C_Volume=(B=255,G=196,R=255,A=255)
	ScoutClassName="TdGame.TdScout"
	ShadowFilterRadius=2.0
	DepthBias=0.02
	ModShadowFadeDistanceExponent=0.2
	CameraRotationThreshold=45.0
	CameraTranslationThreshold=10000.0
	PrimitiveProbablyVisibleTime=8.0
	PercentUnoccludedRequeries=0.125
	ShadowVolumeLightRadiusThreshold=1000.0
	ShadowVolumePrimitiveScreenSpacePercentageThreshold=0.25
	TerrainCollisionMaterialName="EngineMaterials.TerrainCollisionMaterial"
	BeginUPTryCount=200000
	NetClientTicksPerSecond=200.0
}
