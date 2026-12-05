#include "RetailEditorFrame.h"
#include "RetailUnrealEdEngine.h"
#include "RetailGeometryMode.h"
#include "ScopedTransaction.h"
#include "BusyCursor.h"
#include "EngineSoundClasses.h"
#include "LevelUtils.h"
#include "EnginePrefabClasses.h"
#include "LocalizationExport.h"
#include "SystemSettings.h"
#include "SurfaceIterators.h"
#include "UnTerrain.h"
#include "BSPOps.h"
#include "EngineAudioDeviceClassesProfile.h"
#include "RetailEditorMapIO.h"
#include "RetailEditorModes.h"
#include "UISequence.h"
#include "UnAudio.h"
#include "UnEdTran.h"

extern UBOOL GDumpPrimitiveStatsToCSVDuringNextUpdate;

namespace
{
UBOOL DeleteInGeometryMode()
{
	using namespace UE3::RetailUnrealEd;
	UE3::RetailUnrealEd::FEdModeGeometry* Geometry = GetActiveGeometryMode();
	if (!Geometry)
	{
		return FALSE;
	}
	auto* Tool = static_cast<UE3::RetailUnrealEd::FModeTool_GeometryModify*>(Geometry->CurrentTool);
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
	GUnrealEd->SelectNone(TRUE, TRUE, FALSE);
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

template<typename Predicate>
void SelectStaticBrushes(const UEditorEngine& Editor, Predicate Matches)
{
	ULevel* Level = GWorld->CurrentLevel;
	for (INT Index = 0; Index < Level->Actors.Num(); ++Index)
	{
		AActor* Actor = Level->Actors(Index);
		if (Actor && Actor->IsStaticBrush() && (!Editor.bPrefabsLocked || !Actor->IsInPrefabInstance()))
		{
			ABrush* Brush = static_cast<ABrush*>(Actor);
			GUnrealEd->SelectActor(Brush, Matches(*Brush), NULL, FALSE);
		}
	}
	GUnrealEd->NoteSelectionChange();
}

void CopyBrushShape(ABrush& Dest, ABrush& Source)
{
	Dest.Modify();
	Dest.Brush->Polys->Element = Source.Brush->Polys->Element;
	Dest.CopyPosRotScaleFrom(&Source);
	Dest.ClearComponents();
	Dest.ConditionalUpdateComponents();
}

void SendSelectedActors(UBOOL bToBack)
{
	ULevel* Level = GWorld->CurrentLevel;
	Level->Actors.ModifyAllItems();
	TArray<AActor*> Ordered[2];
	for (INT Index = 2; Index < Level->Actors.Num(); ++Index)
	{
		if (AActor* Actor = Level->Actors(Index))
		{
			Ordered[Actor->IsSelected() ? bToBack : !bToBack].AddItem(Actor);
			Actor->MarkPackageDirty();
		}
	}

	check(Level->Actors.Num() >= 2);
	Level->Actors.Remove(2, Level->Actors.Num() - 2);
	for (INT Group = 0; Group < ARRAY_COUNT(Ordered); ++Group)
	{
		for (INT Index = 0; Index < Ordered[Group].Num(); ++Index)
		{
			Level->Actors.AddItem(Ordered[Group](Index));
		}
	}
	if (Ordered[0].Num() || Ordered[1].Num())
	{
		GCallbackEvent->Send(CALLBACK_LevelDirtied);
	}
}

void SwapSelectedActors()
{
	ULevel* Level = GWorld->CurrentLevel;
	INT Selected[2];
	INT NumSelected = 0;
	for (INT Index = 2; Index < Level->Actors.Num() && NumSelected < ARRAY_COUNT(Selected); ++Index)
	{
		AActor* Actor = Level->Actors(Index);
		if (Actor && Actor->IsSelected())
		{
			Selected[NumSelected++] = Index;
			Actor->MarkPackageDirty();
		}
	}
	if (NumSelected == ARRAY_COUNT(Selected))
	{
		Level->Actors.ModifyAllItems();
		Exchange(Level->Actors(Selected[0]), Level->Actors(Selected[1]));
	}
	if (NumSelected)
	{
		GCallbackEvent->Send(CALLBACK_LevelDirtied);
	}
}

void CheckMapTrashcanReferences()
{
	UObject::CollectGarbage(GARBAGE_COLLECTION_KEEPFLAGS);

	TArray<UWorld*> Worlds;
	FLevelUtils::GetWorlds(Worlds, TRUE);
	TArray<UPackage*> WorldPackages;
	for (INT Index = 0; Index < Worlds.Num(); ++Index)
	{
		WorldPackages.AddUniqueItem(Worlds(Index)->GetOutermost());
	}

	TArray<UPackage*> TrashcanPackages;
	TArray<FString> PackageFiles = GPackageFileCache->GetPackageFileList();
	for (INT Index = 0; Index < PackageFiles.Num(); ++Index)
	{
		const FString& File = PackageFiles(Index);
		if (File.InStr(TRASHCAN_DIRECTORY_NAME) != INDEX_NONE)
		{
			if (UPackage* Package = FindObject<UPackage>(ANY_PACKAGE, *FFilename(File).GetBaseFilename()))
			{
				TrashcanPackages.AddUniqueItem(Package);
			}
		}
	}
	if (!TrashcanPackages.Num())
	{
		return;
	}

	for (TObjectIterator<UObject> It; It; ++It)
	{
		UObject* Object = *It;
		if (Object == Object->GetOutermost() || !WorldPackages.ContainsItem(Object->GetOutermost()))
		{
			continue;
		}

		TArray<UObject*> References;
		FArchiveObjectReferenceCollector Collector(&References, NULL, TRUE, FALSE, FALSE, TRUE);
		Object->Serialize(Collector);
		for (INT Index = 0; Index < References.Num(); ++Index)
		{
			UObject* Ref = References(Index);
			UPackage* Trashcan = Ref->GetOutermost();
			if (Ref != Trashcan && TrashcanPackages.ContainsItem(Trashcan))
			{
				const FString Message = FString::Printf(TEXT("%s -> %s  :  %s  ->  %s"),
					*Object->GetOutermost()->GetName(), *Trashcan->GetName(), *Object->GetPathName(), *Ref->GetPathName());
				GWarn->MapCheck_Add(MCTYPE_ERROR, NULL, *Message, TEXT(""));
			}
		}
	}
}
}

UBOOL UEditorEngine::Map_Select(const TCHAR* Cmd, FOutputDevice&)
{
	const FScopedTransaction Transaction(TEXT("Select Brushes"));
	GetSelectedActors()->Modify();
	if (ParseCommand(&Cmd, TEXT("ADDS")))
	{
		SelectStaticBrushes(*this, [](const ABrush& Brush)
		{
			return Brush.CsgOper == CSG_Add && !(Brush.PolyFlags & (PF_NotSolid | PF_Semisolid));
		});
	}
	else if (ParseCommand(&Cmd, TEXT("SUBTRACTS")))
	{
		SelectStaticBrushes(*this, [](const ABrush& Brush)
		{
			return Brush.CsgOper == CSG_Subtract && !(Brush.PolyFlags & (PF_NotSolid | PF_Semisolid));
		});
	}
	else if (ParseCommand(&Cmd, TEXT("SEMISOLIDS")))
	{
		SelectStaticBrushes(*this, [](const ABrush& Brush) { return Brush.PolyFlags & PF_Semisolid; });
	}
	else if (ParseCommand(&Cmd, TEXT("NONSOLIDS")))
	{
		SelectStaticBrushes(*this, [](const ABrush& Brush) { return Brush.PolyFlags & PF_NotSolid; });
	}
	RedrawLevelEditingViewports();
	return TRUE;
}

UBOOL UEditorEngine::Map_Brush(const TCHAR* Cmd, FOutputDevice&)
{
	if (ParseCommand(&Cmd, TEXT("GET")))
	{
		const FScopedTransaction Transaction(TEXT("Brush Get"));
		GetSelectedActors()->Modify();
		ABrush* BuilderBrush = GWorld->GetBrush();
		for (FSelectionIterator It(*GetSelectedActors()); It; ++It)
		{
			AActor* Actor = CastChecked<AActor>(*It);
			if (Actor->IsABrush() && !Actor->IsABuilderBrush())
			{
				CopyBrushShape(*BuilderBrush, *static_cast<ABrush*>(Actor));
				break;
			}
		}
		GUnrealEd->SelectNone(FALSE, TRUE, FALSE);
		GUnrealEd->SelectActor(BuilderBrush, TRUE, NULL, TRUE);
		RedrawLevelEditingViewports();
		return TRUE;
	}
	if (ParseCommand(&Cmd, TEXT("PUT")))
	{
		const FScopedTransaction Transaction(TEXT("Brush Put"));
		ABrush* BuilderBrush = GWorld->GetBrush();
		for (FSelectionIterator It(*GetSelectedActors()); It; ++It)
		{
			AActor* Actor = CastChecked<AActor>(*It);
			if (Actor->IsABrush() && !Actor->IsABuilderBrush())
			{
				CopyBrushShape(*static_cast<ABrush*>(Actor), *BuilderBrush);
			}
		}
		RedrawLevelEditingViewports();
		return TRUE;
	}
	return FALSE;
}

UBOOL UEditorEngine::Map_Sendto(const TCHAR* Cmd, FOutputDevice&)
{
	if (ParseCommand(&Cmd, TEXT("FIRST")))
	{
		const FScopedTransaction Transaction(TEXT("Map SendTo Front"));
		SendSelectedActors(FALSE);
		RedrawLevelEditingViewports();
		return TRUE;
	}
	if (ParseCommand(&Cmd, TEXT("LAST")))
	{
		const FScopedTransaction Transaction(TEXT("Map SendTo Back"));
		SendSelectedActors(TRUE);
		RedrawLevelEditingViewports();
		return TRUE;
	}
	if (ParseCommand(&Cmd, TEXT("SWAP")))
	{
		const FScopedTransaction Transaction(TEXT("Map SendTo Swap"));
		SwapSelectedActors();
		RedrawLevelEditingViewports();
		return TRUE;
	}
	return FALSE;
}

UBOOL UEditorEngine::Map_Setbrush(const TCHAR* Cmd, FOutputDevice&)
{
	const FScopedTransaction Transaction(*LocalizeUnrealEd(TEXT("SetBrushProperties")));
	INT CsgOper = 0;
	const UBOOL bSetCsgOper = Parse(Cmd, TEXT("CSGOPER="), CsgOper);
	WORD BrushColor = 0;
	Parse(Cmd, TEXT("COLOR="), BrushColor);
	FName Group = NAME_None;
	Parse(Cmd, TEXT("GROUP="), Group);
	INT SetFlags = 0;
	INT ClearFlags = 0;
	const UBOOL bSetFlags = Parse(Cmd, TEXT("SETFLAGS="), SetFlags);
	const UBOOL bClearFlags = Parse(Cmd, TEXT("CLEARFLAGS="), ClearFlags);

	ULevel* Level = GWorld->CurrentLevel;
	UBOOL bModified = FALSE;
	for (INT Index = 0; Index < Level->Actors.Num(); ++Index)
	{
		AActor* Actor = Level->Actors(Index);
		if (!Actor || !Actor->IsStaticBrush() || Actor->IsABuilderBrush() || !Actor->IsSelected())
		{
			continue;
		}

		ABrush* Brush = static_cast<ABrush*>(Actor);
		if (bSetFlags || bClearFlags)
		{
			Brush->Modify();
			Brush->PolyFlags = (Brush->PolyFlags & ~ClearFlags) | SetFlags;
			Brush->MarkPackageDirty();
			bModified = TRUE;
		}
		if (bSetCsgOper)
		{
			Brush->Modify();
			Brush->CsgOper = CsgOper;
			Brush->MarkPackageDirty();
			bModified = TRUE;
		}
	}
	if (bModified)
	{
		GCallbackEvent->Send(CALLBACK_LevelDirtied);
	}
	RedrawLevelEditingViewports();
	return TRUE;
}

UBOOL UEditorEngine::Map_Check(const TCHAR*, FOutputDevice&, UBOOL bDeprecated, UBOOL bClearMessages, UBOOL bDisplayResultDialog)
{
	const FScopedBusyCursor BusyCursor;
	GWarn->BeginSlowTask(TEXT("Checking map"), FALSE);
	GWarn->MapCheck_BeginBulkAdd();
	if (bClearMessages)
	{
		GWarn->MapCheck_Clear();
	}

	if (!bDeprecated)
	{
		CheckMapTrashcanReferences();
		const INT NumReferences = CleanBSPMaterials(TRUE, FALSE);
		if (NumReferences > 0)
		{
			const FString Message = FString::Printf(
				TEXT("Run 'Clean BSP Materials' to clear %i unnecessary materal references"), NumReferences);
			GWarn->MapCheck_Add(MCTYPE_WARNING, NULL, *Message, TEXT("CleanBSPMaterials"));
		}
	}

	TMap<FGuid, ALight*> LightGuids;
	const INT Total = FActorIteratorBase::GetProgressDenominator();
	const FString CheckingMap = LocalizeUnrealEd(TEXT("CheckingMap"));
	for (FActorIterator It; It; ++It)
	{
		GWarn->StatusUpdatef(It.GetProgressNumerator(), Total, *CheckingMap);
		AActor* Actor = *It;
		if (bDeprecated)
		{
			Actor->CheckForDeprecated();
			continue;
		}

		Actor->CheckForErrors();
		ALight* Light = Cast<ALight>(Actor);
		if (Light && Light->LightComponent)
		{
			const FGuid& Guid = Light->LightComponent->LightGuid;
			if (ALight* Existing = LightGuids.FindRef(Guid))
			{
				const FString First = FString::Printf(TEXT("%s has same light GUID as %s"),
					*Light->GetName(), *Existing->GetName());
				const FString Second = FString::Printf(TEXT("%s has same light GUID as %s"),
					*Existing->GetName(), *Light->GetName());
				GWarn->MapCheck_Add(MCTYPE_WARNING, Light, *First, TEXT(""));
				GWarn->MapCheck_Add(MCTYPE_WARNING, Existing, *Second, TEXT(""));
			}
			else
			{
				LightGuids.Set(Guid, Light);
			}
		}
	}
	GWarn->MapCheck_EndBulkAdd();
	GWarn->EndSlowTask();
	if (bDisplayResultDialog)
	{
		if (bDeprecated)
		{
			GWarn->MapCheck_ShowConditionally();
		}
		else
		{
			GWarn->MapCheck_Show();
		}
	}
	return TRUE;
}

UBOOL UEditorEngine::Exec_Transaction(const TCHAR* Str, FOutputDevice&)
{
	const UBOOL bUndo = ParseCommand(&Str, TEXT("UNDO"));
	const UBOOL bRedo = ParseCommand(&Str, TEXT("REDO"));
	if (bUndo || bRedo)
	{
		if (bUndo)
		{
			Trans->Undo();
		}
		else
		{
			Trans->Redo();
		}

		TArray<USelection*> SelectionSets;
		for (TObjectIterator<UObject> It; It; ++It)
		{
			It->ClearFlags(RF_EdSelected);
			if (USelection* Selection = Cast<USelection>(*It))
			{
				SelectionSets.AddItem(Selection);
			}
		}
		for (INT Index = 0; Index < SelectionSets.Num(); ++Index)
		{
			SelectionSets(Index)->RefreshObjectFlags();
		}

		GCallbackEvent->Send(CALLBACK_Undo);
		GUnrealEd->NoteSelectionChange();
		GCallbackEvent->Send(CALLBACK_MapChange, MapChangeEventFlags::Default);
	}
	return TRUE;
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
				GUnrealEd->SelectNone(FALSE, TRUE, FALSE);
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
			GUnrealEd->SelectNone(TRUE, TRUE, FALSE);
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

namespace
{
class FScopedMapPropagationPause : private FNoncopyable
{
public:
	FScopedMapPropagationPause() { FObjectPropagator::Pause(); }
	~FScopedMapPropagationPause() { FObjectPropagator::Unpause(); }
};

class FScopedMapProgress : private FNoncopyable
{
public:
	explicit FScopedMapProgress(const TCHAR* Message, UBOOL bEnabled = TRUE)
		: bActive(bEnabled)
	{
		if (bActive)
		{
			GWarn->BeginSlowTask(Message, TRUE);
		}
	}

	~FScopedMapProgress() { Finish(); }

	void Finish()
	{
		if (bActive)
		{
			GWarn->EndSlowTask();
			bActive = FALSE;
		}
	}

private:
	UBOOL bActive;
};

void ClearEditorMapComponents()
{
	if (UE3::RetailUnrealEd::FEdMode* Mode = UE3::RetailUnrealEd::GEditorModeTools().GetCurrentMode())
	{
		if (Mode->Component)
		{
			Mode->Component->ConditionalDetach();
		}
	}
	if (GWorld)
	{
		GWorld->ClearComponents();
	}
}

void CleanseEditorMap(UEditorEngine& Editor, UBOOL bClearSelection, UBOOL bRedraw, const TCHAR* Reason)
{
	if (GIsRunning && !Editor.Bootstrapping)
	{
		if (bClearSelection)
		{
			Editor.GetSelectedActors()->DeselectAll();
			Editor.GetSelectedObjects()->DeselectAll();
		}
		Editor.Trans->Reset(Reason);
		GCallbackEvent->Send(CALLBACK_CleanseEditor);
		if (bRedraw)
		{
			Editor.RedrawLevelEditingViewports();
		}
		UObject::CollectGarbage(GARBAGE_COLLECTION_KEEPFLAGS);
	}
}

void TearDownEditorWorld(UEditorEngine& Editor, const TCHAR* Reason, const TCHAR* Destination)
{
	GUnrealEd->SelectNone(TRUE, TRUE, FALSE);
	ClearEditorMapComponents();

	if (Editor.PreviewAudioComponent)
	{
		Editor.PreviewAudioComponent->Stop();
		Editor.PreviewSoundCue->FirstNode = NULL;
		Editor.PreviewSoundCue = NULL;
		Editor.PreviewAudioComponent->SoundCue = NULL;
		Editor.PreviewAudioComponent = NULL;
	}
	if (Editor.Client && Editor.Client->GetAudioDevice())
	{
		Editor.Client->GetAudioDevice()->Flush(NULL);
	}

	UWorld::CreateNew();
	UWorld* IntermediateWorld = GWorld;
	GCallbackEvent->Send(CALLBACK_MapChange, MapChangeEventFlags::NewMap);
	GUnrealEd->NoteSelectionChange();

	ClearEditorMapComponents();
	IntermediateWorld->TermWorldRBPhys();
	IntermediateWorld->CleanupWorld();
	IntermediateWorld->RemoveFromRoot();
	GWorld = NULL;
	CleanseEditorMap(Editor, TRUE, FALSE, Reason);

	for (TObjectIterator<UWorld> It; It; ++It)
	{
		UWorld* World = *It;
		if (World != IntermediateWorld)
		{
			UObject::StaticExec(*FString::Printf(TEXT("OBJ REFS CLASS=WORLD NAME=%s"), *World->GetPathName()));
			const TMap<UObject*, UProperty*> Route =
				FArchiveTraceRoute::FindShortestRootPath(World, TRUE, GARBAGE_COLLECTION_KEEPFLAGS);
			const FString References = FArchiveTraceRoute::PrintRootPath(Route, World);
			appErrorf(TEXT("%s still around trying to load %s") LINE_TERMINATOR TEXT("%s"),
				*World->GetPathName(), Destination, *References);
		}
	}
}

}

namespace UE3::RetailUnrealEd
{
void UpdateMapPrefabs(UEditorEngine& Editor)
{
	USelection* SelectedActors = Editor.GetSelectedActors();
	TArray<UPrefab*> UpdatedPrefabs;
	TArray<APrefabInstance*> RemovedInstances;
	UBOOL bResetInvalidPrefab = FALSE;

	for (FActorIterator It; It; ++It)
	{
		APrefabInstance* Instance = Cast<APrefabInstance>(*It);
		if (!Instance || Instance->bDeleteMe || Instance->IsPendingKill())
		{
			continue;
		}

		UPrefab* Source = Instance->TemplatePrefab;
		if (!Source)
		{
			Instance->DestroyPrefab(SelectedActors);
			GWorld->DestroyActor(Instance);
			SelectedActors->Deselect(Instance);
			RemovedInstances.AddItem(Instance);
		}
		else
		{
			bResetInvalidPrefab |= !Instance->VerifyMemberArchetypes();
			if (Instance->TemplateVersion < Source->PrefabVersion)
			{
				Instance->UpdatePrefabInstance(SelectedActors);
				Instance->MarkPackageDirty();
				UpdatedPrefabs.AddUniqueItem(Source);
			}
			else if (Instance->TemplateVersion > Source->PrefabVersion)
			{
				bResetInvalidPrefab = TRUE;
				Instance->DestroyPrefab(SelectedActors);
				Instance->InstancePrefab(Source);
			}
		}
	}

	if (UpdatedPrefabs.Num())
	{
		FString Names;
		for (INT Index = 0; Index < UpdatedPrefabs.Num(); ++Index)
		{
			Names += FString::Printf(TEXT("%s\n"), *UpdatedPrefabs(Index)->GetPathName());
		}
		appMsgf(AMT_OK, LocalizeSecure(LocalizeUnrealEd("Prefab_OldPrefabInstancesUpdated"), *Names));
	}
	if (RemovedInstances.Num())
	{
		FString Names;
		for (INT Index = 0; Index < RemovedInstances.Num(); ++Index)
		{
			Names += FString::Printf(TEXT("%s") LINE_TERMINATOR, *RemovedInstances(Index)->GetPathName());
		}
		appMsgf(AMT_OK, LocalizeSecure(LocalizeUnrealEd("Prefab_MissingSourcePrefabs"), *Names));
	}
	if (bResetInvalidPrefab)
	{
		appMsgf(AMT_OK, *LocalizeUnrealEd("Prefab_ResetInvalidPrefab"));
	}
}

}

namespace
{
USequence* FindContainingSequence(USequenceObject* Object)
{
	for (TObjectIterator<USequence> It; It; ++It)
	{
		if (It->SequenceObjects.ContainsItem(Object))
		{
			return *It;
		}
	}
	return NULL;
}

void FixMapSequenceParents()
{
	INT NumFixed = 0;
	for (TObjectIterator<USequenceObject> It; It; ++It)
	{
		USequenceObject* Object = *It;
		if (Object->IsTemplate())
		{
			continue;
		}

		if (!Object->ParentSequence)
		{
			if (USequence* Parent = FindContainingSequence(Object))
			{
				Object->ParentSequence = Parent;
				++NumFixed;
			}
			else if (!Object->IsA(USequence::StaticClass()))
			{
				USequence* Parent = Cast<USequence>(Object->GetOuter());
				if (!Parent)
				{
					Parent = GWorld->GetGameSequence();
				}
				Parent->SequenceObjects.AddItem(Object);
				Object->ParentSequence = Parent;
				++NumFixed;
			}
		}

		if (!Cast<UUISequence>(Object->GetRootSequence()))
		{
			Object->CheckForErrors();
		}
		if (Object->ParentSequence && !Object->ParentSequence->SequenceObjects.ContainsItem(Object))
		{
			if (USequence* Parent = FindContainingSequence(Object))
			{
				Object->ParentSequence = Parent;
				Object->MarkPackageDirty(TRUE);
				++NumFixed;
			}
		}
	}
	if (NumFixed)
	{
		appMsgf(AMT_OK, LocalizeSecure(LocalizeUnrealEd("FixedKismetParentSequences"), NumFixed));
	}
}
}

namespace UE3::RetailUnrealEd
{
UWorld* LoadEditorMapPackages(UEditorEngine& Editor, const TCHAR* Filename,
	const TArray<FString>& StreamingFilenames, UBOOL bPlayWorld)
{
	Editor.UserOpenedFile = Filename;
	const DWORD LoadFlags = bPlayWorld ? LOAD_FindIfFail : LOAD_None;
	for (INT Index = 0; Index < StreamingFilenames.Num(); ++Index)
	{
		UObject::LoadPackage(NULL, *StreamingFilenames(Index), LoadFlags);
	}
	UPackage* Package = UObject::LoadPackage(NULL, Filename, LoadFlags);
	Editor.UserOpenedFile = TEXT("");
	UWorld* World = Package ? FindObject<UWorld>(Package, TEXT("TheWorld")) : NULL;
	if (World)
	{
		GWorld = World;
		World->Init();
		FBSPOps::bspValidateBrush(World->GetBrush()->Brush, FALSE, TRUE);
	}
	return World;
}

void FinishEditorMapActorLoad(UWorld* World)
{
	UPackage* Package = World->GetOutermost();
	for (TObjectIterator<AActor> It; It; ++It)
	{
		AActor* Actor = *It;
		if (Actor->GetOutermost() == Package && !World->ContainsActor(Actor) &&
			!Actor->bDeleteMe && !Actor->IsAPrefabArchetype())
		{
			Actor->bDeleteMe = TRUE;
		}
	}
	for (FActorIterator It; It; ++It)
	{
		It->SetFlags(RF_Transactional);
	}
}
}

UBOOL UEditorEngine::Map_Load(const TCHAR* Cmd, FOutputDevice& Ar)
{
	const FScopedMapPropagationPause Pause;
	TCHAR Filename[256];
	if (!Parse(Cmd, TEXT("FILE="), Filename, ARRAY_COUNT(Filename)))
	{
		Ar.Log(NAME_ExecWarning, *LocalizeUnrealEd("MissingFilename"));
		return TRUE;
	}

	const FScopedBusyCursor BusyCursor;
	INT bPlayWorld = FALSE;
	Parse(Cmd, TEXT("PLAYWORLD="), bPlayWorld);
	if (!bPlayWorld && appStrstr(Filename, PLAYWORLD_PACKAGE_PREFIX))
	{
		appMsgf(AMT_OK, *LocalizeUnrealEd("CannotOpenPIEMapsForEditing"));
		return FALSE;
	}
	UE3::RetailUnrealEd::FEditorModeTools& Modes = UE3::RetailUnrealEd::GEditorModeTools();
	if (Modes.GetCurrentModeID() != UE3::RetailUnrealEd::EM_Default)
	{
		Modes.SetCurrentMode(UE3::RetailUnrealEd::EM_Default);
	}

	const FString LoadingMap = bPlayWorld ? FString() : LocalizeUnrealEd("LoadingMap");
	if (!bPlayWorld)
	{
		Trans->Reset(*LoadingMap);
	}
	FScopedMapProgress Progress(*LoadingMap, !bPlayWorld);
	if (!bPlayWorld)
	{
		EdClearLoadErrors();
		TearDownEditorWorld(*this, *LoadingMap, Filename);
	}

	TCHAR StreamingLevelList[16384];
	TArray<FString> StreamingFilenames;
	if (Parse(Cmd, TEXT("STREAMLVL="), StreamingLevelList, ARRAY_COUNT(StreamingLevelList)))
	{
		FString(StreamingLevelList).ParseIntoArray(&StreamingFilenames, TEXT(";"), TRUE);
	}

	UWorld* World = UE3::RetailUnrealEd::LoadEditorMapPackages(*this, Filename, StreamingFilenames, bPlayWorld);
	if (!World)
	{
		if (!bPlayWorld)
		{
			UWorld::CreateNew();
			GCallbackEvent->Send(CALLBACK_MapChange, MapChangeEventFlags::NewMap);
			GUnrealEd->NoteSelectionChange();
		}
		return FALSE;
	}

	if (!bPlayWorld)
	{
		if (World->GetOutermost()->PackageFlags & PKG_PlayInEditor)
		{
			appErrorf(*LocalizeUnrealEd("CannotOpenPIEMapsForEditing"));
			return FALSE;
		}

		World->AddToRoot();
		GCallbackEvent->Send(CALLBACK_MapChange, MapChangeEventFlags::NewMap);
		GUnrealEd->NoteSelectionChange();
		World->PersistentLevel->SetFlags(RF_Transactional);
		UModel* Model = World->GetModel();
		Model->SetFlags(RF_Transactional);
		if (Model->Polys)
		{
			Model->Polys->SetFlags(RF_Transactional);
		}
		Progress.Finish();
		World->UpdateLevelStreaming();
		UE3::RetailUnrealEd::UpdateMapPrefabs(*this);
		FixMapSequenceParents();
	}

	UE3::RetailUnrealEd::FinishEditorMapActorLoad(World);
	if (!bPlayWorld && GEdLoadErrors.Num())
	{
		GCallbackEvent->Send(CALLBACK_DisplayLoadErrors);
	}
	return TRUE;
}

UBOOL UEditorEngine::Map_Import(const TCHAR* Cmd, FOutputDevice& Ar, UBOOL bNewMap)
{
	const FScopedMapPropagationPause Pause;
	TCHAR Filename[256];
	if (!Parse(Cmd, TEXT("FILE="), Filename, ARRAY_COUNT(Filename)))
	{
		Ar.Log(NAME_ExecWarning, *LocalizeUnrealEd("MissingFilename"));
		return TRUE;
	}

	const FScopedBusyCursor BusyCursor;
	const FString ImportingMap = LocalizeUnrealEd("ImportingMap");
	Trans->Reset(*ImportingMap);
	{
		const FScopedMapProgress Progress(*ImportingMap);
		ClearEditorMapComponents();
		GWorld->CleanupWorld(TRUE);
		if (bNewMap)
		{
			CleanseEditorMap(*this, TRUE, TRUE, *ImportingMap);
			UWorld::CreateNew();
		}
		ImportObject<UWorld>(GWorld->GetOuter(), GWorld->GetFName(), RF_Transactional, Filename);
	}

	GCallbackEvent->Send(CALLBACK_MapChange, MapChangeEventFlags::NewMap);
	GUnrealEd->NoteSelectionChange();
	CleanseEditorMap(*this, FALSE, TRUE, *LocalizeUnrealEd("ImportingActors"));
	return TRUE;
}
