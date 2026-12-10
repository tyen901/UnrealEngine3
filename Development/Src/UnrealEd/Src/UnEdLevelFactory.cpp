/*=============================================================================
	UnEdLevelFactory.cpp: Retail world text import.
=============================================================================*/

#include "../Inc/Editor.h"
#include "../Inc/UnEdTextureImport.h"
#include "BSPOps.h"
#include "MapBakedData.h"
#include "PackageSaveRoots.h"
#include "RetailEditorMapIO.h"
#include "EngineMaterialClasses.h"
#include "EngineSequenceClassesProfile.h"
#include "ScopedTransaction.h"
#include "UnEdTerrainFactories.h"
#include "UnTerrain.h"

class ULevelFactory : public UFactory
{
	DECLARE_BASE_CLASS(ULevelFactory, UFactory, CLASS_None, CASTCLASS_None, Editor)
	DECLARE_SERIALIZER_AND_DTOR(ULevelFactory)
	enum { IsIntrinsic = 0 };
	DECLARE_INTRINSIC_CONSTRUCTOR(ULevelFactory)

	ULevelFactory();
	UObject* FactoryCreateText(UClass* Class, UObject* InParent, FName Name, EObjectFlags Flags,
		UObject* Context, const TCHAR* Type, const TCHAR*& Buffer, const TCHAR* BufferEnd,
		FFeedbackContext* Warn) override;
};

static UBOOL ForceValidActorRefs(UStruct* Struct, BYTE* Data)
{
	UBOOL bChanged = FALSE;
	for (TFieldIterator<UProperty> It(Struct); It; ++It)
	{
		for (INT Index = 0; Index < It->ArrayDim; ++Index)
		{
			BYTE* Value = Data + It->Offset + Index * It->ElementSize;
			if (Cast<UObjectProperty>(*It))
			{
				UObject*& Object = *reinterpret_cast<UObject**>(Value);
				if (Cast<AActor>(Object) && !Object->HasAnyFlags(RF_ArchetypeObject | RF_ClassDefaultObject))
				{
					FActorIterator ActorIt;
					while (ActorIt && *ActorIt != Object)
						++ActorIt;
					if (!ActorIt)
					{
						Object = NULL;
						bChanged = TRUE;
					}
				}
			}
			else if (UStructProperty* Property = Cast<UStructProperty>(*It, CLASS_IsAUStructProperty))
			{
				bChanged |= ForceValidActorRefs(Property->Struct, Value);
			}
		}
	}
	return bChanged;
}

