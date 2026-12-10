/*=============================================================================
	MaterialExpressionCore.cpp - Material expression base and value parameters.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "EngineMaterialClasses.h"
#if UE3_RETAIL_TD
#include "RetailAuthoringShaders.h"
#endif

IMPLEMENT_CLASS(UMaterialExpression);
IMPLEMENT_CLASS(UMaterialExpressionParameter);
IMPLEMENT_CLASS(UMaterialExpressionScalarParameter);
IMPLEMENT_CLASS(UMaterialExpressionStaticSwitchParameter);
IMPLEMENT_CLASS(UMaterialExpressionStaticComponentMaskParameter);
IMPLEMENT_CLASS(UMaterialExpressionVectorParameter);

#if UE3_RETAIL_TD
static_assert(sizeof(UMaterialExpression) == 0x58);
static_assert(__builtin_offsetof(UMaterialExpression, EditorX) == 0x3c);
static_assert(__builtin_offsetof(UMaterialExpression, EditorY) == 0x40);
static_assert(__builtin_offsetof(UMaterialExpression, Compound) == 0x48);
static_assert(__builtin_offsetof(UMaterialExpression, Desc) == 0x4c);
static_assert(sizeof(FExpressionInput) == 0x1c);
static_assert(sizeof(FExpressionOutput) == 0x20);
static_assert(sizeof(UMaterialExpressionParameter) == 0x70);
static_assert(__builtin_offsetof(UMaterialExpressionParameter, ParameterName) == 0x58);
static_assert(__builtin_offsetof(UMaterialExpressionParameter, ExpressionGUID) == 0x60);
static_assert(sizeof(UMaterialExpressionScalarParameter) == 0x74);
static_assert(sizeof(UMaterialExpressionVectorParameter) == 0x80);
static_assert(sizeof(UMaterialExpressionStaticSwitchParameter) == 0xb0);
static_assert(__builtin_offsetof(UMaterialExpressionStaticSwitchParameter, A) == 0x74);
static_assert(__builtin_offsetof(UMaterialExpressionStaticSwitchParameter, B) == 0x90);
static_assert(__builtin_offsetof(UMaterialExpressionStaticSwitchParameter, InstanceOverride) == 0xac);
static_assert(sizeof(UMaterialExpressionStaticComponentMaskParameter) == 0x94);
static_assert(__builtin_offsetof(UMaterialExpressionStaticComponentMaskParameter, Input) == 0x70);
static_assert(__builtin_offsetof(UMaterialExpressionStaticComponentMaskParameter, InstanceOverride) == 0x90);
static_assert(__builtin_offsetof(UMaterialExpressionScalarParameter, DefaultValue) == 0x70);
static_assert(__builtin_offsetof(UMaterialExpressionVectorParameter, DefaultValue) == 0x70);
#endif

#if !UE3_RETAIL_TD
void UMaterialExpression::PostLoad()
{
	Super::PostLoad();

	if (!Material && GetOuter()->IsA(UMaterial::StaticClass()))
	{
		Material = CastChecked<UMaterial>(GetOuter());
	}

	if (!Function && GetOuter()->IsA(UMaterialFunction::StaticClass()))
	{
		Function = CastChecked<UMaterialFunction>(GetOuter());
	}
}
#endif

//
//	UMaterialExpression::PostEditChange
//

void UMaterialExpression::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
#if UE3_RETAIL_TD
	Super::PostEditChangeProperty(PropertyChangedEvent);
	UObject* Outer = GetOuter();
	Outer->PreEditChange(NULL);
	Outer->PostEditChange();
#else
	Super::PostEditChangeProperty(PropertyChangedEvent);

#if !CONSOLE
	if (!GIsImportingT3D && !GIsTransacting)
#endif
	{
		// Don't recompile the outer material if we are in the middle of a transaction
		// as there may be many expressions in the transaction buffer and we would just be recompiling over and over again.
		if (Material)
		{
			Material->PreEditChange(NULL);
			Material->PostEditChange();
		}
		else if (Function)
		{
			Function->PreEditChange(NULL);
			Function->PostEditChange();
		}
	}

	UProperty* PropertyThatChanged = PropertyChangedEvent.Property;
	if( PropertyThatChanged != NULL )
	{
		// Update the preview for this node if we adjusted a property
		bNeedToUpdatePreview = TRUE;
	}
#endif
}

//
//	UMaterialExpression::GetOutputs
//

#if UE3_RETAIL_TD
void UMaterialExpression::GetOutputs(TArray<FExpressionOutput>& OutOutputs) const
{
	OutOutputs.AddItem(FExpressionOutput());
}
#else
TArray<FExpressionOutput>& UMaterialExpression::GetOutputs()
{
	return Outputs;
}
#endif

#if UE3_RETAIL_TD
namespace
{
const UScriptStruct* GetExpressionInputStruct()
{
	return FindField<UScriptStruct>(UMaterialExpression::StaticClass(), TEXT("ExpressionInput"));
}

const UStructProperty* FindExpressionInput(const UStruct* ExpressionClass, INT Index)
{
	const UScriptStruct* InputStruct = GetExpressionInputStruct();
	for (TFieldIterator<UStructProperty> It(ExpressionClass); It; ++It)
	{
		if (It->Struct == InputStruct && Index-- == 0)
		{
			return *It;
		}
	}
	return NULL;
}
}

const TArray<FExpressionInput*> UMaterialExpression::GetInputs()
{
	TArray<FExpressionInput*> Inputs;
	const UScriptStruct* InputStruct = GetExpressionInputStruct();
	for (TFieldIterator<UStructProperty> It(GetClass()); It; ++It)
	{
		if (It->Struct == InputStruct)
		{
			Inputs.AddItem(reinterpret_cast<FExpressionInput*>(reinterpret_cast<BYTE*>(this) + It->Offset));
		}
	}
	return Inputs;
}

FExpressionInput* UMaterialExpression::GetInput(INT InputIndex)
{
	const UStructProperty* Property = FindExpressionInput(GetClass(), InputIndex);
	return Property ? reinterpret_cast<FExpressionInput*>(reinterpret_cast<BYTE*>(this) + Property->Offset) : NULL;
}

FString UMaterialExpression::GetInputName(INT InputIndex) const
{
	const UStructProperty* Property = FindExpressionInput(GetClass(), InputIndex);
	return Property ? Property->GetName() : FString();
}
#else
//
//	UMaterialExpression::GetInputs
//
const TArray<FExpressionInput*> UMaterialExpression::GetInputs()
{
	TArray<FExpressionInput*> Result;
	for( TFieldIterator<UStructProperty> InputIt(GetClass()) ; InputIt ; ++InputIt )
	{
		UStructProperty* StructProp = *InputIt;
		if( StructProp->Struct->GetFName() == NAME_ExpressionInput )
		{
			FExpressionInput* Input = (FExpressionInput*)((BYTE*)this + StructProp->Offset);
			Result.AddItem(Input);
		}
	}
	return Result;
}

//
//	UMaterialExpression::GetInput
//

FExpressionInput* UMaterialExpression::GetInput(INT InputIndex)
{
	INT Index = 0;
	for( TFieldIterator<UStructProperty> InputIt(GetClass()) ; InputIt ; ++InputIt )
	{
		UStructProperty* StructProp = *InputIt;
		if( StructProp->Struct->GetFName() == NAME_ExpressionInput )
		{
			FExpressionInput* Input = (FExpressionInput*)((BYTE*)this + StructProp->Offset);
			if( Index == InputIndex )
			{
				return Input;
			}
			Index++;
		}
	}

	return NULL;
}

//
//	UMaterialExpression::GetInputName
//

FString UMaterialExpression::GetInputName(INT InputIndex) const
{
	INT Index = 0;
	for( TFieldIterator<UStructProperty> InputIt(GetClass()) ; InputIt ; ++InputIt )
	{
		UStructProperty* StructProp = *InputIt;
		if( StructProp->Struct->GetFName() == NAME_ExpressionInput )
		{
			FExpressionInput* Input = (FExpressionInput*)((BYTE*)this + StructProp->Offset);
			if( Index == InputIndex )
			{
				return (Input->InputName.Len() > 0) ? Input->InputName : StructProp->GetFName().ToString();
			}
			Index++;
		}
	}
	return TEXT("");
}

#endif

//
//	UMaterialExpression::GetWidth
//

INT UMaterialExpression::GetWidth() const
{
	return ME_STD_THUMBNAIL_SZ+(ME_STD_BORDER*2);
}

//
//	UMaterialExpression::GetHeight
//

INT UMaterialExpression::GetHeight() const
{
#if UE3_RETAIL_TD
	TArray<FExpressionOutput> Outputs;
	GetOutputs(Outputs);
#endif
	return Max(ME_CAPTION_HEIGHT + Outputs.Num() * ME_STD_TAB_HEIGHT,
		ME_CAPTION_HEIGHT + ME_STD_THUMBNAIL_SZ + ME_STD_BORDER * 2);
}

//
//	UMaterialExpression::UsesLeftGutter
//

UBOOL UMaterialExpression::UsesLeftGutter() const
{
	return 0;
}

//
//	UMaterialExpression::UsesRightGutter
//

UBOOL UMaterialExpression::UsesRightGutter() const
{
	return 0;
}

//
//	UMaterialExpression::GetCaption
//

FString UMaterialExpression::GetCaption() const
{
	return TEXT("Expression");
}

#if !UE3_RETAIL_TD
void UMaterialExpression::GetConnectorToolTip(INT InputIndex, INT OutputIndex, TArray<FString>& OutToolTip)
{
	if (InputIndex != INDEX_NONE)
	{
		const TArray<FExpressionInput*> Inputs = GetInputs();

		INT Index = 0;
		for( TFieldIterator<UStructProperty> InputIt(GetClass()) ; InputIt ; ++InputIt )
		{
			UStructProperty* StructProp = *InputIt;
			if( StructProp->Struct->GetFName() == NAME_ExpressionInput )
			{
				FExpressionInput* Input = (FExpressionInput*)((BYTE*)this + StructProp->Offset);
				if( Index == InputIndex && StructProp->HasMetaData(TEXT("tooltip")) )
				{
					// Set the tooltip from the .uc comments
					// Note: This won't actually work in the material editor yet because the script compiler only generates tooltip metadata
					// For CF_Edit properties, which material inputs are not
					ConvertToMultilineToolTip(StructProp->GetMetaData(TEXT("tooltip")), 40, OutToolTip);
					break;
				}
				Index++;
			}
		}
	}
}
#endif

INT UMaterialExpression::CompilerError(FMaterialCompiler* Compiler, const TCHAR* pcMessage)
{
	return Compiler->Errorf(TEXT("%s> %s"), Desc.Len() > 0 ? *Desc : *GetCaption(), pcMessage);
}

#if !UE3_RETAIL_TD
void UMaterialExpression::Serialize(FArchive& Ar)
{
	Super::Serialize(Ar);

#if WITH_EDITORONLY_DATA
	if ( Ar.Ver() < VER_DEPRECATED_EDITOR_POSITION )
	{
		MaterialExpressionEditorX = EditorX_DEPRECATED;
		MaterialExpressionEditorY = EditorY_DEPRECATED;
	}
#endif // WITH_EDITORONLY_DATA

	if (GetOuter() && GetOuter()->IsA(UMaterial::StaticClass()) && Cast<UMaterial>(GetOuter())->IsFallbackMaterial())
	{
		// Allow legacy fallback materials and their expressions to be garbage collected
		ClearFlags(RF_Standalone);
		// Objects in startup packages will be part of the root set
		RemoveFromRoot();
	}
}
#endif

/**
* MatchesSearchQuery: Check this expression to see if it matches the search query
* @param SearchQuery - User's search query (never blank)
* @return TRUE if the expression matches the search query
*/
#if !UE3_RETAIL_TD
UBOOL UMaterialExpression::MatchesSearchQuery( const TCHAR* SearchQuery )
{
	if (appStristr(SearchQuery, TEXT("NAME=")) != NULL)
	{
		FString SearchString(SearchQuery);
		SearchString = SearchString.Right(SearchString.Len() - 6);
		return (GetName().InStr(SearchString, FALSE, TRUE) != INDEX_NONE);
	}
	return Desc.InStr(SearchQuery, FALSE, TRUE) != -1;
}
#endif

