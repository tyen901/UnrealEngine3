#pragma once

class wxWindow;
class UAnimTree;
class UFont;
class UMorphTargetSet;
class UPhysicsAsset;
class UPostProcessChain;
class UStaticMesh;

namespace UE3::RetailUnrealEd
{
void OpenAnimTreeEditor(wxWindow* Parent, UAnimTree* Tree);
void OpenFontEditor(UFont* Font);
void OpenMorphTargetEditor(wxWindow* Parent, UMorphTargetSet* MorphSet);
void OpenPhysicsAssetEditor(wxWindow* Parent, UPhysicsAsset* Asset);
void OpenPostProcessEditor(wxWindow* Parent, UPostProcessChain* Chain);
void OpenStaticMeshEditor(wxWindow* Parent, UStaticMesh* Mesh);
}
