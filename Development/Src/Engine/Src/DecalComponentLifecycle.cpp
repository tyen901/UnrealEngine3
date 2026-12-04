#include "EnginePrivate.h"
#include "EngineDecalClasses.h"
#include "UnDecalRenderData.h"

void UDecalComponent::BeginDestroy()
{
	Super::BeginDestroy();
	ReleaseResources(FALSE);
	FreeStaticReceivers();
}

UBOOL UDecalComponent::IsReadyForFinishDestroy()
{
	return (!ReleaseResourcesFence || ReleaseResourcesFence->GetNumPendingFences() == 0) &&
		Super::IsReadyForFinishDestroy();
}

void UDecalComponent::FinishDestroy()
{
	for (INT Index = 0; Index < DecalReceivers.Num(); ++Index)
	{
		delete DecalReceivers(Index).RenderData;
	}
	DecalReceivers.Empty();
	delete ReleaseResourcesFence;
	ReleaseResourcesFence = NULL;
	Super::FinishDestroy();
}

void UDecalComponent::BeginPlay()
{
	Super::BeginPlay();
	if (bStaticDecal && GIsGame && !GIsUCC && DetailMode <= GSystemSettings.DetailMode)
	{
		if (StaticReceivers.Num())
		{
			AttachToStaticReceivers();
		}
		else
		{
			ComputeReceivers();
		}
#if !UE3_RETAIL_TD
		bHasBeenAttached = TRUE;
#endif
	}
}

#if UE3_RETAIL_TD
IMPLEMENT_CLASS(UDecalComponent);

void UDecalComponent::execResetToDefaults(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	ResetToDefaults();
}

UBOOL UDecalComponent::IsValidComponent() const
{
	return (!GEngine || IsEnabled()) && Super::IsValidComponent();
}

void UDecalComponent::UpdateTransform()
{
	UpdateOrthoPlanes();
	Super::UpdateTransform();
}

void UDecalComponent::PreSave()
{
	if (bStaticDecal && !GIsUCC)
	{
		FreeStaticReceivers();
		for (INT Index = 0; Index < DecalReceivers.Num(); ++Index)
		{
			const FDecalReceiver& Receiver = DecalReceivers(Index);
			if (Receiver.Component && Receiver.RenderData)
			{
				FStaticReceiverData* Cooked = new FStaticReceiverData;
				Cooked->Component = Receiver.Component;
				Cooked->Vertices = Receiver.RenderData->Vertices;
				Cooked->Indices = Receiver.RenderData->IndexBuffer.Indices;
				Cooked->NumTriangles = Receiver.RenderData->NumTriangles;
				Cooked->LightMap1D = Receiver.RenderData->LightMap1D;
				StaticReceivers.AddItem(Cooked);
			}
		}
		StaticReceivers.Shrink();
	}
}

void UDecalComponent::ResetToDefaults()
{
	if (IsTemplate())
	{
		return;
	}

	DetachFromAny();
	ReleaseResources(FALSE);
	FreeStaticReceivers();
	UDecalComponent* Defaults = GetArchetype<UDecalComponent>();
	for (UProperty* Property = GetClass()->PropertyLink; Property; Property = Property->PropertyLinkNext)
	{
		if (Property->PropertyFlags & (CPF_Native | CPF_DuplicateTransient | CPF_Component))
		{
			continue;
		}

		const UClass* OwnerClass = Property->GetOwnerClass();
		if (OwnerClass && OwnerClass->IsChildOf(UActorComponent::StaticClass()))
		{
			Property->CopyCompleteValue(reinterpret_cast<BYTE*>(this) + Property->Offset,
				reinterpret_cast<BYTE*>(Defaults) + Property->Offset, NULL, this);
		}
	}
}

#if WITH_EDITOR
void UDecalComponent::CheckForErrors()
{
	Super::CheckForErrors();
	const FString OwnerName = Owner ? Owner->GetName() : FString(GNone);
	if (!DecalMaterial)
	{
		GWarn->MapCheck_Add(MCTYPE_WARNING, Owner,
			*FString::Printf(TEXT("%s::%s : Decal's material is NULL"), *OwnerName, *GetName()),
			TEXT("DecalMaterialNull"));
	}
	else
	{
		UMaterial* Material = DecalMaterial->GetMaterial();
		if (Material && !Material->IsA(UDecalMaterial::StaticClass()))
		{
			GWarn->MapCheck_Add(MCTYPE_WARNING, Owner,
				*FString::Printf(TEXT("%s::%s : Decal's material is not a DecalMaterial"), *OwnerName, *GetName()),
				TEXT("DecalMaterialIsAMaterial"));
		}
	}
}
#endif

#if defined(UE3_RETAIL_NATIVE_LOOKUP)
#include "UnCoreNative.h"

static const Native* FindDecalComponentNative(const TCHAR* Name)
{
	static const Native ResetToDefaults = static_cast<Native>(&UDecalComponent::execResetToDefaults);
	return appStrcmp(Name, TEXT("intUDecalComponentexecResetToDefaults")) == 0 ? &ResetToDefaults : NULL;
}

void InitializeRetailDecalComponentRegistrant(INT& Lookup)
{
	UDecalComponent::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindDecalComponentNative);
}
#endif

#endif
