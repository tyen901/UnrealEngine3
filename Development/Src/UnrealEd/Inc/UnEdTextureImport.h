/*=============================================================================
	UnEdTextureImport.h: Retail Editor texture import factories.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/
#pragma once

class UTextureFactory : public UFactory
{
	DECLARE_CLASS_INTRINSIC(UTextureFactory,UFactory,CLASS_CollapseCategories,Editor)

	UBOOL NoCompression;
	UBOOL NoAlpha;
	UBOOL bDeferCompression;
	BYTE CompressionSettings;
	UBOOL bCreateMaterial;
	UBOOL bRGBToDiffuse;
	UBOOL bRGBToEmissive;
	UBOOL bAlphaToSpecular;
	UBOOL bAlphaToEmissive;
	UBOOL bAlphaToOpacity;
	UBOOL bAlphaToOpacityMask;
	UBOOL bTwoSided;
	BYTE Blending;
	BYTE LightingModel;
	BYTE LODGroup;
	UBOOL bFlipBook;
	UBOOL bDitherMipMapAlpha;
	UBOOL bPreserveBorderR;
	UBOOL bPreserveBorderG;
	UBOOL bPreserveBorderB;
	UBOOL bPreserveBorderA;

	UTextureFactory();
	static const TCHAR* StaticConfigName() { return TEXT("Engine"); }
	void StaticConstructor();
	void InitializeIntrinsicPropertyValues();
	UObject* FactoryCreateBinary(UClass* Class, UObject* InParent, FName Name, EObjectFlags Flags, UObject* Context,
		const TCHAR* Type, const BYTE*& Buffer, const BYTE* BufferEnd, FFeedbackContext* Warn) override;
	virtual UTexture2D* CreateTexture(UClass* Class, UObject* InParent, FName Name, EObjectFlags Flags);
	static void SuppressImportOverwriteDialog();
	static UTexture2D* ImportSourceImage(UClass* Class, UObject* Outer, FName Name, EObjectFlags Flags,
		const FString& Filename, FFeedbackContext* Warn);

private:
	static UBOOL bSuppressImportOverwriteDialog;
};

namespace UE3::RetailEditor
{
	UBOOL DefersInterchangeEditChange();
	TArray<UObject*>*& PendingInterchangeCubeEdits();
	UBOOL DeferInterchangeCubeEdit(UObject* Object);
}

class UFontFactory : public UTextureFactory
{
	DECLARE_BASE_CLASS(UFontFactory, UTextureFactory, 0, CASTCLASS_None, Editor)
	DECLARE_SERIALIZER_AND_DTOR(UFontFactory)
	DECLARE_INTRINSIC_CONSTRUCTOR(UFontFactory)
	enum { IsIntrinsic = 0 };

	void InitializeIntrinsicPropertyValues();
	UObject* FactoryCreateBinary(UClass* Class, UObject* InParent, FName Name, EObjectFlags Flags, UObject* Context,
		const TCHAR* Type, const BYTE*& Buffer, const BYTE* BufferEnd, FFeedbackContext* Warn) override;
};
