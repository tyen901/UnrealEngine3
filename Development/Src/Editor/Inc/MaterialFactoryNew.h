#pragma once

class UMaterialFactoryNew : public UFactory
{
	DECLARE_BASE_CLASS(UMaterialFactoryNew, UFactory, CLASS_CollapseCategories, CASTCLASS_None, Editor)
	DECLARE_SERIALIZER_AND_DTOR(UMaterialFactoryNew)
	DECLARE_INTRINSIC_CONSTRUCTOR(UMaterialFactoryNew)
	enum { IsIntrinsic = 0 };
public:

	static const TCHAR* StaticConfigName() { return TEXT("Engine"); }
	void StaticConstructor();
	void InitializeIntrinsicPropertyValues();
	UObject* FactoryCreateNew(UClass* Class,UObject* InParent,FName Name,EObjectFlags Flags,UObject* Context,FFeedbackContext* Warn);
};
