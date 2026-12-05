/*=============================================================================
    Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "EngineParticleClasses.h"
#include "EngineAnimClasses.h"

/*-----------------------------------------------------------------------------
	UParticleModule implementation.
-----------------------------------------------------------------------------*/
IMPLEMENT_CLASS(UParticleModule);
IMPLEMENT_CLASS(UParticleModuleTypeDataBase);

/*-----------------------------------------------------------------------------
	UParticleModuleTypeDataBase implementation.
-----------------------------------------------------------------------------*/
FParticleEmitterInstance* UParticleModuleTypeDataBase::CreateInstance(UParticleEmitter* InEmitterParent, UParticleSystemComponent* InComponent)
{
	return NULL;
}

#if !UE3_RETAIL_TD
void UParticleModule::PostLoad()
{
	Super::PostLoad();

	if (GIsEditor && ParseParam(appCmdLine(), TEXT("FIXUPTANGENTS")))
	{
		// Fix up any legacy tangents in distributions automatically...
		TArray<FParticleCurvePair> Curves;
		GetCurveObjects(Curves);
		for (INT CurveIndex = 0; CurveIndex < Curves.Num(); CurveIndex++)
		{
			FParticleCurvePair& Curve = Curves(CurveIndex);
			if (Curve.CurveObject)
			{
				UDistributionFloatConstantCurve* FloatConstantCurve = Cast<UDistributionFloatConstantCurve>(Curve.CurveObject);
				UDistributionFloatUniformCurve* FloatUniformCurve = Cast<UDistributionFloatUniformCurve>(Curve.CurveObject);
				UDistributionVectorConstantCurve* VectorConstantCurve = Cast<UDistributionVectorConstantCurve>(Curve.CurveObject);
				UDistributionVectorUniformCurve* VectorUniformCurve = Cast<UDistributionVectorUniformCurve>(Curve.CurveObject);

				if (FloatConstantCurve)
				{
					if (FloatConstantCurve->UsingLegacyInterpMethod())
					{
						FloatConstantCurve->UpgradeInterpMethod();
					}
				}
				if (FloatUniformCurve)
				{
					if (FloatUniformCurve->UsingLegacyInterpMethod())
					{
						FloatUniformCurve->UpgradeInterpMethod();
					}
				}
				if (VectorConstantCurve)
				{
					if (VectorConstantCurve->UsingLegacyInterpMethod())
					{
						VectorConstantCurve->UpgradeInterpMethod();
					}
				}
				if (VectorUniformCurve)
				{
					if (VectorUniformCurve->UsingLegacyInterpMethod())
					{
						VectorUniformCurve->UpgradeInterpMethod();
					}
				}
			}
		}
	}

#if !CONSOLE
	if (GetLinker() && (GetLinker()->Ver() < VER_FIXUP_SEEDED_MODULE_DISTRIBUTIONS))
	{
		if (IsTemplate() == FALSE)
		{
			TArray<FParticleCurvePair> ModuleCurves;
			GetCurveObjects(ModuleCurves);
			for (INT CurveIdx = 0; CurveIdx < ModuleCurves.Num(); CurveIdx++)
			{
				FParticleCurvePair& Pair = ModuleCurves(CurveIdx);
				if (Pair.CurveObject != NULL)
				{
					// Check if distribution archetype is wrong
					UObject* ArchetypeObj = Pair.CurveObject->GetArchetype();
					if (ArchetypeObj != NULL)
					{
						if (ArchetypeObj->GetOutermost()->GetName() != TEXT("Engine"))
						{
							debugf(TEXT("Fixing up bad archetype on %s (%s) in particle module %s"),
								*(Pair.CurveObject->GetFullName()), *(ArchetypeObj->GetFullName()), *GetPathName());
							Pair.CurveObject->SetArchetype(Pair.CurveObject->GetClass()->GetDefaultObject());
						}
					}
					else
					{
						warnf(NAME_Warning, TEXT("Found distribution with no archetype: %s (%s)"),
							*(Pair.CurveObject->GetPathName()), *GetPathName());
					}
				}
			}
		}
	}
#endif
}
#endif

void UParticleModule::Spawn(FParticleEmitterInstance* Owner, INT Offset, FLOAT SpawnTime)
{
}

void UParticleModule::Update(FParticleEmitterInstance* Owner, INT Offset, FLOAT DeltaTime)
{
}

#if !UE3_RETAIL_TD
/**
 *	Called on an emitter when all other update operations have taken place
 *	INCLUDING bounding box cacluations!
 *	
 *	@param	Owner		The FParticleEmitterInstance that 'owns' the particle.
 *	@param	Offset		The modules offset into the data payload of the particle.
 *	@param	DeltaTime	The time since the last update.
 */
void UParticleModule::FinalUpdate(FParticleEmitterInstance* Owner, INT Offset, FLOAT DeltaTime)
{
}
#endif