static void ImportSurface(const TCHAR*& Buffer)
{
	UMaterialInterface* Material = NULL;
	FVector Base(0, 0, 0), TextureU(0, 0, 0), TextureV(0, 0, 0), Normal(0, 0, 0);
	DWORD PolyFlags = PF_DefaultFlags;
	INT PropertiesParsed = 0;
	FString Line;
	while (!GetEND(&Buffer, TEXT("SURFACE")))
	{
		if (ParseCommand(&Buffer, TEXT("TEXTURE")))
		{
			++Buffer; // '='
			FString TextureName;
			if (!ParseLine(&Buffer, TextureName, TRUE))
				break;
			if (TextureName != TEXT("None"))
				Material = Cast<UMaterialInterface>(UObject::StaticLoadObject(UMaterialInterface::StaticClass(),
					NULL, *TextureName, NULL, LOAD_NoWarn, NULL));
			++PropertiesParsed;
			continue;
		}
		if (ParseCommand(&Buffer, TEXT("BASE")))
		{
			GetFVECTOR(Buffer, Base);
			++PropertiesParsed;
		}
		else if (ParseCommand(&Buffer, TEXT("TEXTUREU")))
		{
			GetFVECTOR(Buffer, TextureU);
			++PropertiesParsed;
		}
		else if (ParseCommand(&Buffer, TEXT("TEXTUREV")))
		{
			GetFVECTOR(Buffer, TextureV);
			++PropertiesParsed;
		}
		else if (ParseCommand(&Buffer, TEXT("NORMAL")))
		{
			GetFVECTOR(Buffer, Normal);
			++PropertiesParsed;
		}
		else if (ParseCommand(&Buffer, TEXT("POLYFLAGS")))
		{
			Parse(Buffer, TEXT("="), PolyFlags);
			++PropertiesParsed;
		}
		if (!ParseLine(&Buffer, Line))
			break;
	}

	if (PropertiesParsed != 6)
		return;

	const FScopedTransaction Transaction(*LocalizeUnrealEd(TEXT("PasteTextureToSurface")));
	UModel* Model = GWorld->PersistentLevel->Model;
	for (INT Index = 0; Index < Model->Surfs.Num(); ++Index)
	{
		FBspSurf& Surf = Model->Surfs(Index);
		if (!(Surf.PolyFlags & PF_Selected))
			continue;

		Model->ModifySurf(Index, TRUE);
		const FRotationMatrix Rotation(Model->Vectors(Surf.vNormal).Rotation() - Normal.Rotation());
		FVector NewBase = Rotation.TransformFVector(Base);
		FVector NewTextureU = Rotation.TransformNormal(TextureU);
		FVector NewTextureV = Rotation.TransformNormal(TextureV);
		Surf.Material = Material;
		Surf.pBase = FBSPOps::bspAddPoint(Model, &NewBase, TRUE);
		Surf.vTextureU = FBSPOps::bspAddVector(Model, &NewTextureU, FALSE);
		Surf.vTextureV = FBSPOps::bspAddVector(Model, &NewTextureV, FALSE);
		Surf.PolyFlags = PolyFlags & ~PF_Selected;
		UE3::RetailUnrealEd::UpdateBrushPolyFromSurface(Model, Index, TRUE);
	}
}

ULevelFactory::ULevelFactory()
{
	SupportedClass = UWorld::StaticClass();
	new(Formats) FString(TEXT("t3d;Unreal World"));
	bCreateNew = FALSE;
	bText = TRUE;
	bEditorImport = TRUE;
}

static UBOOL ReadOwnedBlock(const TCHAR*& Cursor, const TCHAR* End, FString& Body, FFeedbackContext* Warn)
{
	FString Line;
	while (ParseLine(&Cursor, Line))
	{
		const TCHAR* Str = *Line;
		if (GetEND(&Str, End))
			return TRUE;
		Body += Line;
		Body += TEXT("\r\n");
	}
	Warn->Logf(NAME_Error, TEXT("Unterminated T3D %s block"), End);
	return FALSE;
}

