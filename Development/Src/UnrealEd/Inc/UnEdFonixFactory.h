#pragma once

class UFonixFactory : public UFactory
{
#if UE3_RETAIL_TD
	DECLARE_CLASS_INTRINSIC(UFonixFactory, UFactory, 0, Editor)
#else
	DECLARE_CLASS_INTRINSIC(UFonixFactory, UFactory, 0, UnrealEd)
#endif

	void StaticConstructor();
	void InitializeIntrinsicPropertyValues();
	UObject* FactoryCreateNew(UClass* Class, UObject* InParent, FName Name, EObjectFlags Flags,
		UObject* Context, FFeedbackContext* Warn) override;
};
