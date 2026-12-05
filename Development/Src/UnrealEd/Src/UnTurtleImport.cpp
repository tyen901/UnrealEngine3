#if UE3_RETAIL_TD
#include "../Inc/Editor.h"
#else
#include "UnrealEd.h"
#endif
#include "UnEdTextureImport.h"

#include <cmath>
#include <cwchar>
#include <wx/xml/xml.h>

namespace UE3::RetailUnrealEd
{
namespace
{
constexpr TCHAR ResaveXml[] = TEXT("Turtle\\resave.xml");

const wxXmlNode* FirstElement(const wxXmlNode* Element)
{
	for (; Element; Element = Element->GetNext())
	{
		if (Element->GetType() == wxXML_ELEMENT_NODE)
			return Element;
	}
	return NULL;
}

const wxXmlNode* Child(const wxXmlNode* Parent, const TCHAR* Name)
{
	for (const wxXmlNode* Element = Parent ? Parent->GetChildren() : NULL;
		Element; Element = Element->GetNext())
	{
		if (Element->GetType() == wxXML_ELEMENT_NODE && Element->GetName() == Name)
			return Element;
	}
	return NULL;
}

FString Text(const wxXmlNode* Element)
{
	return Element ? FString(Element->GetNodeContent().c_str()) : FString();
}

UBOOL LoadXml(wxXmlDocument& Document, const FString& FileName, FFeedbackContext& Warn)
{
	const FString AbsolutePath = GFileManager->ConvertToAbsolutePath(*FileName);
	if (Document.Load(wxString(*AbsolutePath)))
		return TRUE;
	Warn.Logf(NAME_Error, TEXT("Could not read Turtle XML: %s"), *FileName);
	return FALSE;
}

ULevel* FindLevel(UWorld& World, const FString& Name)
{
	for (INT LevelIndex = 0; LevelIndex < World.Levels.Num(); ++LevelIndex)
	{
		ULevel* Level = World.Levels(LevelIndex);
		if (Level && Level->GetOutermost()->GetName() == Name)
			return Level;
	}
	return NULL;
}

UBOOL ReadIndex(const FString& Value, INT& OutIndex)
{
	if (Value.Len() == 0)
		return FALSE;
	OutIndex = 0;
	for (INT Index = 0; Index < Value.Len(); ++Index)
	{
		const INT Digit = Value[Index] - TEXT('0');
		if (Digit < 0 || Digit > 9 || OutIndex > (MAXINT - Digit) / 10)
			return FALSE;
		OutIndex = OutIndex * 10 + Digit;
	}
	return TRUE;
}

FLightMap2D* ResolveLightMap(ULevel& Level, const FString& Shape)
{
	const FString TransferMarker(TEXT("TFTD"));
	FString Name;
	if (!Shape.Split(TransferMarker, &Name, NULL, TRUE))
		return NULL;

	if (Shape.StartsWith(TEXT("Model_")))
	{
		FString Component;
		FString ComponentNumber;
		FString Element;
		if (!Name.Split(TEXT("ModelComponent_"), NULL, &Component) ||
			!Component.Split(TEXT("ELEM"), &ComponentNumber, &Element))
			return NULL;
		INT ElementIndex = INDEX_NONE;
		if (!ReadIndex(Element, ElementIndex))
			return NULL;
		const FString ObjectName = FString(TEXT("ModelComponent_")) + ComponentNumber;
		for (INT Index = 0; Index < Level.ModelComponents.Num(); ++Index)
		{
			UModelComponent* Model = Level.ModelComponents(Index);
			if (Model && Model->GetName() == ObjectName && ElementIndex < Model->GetElements().Num())
			{
				FLightMap* LightMap = Model->GetElements()(ElementIndex).LightMap;
				return LightMap ? LightMap->GetLightMap2D() : NULL;
			}
		}
		return NULL;
	}

	FString ActorName;
	FString LOD;
	INT LODIndex = INDEX_NONE;
	if (!Name.Split(TEXT("LOD"), &ActorName, &LOD, TRUE) || !ReadIndex(LOD, LODIndex))
		return NULL;
	for (INT Index = 0; Index < Level.Actors.Num(); ++Index)
	{
		AStaticMeshActor* Actor = Cast<AStaticMeshActor>(Level.Actors(Index));
		if (Actor && Actor->GetName() == ActorName && Actor->StaticMeshComponent)
		{
			UStaticMeshComponent* Mesh = Actor->StaticMeshComponent;
			if (Mesh->LODData.Num() > LODIndex)
			{
				FLightMap* LightMap = Mesh->LODData(LODIndex).LightMap;
				return LightMap ? LightMap->GetLightMap2D() : NULL;
			}
			break;
		}
	}
	return NULL;
}

struct FLightMapScale
{
	FLightMap2D* LightMap;
	FVector4 Coefficients[NUM_STORED_LIGHTMAP_COEF];
};

UBOOL ReadLightMapScales(ULevel& Level, const FString& FileName,
	TArray<FLightMapScale>& Scales, FFeedbackContext& Warn)
{
	wxXmlDocument Document;
	if (!LoadXml(Document, FileName, Warn))
		return FALSE;

	const wxXmlNode* Shapes = Child(Document.GetRoot(), TEXT("minMaxVec"));
	if (!Shapes)
	{
		Warn.Logf(NAME_Error, TEXT("Turtle lightmap metadata has no minMaxVec: %s"), *FileName);
		return FALSE;
	}

	for (const wxXmlNode* Shape = FirstElement(Shapes->GetChildren()); Shape;
		Shape = FirstElement(Shape->GetNext()))
	{
		const FString ShapeName = Text(Child(Shape, TEXT("shape")));
		FLightMap2D* LightMap = ResolveLightMap(Level, ShapeName);
		if (!LightMap)
		{
			Warn.Logf(NAME_Error, TEXT("No lightmap for Turtle shape %s in %s"),
				*ShapeName, *Level.GetOutermost()->GetName());
			return FALSE;
		}

		FLightMapScale& Scale = Scales(Scales.Add());
		Scale.LightMap = LightMap;
		Scale.Coefficients[SIMPLE_LIGHTMAP_COEF_INDEX] = FVector4(1.f, 1.f, 1.f, 1.f);
		const wxXmlNode* BasisList = Child(Shape, TEXT("ComponentMinMaxVec"));
		const wxXmlNode* Channel = Child(BasisList, TEXT("ComponentMinMax"));
		for (INT Coefficient = 0; Coefficient < NUM_DIRECTIONAL_LIGHTMAP_COEF; ++Coefficient)
		{
			FVector4 Value(1.f, 1.f, 1.f, 1.f);
			for (INT Color = 0; Color < 3; ++Color)
			{
				const FString Maximum = Text(Child(Channel, TEXT("maxVal"))).Trim().TrimTrailing();
				TCHAR* End = NULL;
				const DOUBLE Parsed = std::wcstod(*Maximum, &End);
				if (End == *Maximum || *End || !std::isfinite(static_cast<FLOAT>(Parsed)))
				{
					Warn.Logf(NAME_Error, TEXT("Invalid Turtle maxVal for %s in %s"),
						*ShapeName, *FileName);
					return FALSE;
				}
				Value.Component(Color) = static_cast<FLOAT>(Parsed);
				Channel = FirstElement(Channel->GetNext());
			}
			Scale.Coefficients[Coefficient] = Value;
		}
	}
	return TRUE;
}

struct FLightMapTextureImport
{
	FString FileName;
	ULightMapTexture2D* Texture;
};

UBOOL ReadTextureTargets(UWorld& World, const wxXmlNode& Targets,
	TArray<FLightMapTextureImport>& Imports, TArray<FLightMapScale>& Scales, FFeedbackContext& Warn)
{
	static const TCHAR* const Names[] = {TEXT("textureName"), TEXT("textureName1"), TEXT("textureName2")};
	static_assert(ARRAY_COUNT(Names) == NUM_DIRECTIONAL_LIGHTMAP_COEF);
	for (const wxXmlNode* Target = FirstElement(Targets.GetChildren()); Target;
		Target = FirstElement(Target->GetNext()))
	{
		const FString LevelName = Text(Child(Target, TEXT("levelName")));
		ULevel* Level = FindLevel(World, LevelName);
		if (!Level)
		{
			Warn.Logf(NAME_Error, TEXT("Turtle target level is not loaded: %s"), *LevelName);
			return FALSE;
		}

		const FString FirstTexture = Text(Child(Target, Names[0]));
		const FString FileBase = FString(TEXT("Turtle\\bake_")) + FirstTexture + TEXT("_tpRnm");
		for (INT Coefficient = 0; Coefficient < NUM_DIRECTIONAL_LIGHTMAP_COEF; ++Coefficient)
		{
			const FString FullName = Text(Child(Target, Names[Coefficient]));
			if (!FullName.StartsWith(LevelName) || FullName.Len() <= LevelName.Len())
			{
				Warn.Logf(NAME_Error, TEXT("Invalid Turtle texture name %s for %s"),
					*FullName, *LevelName);
				return FALSE;
			}

			const FString ObjectName = FullName.Right(FullName.Len() - LevelName.Len());
			ULightMapTexture2D* Texture = FindObject<ULightMapTexture2D>(Level->GetOutermost(), *ObjectName);
			const FString Tga = FileBase + FString::Printf(TEXT(" %i.tga"), Coefficient);
			if (!Texture || GFileManager->FileSize(*Tga) <= 0)
			{
				Warn.Logf(NAME_Error, TEXT("No Turtle texture %s or image %s"), *ObjectName, *Tga);
				return FALSE;
			}
			Imports.AddItem({Tga, Texture});
		}
		if (!ReadLightMapScales(*Level, FileBase + TEXT(".xml"), Scales, Warn))
			return FALSE;
	}
	return TRUE;
}
}

UBOOL ImportTurtleLightmaps(UWorld& World, FFeedbackContext& Warn)
{
	wxXmlDocument Document;
	if (!LoadXml(Document, ResaveXml, Warn))
		return FALSE;
	const wxXmlNode* Root = Document.GetRoot();
	const wxXmlNode* VertexTargets = Child(Child(Root, TEXT("VertexBakeSettings")), TEXT("targetSurfaces"));
	if (VertexTargets && FirstElement(VertexTargets->GetChildren()))
	{
		Warn.Logf(NAME_Error, TEXT("Turtle vertex bake output requires the native vertex-data importer."));
		return FALSE;
	}

	const wxXmlNode* TextureTargets = Child(Child(Root, TEXT("TextureBakeSettings")), TEXT("targets"));
	if (!TextureTargets)
	{
		Warn.Logf(NAME_Error, TEXT("Turtle resave.xml has no TextureBakeSettings/targets."));
		return FALSE;
	}
	TArray<FLightMapTextureImport> Imports;
	TArray<FLightMapScale> Scales;
	if (!ReadTextureTargets(World, *TextureTargets, Imports, Scales, Warn))
		return FALSE;

	UTextureFactory* Factory = new UTextureFactory;
	const EObjectFlags AssetFlags = RF_Public | RF_Standalone | RF_Transactional;
	for (INT Index = 0; Index < Imports.Num(); ++Index)
	{
		const FLightMapTextureImport& Import = Imports(Index);
		ULightMapTexture2D* Texture = Import.Texture;
		const INT AtlasWidth = Texture->TurtleSizeX;
		const INT AtlasHeight = Texture->TurtleSizeY;
		UObject* Imported = UFactory::StaticImportObject(Texture->GetClass(), Texture->GetOuter(),
			Texture->GetFName(), Texture->GetMaskedFlags(AssetFlags), *Import.FileName, NULL, Factory, TEXT(""), &Warn);
		if (Imported != Texture)
		{
			Warn.Logf(NAME_Error, TEXT("Could not reimport the Turtle lightmap %s"), *Import.FileName);
			return FALSE;
		}
		Texture->TurtleSizeX = AtlasWidth;
		Texture->TurtleSizeY = AtlasHeight;
		Texture->MarkPackageDirty();
	}

	for (INT Index = 0; Index < Scales.Num(); ++Index)
	{
		const FLightMapScale& Scale = Scales(Index);
		for (INT Coefficient = 0; Coefficient < NUM_STORED_LIGHTMAP_COEF; ++Coefficient)
			Scale.LightMap->SetBakedScaleVector(Coefficient, Scale.Coefficients[Coefficient]);
	}
	return TRUE;
}

UBOOL ImportTurtleSurfaceTransfer(UWorld&, FFeedbackContext& Warn)
{
	wxXmlDocument Document;
	if (!LoadXml(Document, ResaveXml, Warn))
		return FALSE;
	const wxXmlNode* Settings = Child(Document.GetRoot(), TEXT("SurfaceTransferSettings"));
	const wxXmlNode* Texture = Child(Child(Settings, TEXT("targets")), TEXT("SurfaceTransferTexture"));
	const wxXmlNode* Targets = Child(Texture, TEXT("targetSurfaces"));
	if (Targets && Child(Targets, TEXT("target")))
	{
		Warn.Logf(NAME_Error,
			TEXT("Turtle surface-transfer output requires the ILPointCloudLib vertex-data importer."));
		return FALSE;
	}
	return TRUE;
}
}
