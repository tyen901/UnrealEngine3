#include "RetailEditorFrame.h"
#include "RetailUnrealEdEngine.h"
#include "UnSkeletalMesh.h"
#include "UnSelection.h"

UBOOL UUnrealEdEngine::Exec_SkeletalMesh(const TCHAR* Str, FOutputDevice&)
{
	if (!ParseCommand(&Str, TEXT("CHARBITS")))
		return FALSE;

	FVector Offset(0.f);
	FRotator Orientation(0, 0, 0);
	const UBOOL HasOffset = GetFVECTOR(Str, TEXT("OFFSET="), Offset);
	TCHAR Angles[80];
	const UBOOL HasOrientation = GetSUBSTRING(Str, TEXT("ORIENTATION="), Angles, ARRAY_COUNT(Angles));
	if (!HasOffset && !HasOrientation)
		return TRUE;

	if (HasOrientation)
	{
		const FLOAT UnrealUnitsPerDegree = 65536.f / 360.f;
		const auto Angle = [&](const TCHAR* Property)
		{
			FLOAT Degrees = 0.f;
			Parse(Angles, Property, Degrees);
			return INT(appFmod(Degrees, 360.f) * UnrealUnitsPerDegree);
		};
		Orientation.Yaw = Angle(TEXT("YAW="));
		Orientation.Pitch = Angle(TEXT("PITCH="));
		Orientation.Roll = Angle(TEXT("ROLL="));
	}

	TArray<UPackage*> Packages;
	for (FSelectionIterator It(*GetSelectedObjects()); It; ++It)
	{
		if (UPackage* Package = Cast<UPackage>(*It))
			Packages.AddUniqueItem(Package);
	}
	if (!Packages.Num())
		return TRUE;

	for (TObjectIterator<USkeletalMesh> It; It; ++It)
	{
		USkeletalMesh* Mesh = *It;
		for (INT Index = 0; Index < Packages.Num(); ++Index)
		{
			if (!Mesh->IsIn(Packages(Index)))
				continue;
			if (HasOffset)
				Mesh->Origin = Offset;
			if (HasOrientation)
				Mesh->RotOrigin = Orientation;
			Mesh->MarkPackageDirty();
			break;
		}
	}
	GCallbackEvent->Send(CALLBACK_RefreshEditor);
	return TRUE;
}
