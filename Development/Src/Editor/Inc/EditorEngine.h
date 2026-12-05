#pragma once

#pragma pack(push, 4)

class UEditorEngine : public UEngine, public FCallbackEventDevice
{
	DECLARE_CLASS_NOEXPORT(UEditorEngine, UEngine, CLASS_Transient | CLASS_Config, Editor)
	NO_DEFAULT_CONSTRUCTOR(UEditorEngine)

	class UModel* TempModel;
	class UTransBuffer* Trans;
	class UTextBuffer* Results;
	TArray<class WxPropertyWindowFrame*> ActorProperties;
	class WxPropertyWindowFrame* LevelProperties;
	class UTexture2D* Bad;
	class UTexture2D* Bkgnd;
	class UTexture2D* BkgndHi;
	class UTexture2D* BadHighlight;
	class UTexture2D* MaterialArrow;
	class UTexture2D* MaterialBackdrop;
	class USoundCue* PreviewSoundCue;
	class UAudioComponent* PreviewAudioComponent;
	class UStaticMesh* TexPropCube;
	class UStaticMesh* TexPropSphere;
	class UStaticMesh* TexPropPlane;
	class UStaticMesh* TexPropCylinder;
	BITFIELD bFastRebuild:1;
	BITFIELD Bootstrapping:1;
	BITFIELD bIsImportingT3D:1;
	INT TerrainEditBrush;
	INT ClickFlags;
	class UPackage* ParentContext;
	FVector ClickLocation;
	FPlaneStorage ClickPlane;
	FVector MouseMovement;
	TArray<class FEditorLevelViewportClient*> ViewportClients;
	FLOAT FarClippingPlane;
	BYTE DetailMode;
	FEditorConstraints Constraints;
	BITFIELD UseSizingBox:1;
	BITFIELD UseAxisIndicator:1;
	FLOAT FOVAngle;
	BITFIELD GodMode:1;
	FStringNoInit AutoSaveDir;
	BITFIELD InvertwidgetZAxis:1;
	FStringNoInit GameCommandLine;
	TArrayNoInit<FString> EditPackages;
	FStringNoInit EditPackagesInPath;
	FStringNoInit EditPackagesOutPath;
	FStringNoInit FRScriptOutputPath;
	BITFIELD AlwaysShowTerrain:1;
	BITFIELD UseActorRotationGizmo:1;
	BITFIELD bShowBrushMarkerPolys:1;
	BITFIELD bUseMayaCameraControls:1;
	BITFIELD bPrefabsLocked:1;
	BITFIELD bEnableSocketSnapping:1;
	FStringNoInit HeightMapExportClassName;
	TArray<class UActorFactory*> ActorFactories;
	FStringNoInit UserOpenedFile;
	FStringNoInit InEditorGameURLOptions;
	class UWorld* PlayWorld;
	FVector PlayWorldLocation;
	FRotator PlayWorldRotation;
	BITFIELD bIsPlayWorldQueued:1;
	BITFIELD bHasPlayWorldPlacement:1;
	BITFIELD bWorldPackageWasDirty:1;
	INT PlayWorldDestination;
	class FObjectPropagator* InEditorPropagator;
	class FObjectPropagator* RemotePropagator;
	BITFIELD bIsPushingView:1;
	BITFIELD bColorPickModeEnabled:1;
	BITFIELD bDecalUpdateRequested:1;
	class UTextureRenderTarget2D* ScratchRenderTarget;
	class UTexture2D* StreamingBoundsTexture;

	static const TCHAR* StaticConfigName() { return TEXT("Engine"); }
	void StaticConstructor();

