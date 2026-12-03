class DistributionVector extends Component
	inherits(FCurveEdInterface)
	native
	collapsecategories
	hidecategories(Object)
	editinlinenew
	abstract;

enum EDistributionVectorLockFlags
{
	EDVLF_None,
	EDVLF_XY,
	EDVLF_XZ,
	EDVLF_YZ,
	EDVLF_XYZ
};

enum EDistributionVectorMirrorFlags
{
	EDVMF_Same,
	EDVMF_Different,
	EDVMF_Mirror
};

struct native RawDistributionVector extends RawDistribution
{
	var() export editinline DistributionVector Distribution;

	structcpptext
	{
		#if !CONSOLE

			void Initialize();
		#endif

	 		const FRawDistribution *GetFastRawDistribution();

			FVector GetValue(FLOAT F=0.0f, UObject* Data=NULL, INT LastExtreme=0, class FRandomStream* InRandomStream = NULL);

			void GetOutRange(FLOAT& MinOut, FLOAT& MaxOut);

			inline UBOOL IsUniform() { return LookupTableNumElements == 2; }
		}
};

var(Baked) bool bCanBeBaked;
var bool bIsDirty;

cpptext
{

#if !CONSOLE

	virtual ERawDistributionOperation GetOperation() { return RDO_None; }

	virtual ERawDistributionLockFlags GetLockFlags(INT InIndex) { return RDL_None; }

	virtual UBOOL IsUniformCurve() { return FALSE; }

	virtual DWORD InitializeRawEntry(FLOAT Time, FVector* Values);
#endif

	virtual FVector	GetValue( FLOAT F = 0.f, UObject* Data = NULL, INT LastExtreme = 0, class FRandomStream* InRandomStream = NULL );

	virtual void	GetInRange(FLOAT& MinIn, FLOAT& MaxIn);
	virtual void	GetOutRange(FLOAT& MinOut, FLOAT& MaxOut);
	virtual	void	GetRange(FVector& OutMin, FVector& OutMax);

	virtual UBOOL CanBeBaked() const
	{
		return bCanBeBaked;
	}

	virtual void Serialize(FArchive& Ar);

	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent);

	virtual UBOOL NeedsLoadForClient() const;
	virtual UBOOL NeedsLoadForServer() const;
}

defaultproperties
{
	bCanBeBaked=true
	bIsDirty=true
}
