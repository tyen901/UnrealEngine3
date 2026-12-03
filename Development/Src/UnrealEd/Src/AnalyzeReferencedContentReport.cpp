#include "EnginePrivate.h"
#include "../Inc/AnalyzeReferencedContentRetail.h"

static_assert(sizeof(UAnalyzeReferencedContentCommandlet) == 0x22c);

using Analysis = UAnalyzeReferencedContentCommandlet;

const INT Analysis::FLightMapStats::TextureResolutions[NumTextureResolutions] = { 256, 128, 64, 32 };

namespace
{
FString ToCsv(const Analysis::FStaticMeshStats& Row)
{
	return FString::Printf(TEXT("%s,%s,%i,%i,%i,%i,%i,%i,%i,%d,%i\r\n"),
		*Row.ResourceType, *Row.ResourceName, Row.InstanceCount, Row.TriangleCount,
		Row.SectionCount, Row.CollisionSectionCount, Row.CollisionPrimitiveCount,
		Row.Maps.Num(), Row.ResourceSize, Row.Scales.Num(), Row.bParticleMesh);
}

FString ToCsv(const Analysis::FTextureStats& Row)
{
	return FString::Printf(TEXT("%s,%s,%i,%i,%i,%i,%i,%i,%s\r\n"),
		*Row.ResourceType, *Row.ResourceName, Row.Materials.Num(), Row.bScriptReferenced,
		Row.Maps.Num(), Row.ResourceSize, Row.LODBias, Row.LODGroup, *Row.Format);
}

FString ToCsv(const Analysis::FMaterialStats& Row)
{
	return FString::Printf(TEXT("%s,%s,%i,%i,%i,%i,%i,%i,%i,%i,%i,%i,%i,%i\r\n"),
		*Row.ResourceType, *Row.ResourceName, Row.BrushCount, Row.StaticMeshInstanceCount,
		Row.StaticMeshes.Num(), Row.bScriptReferenced, Row.Maps.Num(), Row.TextureCount,
		Row.TextureSampleCount, Row.MaxTextureDependencyLength, Row.BasePassInstructions,
		Row.BasePassLightmapInstructions, Row.PointLightShadowMapInstructions, Row.TextureResourceSize);
}

FString ToCsv(const Analysis::FParticleStats& Row)
{
	const FLOAT Ratio = Row.MaxParticlesDrawnPerFrame > 0 ?
		FLOAT(Row.PeakActiveParticles) / Row.MaxParticlesDrawnPerFrame : 0.0f;
	return FString::Printf(TEXT("%s,%s,%i,%i,%i,%i,%i,%i,%1.2f,%i,%i,%i\r\n"),
		*Row.ResourceType, *Row.ResourceName, Row.bScriptReferenced, Row.Maps.Num(),
		Row.EmitterCount, Row.ModuleCount, Row.PeakActiveParticles, Row.MaxParticlesDrawnPerFrame,
		Ratio, Row.CollisionEmitterCount, Row.PhysicsEmitterCount, Row.ResourceSize);
}

FString ToCsv(const Analysis::FTextureToParticleStats& Row)
{
	FString Csv = FString::Printf(TEXT("%s,%s,%s,%i,\r\n"),
		*Row.ResourceName, *Row.Size, *Row.Format, Row.ParticleSystems.Num());
	for (INT Index = 0; Index < Row.ParticleSystems.Num(); ++Index)
	{
		Csv += FString::Printf(TEXT(",,,,%s,\r\n"), *Row.ParticleSystems(Index));
	}
	return Csv;
}

FString ToCsv(const Analysis::FAnimStats& Row)
{
	return FString::Printf(TEXT("%s,%s,%i,%i,%s,%s,%s,%i\r\n"),
		*Row.ResourceType, *Row.ResourceName, Row.bScriptReferenced, Row.Maps.Num(),
		*Row.TranslationFormat, *Row.RotationFormat, *Row.CompressionScheme, Row.AnimationSize);
}

FString ToCsv(const Analysis::FLightMapStats& Row)
{
	constexpr INT MinimumReportedBytes = 5000;
	constexpr FLOAT BytesPerKilobyte = 1024.0f;
	if (Row.CurrentBytes <= MinimumReportedBytes)
	{
		return FString();
	}

	FString Savings;
	UBOOL bSavesMemory = FALSE;
	for (INT SavedBytes : Row.SavingsByLightingType)
	{
		Savings += SavedBytes > 0 ? FString::Printf(TEXT(",%1.3f"), SavedBytes / BytesPerKilobyte) : TEXT(",");
		bSavesMemory |= SavedBytes > 0;
	}
	if (!bSavesMemory)
	{
		return FString();
	}

	return FString::Printf(TEXT("%s,%s,%s,%s,%1.3f%s\r\n"),
		*Row.LevelName, *Row.StaticMeshActor, *Row.StaticMesh, *Row.CurrentLightingType,
		Row.CurrentBytes / BytesPerKilobyte, *Savings);
}

template<typename RowType>
void WriteTable(const FString& Directory, const TCHAR* FilePrefix, const FString& Time,
	const FString& Header, const TMap<FString,RowType>& Rows)
{
	const FString Filename = FString::Printf(TEXT("%s%s-%s-%i-%s.csv"),
		*Directory, FilePrefix, GGameName, GBuiltFromChangeList, *Time);
	FArchive* File = GFileManager->CreateFileWriter(*Filename);
	if (!File)
	{
		return;
	}

	File->Serialize(TCHAR_TO_ANSI(*Header), Header.Len());
	for (typename TMap<FString,RowType>::TConstIterator It(Rows); It; ++It)
	{
		const FString Csv = ToCsv(It.Value());
		File->Serialize(TCHAR_TO_ANSI(*Csv), Csv.Len());
	}
	delete File;
}
}

