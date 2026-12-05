#include "RetailEditorFrame.h"
#include "Properties.h"
#include "RetailPropertyUtils.h"
#include "UnrealEdPrivateClasses.h"

IMPLEMENT_CLASS(UCustomPropertyItemBindings);
static_assert(sizeof(UCustomPropertyItemBindings) == 0x84);

namespace
{
struct FPropertyBindingKey
{
	explicit FPropertyBindingKey(const UProperty& Property, INT InIndex)
		: PropertyPath(Property.GetPathName())
		, ClassName(Property.GetClass()->GetFName())
		, Index(InIndex)
		, bIsArray(Property.ArrayDim > 1 || Property.IsA(UArrayProperty::StaticClass()))
	{
		if (const UStructProperty* Struct = ConstCast<UStructProperty>(&Property))
		{
			StructPath = Struct->Struct->GetPathName();
		}
		else if (const UObjectProperty* Object = ConstCast<UObjectProperty>(&Property))
		{
			ObjectClassPath = Object->PropertyClass->GetPathName();
		}
	}

	bool Matches(const FString& Path) const
	{
		return Path == PropertyPath || (StructPath.Len() && Path == StructPath);
	}

	bool Matches(FName Name, const FString& Path) const
	{
		return ObjectClassPath.Len() && ClassName == Name && ObjectClassPath == Path;
	}

	template<class Entry>
	bool Allows(const Entry& Binding) const
	{
		return !bIsArray || (Index == INDEX_NONE ? Binding.bReplaceArrayHeaders : !Binding.bIgnoreArrayElements);
	}

	FString PropertyPath, StructPath, ObjectClassPath;
	FName ClassName;
	INT Index;
	UBOOL bIsArray;
};

template<class Proxy, class NamedEntries, class TypedEntries>
UClass* FindProxy(WxPropertyWindow_Base* Item, INT ArrayIndex, NamedEntries& Named, TypedEntries& Typed)
{
	const FPropertyBindingKey Key(*Item->Property, ArrayIndex);
	const auto Resolve = [Item, ArrayIndex](auto& Binding) -> UClass*
	{
		if (!Binding.PropertyItemClass && Binding.PropertyItemClassName.Len())
		{
			Binding.PropertyItemClass = LoadClass<Proxy>(NULL, *Binding.PropertyItemClassName,
				NULL, LOAD_None, NULL);
		}
		UClass* Class = Binding.PropertyItemClass;
		return Class && Class->GetDefaultObject<Proxy>()->Supports(Item, ArrayIndex) ? Class : NULL;
	};

	for (INT I = 0; I < Named.Num(); ++I)
	{
		auto& Binding = Named(I);
		if (Key.Matches(Binding.PropertyPathName))
		{
			if (!Key.Allows(Binding)) return NULL;
			if (UClass* Class = Resolve(Binding)) return Class;
		}
	}
	for (INT I = 0; I < Typed.Num(); ++I)
	{
		auto& Binding = Typed(I);
		if (Key.Matches(Binding.PropertyName, Binding.PropertyObjectClassPathName))
		{
			if (!Key.Allows(Binding)) return NULL;
			if (UClass* Class = Resolve(Binding)) return Class;
		}
	}
	return NULL;
}
}

UClass* UCustomPropertyItemBindings::GetCustomDrawProxy(WxPropertyWindow_Base* Item, INT Index)
{
	return FindProxy<UPropertyDrawProxy>(Item, Index, CustomPropertyDrawProxies, CustomPropertyTypeDrawProxies);
}

UClass* UCustomPropertyItemBindings::GetCustomInputProxy(WxPropertyWindow_Base* Item, INT Index)
{
	return FindProxy<UPropertyInputProxy>(Item, Index, CustomPropertyInputProxies, CustomPropertyTypeInputProxies);
}

WxPropertyWindow_Item* UCustomPropertyItemBindings::GetCustomPropertyWindow(UProperty* Property, INT Index)
{
	const FPropertyBindingKey Key(*Property, Index);
	const auto Resolve = [](auto& Binding) -> WxPropertyWindow_Item*
	{
		if (!Binding.WxPropertyItemClass && Binding.PropertyItemClassName.Len())
		{
			Binding.WxPropertyItemClass = wxClassInfo::FindClass(*Binding.PropertyItemClassName);
		}
		wxClassInfo* Class = Binding.WxPropertyItemClass;
		if (Class && Class->IsKindOf(CLASSINFO(WxPropertyWindow_Item)))
		{
			return static_cast<WxPropertyWindow_Item*>(Class->CreateObject());
		}
		return NULL;
	};

	for (INT I = 0; I < CustomPropertyClasses.Num(); ++I)
	{
		auto& Binding = CustomPropertyClasses(I);
		if (Key.Matches(Binding.PropertyPathName))
		{
			if (!Key.Allows(Binding)) return NULL;
			if (auto* Item = Resolve(Binding)) return Item;
		}
	}
	for (INT I = 0; I < CustomPropertyTypeClasses.Num(); ++I)
	{
		auto& Binding = CustomPropertyTypeClasses(I);
		if (Key.Matches(Binding.PropertyName, Binding.PropertyObjectClassPathName))
		{
			if (!Key.Allows(Binding)) return NULL;
			if (auto* Item = Resolve(Binding)) return Item;
		}
	}
	return NULL;
}

namespace UE3::RetailUnrealEd
{
UClass* StaticClassCustomPropertyItemBindings()
{
	return UCustomPropertyItemBindings::StaticClass();
}
}
