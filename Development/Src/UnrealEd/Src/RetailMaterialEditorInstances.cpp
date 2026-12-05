#include "RetailEditorFrame.h"
#include "RetailMaterialEditorInstances.h"

IMPLEMENT_CLASS(UMaterialEditorInstanceConstant);
IMPLEMENT_CLASS(UMaterialEditorInstanceTimeVarying);
static_assert(sizeof(UMaterialEditorInstanceConstant) == 0xb4);
static_assert(sizeof(UMaterialEditorInstanceTimeVarying) == 0xb4);
static_assert(offsetof(UMaterialEditorInstanceConstant, Parent) == 0x58);
static_assert(offsetof(UMaterialEditorInstanceTimeVarying, Parent) == 0x40);
static_assert(offsetof(UMaterialEditorInstanceConstant, SourceInstance) == 0xa4);
static_assert(offsetof(UMaterialEditorInstanceTimeVarying, SourceInstance) == 0xa4);

namespace UE3::RetailUnrealEd
{
UClass* StaticClassMaterialEditorInstanceConstant() { return UMaterialEditorInstanceConstant::StaticClass(); }
UClass* StaticClassMaterialEditorInstanceTimeVarying() { return UMaterialEditorInstanceTimeVarying::StaticClass(); }
}

namespace
{
template<class T> const T* FindParameter(const TArrayNoInit<T>& Values, FName Name)
{
	for (INT Index = 0; Index < Values.Num(); ++Index)
	{
		if (Values(Index).ParameterName == Name)
			return &Values(Index);
	}
	return NULL;
}

void CopyTiming(FEditorParameterValueOverTime& Editor, const FParameterValueOverTime& Source)
{
	Editor.bLoop = Source.bLoop;
	Editor.bAutoActivate = Source.bAutoActivate;
	Editor.CycleTime = Source.CycleTime;
	Editor.bNormalizeTime = Source.bNormalizeTime;
	Editor.OffsetTime = Source.OffsetTime;
	Editor.bOffsetFromEnd = Source.bOffsetFromEnd;
}

void CopyTiming(FParameterValueOverTime& Source, const FEditorParameterValueOverTime& Editor)
{
	Source.bLoop = Editor.bLoop;
	Source.bAutoActivate = Editor.bAutoActivate;
	Source.CycleTime = Editor.CycleTime;
	Source.bNormalizeTime = Editor.bNormalizeTime;
	Source.OffsetTime = Editor.OffsetTime;
	Source.bOffsetFromEnd = Editor.bOffsetFromEnd;
}

template<class Editor, class Runtime, class GetValue, class LoadValue>
void LoadParameters(TArrayNoInit<Editor>& Out, const TArrayNoInit<Runtime>& Existing,
	UMaterial* Root, UMaterialInterface* Parent, void (UMaterial::*Names)(TArray<FName>&, TArray<FGuid>&),
	GetValue ReadInherited, LoadValue ReadOverride)
{
	Out.Empty();
	if (!Root)
		return;
	TArray<FName> Keys;
	TArray<FGuid> Ids;
	(Root->*Names)(Keys, Ids);
	for (INT Index = 0; Index < Keys.Num(); ++Index)
	{
		Editor& Row = Out(Out.AddZeroed());
		Row.ParameterName = Keys(Index);
		Row.ExpressionId = Ids(Index);
		if (const Runtime* Value = FindParameter(Existing, Row.ParameterName))
		{
			Row.bOverride = TRUE;
			ReadOverride(Row, *Value);
		}
		else
		{
			ReadInherited(Row, Parent);
		}
	}
}

template<class Runtime, class Editor, class Copy>
void StoreParameters(TArrayNoInit<Runtime>& Out, const TArrayNoInit<Editor>& Values, Copy CopyValue)
{
	TArray<Runtime> NewValues;
	for (INT Index = 0; Index < Values.Num(); ++Index)
	{
		const Editor& Row = Values(Index);
		if (Row.bOverride)
		{
			Runtime& Item = NewValues(NewValues.AddZeroed());
			CopyValue(Item, Row, FindParameter(Out, Row.ParameterName));
			Item.ParameterName = Row.ParameterName;
			Item.ExpressionGUID = Row.ExpressionId;
		}
	}
	Out = NewValues;
}

template<class Editor> void LoadStaticParameters(Editor& Object, FStaticParameterSet& Parameters)
{
	Object.StaticSwitchParameterValues.Empty(Parameters.StaticSwitchParameters.Num());
	for (INT Index = 0; Index < Parameters.StaticSwitchParameters.Num(); ++Index)
	{
		const FStaticSwitchParameter& Value = Parameters.StaticSwitchParameters(Index);
		auto& Row = Object.StaticSwitchParameterValues(Object.StaticSwitchParameterValues.AddZeroed());
		Row.ParameterName = Value.ParameterName;
		Row.ExpressionId = Value.ExpressionGUID;
		Row.bOverride = Value.bOverride;
		Row.ParameterValue = Value.Value;
	}

	Object.StaticComponentMaskParameterValues.Empty(Parameters.StaticComponentMaskParameters.Num());
	for (INT Index = 0; Index < Parameters.StaticComponentMaskParameters.Num(); ++Index)
	{
		const FStaticComponentMaskParameter& Value = Parameters.StaticComponentMaskParameters(Index);
		auto& Row = Object.StaticComponentMaskParameterValues(Object.StaticComponentMaskParameterValues.AddZeroed());
		Row.ParameterName = Value.ParameterName;
		Row.ExpressionId = Value.ExpressionGUID;
		Row.bOverride = Value.bOverride;
		Row.ParameterValue.R = Value.R;
		Row.ParameterValue.G = Value.G;
		Row.ParameterValue.B = Value.B;
		Row.ParameterValue.A = Value.A;
	}
}

template<class Editor> void StoreStaticParameters(Editor& Object)
{
	FStaticParameterSet Parameters;
	for (INT Index = 0; Index < Object.StaticSwitchParameterValues.Num(); ++Index)
	{
		const auto& Row = Object.StaticSwitchParameterValues(Index);
		Parameters.StaticSwitchParameters.AddItem(
			FStaticSwitchParameter(Row.ParameterName, Row.ParameterValue, Row.bOverride, Row.ExpressionId));
	}
	for (INT Index = 0; Index < Object.StaticComponentMaskParameterValues.Num(); ++Index)
	{
		const auto& Row = Object.StaticComponentMaskParameterValues(Index);
		const auto& Mask = Row.ParameterValue;
		Parameters.StaticComponentMaskParameters.AddItem(FStaticComponentMaskParameter(
			Row.ParameterName, Mask.R, Mask.G, Mask.B, Mask.A, Row.bOverride, Row.ExpressionId));
	}
	Object.SourceInstance->SetStaticParameterValues(&Parameters);
}

template<class Editor> void CopyInstanceSettings(Editor& Object, const UMaterialInstance& Source)
{
	Object.PhysMaterial = Source.PhysMaterial;
	Object.Parent = Source.Parent;
	Object.BakerColorOverride = Source.BakerColorOverride;
	Object.BakerBleedBounceAmountOverride = Source.BakerBleedBounceAmountOverride;
	Object.BakerBleedEmissiveAmountOverride = Source.BakerBleedEmissiveAmountOverride;
	Object.BakerAlphaOverride = Source.BakerAlphaOverride;
	Object.BakerAlphaTextureOverride = Source.BakerAlphaTextureOverride;
	Object.BakerColor = Source.BakerColor;
	Object.BakerBleedBounceAmount = Source.BakerBleedBounceAmount;
	Object.BakerBleedEmissiveAmount = Source.BakerBleedEmissiveAmount;
	Object.BakerAlpha = Source.BakerAlpha;
	Object.BakerAlphaTexture = Source.BakerAlphaTexture;
}

template<class Editor> void CopyInstanceSettings(UMaterialInstance& Source, const Editor& Object)
{
	Source.PhysMaterial = Object.PhysMaterial;
	Source.BakerColorOverride = Object.BakerColorOverride;
	Source.BakerBleedBounceAmountOverride = Object.BakerBleedBounceAmountOverride;
	Source.BakerBleedEmissiveAmountOverride = Object.BakerBleedEmissiveAmountOverride;
	Source.BakerAlphaOverride = Object.BakerAlphaOverride;
	Source.BakerAlphaTextureOverride = Object.BakerAlphaTextureOverride;
	Source.BakerColor = Object.BakerColor;
	Source.BakerBleedBounceAmount = Object.BakerBleedBounceAmount;
	Source.BakerBleedEmissiveAmount = Object.BakerBleedEmissiveAmount;
	Source.BakerAlpha = Object.BakerAlpha;
	Source.BakerAlphaTexture = Object.BakerAlphaTexture;
}

void UpdateVisibleExpressions(UMaterial* Root, FStaticParameterSet& StaticParameters, TArrayNoInit<FGuid>& Visible)
{
	Visible.Empty();
	if (!Root)
		return;
	TArray<UMaterialExpression*> Expressions;
	Root->GetAllReferencedExpressions(Expressions, &StaticParameters);
	for (INT Index = 0; Index < Expressions.Num(); ++Index)
	{
		UMaterialExpression* Expression = Expressions(Index);
		if (const auto* Parameter = Cast<UMaterialExpressionParameter>(Expression))
			Visible.AddUniqueItem(Parameter->ExpressionGUID);
		else if (const auto* Parameter = Cast<UMaterialExpressionTextureSampleParameter>(Expression))
			Visible.AddUniqueItem(Parameter->ExpressionGUID);
		else if (const auto* Parameter = Cast<UMaterialExpressionFontSampleParameter>(Expression))
			Visible.AddUniqueItem(Parameter->ExpressionGUID);
	}
}
}