UINT UParticleModule::RequiredBytes(FParticleEmitterInstance* Owner)
{
	return 0;
}

UINT UParticleModule::RequiredBytesPerInstance(FParticleEmitterInstance* Owner)
{
	return 0;
}

/**
 *	Allows the module to prep its 'per-instance' data block.
 *	
 *	@param	Owner		The FParticleEmitterInstance that 'owns' the particle.
 *	@param	InstData	Pointer to the data block for this module.
 */
UINT UParticleModule::PrepPerInstanceBlock(FParticleEmitterInstance* Owner, void* InstData)
{
	return 0xffffffff;
}

/**
 *	Called when the module is created, this function allows for setting values that make
 *	sense for the type of emitter they are being used in.
 *
 *	@param	Owner			The UParticleEmitter that the module is being added to.
 */
void UParticleModule::SetToSensibleDefaults(UParticleEmitter* Owner)
{
	// The default implementation does nothing...
}

/** Fill an array with each Object property that fulfills the FCurveEdInterface interface. */
void UParticleModule::GetCurveObjects(TArray<FParticleCurvePair>& OutCurves)
{
	for (TFieldIterator<UStructProperty> It(GetClass()); It; ++It)
	{
		// attempt to get a distribution from a random struct property
		UObject* Distribution = FRawDistribution::TryGetDistributionObjectFromRawDistributionProperty(*It, (BYTE*)this);
		if (Distribution)
		{
			FParticleCurvePair* NewCurve = new(OutCurves)FParticleCurvePair;
			check(NewCurve);
			NewCurve->CurveObject = Distribution;
			NewCurve->CurveName = It->GetName();
		}
	}
}

/** Add all curve-editable Objects within this module to the curve. */
void UParticleModule::AddModuleCurvesToEditor(UInterpCurveEdSetup* EdSetup)
{
#if WITH_EDITORONLY_DATA
	TArray<FParticleCurvePair> OutCurves;
	GetCurveObjects(OutCurves);
	for (INT CurveIndex = 0; CurveIndex < OutCurves.Num(); CurveIndex++)
	{
		UObject* Distribution = OutCurves(CurveIndex).CurveObject;
		if (Distribution)
		{
			EdSetup->AddCurveToCurrentTab(Distribution, OutCurves(CurveIndex).CurveName, ModuleEditorColor, bCurvesAsColor, bCurvesAsColor);
		}
	}
#endif // WITH_EDITORONLY_DATA
}

/** Remove all curve-editable Objects within this module from the curve. */
void UParticleModule::RemoveModuleCurvesFromEditor(UInterpCurveEdSetup* EdSetup)
{
	TArray<FParticleCurvePair> OutCurves;
	GetCurveObjects(OutCurves);
	for (INT CurveIndex = 0; CurveIndex < OutCurves.Num(); CurveIndex++)
	{
		UObject* Distribution = OutCurves(CurveIndex).CurveObject;
		if (Distribution)
		{
			EdSetup->RemoveCurve(Distribution);
		}
	}
}

/** Returns true if this Module has any curves that can be pushed into the curve editor. */
UBOOL UParticleModule::ModuleHasCurves()
{
	TArray<FParticleCurvePair> Curves;
	GetCurveObjects(Curves);

	return (Curves.Num() > 0);
}

/** Returns whether any property of this module is displayed in the supplied CurveEd setup. */
UBOOL UParticleModule::IsDisplayedInCurveEd(UInterpCurveEdSetup* EdSetup)
{
	TArray<FParticleCurvePair> Curves;
	GetCurveObjects(Curves);

	for(INT i=0; i<Curves.Num(); i++)
	{
		if(EdSetup->ShowingCurve(Curves(i).CurveObject))
		{
			return true;
		}	
	}

	return false;
}

void UParticleModule::ChangeEditorColor(FColor& Color, UInterpCurveEdSetup* EdSetup)
{
#if WITH_EDITORONLY_DATA
	ModuleEditorColor	= Color;

	TArray<FParticleCurvePair> Curves;
	GetCurveObjects(Curves);

	for (INT TabIndex = 0; TabIndex < EdSetup->Tabs.Num(); TabIndex++)
	{
		FCurveEdTab*	Tab = &(EdSetup->Tabs(TabIndex));
		for (INT CurveIndex = 0; CurveIndex < Tab->Curves.Num(); CurveIndex++)
		{
			FCurveEdEntry* Entry	= &(Tab->Curves(CurveIndex));
			for (INT MyCurveIndex = 0; MyCurveIndex < Curves.Num(); MyCurveIndex++)
			{
				if (Curves(MyCurveIndex).CurveObject == Entry->CurveObject)
				{
					Entry->CurveColor	= Color;
				}
			}
		}
	}
#endif // WITH_EDITORONLY_DATA
}

