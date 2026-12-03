#pragma once

class UColladaFactory : public UFactory
{
    DECLARE_CLASS_INTRINSIC(UColladaFactory, UFactory, 0, Editor)

public:
    UColladaFactory();

    UClass* GetSupportedClass() override;
    UObject* FactoryCreateText(UClass* Class, UObject* Parent, FName Name, EObjectFlags Flags,
        UObject* Context, const TCHAR* Type, const TCHAR*& Buffer, const TCHAR* BufferEnd,
        FFeedbackContext* Warn) override;

    void StaticConstructor();
    void InitializeIntrinsicPropertyValues();

    UBOOL bImportAsSkeletalMesh;
};
