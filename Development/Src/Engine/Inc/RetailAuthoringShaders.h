#pragma once

// One unattended authoring invocation. Cook and runtime never enter this scope.
class FScopedAuthoringMaterialResources
{
public:
	FScopedAuthoringMaterialResources();
	~FScopedAuthoringMaterialResources();
private:
	FScopedAuthoringMaterialResources(const FScopedAuthoringMaterialResources&);
	void operator=(const FScopedAuthoringMaterialResources&);
};

extern UBOOL GAuthoringMaterialResources;
extern UBOOL GReuseAuthoringShaderProbe;