void UParticleModule::AutoPopulateInstanceProperties(UParticleSystemComponent* PSysComp)
{
	for (TFieldIterator<UStructProperty> It(GetClass()); It; ++It)
	{
		// attempt to get a distribution from a random struct property
		UObject* Distribution = FRawDistribution::TryGetDistributionObjectFromRawDistributionProperty(*It, (BYTE*)this);
		if (Distribution)
		{
		    BYTE ParamType	= PSPT_None;
			FName ParamName;

			// only handle particle param types
			UDistributionFloatParticleParameter* DistFloatParam = Cast<UDistributionFloatParticleParameter>(Distribution);
			UDistributionVectorParticleParameter* DistVectorParam = Cast<UDistributionVectorParticleParameter>(Distribution);
			if (DistFloatParam != NULL)
			{
			    ParamType = PSPT_Scalar;
				ParamName = DistFloatParam->ParameterName;
			}
			else 
			if (DistVectorParam != NULL)
			{
				ParamType = PSPT_Vector;
				ParamName = DistVectorParam->ParameterName;
			}

			if (ParamType != PSPT_None)
			{
				UBOOL	bFound	= FALSE;
				for (INT i = 0; i < PSysComp->InstanceParameters.Num(); i++)
				{
					FParticleSysParam* Param = &(PSysComp->InstanceParameters(i));
					
					if (Param->Name == ParamName)
					{
						bFound	=	TRUE;
						break;
					}
				}

				if (!bFound)
				{
					INT NewParamIndex = PSysComp->InstanceParameters.AddZeroed();
					PSysComp->InstanceParameters(NewParamIndex).Name		= ParamName;
					PSysComp->InstanceParameters(NewParamIndex).ParamType	= ParamType;
					PSysComp->InstanceParameters(NewParamIndex).Actor		= NULL;
				}
			}
		}
	}

#if !UE3_RETAIL_TD
	FParticleRandomSeedInfo* SeedInfo = GetRandomSeedInfo();
	if (SeedInfo != NULL)
	{
		if (SeedInfo->ParameterName != NAME_None)
		{
			UBOOL	bFound	= FALSE;
			for (INT ParamIdx = 0; ParamIdx < PSysComp->InstanceParameters.Num(); ParamIdx++)
			{
				FParticleSysParam* Param = &(PSysComp->InstanceParameters(ParamIdx));
				if (Param->Name == SeedInfo->ParameterName)
				{
					bFound = TRUE;
					break;
				}
			}

			if (bFound == FALSE)
			{
				INT NewParamIndex = PSysComp->InstanceParameters.AddZeroed();
				PSysComp->InstanceParameters(NewParamIndex).Name = SeedInfo->ParameterName;
				PSysComp->InstanceParameters(NewParamIndex).ParamType = PSPT_Scalar;
			}
		}
	}
#endif
}

/**
 *	GenerateLODModuleValues
 *	Default implementation.
 *	Function is intended to generate the required values by multiplying the source module
 *	values by the given percentage.
 *	
 *	@param	SourceModule		The module to use as the source for values
 *	@param	Percentage			The percentage of the source values to set
 *	@param	LODLevel			The LOD level being generated
 *
 *	@return	TRUE	if successful
 *			FALSE	if failed
 */
UBOOL UParticleModule::GenerateLODModuleValues(UParticleModule* SourceModule, FLOAT Percentage, UParticleLODLevel* LODLevel)
{
	return TRUE;
}

/**
 *	Store the given percentage of the SourceFloat distribution in the FloatDist
 *
 *	@param	FloatDist			The distribution to put the result into.
 *	@param	SourceFloatDist		The distribution of use as the source.
 *	@param	Percentage			The percentage of the source value to use [0..100]
 *
 *	@return	UBOOL				TRUE if successful, FALSE if not.
 */
