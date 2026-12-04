/**
 * Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
 */
class MaterialExpressionTextureSample extends MaterialExpression
	native(Material)
	collapsecategories
	hidecategories(Object);

var() Texture		Texture;
var ExpressionInput	Coordinates;

cpptext
{
	virtual void SwapReferenceTo(UMaterialExpression* OldExpression, UMaterialExpression* NewExpression = NULL);
	virtual INT Compile(FMaterialCompiler* Compiler, INT OutputIndex);
	virtual void GetOutputs(TArray<FExpressionOutput>& OutOutputs) const;
	virtual INT GetWidth() const;
	virtual FString GetCaption() const;
	virtual INT GetLabelPadding() { return 8; }
}

defaultproperties
{
	bRealtimePreview=True
}