/** Called before applying a transaction to the object.  Default implementation simply calls PreEditChange. */
#if !UE3_RETAIL_TD
void UMaterialExpression::PreEditUndo()
{
	Super::PreEditUndo();
}
#endif

/** Called after applying a transaction to the object.  Default implementation simply calls PostEditChange. */
#if !UE3_RETAIL_TD
void UMaterialExpression::PostEditUndo()
{
	Super::PostEditUndo();

	GCallbackEvent->Send(CALLBACK_Undo, this);	// WxMaterialEditor needs this to detect changes when the window doesn't have focus
}
#endif

/**
 * Generates a GUID for this expression if one doesn't already exist.
 *
 * @param bForceGeneration	Whether we should generate a GUID even if it is already valid.
 */
void UMaterialExpressionParameter::ConditionallyGenerateGUID(UBOOL bForceGeneration)
{
	// If we are in the editor, and we don't have a valid GUID yet, generate one.
	if(GIsEditor && !GIsGame)
	{
		if(bForceGeneration || ExpressionGUID.IsValid()==FALSE)
		{
			ExpressionGUID = appCreateGuid();
			MarkPackageDirty();
		}
	}
}

/** Tries to generate a GUID. */
void UMaterialExpressionParameter::PostLoad()
{
	Super::PostLoad();

	ConditionallyGenerateGUID(FALSE);
}