UBOOL UParticleModule::ConvertFloatDistribution(UDistributionFloat* FloatDist, UDistributionFloat* SourceFloatDist, FLOAT Percentage)
{
	FLOAT	Multiplier	= Percentage / 100.0f;

	UDistributionFloatConstant*				DistConstant		= Cast<UDistributionFloatConstant>(FloatDist);
	UDistributionFloatConstantCurve*		DistConstantCurve	= Cast<UDistributionFloatConstantCurve>(FloatDist);
	UDistributionFloatUniform*				DistUniform			= Cast<UDistributionFloatUniform>(FloatDist);
	UDistributionFloatUniformCurve*			DistUniformCurve	= Cast<UDistributionFloatUniformCurve>(FloatDist);
	UDistributionFloatParticleParameter*	DistParticleParam	= Cast<UDistributionFloatParticleParameter>(FloatDist);

	if (DistParticleParam)
	{
		DistParticleParam->MinOutput	*= Multiplier;
		DistParticleParam->MaxOutput	*= Multiplier;
	}
	else
	if (DistUniformCurve)
	{
		for (INT KeyIndex = 0; KeyIndex < DistUniformCurve->GetNumKeys(); KeyIndex++)
		{
			for (INT SubIndex = 0; SubIndex < DistUniformCurve->GetNumSubCurves(); SubIndex++)
			{
				FLOAT	Value	= DistUniformCurve->GetKeyOut(SubIndex, KeyIndex);
				DistUniformCurve->SetKeyOut(SubIndex, KeyIndex, Value * Multiplier);
			}
		}
	}
	else
	if (DistConstant)
	{
		UDistributionFloatConstant*	SourceConstant	= Cast<UDistributionFloatConstant>(SourceFloatDist);
		check(SourceConstant);
		DistConstant->SetKeyOut(0, 0, SourceConstant->Constant * Multiplier);
	}
	else
	if (DistConstantCurve)
	{
		UDistributionFloatConstantCurve* SourceConstantCurve	= Cast<UDistributionFloatConstantCurve>(SourceFloatDist);
		check(SourceConstantCurve);

		for (INT KeyIndex = 0; KeyIndex < SourceConstantCurve->GetNumKeys(); KeyIndex++)
		{
			DistConstantCurve->CreateNewKey(SourceConstantCurve->GetKeyIn(KeyIndex));
			for (INT SubIndex = 0; SubIndex < SourceConstantCurve->GetNumSubCurves(); SubIndex++)
			{
				FLOAT	Value	= SourceConstantCurve->GetKeyOut(SubIndex, KeyIndex);
				DistConstantCurve->SetKeyOut(SubIndex, KeyIndex, Value * Multiplier);
			}
		}
	}
	else
	if (DistUniform)
	{
		DistUniform->SetKeyOut(0, 0, DistUniform->Min * Multiplier);
		DistUniform->SetKeyOut(1, 0, DistUniform->Max * Multiplier);
	}
	else
	{
		debugf(TEXT("UParticleModule::ConvertFloatDistribution> Invalid distribution?"));
		return FALSE;
	}

	// Safety catch to ensure that the distribution lookup tables get rebuilt...
	FloatDist->bIsDirty = TRUE;
	return TRUE;
}

/**
 *	Store the given percentage of the SourceVector distribution in the VectorDist
 *
 *	@param	VectorDist			The distribution to put the result into.
 *	@param	SourceVectorDist	The distribution of use as the source.
 *	@param	Percentage			The percentage of the source value to use [0..100]
 *
 *	@return	UBOOL				TRUE if successful, FALSE if not.
 */
UBOOL UParticleModule::ConvertVectorDistribution(UDistributionVector* VectorDist, UDistributionVector* SourceVectorDist, FLOAT Percentage)
{
	FLOAT	Multiplier	= Percentage / 100.0f;

	UDistributionVectorConstant*			DistConstant		= Cast<UDistributionVectorConstant>(VectorDist);
	UDistributionVectorConstantCurve*		DistConstantCurve	= Cast<UDistributionVectorConstantCurve>(VectorDist);
	UDistributionVectorUniform*				DistUniform			= Cast<UDistributionVectorUniform>(VectorDist);
	UDistributionVectorUniformCurve*		DistUniformCurve	= Cast<UDistributionVectorUniformCurve>(VectorDist);
	UDistributionVectorParticleParameter*	DistParticleParam	= Cast<UDistributionVectorParticleParameter>(VectorDist);

	if (DistParticleParam)
	{
		DistParticleParam->MinOutput.X	*= Multiplier;
		DistParticleParam->MinOutput.Y	*= Multiplier;
		DistParticleParam->MinOutput.Z	*= Multiplier;
		DistParticleParam->MaxOutput.X	*= Multiplier;
		DistParticleParam->MaxOutput.Y	*= Multiplier;
		DistParticleParam->MaxOutput.Z	*= Multiplier;
	}
	else
	if (DistUniformCurve)
	{
		for (INT KeyIndex = 0; KeyIndex < DistUniformCurve->GetNumKeys(); KeyIndex++)
		{
			for (INT SubIndex = 0; SubIndex < DistUniformCurve->GetNumSubCurves(); SubIndex++)
			{
				FLOAT	Value	= DistUniformCurve->GetKeyOut(SubIndex, KeyIndex);
				DistUniformCurve->SetKeyOut(SubIndex, KeyIndex, Value * Multiplier);
			}
		}
	}
	else
	if (DistConstant)
	{
		DistConstant->Constant.X *= Multiplier;
		DistConstant->Constant.Y *= Multiplier;
		DistConstant->Constant.Z *= Multiplier;
	}
	else
	if (DistConstantCurve)
	{
		for (INT KeyIndex = 0; KeyIndex < DistConstantCurve->GetNumKeys(); KeyIndex++)
		{
			for (INT SubIndex = 0; SubIndex < DistConstantCurve->GetNumSubCurves(); SubIndex++)
			{
				FLOAT	Value	= DistConstantCurve->GetKeyOut(SubIndex, KeyIndex);
				DistConstantCurve->SetKeyOut(SubIndex, KeyIndex, Value * Multiplier);
			}
		}
	}
	else
	if (DistUniform)
	{
		DistUniform->Min.X	*= Multiplier;
		DistUniform->Min.Y	*= Multiplier;
		DistUniform->Min.Z	*= Multiplier;
		DistUniform->Max.X	*= Multiplier;
		DistUniform->Max.Y	*= Multiplier;
		DistUniform->Max.Z	*= Multiplier;
	}
	else
	{
		debugf(TEXT("UParticleModule::ConvertVectorDistribution> Invalid distribution?"));
		return FALSE;
	}

	// Safety catch to ensure that the distribution lookup tables get rebuilt...
	VectorDist->bIsDirty = TRUE;
	return TRUE;
}

