/*=============================================================================
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#pragma once

BEGIN_COMMANDLET(AnalyzeReferencedContent,Editor)

	struct FUsage
	{
		FString ResourceType;
		FString ResourceName;
		TArray<FName> Maps;
		UBOOL bScriptReferenced = FALSE;
	};

	struct FStaticMeshStats : FUsage
	{
		INT InstanceCount = 0;
		INT TriangleCount = 0;
		INT SectionCount = 0;
		INT CollisionSectionCount = 0;
		INT CollisionPrimitiveCount = 0;
		INT ResourceSize = 0;
		TArray<FVector> Scales;
		UBOOL bParticleMesh = FALSE;
	};

	struct FTextureStats : FUsage
	{
		TArray<FString> Materials;
		INT ResourceSize = 0;
		INT LODBias = 0;
		INT LODGroup = 0;
		FString Format;
	};

	struct FMaterialStats : FUsage
	{
		INT BrushCount = 0;
		INT StaticMeshInstanceCount = 0;
		TArray<FString> StaticMeshes;
		INT TextureCount = 0;
		INT TextureSampleCount = 0;
		INT MaxTextureDependencyLength = 0;
		INT BasePassInstructions = 0;
		INT BasePassLightmapInstructions = 0;
		INT PointLightShadowMapInstructions = 0;
		INT TextureResourceSize = 0;
	};

	struct FParticleStats : FUsage
	{
		INT EmitterCount = 0;
		INT ModuleCount = 0;
		INT PeakActiveParticles = 0;
		INT MaxParticlesDrawnPerFrame = 0;
		INT CollisionEmitterCount = 0;
		INT PhysicsEmitterCount = 0;
		INT ResourceSize = 0;
	};

	struct FTextureToParticleStats
	{
		FString ResourceName;
		FString Size;
		FString Format;
		TArray<FString> ParticleSystems;
	};

	struct FAnimStats : FUsage
	{
		FString TranslationFormat;
		FString RotationFormat;
		FString CompressionScheme;
		INT AnimationSize = 0;
	};

	struct FLightMapStats
	{
		FString LevelName;
		FString StaticMeshActor;
		FString StaticMesh;
		FString CurrentLightingType;
		INT CurrentBytes = 0;
		enum { NumTextureResolutions = 4, NumLightingTypes = NumTextureResolutions + 1 };
		static const INT TextureResolutions[NumTextureResolutions];
		INT SavingsByLightingType[NumLightingTypes] = {};
	};

	TMap<FString,FStaticMeshStats> StaticMeshes;
	TMap<FString,FTextureStats> Textures;
	TMap<FString,FMaterialStats> Materials;
	TMap<FString,FParticleStats> Particles;
	TMap<FString,FTextureToParticleStats> TextureToParticles;
	TMap<FString,FAnimStats> Animations;
	TMap<FString,FLightMapStats> LightMaps;
	FShaderType* BasePassShader = NULL;
	FShaderType* BasePassLightmapShader = NULL;
	FShaderType* PointLightShadowMapShader = NULL;

	void HandleObject(UObject* Object, UPackage* LevelPackage, UBOOL bScriptReferenced);
	FStaticMeshStats& GetStaticMeshStats(UStaticMesh* Mesh, UPackage* LevelPackage, UBOOL bScriptReferenced);
	FTextureStats& GetTextureStats(UTexture* Texture, UPackage* LevelPackage, UBOOL bScriptReferenced);
	FMaterialStats& GetMaterialStats(UMaterial* Material, UPackage* LevelPackage, UBOOL bScriptReferenced);
	void HandleParticleSystem(UParticleSystem* System, UPackage* LevelPackage, UBOOL bScriptReferenced);
	void HandleLighting(AStaticMeshActor* Actor);
	void WriteReports(const FString& CurrentTime) const;

END_COMMANDLET
