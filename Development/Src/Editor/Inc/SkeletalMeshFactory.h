#pragma once

class USkeletalMeshFactory : public UFactory
{
	DECLARE_BASE_CLASS(USkeletalMeshFactory,UFactory,0,CASTCLASS_None,Editor)
	DECLARE_SERIALIZER_AND_DTOR(USkeletalMeshFactory)
	DECLARE_INTRINSIC_CONSTRUCTOR(USkeletalMeshFactory)
	enum { IsIntrinsic = 0 };

	UBOOL bAssumeMayaCoordinates;

	USkeletalMeshFactory();
	void StaticConstructor();
	void InitializeIntrinsicPropertyValues();
	UObject* FactoryCreateBinary(UClass* Class, UObject* InParent, FName Name, EObjectFlags Flags,
		UObject* Context, const TCHAR* Type, const BYTE*& Buffer, const BYTE* BufferEnd, FFeedbackContext* Warn) override;
};
