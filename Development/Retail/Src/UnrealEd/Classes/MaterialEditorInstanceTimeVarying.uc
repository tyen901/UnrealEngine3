class MaterialEditorInstanceTimeVarying extends Object
	native;

struct native EditorParameterValueOverTime
{
	var native Guid ExpressionId;
	var() bool bOverride;
	var() name ParameterName;
	var() bool bLoop;
	var() bool bAutoActivate;
	var() float CycleTime;
	var() bool bNormalizeTime;
	var() float OffsetTime;
	var() bool bOffsetFromEnd;
};

struct native ComponentMaskParameterOverTime
{
	var() bool R;
	var() bool G;
	var() bool B;
	var() bool A;
};

struct native EditorVectorParameterValueOverTime extends EditorParameterValueOverTime
{
	var() LinearColor ParameterValue;
	var() InterpCurveVector ParameterValueCurve;
};

struct native EditorScalarParameterValueOverTime extends EditorParameterValueOverTime
{
	var() float ParameterValue;
	var() InterpCurveFloat ParameterValueCurve;
};

struct native EditorTextureParameterValueOverTime extends EditorParameterValueOverTime
{
	var() Texture ParameterValue;
};

struct native EditorFontParameterValueOverTime extends EditorParameterValueOverTime
{
	var() Font FontValue;
	var() int FontPage;
};

struct native EditorStaticSwitchParameterValueOverTime extends EditorParameterValueOverTime
{
	var() bool ParameterValue;
};

struct native EditorStaticComponentMaskParameterValueOverTime extends EditorParameterValueOverTime
{
	var() ComponentMaskParameterOverTime ParameterValue;
};

var() PhysicalMaterial PhysMaterial;
var() MaterialInterface Parent;
var(Baker) bool BakerColorOverride;
var(Baker) bool BakerBleedBounceAmountOverride;
var(Baker) bool BakerBleedEmissiveAmountOverride;
var(Baker) bool BakerAlphaOverride;
var(Baker) bool BakerAlphaTextureOverride;
var() bool bAutoActivateAll;
var(Baker) Color BakerColor;
var(Baker) float BakerBleedBounceAmount;
var(Baker) float BakerBleedEmissiveAmount;
var(Baker) float BakerAlpha;
var(Baker) Texture BakerAlphaTexture;
var() editfixedsize array<EditorVectorParameterValueOverTime> VectorParameterValues;
var() editfixedsize array<EditorScalarParameterValueOverTime> ScalarParameterValues;
var() editfixedsize array<EditorTextureParameterValueOverTime> TextureParameterValues;
var() editfixedsize array<EditorFontParameterValueOverTime> FontParameterValues;
var() editfixedsize array<EditorStaticSwitchParameterValueOverTime> StaticSwitchParameterValues;
var() editfixedsize array<EditorStaticComponentMaskParameterValueOverTime> StaticComponentMaskParameterValues;
var const MaterialInstanceTimeVarying SourceInstance;
var array<Guid> VisibleExpressions;

cpptext
{
	void SetSourceInstance(UMaterialInstanceTimeVarying* Instance);
	void RegenerateArrays();
	void CopyToSourceInstance();
	void PostEditChangeProperty(FPropertyChangedEvent& Event) override;
}

defaultproperties
{
	BakerBleedBounceAmount=1.0
	BakerAlpha=1.0
}
