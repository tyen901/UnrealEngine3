#include "Editor.h"
#include "UnColladaFactory.h"
#include "UnColladaSkeletalMesh.h"
#include "UnColladaStaticMesh.h"
#include "DlgColladaResource.h"

#include <limits>

IMPLEMENT_CLASS(UColladaFactory);

static_assert(sizeof(UFactory) == 0x70 && sizeof(UColladaFactory) == 0x74, "Retail COLLADA factory ABI");

namespace UE3::RetailEditor
{
UClass* StaticClassColladaFactory()
{
    return UColladaFactory::StaticClass();
}
}

UColladaFactory::UColladaFactory()
    : bImportAsSkeletalMesh(FALSE)
{
    bEditorImport = TRUE;
}

void UColladaFactory::StaticConstructor()
{
    UBoolProperty* ImportMode = new(GetClass(), TEXT("bImportAsSkeletalMesh"), RF_Public)
        UBoolProperty(CPP_PROPERTY(bImportAsSkeletalMesh), TEXT("COLLADA"), CPF_Edit);
    ImportMode->BitMask = 1;
}

void UColladaFactory::InitializeIntrinsicPropertyValues()
{
    SupportedClass = NULL;
    new(Formats) FString(TEXT("dae;Collada Skeletal Mesh"));
    bCreateNew = FALSE;
    bEditorImport = TRUE;
    bText = TRUE;
    bImportAsSkeletalMesh = FALSE;
}

UClass* UColladaFactory::GetSupportedClass()
{
    return bImportAsSkeletalMesh ? USkeletalMesh::StaticClass() : UStaticMesh::StaticClass();
}

UObject* UColladaFactory::FactoryCreateText(UClass*, UObject* Parent, FName Name, EObjectFlags Flags,
    UObject*, const TCHAR*, const TCHAR*& Buffer, const TCHAR* BufferEnd, FFeedbackContext* Warn)
{
    if (!Parent || !Buffer || !BufferEnd || Buffer >= BufferEnd ||
        static_cast<std::size_t>(BufferEnd - Buffer) > std::numeric_limits<INT>::max() ||
        (Parent->GetOutermost()->PackageFlags & PKG_Cooked))
    {
        return NULL;
    }

    UnCollada::FMeshDocument Document;
    std::string ParseError;
    const std::wstring Text(Buffer, BufferEnd);
    FTCHARToUTF8 Encoded(Text.c_str());
    if (!Document.Load(static_cast<const ANSICHAR*>(Encoded), Encoded.Length(), ParseError))
    {
        Warn->Logf(NAME_Error, TEXT("%s"), UTF8_TO_TCHAR(ParseError.c_str()));
        return NULL;
    }

    std::vector<std::wstring> Checked;
    if (!UnCollada::ChooseImportResources(Document.Choices(), Checked))
    {
        return NULL;
    }

    FString Error;
    if (bImportAsSkeletalMesh)
    {
        if (USkeletalMesh* Asset = UnCollada::ImportSkeletalMeshSelection(Document, Checked, Parent, Name, Flags, Error))
        {
            return Asset;
        }
    }
    else
    {
        TArray<UStaticMesh*> Assets;
        if (UnCollada::ImportStaticMeshSelection(Document, Checked, Parent, Name, Flags, Assets, Error))
        {
            return Assets.Last();
        }
    }
    Warn->Logf(NAME_Error, TEXT("%s"), *Error);
    return NULL;
}