/**
 *	Comparison routine...
 *	Intended for editor-use only, this function will return TRUE if the given
 *	particle module settings are identical to the one the function is called on.
 *
 *	@param	InModule	The module to compare against.
 *
 *	@return	TRUE		If the modules have all the relevant settings the same.
 *			FALSE		If they don't.
 */
UBOOL UParticleModule::IsIdentical_Deprecated(const UParticleModule* InModule) const
{
	// Valid module?
	if (InModule == NULL)
	{
		return FALSE;
	}

	// Same class?
	if (InModule->GetClass() != GetClass())
	{
		return FALSE;
	}

	for (UProperty* Prop = GetClass()->PropertyLink; Prop; Prop = Prop->PropertyLinkNext)
	{
		// only the properties that could have been modified in the editor should be compared
		// (skipping the name and archetype properties, since name will almost always be different)
		UBOOL bConsiderProperty = Prop->ShouldDuplicateValue();
		if (PropertyIsRelevantForIsIdentical_Deprecated(Prop->GetPureName()) == FALSE)
		{
			bConsiderProperty = FALSE;
		}

		if (bConsiderProperty)
		{
			for (INT i = 0; i < Prop->ArrayDim; i++)
			{
				if (!Prop->Matches(this, InModule, i, FALSE, PPF_DeepComparison))
				{
					return FALSE;
				}
			}
		}
	}

	return TRUE;
}

/**
 *	Used by the comparison routine to check for properties that are irrelevant.
 *
 *	@param	InPropName	The name of the property being checked.
 *
 *	@return	TRUE		If the property is relevant.
 *			FALSE		If it isn't.
 */
UBOOL UParticleModule::PropertyIsRelevantForIsIdentical_Deprecated(const FName& InPropName) const
{
#if UE3_RETAIL_TD
	return !IdenticalIgnoreProperties.ContainsItem(InPropName);
#else
	static TArray<FName> IdenticalIgnoreProperties_ParticleModule;
	static TArray<FName> IdenticalIgnoreProperties_ParticleModuleRequired;
	if( IdenticalIgnoreProperties_ParticleModule.Num() == 0 )
	{
		IdenticalIgnoreProperties_ParticleModule.AddItem(FName(TEXT("bSpawnModule")));
		IdenticalIgnoreProperties_ParticleModule.AddItem(FName(TEXT("bUpdateModule")));
		IdenticalIgnoreProperties_ParticleModule.AddItem(FName(TEXT("bFinalUpdateModule")));
		IdenticalIgnoreProperties_ParticleModule.AddItem(FName(TEXT("bCurvesAsColor")));
		IdenticalIgnoreProperties_ParticleModule.AddItem(FName(TEXT("b3DDrawMode")));
		IdenticalIgnoreProperties_ParticleModule.AddItem(FName(TEXT("bSupported3DDrawMode")));
		IdenticalIgnoreProperties_ParticleModule.AddItem(FName(TEXT("bEditable")));
		IdenticalIgnoreProperties_ParticleModule.AddItem(FName(TEXT("ModuleEditorColor")));
		IdenticalIgnoreProperties_ParticleModule.AddItem(FName(TEXT("IdenticalIgnoreProperties")));
		IdenticalIgnoreProperties_ParticleModule.AddItem(FName(TEXT("LODValidity")));
		IdenticalIgnoreProperties_ParticleModuleRequired.AddItem(FName(TEXT("SpawnRate")));
		IdenticalIgnoreProperties_ParticleModuleRequired.AddItem(FName(TEXT("ParticleBurstMethod")));
		IdenticalIgnoreProperties_ParticleModuleRequired.AddItem(FName(TEXT("BurstList")));
	}
	for (INT IgnoreIndex = 0; IgnoreIndex < IdenticalIgnoreProperties_ParticleModule.Num(); IgnoreIndex++)
	{
		if (IdenticalIgnoreProperties_ParticleModule(IgnoreIndex) == InPropName)
		{
			return FALSE;
		}
	}
	if( IsA( UParticleModuleRequired::StaticClass() ) )
	{
		for (INT IgnoreIndex = 0; IgnoreIndex < IdenticalIgnoreProperties_ParticleModuleRequired.Num(); IgnoreIndex++)
		{
			if (IdenticalIgnoreProperties_ParticleModuleRequired(IgnoreIndex) == InPropName)
			{
				return FALSE;
			}
		}
	}
	return TRUE;
#endif
}