/** Tries to generate a GUID. */
void UMaterialExpressionParameter::PostDuplicate()
{
#if !UE3_RETAIL_TD
	Super::PostDuplicate();
#endif

	// We do not force a guid regen here because this function is used when the Material Editor makes a copy of a material to edit.
	// If we forced a GUID regen, it would cause all of the guids for a material to change everytime a material was edited.
	ConditionallyGenerateGUID(FALSE);
}

/** Tries to generate a GUID. */
void UMaterialExpressionParameter::PostEditImport()
{
#if !UE3_RETAIL_TD
	Super::PostEditImport();
#endif

#if UE3_RETAIL_TD
	// Archive reconstruction retains authored parameter identities; editor paste still creates new ones.
	ConditionallyGenerateGUID(!GAuthoringMaterialResources);
#else
	ConditionallyGenerateGUID(TRUE);
#endif
}

/**
* MatchesSearchQuery: Check this expression to see if it matches the search query
* @param SearchQuery - User's search query (never blank)
* @return TRUE if the expression matches the search query
*/
#if !UE3_RETAIL_TD
UBOOL UMaterialExpressionParameter::MatchesSearchQuery( const TCHAR* SearchQuery )
{
	if( ParameterName.ToString().InStr(SearchQuery, FALSE, TRUE) != -1 )
	{
		return TRUE;
	}

	return Super::MatchesSearchQuery(SearchQuery);
}
#endif

