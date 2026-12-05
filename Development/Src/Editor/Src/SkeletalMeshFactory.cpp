#include "EnginePrivate.h"
#include "UnSkeletalMesh.h"
#include "../Inc/SkeletalMeshFactory.h"
#include "../../UnrealEd/Inc/SkelImport.h"
#include "../../UnrealEd/Inc/UnSkeletalMeshImport.h"
#include "SkeletalMeshPSK.h"
#include "SkeletalMeshReimport.h"

USkeletalMeshFactory::USkeletalMeshFactory()
	: bAssumeMayaCoordinates(TRUE)
{
	bEditorImport = TRUE;
}

void USkeletalMeshFactory::StaticConstructor()
{
	new(GetClass(), TEXT("bAssumeMayaCoordinates"), RF_Public)
		UBoolProperty(CPP_PROPERTY(bAssumeMayaCoordinates), TEXT(""), CPF_Edit);
	GetClass()->HideCategories.AddItem(NAME_Object);
}

void USkeletalMeshFactory::InitializeIntrinsicPropertyValues()
{
	SupportedClass = USkeletalMesh::StaticClass();
	Formats.AddItem(TEXT("psk;Skeletal Mesh"));
	bCreateNew = FALSE;
}

UObject* USkeletalMeshFactory::FactoryCreateBinary(UClass* Class, UObject* InParent, FName Name,
	EObjectFlags Flags, UObject* Context, const TCHAR* Type, const BYTE*& Buffer, const BYTE* BufferEnd,
	FFeedbackContext* Warn)
{
	FSkeletalMeshBinaryImport Import;
	if (!ReadSkeletalMeshPSK(Buffer, BufferEnd, Import))
		return NULL;
	USkeletalMesh* Existing = FindObject<USkeletalMesh>(InParent, *Name.ToString());
	FSkeletalMeshReimport Previous;
	if (Existing)
		Previous.Capture(*Existing);
	USkeletalMesh* Mesh = CastChecked<USkeletalMesh>(StaticConstructObject(Class, InParent, Name, Flags));
	Mesh->PreEditChange(NULL);
	if (bAssumeMayaCoordinates)
		Mesh->RotOrigin = FRotator(0, -16384, 16384);
	GWarn->BeginSlowTask(*LocalizeUnrealEd(TEXT("ImportingSkeletalMeshFile")), TRUE);
	const UBOOL Built = BuildSkeletalMeshFromImportData(Mesh, Import, NULL, bAssumeMayaCoordinates);
	if (Built)
	{
		if (Existing)
			Previous.Restore(*Mesh);
		FinalizeSkeletalMeshImport(Mesh);
	}
	GWarn->EndSlowTask();
	return Built ? Mesh : NULL;
}

IMPLEMENT_CLASS(USkeletalMeshFactory);

static_assert(sizeof(USkeletalMeshFactory) == 0x74);
static_assert(offsetof(USkeletalMeshFactory, bAssumeMayaCoordinates) == 0x70);

namespace UE3::RetailEditor
{
UClass* StaticClassSkeletalMeshFactory()
{
	return USkeletalMeshFactory::StaticClass();
}
}