UObject* ULevelFactory::FactoryCreateText(UClass* Class, UObject* InParent, FName Name,
	EObjectFlags Flags, UObject* Context, const TCHAR* Type, const TCHAR*& Buffer,
	const TCHAR* BufferEnd, FFeedbackContext* Warn)
{
	const UBOOL bPaste = appStricmp(Type, TEXT("paste")) == 0;
	ParseNext(&Buffer);
	if (!GetBEGIN(&Buffer, TEXT("MAP")))
		return bPaste ? GWorld : NULL;

	for (FActorIterator It; It; ++It)
		(*It)->bTempEditor = TRUE;

	if (bPaste)
		UE3::RetailUnrealEd::ClearEditorSelection();
	const TGuardValue<UBOOL> ImportingT3D(GIsImportingT3D, !bPaste);

	UBOOL bExpectMap = FALSE;
	UBOOL bWorldInfoRecord = FALSE;
	INT ActorIndex = 0;
	TMap<AActor*, FString> ActorProperties;
	TMap<AActor*, FString> LocalActorTemplates;
	FString MapObjects, WorldObjects, LevelObjects, ModelPath;
	TArray<FString> SequenceOrder, ComponentOrder, WorldReferenceOrder;
	TArray<UE3::MapText::FBakedData> Baked, Native;
	TArray<UObject*> Imported;
	UBOOL bOwnedLevel = FALSE;
	FString Line;
	while (ParseLine(&Buffer, Line))
	{
		const TCHAR* Str = *Line;
		if (bExpectMap)
		{
			bExpectMap = !GetBEGIN(&Str, TEXT("MAP"));
		}
		else if (GetEND(&Str, TEXT("MAP")))
		{
			bExpectMap = TRUE;
		}
		else if (GetBEGIN(&Str, TEXT("LEVEL")) || GetEND(&Str, TEXT("LEVEL")))
		{
			// Level blocks delimit the text; the current level owns every spawned actor.
		}
		else if (!bPaste && GetBEGIN(&Str, TEXT("MapPackage")))
		{
			if (!ReadOwnedBlock(Buffer, TEXT("MapPackage"), MapObjects, Warn))
				return NULL;
			// The recursive package reader expects the same terminator as .t3dpkg.
			MapObjects += TEXT("End TopLevelPackage\r\n");
		}
		else if (!bPaste && GetBEGIN(&Str, TEXT("WorldObjects")))
		{
			if (!ReadOwnedBlock(Buffer, TEXT("WorldObjects"), WorldObjects, Warn))
				return NULL;
		}
		else if (!bPaste && ParseCommand(&Str, TEXT("WorldReference")))
		{
			WorldReferenceOrder.AddItem(Str);
		}
		else if (!bPaste && GetBEGIN(&Str, TEXT("LevelObjects")))
		{
			bOwnedLevel = TRUE;
			if (!ReadOwnedBlock(Buffer, TEXT("LevelObjects"), LevelObjects, Warn))
				return NULL;
		}
		else if (bOwnedLevel && GetBEGIN(&Str, TEXT("NativeData")))
		{
			if (!(new(Native) UE3::MapText::FBakedData)->Read(Str, Buffer, TEXT("NativeData")))
				return NULL;
		}
		else if (bOwnedLevel && GetBEGIN(&Str, TEXT("BakedData")))
		{
			if (!(new(Baked) UE3::MapText::FBakedData)->Read(Str, Buffer))
			{
				Warn->Logf(NAME_Error, TEXT("Invalid T3D baked data: %s"), *Line);
				return NULL;
			}
		}
		else if (bOwnedLevel && ParseCommand(&Str, TEXT("ModelComponent")))
		{
			FString Path;
			if (!Parse(Str, TEXT("="), Path))
				return NULL;
			ComponentOrder.AddItem(Path);
		}
		else if (bOwnedLevel && ParseCommand(&Str, TEXT("Model")))
		{
			if (!Parse(Str, TEXT("="), ModelPath))
				return NULL;
		}
		else if (bOwnedLevel && ParseCommand(&Str, TEXT("GameSequence")))
		{
			FString Path;
			if (!Parse(Str, TEXT("="), Path))
				return NULL;
			SequenceOrder.AddItem(Path);
		}
		else if (GetBEGIN(&Str, TEXT("ACTOR")))
		{
			UClass* ActorClass = NULL;
			if (!ParseObject<UClass>(Str, TEXT("CLASS="), ActorClass, ANY_PACKAGE) ||
				!ActorClass || !ActorClass->IsChildOf(AActor::StaticClass()))
			{
				if (!bPaste)
				{
					Warn->Logf(NAME_Error, TEXT("Unresolved T3D actor class: %s"), *Line);
					return NULL;
				}
				continue;
			}

			FName ActorName(NAME_None);
			Parse(Str, TEXT("NAME="), ActorName);

			AActor* Archetype = NULL;
			FString ArchetypeName, LocalTemplate;
			if (Parse(Str, TEXT("Archetype="), ArchetypeName))
			{
				TArray<FString> Refs;
				ArchetypeName.ParseIntoArray(&Refs, TEXT("'"), TRUE);
				UClass* Type = Refs.Num() == 2 ? FindObject<UClass>(ANY_PACKAGE, *Refs(0)) : NULL;
				if (Type && Type->IsChildOf(AActor::StaticClass()) && ActorClass->IsChildOf(Type))
				{
					Archetype = Cast<AActor>(UObject::StaticFindObject(Type, ANY_PACKAGE, *Refs(1)));
					if (!Archetype && !bPaste)
					{
						if (Refs(1).StartsWith(GWorld->GetOutermost()->GetName() + TEXT(".")))
							LocalTemplate = Refs(1);
						else
							Archetype = Cast<AActor>(UObject::StaticLoadObject(Type, NULL, *Refs(1), NULL, LOAD_NoWarn | LOAD_NoRedirects, NULL));
					}
				}
				if (!Archetype && !LocalTemplate.Len() && !bPaste)
				{
					Warn->Logf(NAME_Error, TEXT("Unresolved actor archetype %s for %s"), *ArchetypeName, *ActorName.ToString());
					return NULL;
				}
			}

			if (ActorIndex == 0 && ActorClass->IsChildOf(AWorldInfo::StaticClass()))
				bWorldInfoRecord = TRUE;

			FString PropertyText;
			FString PropertyLine;
			UBOOL bEndActor = FALSE;
			while (!(bEndActor = GetEND(&Buffer, TEXT("ACTOR"))) && ParseLine(&Buffer, PropertyLine))
			{
				PropertyText += *PropertyLine;
				PropertyText += TEXT("\r\n");
			}
			if (!bPaste && !bEndActor)
			{
				Warn->Logf(NAME_Error, TEXT("Unterminated T3D actor %s"), *ActorName.ToString());
				return NULL;
			}

			const INT RecordIndex = ActorIndex++;
			if (ActorClass->IsChildOf(ADefaultPhysicsVolume::StaticClass()) ||
				(bPaste && bWorldInfoRecord && RecordIndex < 2))
				continue;

			AActor* Actor = NULL;
			if (!bPaste && bWorldInfoRecord)
			{
				if (RecordIndex == 0)
					Actor = GWorld->GetWorldInfo();
				else if (RecordIndex == 1 && ActorClass == ABrush::StaticClass())
					Actor = GWorld->CurrentLevel->GetBrush();
			}

			AActor* Existing = ActorName != NAME_None
				? FindObject<AActor>(GWorld->CurrentLevel, *ActorName.ToString()) : NULL;
			if (Existing && Existing != Actor)
			{
				if (!bPaste)
				{
					Warn->Logf(NAME_Error, TEXT("Duplicate T3D actor identity: %s"), *ActorName.ToString());
					return NULL;
				}
				Existing->Rename();
			}
			if (Actor)
			{
				if (Actor->GetClass() != ActorClass || (ActorName != NAME_None && Actor->GetFName() != ActorName &&
					!Actor->Rename(*ActorName.ToString(), NULL, REN_ForceNoResetLoaders)))
				{
					Warn->Logf(NAME_Error, TEXT("Could not apply T3D world actor %s"), *ActorName.ToString());
					return NULL;
				}
			}
			else
			{
				Actor = GWorld->SpawnActor(ActorClass, ActorName, FVector(0, 0, 0),
					ActorClass->GetDefaultActor()->Rotation, Archetype, TRUE, FALSE);
			}
			if (Actor)
			{
				ActorProperties.Set(Actor, *PropertyText);
				if (LocalTemplate.Len())
					LocalActorTemplates.Set(Actor, LocalTemplate);
			}
			else if (!bPaste)
			{
				Warn->Logf(NAME_Error, TEXT("Could not spawn T3D actor %s"), *ActorName.ToString());
				return NULL;
			}
		}
		else if (GetBEGIN(&Str, TEXT("TERRAIN")))
		{
			UClass* TerrainClass;
			if (!ParseObject<UClass>(Str, TEXT("CLASS="), TerrainClass, ANY_PACKAGE))
				continue;

			FName TerrainName(NAME_None);
			Parse(Str, TEXT("NAME="), TerrainName);
			if (TerrainName != NAME_None)
			{
				if (ATerrain* Existing = FindObject<ATerrain>(GWorld->CurrentLevel, *TerrainName.ToString()))
					Existing->Rename();
			}

			UTerrainFactory* TerrainFactory = new UTerrainFactory;
			TerrainFactory->ActorMap = &ActorProperties;
			TerrainFactory->FactoryCreateText(ATerrain::StaticClass(), UPackage::StaticClass(),
				TerrainName, 0, NULL, Type, Buffer, BufferEnd, Warn);
		}
		else if (GetBEGIN(&Str, TEXT("SURFACE")))
		{
			ImportSurface(Buffer);
		}
	}

	ULevel* Level = GWorld->CurrentLevel;
	if (bOwnedLevel)
	{
		// All actors have their final identity; allocate every other Outer before
		// importing any references (including forward links in Kismet and streaming).
		for (ET3DObjectPass Pass : { T3D_Allocate, T3D_Apply })
		{
			if ((MapObjects.Len() && !ImportT3DHierarchy(GWorld->GetOutermost(), *MapObjects, Pass, Warn, &Imported)) ||
				!ImportT3DHierarchy(GWorld, *WorldObjects, Pass, Warn, &Imported) ||
				!ImportT3DHierarchy(Level, *LevelObjects, Pass, Warn, &Imported))
				return NULL;
			if (Pass == T3D_Allocate)
			{
				for (TMap<AActor*, FString>::TIterator It(ActorProperties); It; ++It)
					if (!ImportT3DHierarchy(It.Key(), *It.Value(), Pass, Warn))
						return NULL;
				for (TMap<AActor*, FString>::TIterator It(LocalActorTemplates); It; ++It)
				{
					AActor* Template = FindObject<AActor>(ANY_PACKAGE, *It.Value());
					if (!Template || !It.Key()->IsA(Template->GetClass()))
					{
						Warn->Logf(NAME_Error, TEXT("Unresolved local actor archetype %s"), *It.Value());
						return NULL;
					}
					It.Key()->SetArchetype(Template);
				}
			}
		}
		GWorld->ExtraReferencedObjects.Empty(WorldReferenceOrder.Num());
		for (INT I = 0; I < WorldReferenceOrder.Num(); ++I)
		{
			const TCHAR* Record = *WorldReferenceOrder(I);
			UObject* Object = NULL;
			if (!ParseCommand(&Record, TEXT("None")))
			{
				FString ClassPath, Path;
				UClass* Class = Parse(Record, TEXT("Class="), ClassPath) ?
					LoadObject<UClass>(NULL, *ClassPath, NULL, LOAD_NoWarn, NULL) : NULL;
				Object = Class && Parse(Record, TEXT("Path="), Path) ?
					StaticLoadObject(Class, NULL, *Path, NULL, LOAD_NoWarn | LOAD_NoRedirects, NULL) : NULL;
				if (!Object || Object->GetClass() != Class || Object->GetPathName() != Path)
				{
					Warn->Logf(NAME_Error, TEXT("Unresolved world reference %s"), Record);
					return NULL;
				}
			}
			GWorld->ExtraReferencedObjects.AddItem(Object);
		}
		Level->GameSequences.Empty();
		for (INT I = 0; I < SequenceOrder.Num(); ++I)
		{
			USequence* Seq = SequenceOrder(I) == TEXT("None") ? NULL : FindObject<USequence>(ANY_PACKAGE, *SequenceOrder(I));
			if (SequenceOrder(I) != TEXT("None") && (!Seq || Seq->GetOuter() != Level))
			{
				Warn->Logf(NAME_Error, TEXT("Unresolved level sequence %s"), *SequenceOrder(I));
				return NULL;
			}
			Level->GameSequences.AddItem(Seq);
		}

		if (ModelPath.Len())
		{
			UModel* Model = FindObject<UModel>(ANY_PACKAGE, *ModelPath);
			if (!Model || Model->GetOutermost() != Level->GetOutermost())
			{
				Warn->Logf(NAME_Error, TEXT("Unresolved level BSP model %s"), *ModelPath);
				return NULL;
			}
			if (!Baked.Num() && !Native.Num() && Model->Polys)
			{
				FBSPOps::RebuildBrush(Model);
				Level->InvalidateModelGeometry();
				Level->Model = Model;
				Level->UpdateModelComponents();
			}
			else
				Level->Model = Model;
		}
	}

	// Imported native models already carry the BSP, polygon owner and collision
	// representation. Do not build a replacement from their still-empty declarations.
	TSet<UModel*> NativeModels;
	const FString ModelClass = UModel::StaticClass()->GetPathName();
	for (INT I = 0; I < Native.Num(); ++I)
		if (Native(I).Owner.Class == ModelClass)
		{
			UModel* Model = Cast<UModel>(Native(I).Owner.Resolve(Level));
			if (!Model || Model->GetOutermost() != Level->GetOutermost())
			{
				Warn->Logf(NAME_Error, TEXT("Unresolved native level model %s"), *Native(I).Owner.Path);
				return NULL;
			}
			NativeModels.Add(Model);
		}

	// Spawn every actor before resolving textual references between them.
	AWorldInfo* WorldInfo = GWorld->GetWorldInfo();
	for (FActorIterator It; It; ++It)
	{
		AActor* Actor = *It;
		const FString* PropertyText = ActorProperties.Find(Actor);
		UBOOL bChanged = PropertyText != NULL;
		if (PropertyText)
		{
			Actor->PreEditChange(NULL);
			if (bOwnedLevel)
			{
				if (!ImportT3DHierarchy(Actor, **PropertyText, T3D_Apply, Warn, &Imported))
					return NULL;
			}
			else
				ImportObjectProperties(reinterpret_cast<BYTE*>(Actor), **PropertyText, Actor->GetClass(),
					Actor, Actor, Warn, 0);
			if (bPaste)
			{
				GObjectPropagator->PropagateActor(Actor);
				UE3::RetailUnrealEd::SelectImportedActor(Actor);
			}
		}

		ABrush* Brush = Cast<ABrush>(Actor);
		const UBOOL bStaticBrush = Brush && Brush->IsABrush() && Brush->IsStatic() && !Brush->IsAVolume();
		const UBOOL bNativeBrush = Brush && NativeModels.Contains(Brush->Brush);
		if (bChanged && Brush && Brush->Brush && !bNativeBrush)
		{
			if (bStaticBrush)
				FBSPOps::bspValidateBrush(Brush->Brush, TRUE, FALSE);
			else
				FBSPOps::RebuildBrush(Brush->Brush);
		}

		if (Actor->WorldInfo != WorldInfo)
		{
			Actor->WorldInfo = WorldInfo;
			bChanged |= ForceValidActorRefs(Actor->GetClass(), reinterpret_cast<BYTE*>(Actor));
		}

		if (Brush && Brush->BrushComponent)
		{
			Brush->BrushComponent->Brush = Brush->Brush;
			if (bStaticBrush && Brush->CsgOper == CSG_Active)
			{
				INT LevelIndex = 0;
				while (LevelIndex < GWorld->Levels.Num() && GWorld->Levels(LevelIndex)->GetBrush() != Brush)
					++LevelIndex;
				if (LevelIndex == GWorld->Levels.Num())
				{
					GWorld->DestroyActor(Brush, FALSE, TRUE);
					continue;
				}
			}
		}
		else if (!bChanged)
		{
			continue;
		}

		// AVolume::PostEditImport recooks its moving brush and ABrush::PostEditChange
		// rebuilds bounds. Neither is an edit to the restored retail geometry.
		if (!bNativeBrush)
		{
			Actor->PostEditImport();
			Actor->PostEditChange();
		}
	}

	for (INT I = 0; I < Imported.Num(); ++I)
	{
		if (USequence* Seq = Cast<USequence>(Imported(I)))
			for (INT J = 0; J < Seq->SequenceObjects.Num(); ++J)
				if (Seq->SequenceObjects(J))
					Seq->SequenceObjects(J)->ParentSequence = Seq;
		// Light paste/edit callbacks erase built flags and GUIDs; this is the same light.
		if (bOwnedLevel && (Imported(I)->IsA(ULightComponent::StaticClass()) ||
			Imported(I)->IsA(UTexture2D::StaticClass()) || UE3::RetailEditor::DeferInterchangeCubeEdit(Imported(I))))
			continue;
		Imported(I)->PostEditImport();
		Imported(I)->PostEditChange();
	}

	if (Native.Num())
	{
		// Brushes and lighting callbacks above can rebuild author data. Restore the source
		// records after the final callback, with every local identity already declared.
		Level->InvalidateModelGeometry();
		Level->Model->ReleaseResourcesFence.Wait();
		for (INT I = 0; I < Native.Num(); ++I)
		{
			UObject* Owner = Native(I).Owner.Resolve(Level);
			if (!Owner || Owner->GetOutermost() != Level->GetOutermost())
			{
				Warn->Logf(NAME_Error, TEXT("Unresolved native map object %s %s"), *Native(I).Owner.Class, *Native(I).Owner.Path);
				return NULL;
			}
			if (!UE3::MapText::ImportNativeBody(Native(I), Owner, Warn))
				return NULL;
		}
	}
	if (Baked.Num())
	{
		// PostEditChange invalidates lighting by design. Restore these bindings only
		// after all edits, with every referenced object already at its final path.
		Level->InvalidateModelGeometry();
		Level->Model->ReleaseResourcesFence.Wait();
		UE3::MapText::FLightingDomains Domains;
		for (INT I = 0; I < Baked.Num(); ++I)
		{
			UObject* Object = Baked(I).Owner.Resolve(Level);
			if (!Object || Object->GetOutermost() != Level->GetOutermost() ||
				(Object->IsA(UModel::StaticClass()) && Object != Level->Model) ||
				!UE3::MapText::Apply(Baked(I), Object, Warn, Domains))
			{
				Warn->Logf(NAME_Error, TEXT("Could not restore baked map data for %s"), *Baked(I).Owner.Path);
				return NULL;
			}
		}
		if (Level->Model->Polys && !Level->Model->Polys->Element.Num() && Level->Model->Nodes.Num())
			GEditor->bspBuildFPolys(Level->Model, FALSE, 0);
		for (INT I = 0; I < ComponentOrder.Num(); ++I)
		{
			UModelComponent* Component = ComponentOrder(I) == TEXT("None") ? NULL :
				FindObject<UModelComponent>(ANY_PACKAGE, *ComponentOrder(I));
			if (ComponentOrder(I) != TEXT("None") && (!Component || Component->GetOuter() != Level ||
				Component->GetModel() != Level->Model))
			{
				Warn->Logf(NAME_Error, TEXT("Unresolved BSP component %s"), *ComponentOrder(I));
				return NULL;
			}
			Level->ModelComponents.AddItem(Component);
		}
		// The native vertex buffer is derived from the restored BSP (including both shadow UVs).
		if (GIsUCC)
			Level->Model->BuildVertexBuffers();
		else
		{
			Level->Model->UpdateVertices();
			for (INT I = 0; I < Level->ModelComponents.Num(); ++I)
				if (Level->ModelComponents(I))
					Level->ModelComponents(I)->BuildRenderData();
			Level->UpdateModelComponents();
		}
	}

	if (TArray<UObject*>* Declared = UE3::Package::AdditionalSaveRoots())
		Declared->Append(Imported);
	return GWorld;
}
IMPLEMENT_CLASS(ULevelFactory);

#if _WINDOWS && !PLATFORM_64BITS
static_assert(sizeof(ULevelFactory) == 0x70);
#endif

namespace UE3::RetailEditor
{
	UClass* StaticClassLevelFactory() { return ULevelFactory::StaticClass(); }
}
