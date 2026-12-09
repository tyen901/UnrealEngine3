#pragma once

// One unattended authoring invocation. Cook and runtime never enter this scope.
class FScopedAuthoringMaterialResources
{
public:
	explicit FScopedAuthoringMaterialResources(UBOOL bUseRetailResults);
	~FScopedAuthoringMaterialResources();
private:
	FScopedAuthoringMaterialResources(const FScopedAuthoringMaterialResources&);
	void operator=(const FScopedAuthoringMaterialResources&);
};

extern UBOOL GAuthoringMaterialResources;
class FMaterial;
struct FRetailMaterialResult
{
	FGuid Id;
	DWORD Dropped;
	TArray<FString> Errors;
};
extern UBOOL GUseRetailMaterialResults;
extern TMap<const FMaterial*, FRetailMaterialResult> GRetailMaterialResults;
