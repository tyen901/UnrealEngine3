#pragma once
class UAnimSet;
class USkeletalMesh;

namespace UE3::RetailEditor
{
void ImportPSAIntoAnimSet(UAnimSet* AnimSet, const TCHAR* FileName, USkeletalMesh* PreviewMesh, UBOOL bSilence = FALSE);
}