/**
 *	Generates a new module for LOD levels, setting the values appropriately.
 *	Note that the module returned could simply be the module it was called on.
 *
 *	@param	SourceLODLevel		The source LODLevel
 *	@param	DestLODLevel		The destination LODLevel
 *	@param	Percentage			The percentage value that should be used when setting values
 *
 *	@return	UParticleModule*	The generated module, or this if percentage == 100.
 */
UParticleModule* UParticleModule::GenerateLODModule(UParticleLODLevel* SourceLODLevel, UParticleLODLevel* DestLODLevel, FLOAT Percentage, 
	UBOOL bGenerateModuleData, UBOOL bForceModuleConstruction)
{
	if (WillGeneratedModuleBeIdentical(SourceLODLevel, DestLODLevel, Percentage) && !bForceModuleConstruction)
	{
		LODValidity |= (1 << DestLODLevel->Level);
		return this;
	}

	// Otherwise, construct a new object and set the values appropriately... if required.
	UParticleModule* NewModule = NULL;

	UObject* DupObject = UObject::StaticDuplicateObject(this, this, GetOuter(), TEXT("None"));
	if (DupObject)
	{
		NewModule = CastChecked<UParticleModule>(DupObject);
		NewModule->LODValidity = (1 << DestLODLevel->Level);
		if (bGenerateModuleData)
		{
			if (NewModule->GenerateLODModuleValues(this, Percentage, DestLODLevel) == FALSE)
			{
				FString NameDump;
				GetName(NameDump);
				debugf(TEXT("ERROR - GenerateFromLODLevel - Failed to generate LOD module values for %s!"), *NameDump);
				NewModule = NULL;
			}
		}
	}
	
	return NewModule;
}

/**
 *	Returns TRUE if the module validiy flags indicate this module is used in the given LOD level.
 *
 *	@param	SourceLODIndex		The index of the source LODLevel
 *
 *	@return	UBOOL				TRUE if the generated module is used, FALSE if not.
 */
UBOOL UParticleModule::IsUsedInLODLevel(INT SourceLODIndex) const
{
	if ((SourceLODIndex >= 0) && (SourceLODIndex <= 7))
	{
		return ((LODValidity & (1 << SourceLODIndex)) != 0);
	}
	return FALSE;
}

/**
 *	Retrieve the ParticleSysParams associated with this module.
 *
 *	@param	ParticleSysParamList	The list of FParticleSysParams to add to
 */
void UParticleModule::GetParticleSysParamsUtilized(TArray<FString>& ParticleSysParamList)
{
}
						   
/**
 *	Retrieve the distributions that use ParticleParameters in this module.
 *
 *	@param	ParticleParameterList	The list of ParticleParameter distributions to add to
 */
