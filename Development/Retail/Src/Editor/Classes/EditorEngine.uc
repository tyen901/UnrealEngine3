class EditorEngine extends Engine
	transient
	native
	config(Engine)
	noexport;

var private native const noexport Pointer VfTable_FCallbackEventDevice;
var const Model TempModel;
var const TransBuffer Trans;
var const TextBuffer Results;
var const array<Pointer> ActorProperties;
var const Pointer LevelProperties;
var const Texture2D Bad;
var const Texture2D Bkgnd;
var const Texture2D BkgndHi;
var const Texture2D BadHighlight;
var const Texture2D MaterialArrow;
var const Texture2D MaterialBackdrop;
var const transient SoundCue PreviewSoundCue;
var const export editinline transient AudioComponent PreviewAudioComponent;
var StaticMesh TexPropCube;
var StaticMesh TexPropSphere;
var StaticMesh TexPropPlane;
var StaticMesh TexPropCylinder;
var const bool bFastRebuild;
var const bool bBootstrapping;
var const bool bIsImportingT3D;
var const int TerrainEditBrush;
var const int ClickFlags;
var const Package ParentContext;
var const Vector ClickLocation;
var const Plane ClickPlane;
var const Vector MouseMovement;
var native const array<Pointer> ViewportClients;
var const float FarClippingPlane;
var Scene.EDetailMode DetailMode;
var const noexport Pointer ConstraintsVtbl;
var(Grid) noexport config bool GridEnabled;
var(Grid) noexport config bool SnapScaleEnabled;
var(Grid) noexport config bool SnapVertices;
var(Grid) noexport config int ScaleGridSize;
var(Grid) noexport config float SnapDistance;
var(Grid) noexport config float GridSizes[11];
var(Grid) noexport config int CurrentGridSz;
var(RotationGrid) noexport config bool RotGridEnabled;
var(RotationGrid) noexport config Rotator RotGridSize;
var(Advanced) config bool UseSizingBox;
var(Advanced) config bool UseAxisIndicator;
var(Advanced) config float FOVAngle;
var(Advanced) config bool GodMode;
var(Advanced) config string AutoSaveDir;
var(Advanced) config bool InvertwidgetZAxis;
var(Advanced) config string GameCommandLine;
var(Advanced) globalconfig array<config string> EditPackages;
var(Advanced) config string EditPackagesInPath;
var(Advanced) config string EditPackagesOutPath;
var(Advanced) config string FRScriptOutputPath;
var(Advanced) config bool AlwaysShowTerrain;
var(Advanced) config bool UseActorRotationGizmo;
var(Advanced) config bool bShowBrushMarkerPolys;
var(Advanced) config bool bUseMayaCameraControls;
var(Advanced) config bool bPrefabsLocked;
var(Advanced) config bool bEnableSocketSnapping;
var config string HeightMapExportClassName;
var const array<ActorFactory> ActorFactories;
var string UserOpenedFile;
var(Advanced) config string InEditorGameURLOptions;
var const World PlayWorld;
var const Vector PlayWorldLocation;
var const Rotator PlayWorldRotation;
var const bool bIsPlayWorldQueued;
var const bool bHasPlayWorldPlacement;
var const bool bWorldPackageWasDirty;
var const int PlayWorldDestination;
var const Pointer InEditorPropagator;
var const Pointer RemotePropagator;
var bool bIsPushingView;
var const transient bool bColorPickModeEnabled;
var const transient bool bDecalUpdateRequested;
var const transient TextureRenderTarget2D ScratchRenderTarget;
var const transient Texture2D StreamingBoundsTexture;

defaultproperties
{
	Bad=Texture2D'EditorResources.Bad'
	Bkgnd=Texture2D'EditorResources.Bkgnd'
	BkgndHi=Texture2D'EditorResources.BkgndHi'
	BadHighlight=Texture2D'EditorResources.BadHighlight'
	MaterialArrow=Texture2D'EditorResources.MaterialArrow'
	MaterialBackdrop=Texture2D'EditorResources.MaterialBackdrop'
	TexPropCube=StaticMesh'EditorMeshes.TexPropCube'
	TexPropSphere=StaticMesh'EditorMeshes.TexPropSphere'
	TexPropPlane=StaticMesh'EditorMeshes.TexPropPlane'
	TexPropCylinder=StaticMesh'EditorMeshes.TexPropCylinder'
	DetailMode=None
	ConstraintsVtbl=()
	GridEnabled=true
	SnapScaleEnabled=true
	ScaleGridSize=5
	SnapDistance=10.0000000
	CurrentGridSz=4
	RotGridEnabled=true
	RotGridSize=(Pitch=1024,Yaw=1024,Roll=1024)
	UseAxisIndicator=true
	FOVAngle=90.0000000
	GodMode=true
	AutoSaveDir="..\\TdGame\\Content\\Maps\\Autosaves"
	InvertwidgetZAxis=true
	GameCommandLine="-log"
	EditPackages(0)="Core"
	EditPackages(1)="Engine"
	EditPackages(2)="GameFramework"
	EditPackages(3)="Editor"
	EditPackages(4)="UnrealEd"
	EditPackages(5)="Ts"
	EditPackages(6)="IpDrv"
	EditPackages(7)="Tp"
	EditPackages(8)="TdGame"
	EditPackages(9)="TdSharedContent"
	EditPackages(10)="TdSpContent"
	EditPackages(11)="TdSpBossContent"
	EditPackages(12)="TdMpContent"
	EditPackages(13)="TdTuContent"
	EditPackages(14)="TdTTContent"
	EditPackages(15)="TdMenuContent"
	EditPackages(16)="TdEditor"
	EditPackages(17)="Fp"
	EditPackagesInPath="..\\Development\\Src"
	EditPackagesOutPath="..\\TdGame\\Script"
	FRScriptOutputPath="..\\TdGame\\ScriptFinalRelease"
	bUseMayaCameraControls=true
	bPrefabsLocked=true
	HeightMapExportClassName="TerrainHeightMapExporterTextT3D"
	LocalPlayerClassName="Editor.EditorPlayer"
}