void UMaterialEditorInstanceConstant::SetSourceInstance(UMaterialInstanceConstant* Instance)
{
	SourceInstance = Instance;
	CopyInstanceSettings(*this, *Instance);
	RegenerateArrays();
}

void UMaterialEditorInstanceConstant::RegenerateArrays()
{
	UMaterial* Root = Parent ? Parent->GetMaterial() : NULL;
	LoadParameters(VectorParameterValues, SourceInstance->VectorParameterValues, Root, Parent, &UMaterial::GetAllVectorParameterNames,
		[](auto& Row, UMaterialInterface* Parent) { Parent->GetVectorParameterValue(Row.ParameterName, Row.ParameterValue); },
		[](auto& Row, const auto& Value) { Row.ParameterValue = Value.ParameterValue; });
	LoadParameters(ScalarParameterValues, SourceInstance->ScalarParameterValues, Root, Parent, &UMaterial::GetAllScalarParameterNames,
		[](auto& Row, UMaterialInterface* Parent) { Parent->GetScalarParameterValue(Row.ParameterName, Row.ParameterValue); },
		[](auto& Row, const auto& Value) { Row.ParameterValue = Value.ParameterValue; });
	LoadParameters(TextureParameterValues, SourceInstance->TextureParameterValues, Root, Parent, &UMaterial::GetAllTextureParameterNames,
		[](auto& Row, UMaterialInterface* Parent) { Parent->GetTextureParameterValue(Row.ParameterName, Row.ParameterValue); },
		[](auto& Row, const auto& Value) { Row.ParameterValue = Value.ParameterValue; });
	LoadParameters(FontParameterValues, SourceInstance->FontParameterValues, Root, Parent, &UMaterial::GetAllFontParameterNames,
		[](auto& Row, UMaterialInterface* Parent) { Parent->GetFontParameterValue(Row.ParameterName, Row.FontValue, Row.FontPage); },
		[](auto& Row, const auto& Value) { Row.FontValue = Value.FontValue; Row.FontPage = Value.FontPage; });
	FStaticParameterSet StaticParameters;
	SourceInstance->GetStaticParameterValues(&StaticParameters);
	LoadStaticParameters(*this, StaticParameters);
	UpdateVisibleExpressions(Root, StaticParameters, VisibleExpressions);
}