	void InitEditor();
	void InitBuilderBrush();
	void BuildLighting(const FLightingBuildOptions& Options);
	void FinishDestroy() override;
	void Serialize(FArchive& Ar) override;
	void Init() override;
	void Tick(FLOAT DeltaSeconds) override;
	void SetClientTravel(const TCHAR* NextURL, ETravelType TravelType) override;
	UBOOL Exec(const TCHAR* Cmd, FOutputDevice& Ar) override;
	UBOOL Exec_Class(const TCHAR* Cmd, FOutputDevice& Ar);
	UBOOL Exec_StaticMesh(const TCHAR* Cmd, FOutputDevice& Ar);
	UBOOL Exec_Brush(const TCHAR* Cmd, FOutputDevice& Ar, const TCHAR* Stream);
	UBOOL Exec_Poly(const TCHAR* Cmd, FOutputDevice& Ar);
	UBOOL Exec_Transaction(const TCHAR* Cmd, FOutputDevice& Ar);
	UBOOL Exec_Camera(const TCHAR* Cmd, FOutputDevice& Ar);
	UBOOL Map_Select(const TCHAR* Cmd, FOutputDevice& Ar);
	UBOOL Map_Brush(const TCHAR* Cmd, FOutputDevice& Ar);
	UBOOL Map_Sendto(const TCHAR* Cmd, FOutputDevice& Ar);
	UBOOL Map_Rebuild(const TCHAR* Cmd, FOutputDevice& Ar);
	UBOOL Map_Load(const TCHAR* Cmd, FOutputDevice& Ar);
	UBOOL Map_Import(const TCHAR* Cmd, FOutputDevice& Ar, UBOOL bNewMap);
	UBOOL Map_Setbrush(const TCHAR* Cmd, FOutputDevice& Ar);
	UBOOL Map_Check(const TCHAR* Cmd, FOutputDevice& Ar, UBOOL bDeprecated, UBOOL bClearMessages, UBOOL bDisplayResultDialog);
	UBOOL Map_Scale(const TCHAR* Cmd, FOutputDevice& Ar);
	UBOOL PruneAnimSetsInLevel(ULevel* Level, TMap<FString, UBOOL>* SkipAnimSets);
	UBOOL BakeAnimSetsInLevel(ULevel* Level, TMap<FString, UBOOL>* SkipAnimSets);
	UBOOL Map_Rotgrid(const TCHAR* Cmd, FOutputDevice& Ar);
	UBOOL Exec_Obj(const TCHAR* Cmd, FOutputDevice& Ar);
	virtual void SetPivot(FVector NewPivot, UBOOL SnapPivotToGrid, UBOOL MoveActors, UBOOL bIgnoreAxis);
	virtual void FinishAllSnaps();
	virtual void RedrawLevelEditingViewports(UBOOL bInvalidateHitProxies = TRUE);
	virtual void StartQueuedPlayMapRequest();
	virtual UBOOL SavePlayWorldPackages(const TCHAR* Prefix, UBOOL bConsolePlay);
	virtual FString BuildPlayWorldURL(const TCHAR* MapName);
	virtual UBOOL SpawnPlayFromHereTeleporter(UWorld* World, class ATeleporter*& PlayerStart);
	virtual void PlayInEditor();
	virtual void PlayOnConsole(INT ConsoleIndex);
	virtual void EndPlayMap();
	void RestoreRealtimeViewports();

	void bspBuildFPolys(UModel* Model, UBOOL SurfLinks, INT NodeIndex);
	void bspCleanup(UModel* Model);
	void bspOptGeom(UModel* Model);
	void TestVisibility(UModel* Model, INT A, INT B);
	INT bspNodeToFPoly(UModel* Model, INT NodeIndex, FPoly* Polygon);
	INT bspBrushCSG(ABrush* Brush, UModel* Model, DWORD PolyFlags, ECsgOper CSGOper,
		UBOOL bBuildBounds, UBOOL bMergePolys, UBOOL bReplaceNULLMaterialRefs, UBOOL bShowProgressBar=TRUE);
	INT polyFindMaster(UModel* Model, INT SurfaceIndex, FPoly& Polygon);
	virtual void bspMergeCoplanars(UModel* Model, UBOOL RemapLinks, UBOOL MergeDisparateTextures);
	virtual UBOOL MakeScripts(UClass* BaseClass, FFeedbackContext* Warn, UBOOL MakeAll, UBOOL Booting,
		UBOOL MakeSubclasses, UPackage* LimitOuter = NULL, UBOOL bParseOnly = FALSE);
	virtual UBOOL SafeExec(const TCHAR* Cmd, FOutputDevice& Ar);

	void ResetTransaction(const TCHAR* Action);
	INT BeginTransaction(const TCHAR* SessionName);
	INT EndTransaction();
	void CancelTransaction(INT Index);

	void SetObjectPropagationDestination(INT Destination);
	void ApplyDeltaToActor(AActor* Actor, UBOOL bDelta, const FVector* Translation,
		const FRotator* Rotation, const FVector* Scaling, UBOOL bAltDown = FALSE,
		UBOOL bShiftDown = FALSE, UBOOL bControlDown = FALSE) const;

	USelection* GetSelectedActors() const;
	USelection* GetSelectedObjects() const;
};
#pragma pack(pop)