void UParticleModule::GetParticleParametersUtilized(TArray<FString>& ParticleParameterList)
{
	for (TFieldIterator<UStructProperty> It(GetClass()); It; ++It)
	{
		// attempt to get a distribution from a random struct property
		UObject* Distribution = FRawDistribution::TryGetDistributionObjectFromRawDistributionProperty(*It, (BYTE*)this);
		if (Distribution)
		{
			UDistributionFloatParticleParameter* FloatPP = Cast<UDistributionFloatParticleParameter>(Distribution);
			UDistributionVectorParticleParameter* VectorPP = Cast<UDistributionVectorParticleParameter>(Distribution);

			// only handle particle param types
			if (FloatPP)
			{
				ParticleParameterList.AddItem(
					FString::Printf(
						TEXT("FLOAT : %32s - MinIn %10.5f, MaxIn %10.5f, MinOut %10.5f, MaxOut %10.5f, Mode %10s, Constant %10.5f\n"),
						*(FloatPP->ParameterName.ToString()),
						FloatPP->MinInput,
						FloatPP->MaxInput,
						FloatPP->MinOutput,
						FloatPP->MaxOutput,
						(FloatPP->ParamMode == DPM_Normal) ? TEXT("Normal") :
							(FloatPP->ParamMode == DPM_Abs) ? TEXT("Absolute") :
								(FloatPP->ParamMode == DPM_Direct) ? TEXT("Direct") :
									TEXT("????"),
						FloatPP->Constant)
						);
			}
			else 
			if (VectorPP)
			{
				FString ParamString;

				ParamString = FString::Printf(TEXT("VECTOR: %32s - "), *(VectorPP->ParameterName.ToString()));
				ParamString += FString::Printf(TEXT("MinIn %10.5f,%10.5f,%10.5f, "), 
					VectorPP->MinInput.X, VectorPP->MinInput.Y, VectorPP->MinInput.Z);
				ParamString += FString::Printf(TEXT("MaxIn %10.5f,%10.5f,%10.5f, "),
					VectorPP->MaxInput.X, VectorPP->MaxInput.Y, VectorPP->MaxInput.Z);
				ParamString += FString::Printf(TEXT("MinOut %10.5f,%10.5f,%10.5f, "),
						VectorPP->MinOutput.X, VectorPP->MinOutput.Y, VectorPP->MinOutput.Z);
				ParamString += FString::Printf(TEXT("MaxOut %10.5f,%10.5f,%10.5f, "),
						VectorPP->MaxOutput.X, VectorPP->MaxOutput.Y, VectorPP->MaxOutput.Z);
				ParamString += FString::Printf(TEXT("Mode %10s,%10s,%10s, "),
						(VectorPP->ParamModes[0] == DPM_Normal) ? TEXT("Normal") :
							(VectorPP->ParamModes[0] == DPM_Abs) ? TEXT("Absolute") :
								(VectorPP->ParamModes[0] == DPM_Direct) ? TEXT("Direct") :
									TEXT("????"),
						(VectorPP->ParamModes[1] == DPM_Normal) ? TEXT("Normal") :
							(VectorPP->ParamModes[1] == DPM_Abs) ? TEXT("Absolute") :
								(VectorPP->ParamModes[1] == DPM_Direct) ? TEXT("Direct") :
									TEXT("????"),
						(VectorPP->ParamModes[2] == DPM_Normal) ? TEXT("Normal") :
							(VectorPP->ParamModes[2] == DPM_Abs) ? TEXT("Absolute") :
								(VectorPP->ParamModes[2] == DPM_Direct) ? TEXT("Direct") :
									TEXT("????"));
				ParamString += FString::Printf(TEXT("Constant %10.5f,%10.5f,%10.5f\n"),
						VectorPP->Constant.X, VectorPP->Constant.Y, VectorPP->Constant.Z);
				ParticleParameterList.AddItem(ParamString);
			}
		}
	}
}

#if !UE3_RETAIL_TD
/** 
 *	Prepare a random seed instance payload...
 *
 *	@param	Owner					The emitter instance that owns this module
 *	@param	InRandSeedPayload		The random seed instance payload to initialize
 *	@param	InRandSeedInfo			The random seed info of the module
 *
 *	@return	UINT					0xffffffff is failed
 */
UINT UParticleModule::PrepRandomSeedInstancePayload(FParticleEmitterInstance* Owner, FParticleRandomSeedInstancePayload* InRandSeedPayload, const FParticleRandomSeedInfo& InRandSeedInfo)
{
	if (InRandSeedPayload != NULL)
	{
		appMemzero(InRandSeedPayload, sizeof(FParticleRandomSeedInstancePayload));

		// See if the parameter is set on the instance...
		if ((Owner != NULL) && (Owner->Component != NULL) && (InRandSeedInfo.bGetSeedFromInstance == TRUE))
		{
			FLOAT SeedValue;
			if (Owner->Component->GetFloatParameter(InRandSeedInfo.ParameterName, SeedValue) == TRUE)
			{
				if (InRandSeedInfo.bInstanceSeedIsIndex == FALSE)
				{
					InRandSeedPayload->RandomStream.Initialize(appRound(SeedValue));
				}
				else
				{
					if (InRandSeedInfo.RandomSeeds.Num() > 0)
					{
						INT Index = Min<INT>((InRandSeedInfo.RandomSeeds.Num() - 1), appTrunc(SeedValue));
						InRandSeedPayload->RandomStream.Initialize(InRandSeedInfo.RandomSeeds(Index));
						return 0;
					}
					else
					{
						return 0xffffffff;
					}
				}
				return 0;
			}
		}

		// Pick a seed to use and initialize it!!!!
		if (InRandSeedInfo.RandomSeeds.Num() > 0)
		{
			InRandSeedPayload->RandomStream.Initialize(InRandSeedInfo.RandomSeeds(0));
			return 0;
		}
	}
	return 0xffffffff;
}

/**
 *	Set the random seed info entry at the given index to the given seed
 *
 *	@param	InIndex			The index of the entry to set
 *	@param	InRandomSeed	The seed to set the entry to
 *
 *	@return	UBOOL			TRUE if successful; FALSE if not (not found, etc.)
 */
