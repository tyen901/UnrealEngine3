#pragma once

class UPolysFactory : public UFactory
{
#if UE3_RETAIL_TD
	DECLARE_CLASS_INTRINSIC(UPolysFactory,UFactory,0,Editor)
#else
	DECLARE_CLASS_INTRINSIC(UPolysFactory,UFactory,0,UnrealEd)
#endif
	UPolysFactory();
	void InitializeIntrinsicPropertyValues();
	UObject* FactoryCreateText( UClass* Class, UObject* InParent, FName Name, EObjectFlags Flags,
		UObject* Context, const TCHAR* Type, const TCHAR*& Buffer, const TCHAR* BufferEnd, FFeedbackContext* Warn ) override;
};

class UModelFactory : public UFactory
{
#if UE3_RETAIL_TD
	DECLARE_CLASS_INTRINSIC(UModelFactory,UFactory,0,Editor)
#else
	DECLARE_CLASS_INTRINSIC(UModelFactory,UFactory,0,UnrealEd)
#endif
	UModelFactory();
	void InitializeIntrinsicPropertyValues();
	UObject* FactoryCreateText( UClass* Class, UObject* InParent, FName Name, EObjectFlags Flags,
		UObject* Context, const TCHAR* Type, const TCHAR*& Buffer, const TCHAR* BufferEnd, FFeedbackContext* Warn ) override;
};
