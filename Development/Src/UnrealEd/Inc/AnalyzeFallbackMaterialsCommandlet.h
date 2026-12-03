/*=============================================================================
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#pragma once

#if UE3_RETAIL_TD
BEGIN_COMMANDLET(AnalyzeFallbackMaterials,Editor)

	struct FMaterialStats
	{
		FString ResourceType;
		FString ResourceName;
		DWORD DroppedComponents;
		UBOOL bAuthoredFallback;
		TArray<FString> CompileErrors;

		FString GeneratedFallbackToCSV() const;
		FString FallbackErrorsToCSV() const;
	};

	void HandleObject(UObject* Object);
	TMap<FString,FMaterialStats> ResourceNameToMaterialStats;
END_COMMANDLET
#endif