UBOOL UParticleModule::SetRandomSeedEntry(INT InIndex, INT InRandomSeed)
{
	FParticleRandomSeedInfo* SeedInfo = GetRandomSeedInfo();
	if (SeedInfo != NULL)
	{
		if (SeedInfo->RandomSeeds.Num() <= InIndex)
		{
			SeedInfo->RandomSeeds.AddZeroed(InIndex - SeedInfo->RandomSeeds.Num() + 1);
		}

		SeedInfo->RandomSeeds(InIndex) = InRandomSeed;
		return TRUE;
	}
	return FALSE;
}
#endif

#if UE3_RETAIL_TD
IMPLEMENT_CLASS(UParticleModuleTypeDataBeam);
IMPLEMENT_CLASS(UParticleModuleTypeDataTrail);

FParticleEmitterInstance* UParticleModuleTypeDataBeam::CreateInstance(
	UParticleEmitter* InEmitterParent, UParticleSystemComponent* InComponent)
{
	SetToSensibleDefaults(InEmitterParent);
	FParticleEmitterInstance* Instance = new FParticleBeamEmitterInstance();
	Instance->InitParameters(InEmitterParent, InComponent, TRUE);
	return Instance;
}

FParticleEmitterInstance* UParticleModuleTypeDataTrail::CreateInstance(
	UParticleEmitter* InEmitterParent, UParticleSystemComponent* InComponent)
{
	SetToSensibleDefaults(InEmitterParent);
	FParticleEmitterInstance* Instance = new FParticleTrailEmitterInstance();
	Instance->InitParameters(InEmitterParent, InComponent, TRUE);
	return Instance;
}

void UParticleModuleTypeDataBeam::Spawn(FParticleEmitterInstance* Owner, INT Offset, FLOAT)
{
	if (EndPointMethod == PEBEPM_Distribution_Constant)
	{
		SPAWN_INIT;
		PARTICLE_ELEMENT(FVector, Tangent);
		Tangent = EndPointDirection.GetValue(Owner->EmitterTime, Owner->Component);
	}
}

UINT UParticleModuleTypeDataBeam::RequiredBytes(FParticleEmitterInstance*)
{
	return EndPointMethod == PEBEPM_Distribution_Constant ? sizeof(FVector) : 0;
}

static_assert(sizeof(UParticleModuleTypeDataBeam) == 0xf0);
static_assert(offsetof(UParticleModuleTypeDataBeam, EndPointMethod) == 0x55);
static_assert(offsetof(UParticleModuleTypeDataBeam, EndPointDirection) == 0xcc);
static_assert(sizeof(UParticleModuleTypeDataTrail) == 0x84);
// The legacy instances have no additional state or dynamic packet override.
static_assert(sizeof(FParticleBeamEmitterInstance) == sizeof(FParticleEmitterInstance));
static_assert(sizeof(FParticleTrailEmitterInstance) == sizeof(FParticleEmitterInstance));

static_assert(sizeof(UParticleModule) == 0x54);
static_assert(sizeof(UParticleModuleTypeDataBase) == 0x54);
static_assert(offsetof(UParticleModule, ModuleEditorColor) == 0x40);
static_assert(offsetof(UParticleModule, LODValidity) == 0x44);
static_assert(offsetof(UParticleModule, IdenticalIgnoreProperties) == 0x48);

namespace UE3::RetailEngine
{
UClass* StaticClassParticleModule()
{
	return UParticleModule::StaticClass();
}

UClass* StaticClassParticleModuleTypeDataBeam()
{
	return UParticleModuleTypeDataBeam::StaticClass();
}

UClass* StaticClassParticleModuleTypeDataTrail()
{
	return UParticleModuleTypeDataTrail::StaticClass();
}

UClass* StaticClassParticleModuleTypeDataBase()
{
	return UParticleModuleTypeDataBase::StaticClass();
}
}
#endif

#if UE3_RETAIL_NATIVE_LOOKUP
static_assert(sizeof(UParticleModuleUberBase) == 0x60);
static_assert(sizeof(UParticleModuleUberLTISIVCL) == 0x108);
static_assert(sizeof(UParticleModuleUberLTISIVCLIL) == 0x124);
static_assert(sizeof(UParticleModuleUberLTISIVCLILIRSSBLIRR) == 0x17c);
static_assert(sizeof(UParticleModuleUberRainDrops) == 0xe8);
static_assert(sizeof(UParticleModuleUberRainImpacts) == 0x180);
static_assert(sizeof(UParticleModuleUberRainSplashA) == 0x10c);
static_assert(sizeof(UParticleModuleUberRainSplashB) == 0x10c);
IMPLEMENT_CLASS(UParticleModuleUberBase);
#include "ParticleModules_Uber.inl"
#endif