void UMaterialEditorInstanceConstant::CopyToSourceInstance()
{
	StoreParameters(SourceInstance->VectorParameterValues, VectorParameterValues,
		[](auto& Value, const auto& Row, const auto*) { Value.ParameterValue = Row.ParameterValue; });
	StoreParameters(SourceInstance->ScalarParameterValues, ScalarParameterValues,
		[](auto& Value, const auto& Row, const auto*) { Value.ParameterValue = Row.ParameterValue; });
	StoreParameters(SourceInstance->TextureParameterValues, TextureParameterValues,
		[](auto& Value, const auto& Row, const auto*) { Value.ParameterValue = Row.ParameterValue; });
	StoreParameters(SourceInstance->FontParameterValues, FontParameterValues,
		[](auto& Value, const auto& Row, const auto*) { Value.FontValue = Row.FontValue; Value.FontPage = Row.FontPage; });
	CopyInstanceSettings(*SourceInstance, *this);
	StoreStaticParameters(*this);
	SourceInstance->MarkPackageDirty();
	SourceInstance->PostEditChange();
}

void UMaterialEditorInstanceConstant::PostEditChangeProperty(FPropertyChangedEvent& Event)
{
	if (SourceInstance)
	{
		SourceInstance->Modify();
		if (Parent != SourceInstance->Parent)
		{
			if (Parent && Parent->IsDependent(SourceInstance))
				Parent = SourceInstance->Parent;
			else
				SourceInstance->SetParent(Parent);
			RegenerateArrays();
		}
		CopyToSourceInstance();
		FStaticParameterSet StaticParameters;
		SourceInstance->GetStaticParameterValues(&StaticParameters);
		UpdateVisibleExpressions(Parent ? Parent->GetMaterial() : NULL, StaticParameters, VisibleExpressions);
	}
	Super::PostEditChangeProperty(Event);
}

