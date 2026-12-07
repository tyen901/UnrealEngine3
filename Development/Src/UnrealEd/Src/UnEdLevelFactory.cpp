/*=============================================================================
	UnEdLevelFactory.cpp: Retail world text import.
=============================================================================*/

#include "../Inc/Editor.h"
#include "BSPOps.h"
#include "RetailEditorMapIO.h"
#include "EngineMaterialClasses.h"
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

	UE3::RetailUnrealEd::ClearEditorSelection();
	const TGuardValue<UBOOL> ImportingT3D(GIsImportingT3D, !bPaste);

	UBOOL bExpectMap = FALSE;
	UBOOL bWorldInfoRecord = FALSE;
	INT ActorIndex = 0;
	TMap<AActor*, FString> ActorProperties;
	FString WorldObjects, LevelSequences;
	TArray<FString> SequenceOrder;
	TArray<UObject*> Imported;
	UBOOL bLevelSequences = FALSE;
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
		else if (!bPaste && (GetBEGIN(&Str, TEXT("WorldObjects")) || (bLevelSequences = GetBEGIN(&Str, TEXT("LevelSequences")))))
		{
			const TCHAR* End = bLevelSequences ? TEXT("LevelSequences") : TEXT("WorldObjects");
			FString& Body = bLevelSequences ? LevelSequences : WorldObjects;
			while (ParseLine(&Buffer, Line))
			{
				const TCHAR* Item = *Line;
				if (GetEND(&Item, End))
					break;
				FString Sequence;
				if (bLevelSequences && Parse(Item, TEXT("GameSequence="), Sequence))
					SequenceOrder.AddItem(Sequence);
				else
					Body += Line + TEXT("\r\n");
			}
			bLevelSequences = FALSE;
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
			FString ArchetypeName;
			if (Parse(Str, TEXT("Archetype="), ArchetypeName))
			{
				TArray<FString> Refs;
				ArchetypeName.ParseIntoArray(&Refs, TEXT("'"), TRUE);
				if (Refs.Num() == 2)
				{
					if (UClass* ArchetypeClass = FindObject<UClass>(ANY_PACKAGE, *Refs(0)))
					{
						if (ArchetypeClass->IsChildOf(AActor::StaticClass()))
							Archetype = Cast<AActor>(UObject::StaticFindObject(ArchetypeClass, ANY_PACKAGE, *Refs(1)));
						else
							Warn->Logf(NAME_Warning, TEXT("Invalid archetype specified in subobject definition '%s': %s is not a child of Actor"),
								Str, *Refs(0));
					}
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
				ActorProperties.Set(Actor, *PropertyText);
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

	// The same recursive importer allocates all map-owned objects before any
	// reflected actor or Kismet link is read. Clipboard imports retain their semantics.
	if (!bPaste)
	{
		if (!ImportT3DHierarchy(GWorld, *WorldObjects, T3D_Allocate, Warn) ||
			!ImportT3DHierarchy(GWorld->CurrentLevel, *LevelSequences, T3D_Allocate, Warn))
			return NULL;
		for (TMap<AActor*, FString>::TIterator It(ActorProperties); It; ++It)
			if (!ImportT3DHierarchy(It.Key(), *It.Value(), T3D_Allocate, Warn))
				return NULL;
		if (!ImportT3DHierarchy(GWorld, *WorldObjects, T3D_Apply, Warn, &Imported) ||
			!ImportT3DHierarchy(GWorld->CurrentLevel, *LevelSequences, T3D_Apply, Warn, &Imported))
			return NULL;
		GWorld->CurrentLevel->GameSequences.Empty();
		for (INT I = 0; I < SequenceOrder.Num(); ++I)
		{
			USequence* Sequence = FindObject<USequence>(ANY_PACKAGE, *SequenceOrder(I));
			if (SequenceOrder(I) != TEXT("None") && (!Sequence || Sequence->GetOuter() != GWorld->CurrentLevel))
			{
				Warn->Logf(NAME_Error, TEXT("Unresolved level sequence %s"), *SequenceOrder(I));
				return NULL;
			}
			GWorld->CurrentLevel->GameSequences.AddItem(Sequence);
		}
		for (INT I = 0; I < Imported.Num(); ++I)
			if (USequence* Seq = Cast<USequence>(Imported(I)))
				for (INT J = 0; J < Seq->SequenceObjects.Num(); ++J)
					if (Seq->SequenceObjects(J))
						Seq->SequenceObjects(J)->ParentSequence = Seq;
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
			if (bPaste)
			{
				ImportObjectProperties(reinterpret_cast<BYTE*>(Actor), **PropertyText, Actor->GetClass(),
					Actor, Actor, Warn, 0);
				GObjectPropagator->PropagateActor(Actor);
			}
			else if (!ImportT3DHierarchy(Actor, **PropertyText, T3D_Apply, Warn, &Imported))
				return NULL;
			UE3::RetailUnrealEd::SelectImportedActor(Actor);
		}

		ABrush* Brush = Cast<ABrush>(Actor);
		const UBOOL bStaticBrush = Brush && Brush->IsABrush() && Brush->IsStatic() && !Brush->IsAVolume();
		if (bChanged && Brush && Brush->Brush)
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

		Actor->PostEditImport();
		Actor->PostEditChange();
	}

	for (INT I = 0; I < Imported.Num(); ++I)
	{
		Imported(I)->PostEditImport();
		Imported(I)->PostEditChange();
	}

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
