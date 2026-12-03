/*=============================================================================
	AnimationFactories.h: Editor animation asset factories.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#pragma once

class UAnimSetFactoryNew : public UFactory
{
	DECLARE_BASE_CLASS(UAnimSetFactoryNew,UFactory,0,CASTCLASS_None,Editor)
	DECLARE_SERIALIZER_AND_DTOR(UAnimSetFactoryNew)
	DECLARE_INTRINSIC_CONSTRUCTOR(UAnimSetFactoryNew)
	enum { IsIntrinsic = 0 };
	void StaticConstructor();
	void InitializeIntrinsicPropertyValues();
	UObject* FactoryCreateNew(UClass* Class,UObject* InParent,FName Name,EObjectFlags Flags,UObject* Context,FFeedbackContext* Warn) override;
};

class UAnimTreeFactoryNew : public UFactory
{
	DECLARE_BASE_CLASS(UAnimTreeFactoryNew,UFactory,0,CASTCLASS_None,Editor)
	DECLARE_SERIALIZER_AND_DTOR(UAnimTreeFactoryNew)
	DECLARE_INTRINSIC_CONSTRUCTOR(UAnimTreeFactoryNew)
	enum { IsIntrinsic = 0 };
	void StaticConstructor();
	void InitializeIntrinsicPropertyValues();
	UObject* FactoryCreateNew(UClass* Class,UObject* InParent,FName Name,EObjectFlags Flags,UObject* Context,FFeedbackContext* Warn) override;
};