void UMaterialEditorInstanceTimeVarying::SetSourceInstance(UMaterialInstanceTimeVarying* Instance)
{
	SourceInstance = Instance;
	CopyInstanceSettings(*this, *Instance);
	bAutoActivateAll = Instance->bAutoActivateAll;
	RegenerateArrays();
}

void UMaterialEditorInstanceTimeVarying::RegenerateArrays()
{
	UMaterial* Root = Parent ? Parent->GetMaterial() : NULL;
	LoadParameters(VectorParameterValues, SourceInstance->VectorParameterValues, Root, Parent, &UMaterial::GetAllVectorParameterNames,
		[](auto& Row, UMaterialInterface* Parent) { Parent->GetVectorParameterValue(Row.ParameterName, Row.ParameterValue); Row.CycleTime = 1.f; Parent->GetVectorCurveParameterValue(Row.ParameterName, Row.ParameterValueCurve); },
		[](auto& Row, const auto& Value) { Row.ParameterValue = Value.ParameterValue; CopyTiming(Row, Value); Row.ParameterValueCurve = Value.ParameterValueCurve; });
	LoadParameters(ScalarParameterValues, SourceInstance->ScalarParameterValues, Root, Parent, &UMaterial::GetAllScalarParameterNames,
		[](auto& Row, UMaterialInterface* Parent) { Parent->GetScalarParameterValue(Row.ParameterName, Row.ParameterValue); Row.CycleTime = 1.f; Parent->GetScalarCurveParameterValue(Row.ParameterName, Row.ParameterValueCurve); },
		[](auto& Row, const auto& Value) { Row.ParameterValue = Value.ParameterValue; CopyTiming(Row, Value); Row.ParameterValueCurve = Value.ParameterValueCurve; });
	LoadParameters(TextureParameterValues, SourceInstance->TextureParameterValues, Root, Parent, &UMaterial::GetAllTextureParameterNames,
		[](auto& Row, UMaterialInterface* Parent) { Parent->GetTextureParameterValue(Row.ParameterName, Row.ParameterValue); Row.CycleTime = 1.f; },
		[](auto& Row, const auto& Value) { Row.ParameterValue = Value.ParameterValue; CopyTiming(Row, Value); });
	LoadParameters(FontParameterValues, SourceInstance->FontParameterValues, Root, Parent, &UMaterial::GetAllFontParameterNames,
		[](auto& Row, UMaterialInterface* Parent) { Parent->GetFontParameterValue(Row.ParameterName, Row.FontValue, Row.FontPage); Row.CycleTime = 1.f; },
		[](auto& Row, const auto& Value) { Row.FontValue = Value.FontValue; Row.FontPage = Value.FontPage; CopyTiming(Row, Value); });
	FStaticParameterSet StaticParameters;
	SourceInstance->GetStaticParameterValues(&StaticParameters);
	LoadStaticParameters(*this, StaticParameters);
	UpdateVisibleExpressions(Root, StaticParameters, VisibleExpressions);
}

