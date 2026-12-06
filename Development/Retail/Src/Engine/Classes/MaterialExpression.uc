/**
 * Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
 */
class MaterialExpression extends Object within Material
	native(Material)
	abstract;

struct ExpressionInput
{
	var MaterialExpression Expression;
	var int Mask, MaskR, MaskG, MaskB, MaskA;
	var int GCC64_Padding;
};

var int EditorX, EditorY;
var() bool bRealtimePreview;
var bool bIsParameterExpression;
var const MaterialExpressionCompound Compound;
var() string Desc;

cpptext
{
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent);
	virtual void SwapReferenceTo(UMaterialExpression* OldExpression, UMaterialExpression* NewExpression = NULL) {}
	virtual INT Compile(FMaterialCompiler* Compiler, INT OutputIndex) { return INDEX_NONE; }
	virtual INT CompilePreview(FMaterialCompiler* Compiler, INT OutputIndex) { return Compile(Compiler, OutputIndex); }
	virtual void GetOutputs(TArray<FExpressionOutput>& OutOutputs) const;
	virtual const TArray<FExpressionInput*> GetInputs();
	virtual FExpressionInput* GetInput(INT InputIndex);
	virtual FString GetInputName(INT InputIndex) const;
	virtual UBOOL IsInputConnectionRequired(INT InputIndex) const { return TRUE; }
	virtual INT GetWidth() const;
	virtual INT GetHeight() const;
	virtual UBOOL UsesLeftGutter() const;
	virtual UBOOL UsesRightGutter() const;
	virtual FString GetCaption() const;
	virtual void GetExpressionToolTip(TArray<FString>& OutToolTip) {}
	virtual int GetLabelPadding() { return 0; }
	virtual INT CompilerError(FMaterialCompiler* Compiler, const TCHAR* pcMessage);
	virtual UBOOL NeedsRealtimePreview() { return FALSE; }
#if WITH_EDITOR
	virtual void ClearInputExpressions() {}
#endif
	virtual void SetStaticParameterOverrides(const FStaticParameterSet* Permutation) {}
	virtual void ClearStaticParameterOverrides() {}
}
