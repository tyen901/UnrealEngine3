#include "RetailEditorFrame.h"
#include "RetailUnrealEdEngine.h"
#include "RetailGeometryMode.h"
#include "ScopedTransaction.h"
#include "BusyCursor.h"
#include "EngineSoundClasses.h"
#include "EnginePrefabClasses.h"
#include "LocalizationExport.h"
#include "SurfaceIterators.h"
#include "SystemSettings.h"
#include "UnTerrain.h"

extern UBOOL GDumpPrimitiveStatsToCSVDuringNextUpdate;

namespace
{
void DeselectActorsAndSurfaces(UEditorEngine& Editor, UBOOL bNotify)
{
	if (GEdSelectionLock)
	{
		return;
	}

	USelection* Selection = Editor.GetSelectedActors();
	TArray<AActor*> Selected;
	for (FSelectionIterator It(*Selection); It; ++It)
	{
		Selected.AddItem(CastChecked<AActor>(*It));
	}
	Selection->Modify();
	for (INT Index = 0; Index < Selected.Num(); ++Index)
	{
		GUnrealEd->SelectActor(Selected(Index), FALSE, NULL, FALSE);
	}

	UBOOL bDeselectSurface = FALSE;
	for (TSelectedSurfaceIterator<> It; It; ++It)
	{
		It.GetModel()->ModifySurf(It.GetSurfaceIndex(), FALSE);
		It->PolyFlags &= ~PF_Selected;
		bDeselectSurface = TRUE;
	}

	if (Selected.Num() || bDeselectSurface)
	{
		Selection->DeselectAll();
		if (bNotify)
		{
			GUnrealEd->NoteSelectionChange();
		}
	}
}

UBOOL DeleteInGeometryMode()
{
	using namespace UE3::RetailUnrealEd;
	FEdModeGeometry* Geometry = GetActiveGeometryMode();
	if (!Geometry)
	{
		return FALSE;
	}
	FModeTool_GeometryModify* Tool = static_cast<FModeTool_GeometryModify*>(Geometry->CurrentTool);
	for (INT Index = 0; Index < Tool->Modifiers.Num(); ++Index)
	{
		if (UGeomModifier_Delete* Modifier = Cast<UGeomModifier_Delete>(Tool->Modifiers(Index)))
		{
			if (Modifier->Apply())
			{
				return TRUE;
			}
		}
	}
	return FALSE;
}

void SelectPrefabActors(UEditorEngine& Editor)
{
	TArray<AActor*> Selected;
	for (FSelectionIterator It(*Editor.GetSelectedActors()); It; ++It)
	{
		Selected.AddItem(CastChecked<AActor>(*It));
	}
	DeselectActorsAndSurfaces(Editor, TRUE);
	for (INT Index = 0; Index < Selected.Num(); ++Index)
	{
		AActor* Actor = Selected(Index);
		if (APrefabInstance* Prefab = Actor->FindOwningPrefabInstance())
		{
			GUnrealEd->SelectActor(Prefab, TRUE, NULL, FALSE);
			TArray<AActor*> Instances;
			Prefab->GetActorsInPrefabInstance(Instances);
			for (INT ActorIndex = 0; ActorIndex < Instances.Num(); ++ActorIndex)
			{
				GUnrealEd->SelectActor(Instances(ActorIndex), TRUE, NULL, FALSE);
			}
		}
	}
	GUnrealEd->NoteSelectionChange();
}

void SetShadowParent(FOutputDevice& Ar)
{
	TArray<ADynamicSMActor*> Children;
	ADynamicSMActor* Parent = NULL;
	for (FSelectedActorIterator It; It; ++It)
	{
		ADynamicSMActor* Actor = Cast<ADynamicSMActor>(*It);
		if (!Actor || !Actor->StaticMeshComponent)
		{
			continue;
		}
		if (!Parent)
		{
			Parent = Actor;
		}
		else
		{
			Children.AddItem(Actor);
		}
	}

	if (!Parent || !Children.Num())
	{
		Ar.Logf(TEXT("couldn't find at least 2 DynamicSMActors"));
		return;
	}

	Ar.Logf(TEXT("Shadow parent is %s"), *Parent->GetName());
	const FScopedTransaction Transaction(TEXT("SetShadowParent"));
	Parent->StaticMeshComponent->SetShadowParent(NULL);
	for (INT Index = 0; Index < Children.Num(); ++Index)
	{
		ADynamicSMActor* Child = Children(Index);
		Child->StaticMeshComponent->Modify();
		Child->StaticMeshComponent->MarkPackageDirty();
		Child->StaticMeshComponent->SetShadowParent(Parent->StaticMeshComponent);
		Ar.Logf(TEXT("Parenting %s to %s"), *Child->GetName(), *Parent->GetName());
	}
}

static UBOOL IsInALevel(UObject* Obj)
{
	UObject* Outer = Obj->GetOuter();

	// Keep looping while we walk up Outer chain.
	while(Outer)
	{
		if(Outer->IsA(ULevel::StaticClass()))
		{
			return TRUE;
		}

		Outer = Outer->GetOuter();
	}

	return FALSE;
}

#include "CleanBSPMaterials.inl"

class FWaveCluster
{
public:
	FWaveCluster() {}
	FWaveCluster(const TCHAR* InName)
		:	Name( InName )
		,	Num( 0 )
		,	Size( 0 )
	{}