void UMaterialEditorInstanceTimeVarying::CopyToSourceInstance()
{
	StoreParameters(SourceInstance->VectorParameterValues, VectorParameterValues,
		[](auto& Value, const auto& Row, const auto* Prior) { Value.ParameterValue = Row.ParameterValue; Value.ParameterValueCurve = Row.ParameterValueCurve; CopyTiming(Value, Row); Value.StartTime = Prior ? Prior->StartTime : -1.f; });
	StoreParameters(SourceInstance->ScalarParameterValues, ScalarParameterValues,
		[](auto& Value, const auto& Row, const auto* Prior) { Value.ParameterValue = Row.ParameterValue; Value.ParameterValueCurve = Row.ParameterValueCurve; CopyTiming(Value, Row); Value.StartTime = Prior ? Prior->StartTime : -1.f; });
	StoreParameters(SourceInstance->TextureParameterValues, TextureParameterValues,
		[](auto& Value, const auto& Row, const auto* Prior) { Value.ParameterValue = Row.ParameterValue; CopyTiming(Value, Row); Value.StartTime = Prior ? Prior->StartTime : -1.f; });
	StoreParameters(SourceInstance->FontParameterValues, FontParameterValues,
		[](auto& Value, const auto& Row, const auto* Prior) { Value.FontValue = Row.FontValue; Value.FontPage = Row.FontPage; CopyTiming(Value, Row); Value.StartTime = Prior ? Prior->StartTime : -1.f; });
	SourceInstance->bAutoActivateAll = bAutoActivateAll;
	CopyInstanceSettings(*SourceInstance, *this);
	StoreStaticParameters(*this);
	SourceInstance->MarkPackageDirty();
	SourceInstance->PostEditChange();
}

void UMaterialEditorInstanceTimeVarying::PostEditChangeProperty(FPropertyChangedEvent& Event)
{
	if (SourceInstance)
	{
		SourceInstance->Modify();
		if (Parent != SourceInstance->Parent)
		{
			if (Parent && Parent->IsDependent(SourceInstance))
				Parent = SourceInstance->Parent;
			else
				SourceInstance->SetParent(Parent);
			RegenerateArrays();
		}
		CopyToSourceInstance();
		FStaticParameterSet StaticParameters;
		SourceInstance->GetStaticParameterValues(&StaticParameters);
		UpdateVisibleExpressions(Parent ? Parent->GetMaterial() : NULL, StaticParameters, VisibleExpressions);
	}
	Super::PostEditChangeProperty(Event);
}
