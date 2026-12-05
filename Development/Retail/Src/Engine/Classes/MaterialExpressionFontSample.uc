class MaterialExpressionFontSample extends MaterialExpression
	native(Material)
	collapsecategories
	hidecategories(Object);

var() Font Font;
var() int FontTexturePage;

cpptext
{
	virtual INT Compile(FMaterialCompiler* Compiler, INT OutputIndex);

	virtual INT GetWidth() const;
	virtual void GetOutputs(TArray<FExpressionOutput>& OutOutputs) const;

	virtual FString GetCaption() const;

	virtual INT GetLabelPadding() { return 8; }
}

defaultproperties
{
	bRealtimePreview=true
}