void UMaterialExpressionParameter::GetAllParameterNames(TArray<FName> &OutParameterNames, TArray<FGuid> &OutParameterIds)
{
	INT CurrentSize = OutParameterNames.Num();
	OutParameterNames.AddUniqueItem(ParameterName);

	if(CurrentSize != OutParameterNames.Num())
	{
		OutParameterIds.AddItem(ExpressionGUID);
	}
}

//
//	UMaterialExpressionVectorParameter::Compile
//

INT UMaterialExpressionVectorParameter::Compile(FMaterialCompiler* Compiler, INT OutputIndex)
{
	return Compiler->VectorParameter(ParameterName,DefaultValue);
}

#if UE3_RETAIL_TD
void UMaterialExpressionVectorParameter::GetOutputs(TArray<FExpressionOutput>& OutOutputs) const
{
	OutOutputs.AddItem(FExpressionOutput(TRUE, TRUE, TRUE, TRUE, FALSE));
	OutOutputs.AddItem(FExpressionOutput(TRUE, TRUE, FALSE, FALSE, FALSE));
	OutOutputs.AddItem(FExpressionOutput(TRUE, FALSE, TRUE, FALSE, FALSE));
	OutOutputs.AddItem(FExpressionOutput(TRUE, FALSE, FALSE, TRUE, FALSE));
	OutOutputs.AddItem(FExpressionOutput(TRUE, FALSE, FALSE, FALSE, TRUE));
}
#endif

