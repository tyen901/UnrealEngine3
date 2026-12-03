class DistributionFloat extends Component
	inherits(FCurveEdInterface)
	native
	collapsecategories
	hidecategories(Object)
	editinlinenew
	abstract;

struct native RawDistributionFloat extends RawDistribution
{
	var() export noclear editinline DistributionFloat Distribution;

	structcpptext
	{
		#if !CONSOLE

			void Initialize();
		#endif

			const FRawDistribution* GetFastRawDistribution();

			FLOAT GetValue(FLOAT F=0.0f, UObject* Data=NULL, class FRandomStream* InRandomStream = NULL);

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

	virtual DWORD InitializeRawEntry(FLOAT Time, FLOAT* Values);
#endif

	virtual FLOAT	GetValue( FLOAT F = 0.f, UObject* Data = NULL, class FRandomStream* InRandomStream = NULL );

	virtual void	GetInRange(FLOAT& MinIn, FLOAT& MaxIn);
	virtual void	GetOutRange(FLOAT& MinOut, FLOAT& MaxOut);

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
