class MaterialExpressionTransformPosition extends MaterialExpression
	native(Material)
	collapsecategories
	hidecategories(Object);

var ExpressionInput Input;

var() const enum EMaterialPositionTransform
{
	TRANSFORMPOS_World
} TransformType;

cpptext
{
	virtual INT Compile(FMaterialCompiler* Compiler, INT OutputIndex);
	virtual FString GetCaption() const;
	virtual void SwapReferenceTo(UMaterialExpression* OldExpression, UMaterialExpression* NewExpression = NULL);
}