FString UMaterialExpressionVectorParameter::GetCaption() const
{
	return FString::Printf(

#if UE3_RETAIL_TD
		TEXT("Parm '%s' (%.3g,%.3g,%.3g,%.3g)"),
#else
		TEXT("Param '%s' (%.3g,%.3g,%.3g,%.3g)"),
#endif
		 *ParameterName.ToString(),
		 DefaultValue.R,
		 DefaultValue.G,
		 DefaultValue.B,
		 DefaultValue.A );
}

//
//	UMaterialExpressionScalarParameter::Compile
//

INT UMaterialExpressionScalarParameter::Compile(FMaterialCompiler* Compiler, INT OutputIndex)
{
	return Compiler->ScalarParameter(ParameterName,DefaultValue);
}

FString UMaterialExpressionScalarParameter::GetCaption() const
{
	 return FString::Printf(

#if UE3_RETAIL_TD
		TEXT("Parm '%s' (%.4g)"),
#else
		TEXT("Param '%s' (%.4g)"),
#endif
		 *ParameterName.ToString(),
		 DefaultValue );
}

//
//	UMaterialExpressionStaticSwitchParameter::Compile
//

INT UMaterialExpressionStaticSwitchParameter::Compile(FMaterialCompiler* Compiler, INT OutputIndex)
{
#if UE3_RETAIL_TD
	return GetEffectiveInput(InstanceOverride).Compile(Compiler);
#else
	//if the override is set, use the values from it
	if (InstanceOverride)
	{
		if (InstanceOverride->Value)
		{
			return A.Compile(Compiler);
		}
		else
		{
			return B.Compile(Compiler);
		}
	}
	else
	{
		//use the default values for the expression
		if (DefaultValue)
		{
			return A.Compile(Compiler);
		}
		else
		{
			return B.Compile(Compiler);
		}
	}
#endif
}

FString UMaterialExpressionStaticSwitchParameter::GetCaption() const
{
#if UE3_RETAIL_TD
	const TCHAR* Format = TEXT("Switch Parm '%s'");
	if (ExtendedCaptionDisplay)
	{
		Format = DefaultValue ? TEXT("Static Switch Parm '%s' (TRUE)") : TEXT("Static Switch Parm '%s' (FALSE)");
	}
	return FString::Printf(Format, *ParameterName.ToString());
#else
	if (ExtendedCaptionDisplay)
	{
		if (DefaultValue)
		{
			return FString::Printf(TEXT("Static Switch Param '%s' (TRUE)"), *ParameterName.ToString());
		}
		else
		{
			return FString::Printf(TEXT("Static Switch Param '%s' (FALSE)"), *ParameterName.ToString());
		}
	}
	else
	{
		return FString::Printf(TEXT("Switch Param '%s'"), *ParameterName.ToString());
	}
#endif
}

#if !UE3_RETAIL_TD
FString UMaterialExpressionStaticSwitchParameter::GetInputName(INT InputIndex) const
{
	if (InputIndex == 0)
	{
		return TEXT("True");
	}
	else
	{
		return TEXT("False");
	}
}
#endif

void UMaterialExpressionStaticSwitchParameter::SwapReferenceTo( UMaterialExpression* OldExpression, UMaterialExpression* NewExpression )
{
	Super::SwapReferenceTo( OldExpression, NewExpression );
	if (A.Expression == OldExpression)
	{
		A.Expression = NewExpression;
	}
	if (B.Expression == OldExpression)
	{
		B.Expression = NewExpression;
	}
}

#if WITH_EDITOR && !UE3_RETAIL_TD
/**
 *	Called by the CleanupMaterials function, this will clear the inputs of the expression.
 *	This only needs to be implemented by expressions that have bUsedByStaticParameterSet set to TRUE.
 */
