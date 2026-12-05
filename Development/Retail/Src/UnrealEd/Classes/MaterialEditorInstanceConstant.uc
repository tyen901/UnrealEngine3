class MaterialEditorInstanceConstant extends Object
	native;

struct native EditorParameterValue
{
	var() bool bOverride;
	var() name ParameterName;
	var native Guid ExpressionId;
};

struct native ComponentMaskParameter
{
	var() bool R;
	var() bool G;
	var() bool B;
	var() bool A;
};

struct native EditorVectorParameterValue extends EditorParameterValue
{
	var() LinearColor ParameterValue;
};

struct native EditorScalarParameterValue extends EditorParameterValue
{
	var() float ParameterValue;
};

struct native EditorTextureParameterValue extends EditorParameterValue
{
	var() Texture ParameterValue;
};

struct native EditorFontParameterValue extends EditorParameterValue
{
	var() Font FontValue;
	var() int FontPage;
};

struct native EditorStaticSwitchParameterValue extends EditorParameterValue
{
	var() bool ParameterValue;
};

struct native EditorStaticComponentMaskParameterValue extends EditorParameterValue
{
	var() ComponentMaskParameter ParameterValue;
};

var() PhysicalMaterial PhysMaterial;
var(Baker) bool BakerColorOverride;
var(Baker) bool BakerBleedBounceAmountOverride;
var(Baker) bool BakerBleedEmissiveAmountOverride;
var(Baker) bool BakerAlphaOverride;
var(Baker) bool BakerAlphaTextureOverride;
var(Baker) Color BakerColor;
var(Baker) float BakerBleedBounceAmount;
var(Baker) float BakerBleedEmissiveAmount;
var(Baker) float BakerAlpha;
var(Baker) Texture BakerAlphaTexture;
var() MaterialInterface Parent;
var() editfixedsize array<EditorVectorParameterValue> VectorParameterValues;
var() editfixedsize array<EditorScalarParameterValue> ScalarParameterValues;
var() editfixedsize array<EditorTextureParameterValue> TextureParameterValues;
var() editfixedsize array<EditorFontParameterValue> FontParameterValues;
var() editfixedsize array<EditorStaticSwitchParameterValue> StaticSwitchParameterValues;
var() editfixedsize array<EditorStaticComponentMaskParameterValue> StaticComponentMaskParameterValues;
var const MaterialInstanceConstant SourceInstance;
var array<Guid> VisibleExpressions;

cpptext
{
	void SetSourceInstance(UMaterialInstanceConstant* Instance);
	void RegenerateArrays();
	void CopyToSourceInstance();
	void PostEditChangeProperty(FPropertyChangedEvent& Event) override;
}
