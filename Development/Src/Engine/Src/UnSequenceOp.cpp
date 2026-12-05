#include "EnginePrivate.h"
#include "EngineSequenceClassesProfile.h"
#include "UnLinkedObjDrawUtils.h"

#if _WINDOWS && !PLATFORM_64BITS
static_assert(sizeof(FSeqOpInputLink) == 0x20);
static_assert(sizeof(FSeqOpOutputLink) == 0x2c);
static_assert(sizeof(FSeqVarLink) == 0x40);
static_assert(sizeof(FSeqEventLink) == 0x24);
static_assert(sizeof(USequenceObject) == 0x84);
static_assert(sizeof(USequenceOp) == 0xc4);
static_assert(sizeof(USequenceAction) == 0xdc);
static_assert(sizeof(USeqAct_PlayFaceFXAnim) == 0xf8);
#endif

#if UE3_RETAIL_NATIVE_LOOKUP

#include "UnCoreNative.h"
#include "UnSequenceQueries.inl"
#include "UnSequenceEditing.inl"
#include "UnPrefabSequenceLinks.inl"

IMPLEMENT_CLASS(USequenceOp);

void USequenceOp::CheckForErrors()
{
	const USequenceOp* DefaultOp = GetArchetype<USequenceOp>();
	for (INT Index = 0; Index < VariableLinks.Num(); ++Index)
	{
		FSeqVarLink& Link = VariableLinks(Index);
		for (INT Variable = Link.LinkedVariables.Num() - 1; Variable >= 0; --Variable)
		{
			if (!Link.LinkedVariables(Variable))
			{
				Modify(FALSE);
				Link.LinkedVariables.Remove(Variable);
			}
		}

		if (Link.PropertyName == NAME_None && Index < DefaultOp->VariableLinks.Num())
		{
			const FSeqVarLink& DefaultLink = DefaultOp->VariableLinks(Index);
			if (Link.LinkDesc == DefaultLink.LinkDesc && DefaultLink.PropertyName != NAME_None)
			{
				Modify(FALSE);
				Link.PropertyName = DefaultLink.PropertyName;
			}
		}
	}

	for (INT Index = 0; Index < OutputLinks.Num(); ++Index)
	{
		FSeqOpOutputLink& Link = OutputLinks(Index);
		for (INT Output = Link.Links.Num() - 1; Output >= 0; --Output)
		{
			if (!Link.Links(Output).LinkedOp)
			{
				Modify(FALSE);
				Link.Links.Remove(Output);
			}
		}
	}
}

namespace
{
const Native* FindSequenceOpNative(const TCHAR* Name)
{
	static const struct
	{
		const TCHAR* Name;
		Native Function;
	} Entries[] =
	{
		{ TEXT("intUSequenceOpexecPublishLinkedVariableValues"), static_cast<Native>(&USequenceOp::execPublishLinkedVariableValues) },
		{ TEXT("intUSequenceOpexecPopulateLinkedVariableValues"), static_cast<Native>(&USequenceOp::execPopulateLinkedVariableValues) },
		{ TEXT("intUSequenceOpexecLinkedVariables"), static_cast<Native>(&USequenceOp::execLinkedVariables) },
		{ TEXT("intUSequenceOpexecGetBoolVars"), static_cast<Native>(&USequenceOp::execGetBoolVars) },
		{ TEXT("intUSequenceOpexecGetObjectVars"), static_cast<Native>(&USequenceOp::execGetObjectVars) },
		{ TEXT("intUSequenceOpexecGetLinkedObjects"), static_cast<Native>(&USequenceOp::execGetLinkedObjects) },
		{ TEXT("intUSequenceOpexecHasLinkedOps"), static_cast<Native>(&USequenceOp::execHasLinkedOps) },
	};
	for (INT Index = 0; Index < ARRAY_COUNT(Entries); ++Index)
	{
		if (appStrcmp(Name, Entries[Index].Name) == 0)
		{
			return &Entries[Index].Function;
		}
	}
	return NULL;
}
}

void InitializeRetailSequenceOpRegistrant(INT& Lookup)
{
	USequenceOp::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindSequenceOpNative);
}

void USequenceOp::PostLoad()
{
	Super::PostLoad();
}

#endif

namespace
{
USequenceVariable* FirstLinkedVariable(const FSeqVarLink& Link)
{
	for (INT Index = 0; Index < Link.LinkedVariables.Num(); ++Index)
	{
		if (USequenceVariable* Variable = Link.LinkedVariables(Index))
		{
			return Variable;
		}
	}
	return NULL;
}

UProperty* GetLinkedProperty(USequenceOp& Op, FSeqVarLink& Link)
{
	if (Link.CachedProperty == NULL)
	{
		Link.CachedProperty = FindField<UProperty>(Op.GetClass(), Link.PropertyName);
	}
	return Link.CachedProperty;
}
}

void USequenceOp::InitializeLinkedVariableValues()
{
}

UBOOL USequenceOp::UpdateOp(FLOAT DeltaTime)
{
	return TRUE;
}

void USequenceOp::Activated()
{
}

void USequenceOp::OnReceivedImpulse(USequenceOp* ActivatorOp, INT InputLinkIndex)
{
	if (ActivatorOp)
	{
		PlayerIndex = ActivatorOp->PlayerIndex;
	}
}

void USequenceOp::DeActivated()
{
	if (bAutoActivateOutputLinks)
	{
		for (INT Index = 0; Index < OutputLinks.Num(); ++Index)
		{
			OutputLinks(Index).ActivateOutputLink();
		}
	}
}

void USequenceOp::PublishLinkedVariableValues()
{
	for (INT Index = 0; Index < VariableLinks.Num(); ++Index)
	{
		FSeqVarLink& Link = VariableLinks(Index);
		if (Link.PropertyName == NAME_None || Link.LinkedVariables.Num() == 0)
		{
			continue;
		}
		if (UProperty* Property = GetLinkedProperty(*this, Link))
		{
			if (USequenceVariable* Variable = FirstLinkedVariable(Link))
			{
				Variable->PublishValue(this, Property, Link);
			}
		}
	}
}

void USequenceOp::PopulateLinkedVariableValues()
{
	for (INT Index = 0; Index < VariableLinks.Num(); ++Index)
	{
		FSeqVarLink& Link = VariableLinks(Index);
		if (Link.LinkedVariables.Num() == 0)
		{
			continue;
		}
		if (Link.PropertyName != NAME_None)
		{
			if (UProperty* Property = GetLinkedProperty(*this, Link))
			{
				if (USequenceVariable* Variable = FirstLinkedVariable(Link))
				{
					Variable->PopulateValue(this, Property, Link);
				}
			}
		}
		for (INT VariableIndex = 0; VariableIndex < Link.LinkedVariables.Num(); ++VariableIndex)
		{
			if (USequenceVariable* Variable = Link.LinkedVariables(VariableIndex))
			{
				Variable->PostPopulateValue(this, Link);
			}
		}
	}
}