void UMaterialExpressionStaticSwitchParameter::ClearInputExpressions()
{
	A.Expression = NULL;
	B.Expression = NULL;
}
#endif


#if UE3_RETAIL_TD
FExpressionInput& UMaterialExpressionStaticSwitchParameter::GetEffectiveInput(const FStaticSwitchParameter* Parameter)
{
	return (Parameter ? Parameter->Value : DefaultValue) ? A : B;
}
#endif

//
//	UMaterialExpressionStaticComponentMaskParameter::Compile
//

INT UMaterialExpressionStaticComponentMaskParameter::Compile(FMaterialCompiler* Compiler, INT OutputIndex)
{
#if UE3_RETAIL_TD
	if (!Input.Expression)
	{
		return Compiler->Errorf(TEXT("Missing ComponentMask input"));
	}
	const INT CompiledInput = Input.Compile(Compiler);
	if (const FStaticComponentMaskParameter* Parameter = InstanceOverride)
	{
		return Compiler->ComponentMask(CompiledInput, Parameter->R, Parameter->G, Parameter->B, Parameter->A);
	}
	return Compiler->ComponentMask(CompiledInput, DefaultR, DefaultG, DefaultB, DefaultA);
#else
	//if the override is set, use its values
	if (InstanceOverride)
	{
		if(!Input.Expression)
		{
			return Compiler->Errorf(TEXT("Missing ComponentMaskParameter input"));
		}
		else
		{
			return Compiler->ComponentMask(
				Input.Compile(Compiler),
				InstanceOverride->R,
				InstanceOverride->G,
				InstanceOverride->B,
				InstanceOverride->A
				);
		}
	}
	else
	{
		//use the default expression settings
		if(!Input.Expression)
		{
			return Compiler->Errorf(TEXT("Missing ComponentMaskParameter input"));
		}
		else
		{
			return Compiler->ComponentMask(
				Input.Compile(Compiler),
				DefaultR,
				DefaultG,
				DefaultB,
				DefaultA
				);
		}
	}
#endif
}

//
//	UMaterialExpressionStaticComponentMaskParameter::GetCaption
//

FString UMaterialExpressionStaticComponentMaskParameter::GetCaption() const
{
#if UE3_RETAIL_TD
	return FString::Printf(TEXT("Mask Parm '%s'"), *ParameterName.ToString());
#else
	return FString::Printf(TEXT("Mask Param '%s'"), *ParameterName.ToString());
#endif
}

void UMaterialExpressionStaticComponentMaskParameter::SwapReferenceTo( UMaterialExpression* OldExpression, UMaterialExpression* NewExpression )
{
	Super::SwapReferenceTo( OldExpression, NewExpression );
	if (Input.Expression == OldExpression)
	{
		Input.Expression = NewExpression;
	}
}

#if WITH_EDITOR && !UE3_RETAIL_TD
/**
 *	Called by the CleanupMaterials function, this will clear the inputs of the expression.
 *	This only needs to be implemented by expressions that have bUsedByStaticParameterSet set to TRUE.
 */
void UMaterialExpressionStaticComponentMaskParameter::ClearInputExpressions()
{
	Input.Expression = NULL;
}
#endif

#if !UE3_RETAIL_TD
void UMaterialExpressionStaticComponentMaskParameter::SetStaticParameterOverrides(const FStaticParameterSet* Permutation)
{
	for(INT ComponentMaskIndex = 0;ComponentMaskIndex < Permutation->StaticComponentMaskParameters.Num();ComponentMaskIndex++)
	{
		const FStaticComponentMaskParameter * InstanceComponentMaskParameter = &Permutation->StaticComponentMaskParameters(ComponentMaskIndex);
		if(ParameterName == InstanceComponentMaskParameter->ParameterName)
		{
			InstanceOverride = InstanceComponentMaskParameter;
			break;
		}
	}
}
#endif

#if !UE3_RETAIL_TD
void UMaterialExpressionStaticComponentMaskParameter::ClearStaticParameterOverrides()
{
	InstanceOverride = NULL;
}
#endif
