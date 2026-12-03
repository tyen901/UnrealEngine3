#pragma once

#if UE3_RETAIL_TD
#define ENABLE_DECLARECLASS_MACRO 1
#include "UnObjBas.h"
#undef ENABLE_DECLARECLASS_MACRO

class UUISkin;
class UUIState;

class UUIStyleResolver : public UInterface
{
public:
	DECLARE_ABSTRACT_CLASS(UUIStyleResolver, UInterface, CLASS_Interface, Engine)
	NO_DEFAULT_CONSTRUCTOR(UUIStyleResolver)
};

class IUIStyleResolver
{
protected:
	virtual ~IUIStyleResolver() {}

public:
	typedef UUIStyleResolver UClassType;

	virtual UObject* GetUObjectInterfaceUIStyleResolver() = 0;
	virtual FName GetStyleResolverTag() = 0;
	virtual UBOOL SetStyleResolverTag(FName NewResolverTag) = 0;
	virtual UBOOL NotifyResolveStyle(UUISkin* ActiveSkin, UBOOL bClearExistingValue,
		UUIState* CurrentMenuState, FName StylePropertyName) = 0;
};
#endif
