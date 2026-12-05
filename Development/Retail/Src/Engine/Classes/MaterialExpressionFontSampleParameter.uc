class MaterialExpressionFontSampleParameter extends MaterialExpressionFontSample
	native(Material)
	collapsecategories
	hidecategories(Object);

var() name ParameterName;

var const guid ExpressionGUID;

cpptext
{
	virtual INT Compile(FMaterialCompiler* Compiler, INT OutputIndex);

	virtual FString GetCaption() const;

	virtual void SetDefaultFont();

	void ConditionallyGenerateGUID(UBOOL bForceGeneration=FALSE);

	virtual void PostLoad();

	virtual void PostDuplicate();

	virtual void PostEditImport();


	void GetAllParameterNames(TArray<FName> &OutParameterNames, TArray<FGuid> &OutParameterIds);
}

defaultproperties
{
	bIsParameterExpression=true
}
