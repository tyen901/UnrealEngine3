class MaterialInstanceTimeVarying extends MaterialInstance
	native(Material);


struct native ParameterValueOverTime
{
	var guid ExpressionGUID;

	/** when this is parameter is to start "ticking" then this value will be set to the current game time **/
	var transient float StartTime;

	var() name ParameterName;

	/** if true, then the CycleTime is the loop time and time loops **/
	var() bool bLoop;

	/** This will auto activate this param **/
	var() bool bAutoActivate;

	/** this controls time normalization and the loop time **/
	var() float	CycleTime;

	/** if true, then the CycleTime is used to scale time so all keys are between zero and one **/
	var() bool bNormalizeTime;

	/** How much time this will wait before actually firing off.  This is useful for keeping the curves being just the data for controlling the param and not a bunch of slack in the beginning (e.g. to wait N seconds then start fading) **/
	var() float OffsetTime;

	/** When using OffsetTime it is nice to be able to offset from the end of the decal's lifetime (e.g. you want to fade out the decal, you want to change the color of the decal before it fades away etc.) **/
	var() bool bOffsetFromEnd; 

	structcpptext
	{
		/** Constructors */
		FParameterValueOverTime() {}
		FParameterValueOverTime(EEventParm)
		{
			appMemzero(this, sizeof(FParameterValueOverTime));
		}
		void InitToDefaults()
		{
			appMemzero(this, sizeof(FParameterValueOverTime));
			StartTime=-1.0f;
			bLoop=FALSE;
			bAutoActivate=FALSE;
			CycleTime=1.0f;
			bNormalizeTime=FALSE;
		}
		FParameterValueOverTime(ENativeConstructor)
		{
			InitToDefaults();
		}
	}

	structdefaultproperties
	{
		StartTime=-1.0f
		bLoop=FALSE
		bAutoActivate=FALSE
		CycleTime=1.0f
		bNormalizeTime=FALSE
	}
};

struct native FontParameterValueOverTime extends ParameterValueOverTime
{
	var() Font		FontValue;
	var() int		FontPage;
};

struct native ScalarParameterValueOverTime extends ParameterValueOverTime
{
	/** This allows MITVs to have both single scalar and curve values **/
	var() float	ParameterValue;

	/** This will automatically be used if there are any values in this Curve **/
	var() InterpCurveFloat ParameterValueCurve;
};

struct native TextureParameterValueOverTime extends ParameterValueOverTime
{
	var() Texture	ParameterValue;
};

struct native VectorParameterValueOverTime extends ParameterValueOverTime
{
	var() LinearColor	ParameterValue;

	/** This will automatically be used if there are any values in this Curve **/
	var() InterpCurveVector ParameterValueCurve;
};

/** causes all parameters to start playing immediately **/
var() bool bAutoActivateAll;

/** This sets how long the MITV will be around (i.e. this MITV is owned by a decal which lasts N seconds).  It is used for bOffsetFromEnd functionality **/
var transient float Duration;

var() array<FontParameterValueOverTime>		FontParameterValues;
var() array<ScalarParameterValueOverTime>		ScalarParameterValues;
var() array<TextureParameterValueOverTime>	TextureParameterValues;
var() array<VectorParameterValueOverTime>		VectorParameterValues;

cpptext
{
	UMaterialInstanceTimeVarying();

	virtual void InitResources() override;
	virtual UBOOL GetFontParameterValue(FName ParameterName, UFont*& OutFontValue, INT& OutFontPage) override;
	virtual UBOOL GetScalarParameterValue(FName ParameterName, FLOAT& OutValue) override;
	virtual UBOOL GetScalarCurveParameterValue(FName ParameterName, FInterpCurveFloat& OutValue) override;
	virtual UBOOL GetTextureParameterValue(FName ParameterName, UTexture*& OutValue) override;
	virtual UBOOL GetVectorParameterValue(FName ParameterName, FLinearColor& OutValue) override;
	virtual UBOOL GetVectorCurveParameterValue(FName ParameterName, FInterpCurveVector& OutValue) override;
	virtual void PostLoad() override;
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
}

native function SetParent(MaterialInterface NewParent);
native function SetScalarParameterValue(name ParameterName, float Value);
native function SetScalarCurveParameterValue(name ParameterName, const out InterpCurveFloat Value);
native function SetScalarStartTime(name ParameterName, float Value);
native function SetDuration(float Value);
native function SetTextureParameterValue(name ParameterName, Texture Value);
native function SetVectorParameterValue(name ParameterName, const out LinearColor Value);
native function SetVectorCurveParameterValue(name ParameterName, const out InterpCurveVector Value);
native function SetVectorStartTime(name ParameterName, float Value);
native function SetFontParameterValue(name ParameterName, Font FontValue, int FontPage);
native function ClearParameterValues();

defaultproperties
{
	bAutoActivateAll=FALSE
	Duration=0.0
}
