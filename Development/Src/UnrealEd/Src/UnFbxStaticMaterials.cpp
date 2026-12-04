#include "UnrealEd.h"

#if WITH_FBX

#include "Factories.h"
#include "EngineMaterialClasses.h"
#include "UnFbxStaticImport.h"
#include "UnFbxSourceData.h"

namespace UnFbx
{
FString MakeImportName(const char* Utf8Name)
{
	FString Name(UTF8_TO_TCHAR(Utf8Name));
	const INT NamespaceSeparator = Name.InStr(TEXT(":"), TRUE);
	if (NamespaceSeparator != INDEX_NONE)
	{
		Name = Name.Mid(NamespaceSeparator + 1);
	}
	const TCHAR* InvalidCharacters = TEXT(".,/`%");
	for (INT Index = 0; Index < Name.Len(); ++Index)
	{
		if (appStrchr(InvalidCharacters, Name[Index]))
		{
			Name[Index] = TEXT('_');
		}
	}
	return Name;
}

namespace
{
UObject* GetAssetGroup(UObject* Parent, UBOOL bSeparate, const TCHAR* Group)
{
	if (!bSeparate)
	{
		return Parent;
	}
	UObject* GroupOuter = Parent == Parent->GetOutermost() ? Parent : Parent->GetOuter();
	return UObject::CreatePackage(GroupOuter, Group);
}

FString StripSkinOrder(const FString& Name)
{
	const INT Suffix = Name.Len() - 6;
	if (Suffix > 0 && appStrnicmp(*Name + Suffix, TEXT("skin"), 4) == 0 &&
		appIsDigit(Name[Suffix + 4]) && appIsDigit(Name[Suffix + 5]))
	{
		return Name.Left(Suffix);
	}
	return Name;
}

UTexture* ImportTexture(const ufbx_texture& Src, UObject* Parent, const FFilename& ScenePath,
	const UFbxImportUI& Options, UBOOL bNormal)
{
	const FFilename Absolute(UTF8_TO_TCHAR(Src.absolute_filename.data));
	const FFilename Relative(UTF8_TO_TCHAR(Src.relative_filename.data));
	const FFilename Filename = Absolute.Len() ? Absolute : Relative;
	const FString AssetName = Filename.GetBaseFilename();
	if (AssetName.Len() == 0)
	{
		warnf(NAME_Warning, TEXT("FBX texture '%s' has no filename."), UTF8_TO_TCHAR(Src.name.data));
		return NULL;
	}

	TArray<BYTE> Bytes;
	const BYTE* Begin = NULL;
	INT Size = 0;
	if (Src.content.size != 0 && Src.content.size <= MAXINT)
	{
		Begin = static_cast<const BYTE*>(Src.content.data);
		Size = INT(Src.content.size);
	}
	else
	{
		const FString Folder = ScenePath.GetPath();
		if (!appLoadFileToArray(Bytes, *Filename) &&
			!appLoadFileToArray(Bytes, *(Folder * Relative)) &&
			!appLoadFileToArray(Bytes, *(Folder * Relative.GetCleanFilename())))
		{
			warnf(NAME_Warning, TEXT("Unable to find FBX texture %s."), *Filename);
			return NULL;
		}
		Begin = Bytes.GetTypedData();
		Size = Bytes.Num();
	}
	if (Size == 0)
	{
		return NULL;
	}

	UObject* Group = GetAssetGroup(Parent, Options.bAutoCreateGroups, TEXT("Textures"));
	UTextureFactory* Factory = new UTextureFactory;
	Factory->SuppressImportOverwriteDialog();
	if (bNormal && FindObject<UTexture>(Group, *AssetName) == NULL)
	{
		Factory->LODGroup = TEXTUREGROUP_WorldNormalMap;
		Factory->CompressionSettings = TC_Normalmap;
	}
	const FString Extension = Filename.GetExtension().ToLower();
	return Cast<UTexture>(Factory->FactoryCreateBinary(UTexture2D::StaticClass(), Group, *AssetName,
		RF_Public | RF_Standalone, NULL, *Extension, Begin, Begin + Size, GWarn));
}

void UseOutput(FExpressionInput& Input)
{
	const TArray<FExpressionOutput> Outputs = Input.Expression->GetOutputs();
	const FExpressionOutput& Output = Outputs(0);
	Input.Mask = Output.Mask;
	Input.MaskR = Output.MaskR;
	Input.MaskG = Output.MaskG;
	Input.MaskB = Output.MaskB;
	Input.MaskA = Output.MaskA;
}

UBOOL AddTexture(UMaterial& Material, FExpressionInput& Input, const ufbx_material_map& Map,
	UObject* Parent, const FFilename& Filename, const UFbxImportUI& Options,
	const TArray<FString>& UVNames, UBOOL bNormal)
{
	const ufbx_texture* Src = Map.texture;
	if (Src == NULL)
	{
		return FALSE;
	}
	if (Src->type == UFBX_TEXTURE_LAYERED)
	{
		warnf(NAME_Warning, TEXT("Layered textures are not supported (material %s)."), *Material.GetName());
		return FALSE;
	}

	UBOOL bCreated = FALSE;
	for (size_t Index = 0; Index < Src->file_textures.count; ++Index)
	{
		const ufbx_texture* File = Src->file_textures.data[Index];
		if (UTexture* Texture = ImportTexture(*File, Parent, Filename, Options, bNormal))
		{
			UMaterialExpressionTextureSample* Sample = ConstructObject<UMaterialExpressionTextureSample>(
				UMaterialExpressionTextureSample::StaticClass(), &Material);
			UMaterialExpressionTextureCoordinate* Coord = ConstructObject<UMaterialExpressionTextureCoordinate>(
				UMaterialExpressionTextureCoordinate::StaticClass(), &Material);
			Material.Expressions.AddItem(Sample);
			Material.Expressions.AddItem(Coord);
			Coord->CoordinateIndex = Max(0, UVNames.FindItemIndex(FString(UTF8_TO_TCHAR(File->uv_set.data))));
			Sample->Coordinates.Expression = Coord;
			Sample->Texture = Texture;
			Input.Expression = Sample;
			UseOutput(Input);
			bCreated = TRUE;
		}
	}
	return bCreated;
}

UMaterialInterface* CreateMaterial(const ufbx_material& Src, const FString& SourceName, UObject* Parent,
	const FFilename& Filename, const UFbxImportUI& Options, const TArray<FString>& UVNames)
{
	const FString Name = StripSkinOrder(SourceName);
	UObject* Group = GetAssetGroup(Parent, Options.bAutoCreateGroups, TEXT("Materials"));
	if (UMaterialInterface* Existing = FindObject<UMaterialInterface>(Group, *Name))
	{
		return Existing;
	}
	UMaterialFactoryNew* Factory = new UMaterialFactoryNew;
	UMaterial* Mat = Cast<UMaterial>(Factory->FactoryCreateNew(
		UMaterial::StaticClass(), Group, *Name, RF_Public | RF_Standalone, NULL, GWarn));
	if (Mat == NULL)
	{
		return NULL;
	}
	const ufbx_material_fbx_maps& Fbx = Src.fbx;
	AddTexture(*Mat, Mat->DiffuseColor, Fbx.diffuse_color, Parent, Filename, Options, UVNames, FALSE);
	AddTexture(*Mat, Mat->DiffusePower, Fbx.diffuse_factor, Parent, Filename, Options, UVNames, FALSE);
	AddTexture(*Mat, Mat->EmissiveColor, Fbx.emission_color, Parent, Filename, Options, UVNames, FALSE);
	AddTexture(*Mat, Mat->SpecularColor, Fbx.specular_color, Parent, Filename, Options, UVNames, FALSE);
	AddTexture(*Mat, Mat->SpecularColor, Fbx.specular_factor, Parent, Filename, Options, UVNames, FALSE);
	AddTexture(*Mat, Mat->SpecularPower, Fbx.specular_exponent, Parent, Filename, Options, UVNames, FALSE);
	if (!AddTexture(*Mat, Mat->Normal, Fbx.normal_map, Parent, Filename, Options, UVNames, TRUE))
	{
		AddTexture(*Mat, Mat->Normal, Fbx.bump, Parent, Filename, Options, UVNames, TRUE);
	}
	if (Mat->DiffuseColor.Expression == NULL)
	{
		UMaterialExpressionVectorParameter* Color = ConstructObject<UMaterialExpressionVectorParameter>(
			UMaterialExpressionVectorParameter::StaticClass(), Mat);
		Color->DefaultValue.R = 0.5f + (0.5f * rand()) / RAND_MAX;
		Color->DefaultValue.G = 0.5f + (0.5f * rand()) / RAND_MAX;
		Color->DefaultValue.B = 0.5f + (0.5f * rand()) / RAND_MAX;
		Mat->Expressions.AddItem(Color);
		Mat->DiffuseColor.Expression = Color;
		UseOutput(Mat->DiffuseColor);
	}
	FlushShaderFileCache();
	FGlobalComponentReattachContext Reattach;
	Mat->PreEditChange(NULL);
	Mat->PostEditChange();
	return Mat;
}
}

void CreateSourceNodeMaterials(const ufbx_node& Node, UObject* Parent, const FFilename& Filename,
	const UFbxImportUI& Options, const TArray<FString>& UVNames, TArray<FString>& Names,
	TArray<UMaterialInterface*>& Materials, UBOOL bAllowNewAssets)
{
	for (size_t Index = 0; Index < Node.materials.count; ++Index)
	{
		const ufbx_material* Src = Node.materials.data[Index];
		const FString Name = MakeImportName(Src->name.data);
		Names.AddItem(Name);
		if (bAllowNewAssets && Options.bImportMaterials)
		{
			Materials.AddItem(CreateMaterial(*Src, Name, Parent, Filename, Options, UVNames));
		}
		else
		{
			if (bAllowNewAssets && Options.bImportTextures)
			{
				for (size_t I = 0; I < Src->textures.count; ++I)
				{
					const ufbx_texture* Texture = Src->textures.data[I].texture;
					const UBOOL bNormal = Texture == Src->fbx.normal_map.texture || Texture == Src->fbx.bump.texture;
					for (size_t T = 0; T < Texture->file_textures.count; ++T)
					{
						ImportTexture(*Texture->file_textures.data[T], Parent, Filename, Options, bNormal);
					}
				}
			}
			Materials.AddItem(FindObject<UMaterialInterface>(Parent, *Name));
		}
	}
}
}

#endif