void UAnalyzeReferencedContentCommandlet::WriteReports(const FString& CurrentTime) const
{
	const FString Directory = appGameLogDir() + TEXT("AssetStatsCSVs") + PATH_SEPARATOR;
	GFileManager->MakeDirectory(*Directory);
	WriteTable(Directory, TEXT("StaticMeshStats"), CurrentTime,
		TEXT("ResourceType,ResourceName,NumInstances,NumTriangles,NumSections,NumSectionsWithCollision,CollisionPrims,NumMapsUsedIn,ResourceSize,ScalesUsed,ParticleMesh\r\n"),
		StaticMeshes);
	WriteTable(Directory, TEXT("TextureStats"), CurrentTime,
		TEXT("ResourceType,ResourceName,NumMaterialsUsedBy,ScriptReferenced,NumMapsUsedIn,ResourceSize,LODBias,LODGroup,Format\r\n"),
		Textures);
	WriteTable(Directory, TEXT("MaterialStats"), CurrentTime,
		TEXT("ResourceType,ResourceName,NumBrushesAppliedTo,NumStaticMeshInstancesAppliedTo,NumStaticMeshesAppliedTo,ScriptReferenced,NumMapsUsedIn,NumTextures,NumTextureSamples,MaxTextureDependencyLength,BasePass,BasePassLightmap,PointLightShadowMap,ResourceSizeOfReferencedTextures\r\n"),
		Materials);
	WriteTable(Directory, TEXT("ParticleStats"), CurrentTime,
		TEXT("ResourceType,ResourceName,ScriptReferenced,NumMapsUsedIn,NumEmitters,NumModules,NumPeakActiveParticles,MaxParticlesDrawnPerFrame,PeakToMaxDrawnRatio,NumEmittersUsingCollision,NumEmittersUsingPhysics,NumBytesUsed\r\n"),
		Particles);
	WriteTable(Directory, TEXT("TextureToParticleStats"), CurrentTime,
		TEXT("ResourceName,Size,Format,NumParticleSystemsUsedIn\r\n"),
		TextureToParticles);
	WriteTable(Directory, TEXT("AnimStats"), CurrentTime,
		TEXT("ResourceType,ResourceName,ScriptReferenced,NumMapsUsedIn,TransFormat,RotFormat,CompressionScheme,AnimSize\r\n"),
		Animations);

	FString LightMapHeader(TEXT("LevelName,StaticMeshActor,StaticMesh,CurrentLightingType,CurrentUsage(kb)"));
	for (INT Size : FLightMapStats::TextureResolutions)
	{
		LightMapHeader += FString::Printf(TEXT(",%d-Texture Savings"), Size);
	}
	LightMapHeader += TEXT(",Vertex Savings\r\n");
	WriteTable(Directory, TEXT("LightMapStats"), CurrentTime, LightMapHeader, LightMaps);
}
