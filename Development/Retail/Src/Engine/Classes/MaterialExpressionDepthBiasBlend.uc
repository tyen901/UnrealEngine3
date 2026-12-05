class MaterialExpressionDepthBiasBlend extends MaterialExpressionTextureSample
	native(Material)
	collapsecategories
	hidecategories(Object);

var() bool bNormalize;
var() float BiasScale;
var ExpressionInput Bias;

cpptext
{
	virtual INT Compile(FMaterialCompiler* Compiler, INT OutputIndex);
	virtual void GetOutputs(TArray<FExpressionOutput>& OutOutputs) const;
	virtual INT GetWidth() const;
	virtual FString GetCaption() const;
	virtual INT GetLabelPadding() { return 8; }
	virtual void SwapReferenceTo(UMaterialExpression* OldExpression, UMaterialExpression* NewExpression = NULL);
}

defaultproperties
{
	BiasScale=1.0
}
