/**
 * Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
 */
class MaterialExpressionVectorParameter extends MaterialExpressionParameter
	native(Material)
	collapsecategories
	hidecategories(Object);

var() LinearColor	DefaultValue;

cpptext
{
	virtual INT Compile(FMaterialCompiler* Compiler, INT OutputIndex);
	virtual void GetOutputs(TArray<FExpressionOutput>& OutOutputs) const;
	virtual FString GetCaption() const;
}

defaultproperties
{
	DefaultValue=(R=0,G=0,B=0,A=1)
}