	FString Name;
	INT Num;
	INT Size;
};

INT CDECL CompareWavePath(const void* Left, const void* Right)
{
	USoundNodeWave* A = *static_cast<USoundNodeWave* const*>(Left);
	USoundNodeWave* B = *static_cast<USoundNodeWave* const*>(Right);
	return appStricmp(*A->GetPathName(), *B->GetPathName());
}

void CheckSounds()
{
	TArray<USoundNodeWave*> WaveList;
	for( FObjectIterator It(USoundNodeWave::StaticClass()); It; ++It )
	{
		USoundNodeWave* Wave = static_cast<USoundNodeWave*>(*It);
		if ( !Wave->HasAnyFlags( RF_Marked ) )
		{
			WaveList.AddItem( Wave );
		}
		Wave->ClearFlags( RF_Marked );
	}

	// Sort based on full path name.
	appQsort(WaveList.GetData(), WaveList.Num(), sizeof(USoundNodeWave*), CompareWavePath);

	TArray<FWaveCluster> Clusters;
	Clusters.AddItem( FWaveCluster(TEXT("Total")) );
	Clusters.AddItem( FWaveCluster(TEXT("Ambient")) );
	Clusters.AddItem( FWaveCluster(TEXT("Foley")) );
	Clusters.AddItem( FWaveCluster(TEXT("Chatter")) );
	Clusters.AddItem( FWaveCluster(TEXT("Dialog")) );
	Clusters.AddItem( FWaveCluster(TEXT("Efforts")) );
	const INT NumCoreClusters = Clusters.Num();

	// Output information.
	INT TotalSize = 0;
	debugf( TEXT("=================================================================================") );
	debugf( TEXT("%60s %10s"), TEXT("Wave Name"), TEXT("Size") );
	for ( INT WaveIndex = 0 ; WaveIndex < WaveList.Num() ; ++WaveIndex )
	{
		USoundNodeWave* Wave = WaveList(WaveIndex);
		const INT WaveSize = Wave->GetResourceSize();
		UPackage* WavePackage = Wave->GetOutermost();
		const FString PackageName( WavePackage->GetName() );

		// Totals.
		Clusters(0).Num++;
		Clusters(0).Size += WaveSize;

		// Core clusters
		for ( INT ClusterIndex = 1 ; ClusterIndex < NumCoreClusters ; ++ClusterIndex )
		{
			FWaveCluster& Cluster = Clusters(ClusterIndex);
			if ( PackageName.InStr( Cluster.Name ) != -1 )
			{
				Cluster.Num++;
				Cluster.Size += WaveSize;
			}
		}

		// Package
		UBOOL bFoundMatch = FALSE;
		for ( INT ClusterIndex = NumCoreClusters ; ClusterIndex < Clusters.Num() ; ++ClusterIndex )
		{
			FWaveCluster& Cluster = Clusters(ClusterIndex);
			if ( PackageName == Cluster.Name )
			{
				// Found a cluster with this package name.
				Cluster.Num++;
				Cluster.Size += WaveSize;
				bFoundMatch = TRUE;
				break;
			}
		}
		if ( !bFoundMatch )
		{
			// Create a new cluster with the package name.
			FWaveCluster NewCluster( *PackageName );
			NewCluster.Num = 1;
			NewCluster.Size = WaveSize;
			Clusters.AddItem( NewCluster );
		}

		// Dump bulk sound list.
		debugf( TEXT("%70s %10.2fk"), *Wave->GetPathName(), ((FLOAT)WaveSize)/1024.f );
	}
	debugf( TEXT("=================================================================================") );
	debugf( TEXT("%60s %10s %10s"), TEXT("Cluster Name"), TEXT("Num"), TEXT("Size") );
	debugf( TEXT("=================================================================================") );
	INT TotalClusteredSize = 0;
	for ( INT ClusterIndex = 0 ; ClusterIndex < Clusters.Num() ; ++ClusterIndex )
	{
		const FWaveCluster& Cluster = Clusters(ClusterIndex);
		if ( ClusterIndex == NumCoreClusters )
		{
			debugf( TEXT("---------------------------------------------------------------------------------") );
			TotalClusteredSize += Cluster.Size;
		}
		debugf( TEXT("%60s %10i %10.2fMB"), *Cluster.Name, Cluster.Num, ((FLOAT)Cluster.Size)/(1024.f*1024.f) );
	}
	debugf( TEXT("=================================================================================") );
	debugf( TEXT("Total Clusterd: %10.2fMB"), ((FLOAT)TotalClusteredSize)/(1024.f*1024.f) );
}
}

