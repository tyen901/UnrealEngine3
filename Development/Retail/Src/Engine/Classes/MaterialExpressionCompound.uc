class MaterialExpressionCompound extends MaterialExpression
	native(Material)
	collapsecategories
	hidecategories(Object);

var const array<MaterialExpression> MaterialExpressions;
var() string Caption;
var() bool bExpanded;

cpptext
{
	virtual void SwapReferenceTo(UMaterialExpression* OldExpression, UMaterialExpression* NewExpression = NULL);
	virtual FString GetCaption() const;
}