UBOOL UEditorEngine::Exec(const TCHAR* Stream, FOutputDevice& Ar)
{
	TCHAR Buffer[MAX_EDCMD];
	appStrncpy(Buffer, Stream, ARRAY_COUNT(Buffer));
	const TCHAR* Cmd = Buffer;

	if (SafeExec(Stream, Ar))
	{
		return TRUE;
	}

	if (ParseCommand(&Cmd, TEXT("EDCALLBACK")))
	{
		if (ParseCommand(&Cmd, TEXT("SURFPROPS")))
			GCallbackEvent->Send(CALLBACK_SurfProps);
		else if (ParseCommand(&Cmd, TEXT("ACTORPROPS")))
			GCallbackEvent->Send(CALLBACK_SelectedProps);
		else if (ParseCommand(&Cmd, TEXT("FITTEXTURETOSURFACE")))
			GCallbackEvent->Send(CALLBACK_FitTextureToSurface);
	}
	else if (ParseCommand(&Cmd, TEXT("STATICMESH")))
	{
		if (Exec_StaticMesh(Cmd, Ar)) return TRUE;
	}
	else if (ParseCommand(&Cmd, TEXT("BRUSH")))
	{
		if (Exec_Brush(Cmd, Ar, Stream)) return TRUE;
	}
	else if (ParseCommand(&Cmd, TEXT("BSP")) || ParseCommand(&Cmd, TEXT("LIGHT")))
	{
		// Deprecated commands continue through the common fallback.
	}
	else if (ParseCommand(&Cmd, TEXT("MAP")))
	{
		if (ParseCommand(&Cmd, TEXT("ROTGRID"))) return Map_Rotgrid(Cmd, Ar);
		if (ParseCommand(&Cmd, TEXT("SELECT"))) return Map_Select(Cmd, Ar);
		if (ParseCommand(&Cmd, TEXT("BRUSH"))) return Map_Brush(Cmd, Ar);
		if (ParseCommand(&Cmd, TEXT("SENDTO"))) return Map_Sendto(Cmd, Ar);
		if (ParseCommand(&Cmd, TEXT("REBUILD"))) return Map_Rebuild(Cmd, Ar);
		if (!ParseCommand(&Cmd, TEXT("NEW")))
		{
			if (ParseCommand(&Cmd, TEXT("LOAD"))) return Map_Load(Cmd, Ar);
			if (ParseCommand(&Cmd, TEXT("IMPORT"))) return Map_Import(Cmd, Ar, TRUE);
			if (ParseCommand(&Cmd, TEXT("IMPORTADD")))
			{
				DeselectActorsAndSurfaces(*this, FALSE);
				return Map_Import(Cmd, Ar, FALSE);
			}
			if (!ParseCommand(&Cmd, TEXT("EXPORT")))
			{
				if (ParseCommand(&Cmd, TEXT("SETBRUSH"))) return Map_Setbrush(Cmd, Ar);
				const UBOOL bCheck = ParseCommand(&Cmd, TEXT("CHECK"));
				const UBOOL bCheckDeprecated = !bCheck && ParseCommand(&Cmd, TEXT("CHECKDEP"));
				if (bCheck || bCheckDeprecated)
				{
					const UBOOL bClear = !ParseCommand(&Cmd, TEXT("DONTCLEARMESSAGES"));
					return Map_Check(Cmd, Ar, bCheckDeprecated, bClear, TRUE);
				}
				if (ParseCommand(&Cmd, TEXT("SCALE"))) return Map_Scale(Cmd, Ar);
			}
		}
	}
	else if (ParseCommand(&Cmd, TEXT("SELECT")))
	{
		if (ParseCommand(&Cmd, TEXT("NONE")))
		{
			const FScopedTransaction Transaction(TEXT("Select None"));
			DeselectActorsAndSurfaces(*this, TRUE);
			RedrawLevelEditingViewports();
			return TRUE;
		}
	}
	else if (ParseCommand(&Cmd, TEXT("DELETE")))
	{
		return DeleteInGeometryMode() || Exec(TEXT("ACTOR DELETE"), Ar);
	}
	else if (ParseCommand(&Cmd, TEXT("DUPLICATE")))
	{
		return Exec(TEXT("ACTOR DUPLICATE"), Ar);
	}
	else if (ParseCommand(&Cmd, TEXT("POLY")))
	{
		if (Exec_Poly(Cmd, Ar)) return TRUE;
	}
	else if (ParseCommand(&Cmd, TEXT("NEWANIM")))
	{
		// Deprecated in the retail command list.
	}
	else if (ParseCommand(&Cmd, TEXT("TRANSACTION")))
	{
		if (Exec_Transaction(Cmd, Ar)) return TRUE;
	}
	else if (ParseCommand(&Cmd, TEXT("OBJ")))
	{
		if (Exec_Obj(Cmd, Ar)) return TRUE;
	}
	else if (ParseCommand(&Cmd, TEXT("CLASS")))
	{
		if (Exec_Class(Cmd, Ar)) return TRUE;
	}
	else if (ParseCommand(&Cmd, TEXT("CAMERA")))
	{
		if (Exec_Camera(Cmd, Ar)) return TRUE;
	}

	if (ParseCommand(&Cmd, TEXT("LEVEL")))
	{
		return FALSE;
	}
	if (ParseCommand(&Cmd, TEXT("PREFAB")))
	{
		if (ParseCommand(&Cmd, TEXT("SELECTACTORSINPREFABS")))
		{
			SelectPrefabActors(*this);
			return TRUE;
		}
		return FALSE;
	}
	if (ParseCommand(&Cmd, TEXT("QUIT_EDITOR")))
	{
		GApp->EditorFrame->Close();
		return TRUE;
	}
	if (ParseCommand(&Cmd, TEXT("SETSHADOWPARENT")))
	{
		SetShadowParent(Ar);
		return TRUE;
	}
	if (GWorld->Exec(Stream, Ar) || UEngine::Exec(Stream, Ar))
	{
		return TRUE;
	}
	if (ParseCommand(&Cmd, TEXT("SELECTNAME")))
	{
		FName FindName = NAME_None;
		Parse(Cmd, TEXT("NAME="), FindName);
		for (FActorIterator It; It; ++It)
		{
			GUnrealEd->SelectActor(*It, It->GetFName() == FindName, NULL, FALSE);
		}
		return TRUE;
	}
	if (ParseCommand(&Cmd, TEXT("DUMPPUBLIC")))
	{
		for (FObjectIterator It; It; ++It)
		{
			if (It->HasAnyFlags(RF_Public) && IsInALevel(*It))
				debugf(TEXT("--%s"), *It->GetFullName());
		}
		return FALSE;
	}
	if (ParseCommand(&Cmd, TEXT("EXPORTLOC")))
	{
		while (*Cmd == ' ') ++Cmd;
		if (UPackage* Package = LoadPackage(NULL, Cmd, LOAD_None))
		{
			FString IntName;
			FLocalizationExport::GenerateIntNameFromPackageName(Cmd, IntName);
			FLocalizationExport::ExportPackage(Package, *IntName, FALSE, TRUE);
		}
		return FALSE;
	}
	if (ParseCommand(&Cmd, TEXT("JUMPTO")))
	{
		FVector Location;
		if (GetFVECTOR(Cmd, Location))
		{
			for (INT Index = 0; Index < ViewportClients.Num(); ++Index)
				ViewportClients(Index)->ViewLocation = Location;
		}
		return TRUE;
	}
	if (ParseCommand(&Cmd, TEXT("SELECTDYNAMIC")))
	{
		for (TObjectIterator<UPrimitiveComponent> It; It; ++It)
		{
			UPrimitiveComponent* Component = *It;
			if (!Component->HiddenEditor && !Component->HiddenGame && !Component->HasStaticShadowing() &&
				(Component->IsA(UStaticMeshComponent::StaticClass()) ||
				 Component->IsA(USkeletalMeshComponent::StaticClass()) ||
				 Component->IsA(UTerrainComponent::StaticClass())))
			{
				if (AActor* Owner = Component->GetOwner())
					GUnrealEd->SelectActor(Owner, TRUE, NULL, FALSE);
			}
		}
		return TRUE;
	}
	if (ParseCommand(&Cmd, TEXT("DUMPPRIMITIVESTATS")))
	{
		GDumpPrimitiveStatsToCSVDuringNextUpdate = TRUE;
		return TRUE;
	}
	if (ParseCommand(&Cmd, TEXT("TAGSOUNDS")))
	{
		for (TObjectIterator<USoundNodeWave> It; It; ++It)
			It->SetFlags(RF_Marked);
		return TRUE;
	}
	if (ParseCommand(&Cmd, TEXT("CHECKSOUNDS")))
	{
		CheckSounds();
		return TRUE;
	}
	if (ParseCommand(&Cmd, TEXT("PRUNEANIMSETS")))
	{
		PruneAnimSetsInLevel(GWorld->CurrentLevel, NULL);
		return TRUE;
	}
	if (ParseCommand(&Cmd, TEXT("BAKEANIMSETS")))
	{
		BakeAnimSetsInLevel(GWorld->CurrentLevel, NULL);
		return TRUE;
	}
	if (ParseCommand(&Cmd, TEXT("SETDETAILMODE")))
	{
		BYTE Mode = DM_High;
		if (Parse(Cmd, TEXT("MODE="), Mode))
		{
			TArray<AActor*> ActorsToDeselect;
			for (FSelectionIterator It(*GetSelectedActors()); It; ++It)
			{
				AActor* Actor = CastChecked<AActor>(*It);
				for (INT Index = 0; Index < Actor->Components.Num(); ++Index)
				{
					UPrimitiveComponent* Component = Cast<UPrimitiveComponent>(Actor->Components(Index));
					if (!Component || Component->DetailMode == Mode)
						continue;
					Component->Modify();
					Component->DetailMode = Mode;
					Component->BeginDeferredReattach();
					if (Component->DetailMode > GSystemSettings.DetailMode)
						ActorsToDeselect.AddUniqueItem(Actor);
				}
			}
			for (INT Index = 0; Index < ActorsToDeselect.Num(); ++Index)
				GUnrealEd->SelectActor(ActorsToDeselect(Index), FALSE, NULL, FALSE);
		}
		GCallbackEvent->Send(CALLBACK_LevelDirtied);
		GCallbackEvent->Send(CALLBACK_RefreshPropertyWindows);
		GCallbackEvent->Send(CALLBACK_RefreshEditor);
		RedrawLevelEditingViewports();
		return TRUE;
	}
	if (ParseCommand(&Cmd, TEXT("SETDETAILMODEVIEW")))
	{
		BYTE Mode = DM_High;
		if (Parse(Cmd, TEXT("MODE="), Mode))
		{
			DetailMode = Mode;
			GSystemSettings.DetailMode = DetailMode;
			FGlobalComponentReattachContext Reattach;
		}
		RedrawLevelEditingViewports();
		return TRUE;
	}
	if (ParseCommand(&Cmd, TEXT("REMOVECOOKEDPS3AUDIO")))
	{
		UPackage* Package = NULL;
		if (ParseObject<UPackage>(Cmd, TEXT("PACKAGE="), Package, NULL))
		{
			for (TObjectIterator<USoundNodeWave> It; It; ++It)
				if (It->IsIn(Package))
					It->CompressedPS3Data.RemoveBulkData();
		}
		return FALSE;
	}
	if (ParseCommand(&Cmd, TEXT("FARPLANE")))
	{
		if (Parse(Cmd, TEXT("DIST="), FarClippingPlane))
			RedrawLevelEditingViewports();
		return TRUE;
	}
	if (ParseCommand(&Cmd, TEXT("FORCEREALTIMECOMPRESSION")))
	{
		UPackage* Package = NULL;
		if (ParseObject<UPackage>(Cmd, TEXT("PACKAGE="), Package, NULL))
		{
			for (TObjectIterator<USoundNodeWave> It; It; ++It)
			{
				if (It->IsIn(Package))
				{
					It->bForceRealTimeDecompression = TRUE;
					It->MarkPackageDirty();
				}
			}
		}
		return TRUE;
	}
	if (ParseCommand(&Cmd, TEXT("CLEANBSPMATERIALS")))
	{
		const FScopedBusyCursor BusyCursor;
		const FScopedTransaction Transaction(TEXT("Clean BSP materials"));
		const INT Cleared = CleanBSPMaterials(FALSE, TRUE);
		appMsgf(AMT_OK, LocalizeSecure(LocalizeUnrealEd("CleanBSPMaterialsReportF"), Cleared));
		return TRUE;
	}
	return FALSE;
}
