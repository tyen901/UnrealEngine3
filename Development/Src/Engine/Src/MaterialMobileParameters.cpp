/*=============================================================================
	MaterialMobileParameters.cpp: Mobile material parameter access.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "EngineMaterialClasses.h"
#if WITH_EDITOR
#include "MaterialInstanceConstant.h"
#endif

UBOOL UMaterialInterface::GetMobileScalarParameterValue(FName ParameterName, FLOAT& OutValue)
{
	//@todo. Do we need a faster way to do this?
	if (ParameterName == NAME_MobileSpecularPower)
	{
		OutValue = MobileSpecularPower;
		return TRUE;
	}
	else if (ParameterName == NAME_MobileEnvironmentAmount)
	{
		OutValue = MobileEnvironmentAmount;
		return TRUE;
	}
	else if (ParameterName == NAME_MobileEnvironmentFresnelAmount)
	{
		OutValue = MobileEnvironmentFresnelAmount;
		return TRUE;
	}
	else if (ParameterName == NAME_MobileEnvironmentFresnelExponent)
	{
		OutValue = MobileEnvironmentFresnelExponent;
		return TRUE;
	}
	else if (ParameterName == NAME_MobileRimLightingStrength)
	{
		OutValue = MobileRimLightingStrength;
		return TRUE;
	}
	else if (ParameterName == NAME_MobileRimLightingExponent)
	{
		OutValue = MobileRimLightingExponent;
		return TRUE;
	}
	else if (ParameterName == NAME_MobileBumpOffsetReferencePlane)
	{
		OutValue = MobileBumpOffsetReferencePlane;
		return TRUE;
	}
	else if (ParameterName == NAME_MobileBumpOffsetHeightRatio)
	{
		OutValue = MobileBumpOffsetHeightRatio;
		return TRUE;
	}
	else if (ParameterName == NAME_MobileTransformCenterX)
	{
		OutValue = MobileTransformCenterX;
		return TRUE;
	}
	else if (ParameterName == NAME_MobileTransformCenterY)
	{
		OutValue = MobileTransformCenterY;
		return TRUE;
	}
	else if (ParameterName == NAME_MobilePannerSpeedX)
	{
		OutValue = MobilePannerSpeedX;
		return TRUE;
	}
	else if (ParameterName == NAME_MobilePannerSpeedY)
	{
		OutValue = MobilePannerSpeedY;
		return TRUE;
	}
	else if (ParameterName == NAME_MobileRotateSpeed)
	{
		OutValue = MobileRotateSpeed;
		return TRUE;
	}
	else if (ParameterName == NAME_MobileFixedScaleX)
	{
		OutValue = MobileFixedScaleX;
		return TRUE;
	}
	else if (ParameterName == NAME_MobileFixedScaleY)
	{
		OutValue = MobileFixedScaleY;
		return TRUE;
	}
	else if (ParameterName == NAME_MobileSineScaleX)
	{
		OutValue = MobileSineScaleX;
		return TRUE;
	}
	else if (ParameterName == NAME_MobileSineScaleY)
	{
		OutValue = MobileSineScaleY;
		return TRUE;
	}
	else if (ParameterName == NAME_MobileSineScaleFrequencyMultipler)
	{
		OutValue = MobileSineScaleFrequencyMultipler;
		return TRUE;
	}
	else if (ParameterName == NAME_MobileFixedOffsetX)
	{
		OutValue = MobileFixedOffsetX;
		return TRUE;
	}
	else if (ParameterName == NAME_MobileFixedOffsetY)
	{
		OutValue = MobileFixedOffsetY;
		return TRUE;
	}
	else if (ParameterName == NAME_MobileTangentVertexFrequencyMultiplier)
	{
		OutValue = MobileTangentVertexFrequencyMultiplier;
		return TRUE;
	}
	else if (ParameterName == NAME_MobileVerticalFrequencyMultiplier)
	{
		OutValue = MobileVerticalFrequencyMultiplier;
		return TRUE;
	}
	else if (ParameterName == NAME_MobileMaxVertexMovementAmplitude)
	{
		OutValue = MobileMaxVertexMovementAmplitude;
		return TRUE;
	}
	else if (ParameterName == NAME_MobileSwayFrequencyMultiplier)
	{
		OutValue = MobileSwayFrequencyMultiplier;
		return TRUE;
	}
	else if (ParameterName == NAME_MobileSwayMaxAngle)
	{
		OutValue = MobileSwayMaxAngle;
		return TRUE;
	}
	else if (ParameterName == NAME_MobileOpacityMultiplier)
	{
		OutValue = MobileOpacityMultiplier;
		return TRUE;
	}

	return FALSE;
}

UBOOL UMaterialInterface::GetMobileTextureParameterValue(FName ParameterName, UTexture*& OutValue)
{
	if (ParameterName == NAME_MobileBaseTexture)
	{
		OutValue = MobileBaseTexture ? MobileBaseTexture : (GEngine ? GEngine->DefaultTexture : NULL);
		return TRUE;
	}
	else if (ParameterName == NAME_MobileNormalTexture)
	{
		OutValue = MobileNormalTexture;
		return TRUE;
	}
	else if (ParameterName == NAME_MobileEmissiveTexture)
	{
		OutValue = MobileEmissiveTexture;
		return TRUE;
	}
	else if (ParameterName == NAME_MobileEnvironmentTexture)
	{
		OutValue = MobileEnvironmentTexture;
		return TRUE;
	}
	else if (ParameterName == NAME_MobileMaskTexture)
	{
		OutValue = MobileMaskTexture;
		return TRUE;
	}
	else if (ParameterName == NAME_MobileDetailTexture)
	{
		OutValue = MobileDetailTexture;
		return TRUE;
	}
	else if (ParameterName == NAME_MobileDetailTexture2)
	{
		OutValue = MobileDetailTexture2;
		return TRUE;
	}
	else if (ParameterName == NAME_MobileDetailTexture3)
	{
		OutValue = MobileDetailTexture3;
		return TRUE;
	}
	
	return FALSE;
}

UBOOL UMaterialInterface::GetMobileVectorParameterValue(FName ParameterName, FLinearColor& OutValue)
{
	if (ParameterName == NAME_MobileSpecularColor)
	{
		OutValue = MobileSpecularColor;
		return TRUE;
	}
	else if (ParameterName == NAME_MobileEmissiveColor)
	{
		OutValue = MobileEmissiveColor;
		return TRUE;
	}
	else if (ParameterName == NAME_MobileEnvironmentColor)
	{
		OutValue = MobileEnvironmentColor;
		return TRUE;
	}
	else if (ParameterName == NAME_MobileRimLightingColor)
	{
		OutValue = MobileRimLightingColor;
		return TRUE;
	}
	else if (ParameterName == NAME_MobileDefaultUniformColor)
	{
		OutValue = MobileDefaultUniformColor;
		return TRUE;
	}

	return FALSE;
}

/**
 * Returns True if this material is a valid mobile value source for the specified value source.
 *
 * @param InSource The mobile value source to use with this material.
 */
UBOOL UMaterialInterface::IsValidMobileValueSource (const EMobileValueSource InSource) const
{
	// NOTE: We can't currently know whether the mesh will have vertex color data when processing materials
	const UBOOL bHaveVertexColors = TRUE;

	const UBOOL bIsValid =
		(InSource == MVS_Constant) ||
		((InSource >= MVS_VertexColorRed) && (InSource <= MVS_VertexColorAlpha) && bHaveVertexColors) ||
		((InSource >= MVS_BaseTextureRed) && (InSource <= MVS_BaseTextureAlpha) && (MobileBaseTexture != NULL)) ||
		((InSource >= MVS_MaskTextureRed) && (InSource <= MVS_MaskTextureAlpha) && (MobileMaskTexture != NULL)) ||
		((InSource == MVS_NormalTextureAlpha) && (MobileNormalTexture != NULL)) ||
		((InSource >= MVS_EmissiveTextureRed) && (InSource <= MVS_EmissiveTextureAlpha) && (MobileEmissiveTexture != NULL));

	return bIsValid;
}

#if !UE3_RETAIL_NATIVE_LOOKUP
/**
 * Determines the texel on the physical material mask that was hit and returns the physical material corresponding to hit texel's color
 * 
 * @param HitUV the UV that was hit during collision.
 */
UPhysicalMaterial* UMaterialInterface::DetermineMaskedPhysicalMaterialFromUV( const FVector2D& UV ) const
{
	// The return value 
	UPhysicalMaterial* RetMaterial = NULL;
	if( HasValidPhysicalMaterialMask() )
	{	
		UTexture2D* MaskTexture = GetPhysicalMaterialMaskTexture();
		// If we are at this point the mask texture should be valid
		check( MaskTexture );

		// The width and height of the mask texture
		const UINT MaskWidth = (UINT)(MaskTexture->GetSurfaceWidth());
		const UINT MaskHeight = (UINT)(MaskTexture->GetSurfaceHeight());

		// The number of bytes  needed to store all 1 bit pixels in a line of pixels is the width of the image divided by the number of bits in a byte
		const UINT BytesPerLine = MaskWidth / 8;

		// Nearest texel (point sample texture lookup)
		FLOAT BoundX = UV.X - appFloor(UV.X); // convert UVs from large range into 0-1
		const UINT NearestTexelX = Clamp<UINT>(appRound( BoundX * MaskWidth ), 0, MaskWidth - 1);
		FLOAT BoundY = UV.Y - appFloor(UV.Y);
		const UINT NearestTexelY = Clamp<UINT>(appRound( BoundY * MaskHeight ), 0, MaskHeight - 1);	

		// The index to the byte in the image data that contains the nearest texel
		const UINT ByteIndexX = NearestTexelX / 8;
		
		// Get the texel data to determine the color of the hit texel
		const TArray<BYTE>& Texels = MaskTexture->AccessSystemMemoryData();
		
		// The byte that contains the hit texel 
		const BYTE TexelByte = Texels( NearestTexelY * BytesPerLine + ByteIndexX );
		
			
		// Get the actual bit index that was hit.  We will use this index to look at the actual bit in the Byte that contains our hit texel.
		// If the texel index is less than 8, just use that as the bit index, 
		// otherwise the bit that corresponds to the hit texel is: texel index - byte containing the pixel * num bits in a byte).  
		const BYTE TexelBitIndex = NearestTexelX < 8 ? NearestTexelX : (NearestTexelX - ByteIndexX*8);

		// Determine state of the bit, (account for most significant bit as left most texel)
		if( ( TexelByte & ( 1<<(7-TexelBitIndex) ) ) != 0 )
		{
			// The bit is set which means its black
			// Texel is black at this spot so return the black phys mat
			RetMaterial = GetBlackPhysicalMaterial();
		}
		else
		{
			// The bit is not set which means its white
			// Texel is white at this spot so return the white phys mat
			RetMaterial = GetWhitePhysicalMaterial();
		}
	}
	else
	{
		// Invalid physical material mask setup.  Log a warning
		GWarn->Logf(TEXT("Physical material mask is not valid.  The masked texture must be PF_A1 format, and all physical material mask entries on the material must be valid."));
	}

	return RetMaterial;
}
#endif

/**
 *	Retrieve the list of mobile parameter group names.
 *
 *	@param	OutGroupNames		TArray filled with the group names
 */
void UMaterialInterface::GetMobileParameterGroupNames(TArray<FName>& OutGroupNames)
{
	OutGroupNames.Empty();
	OutGroupNames.AddItem(NAME_Base);
	OutGroupNames.AddItem(NAME_Specular);
	OutGroupNames.AddItem(NAME_Emissive);
	OutGroupNames.AddItem(NAME_Environment);
	OutGroupNames.AddItem(NAME_RimLighting);
	OutGroupNames.AddItem(NAME_BumpOffset);
	OutGroupNames.AddItem(NAME_Masking);
	OutGroupNames.AddItem(NAME_TextureBlending);
	OutGroupNames.AddItem(NAME_ColorBlending);
	OutGroupNames.AddItem(NAME_TextureTransform);
	OutGroupNames.AddItem(NAME_VertexAnimation);
}

/**
 *	Retrieve the list of mobile scalar parameter names for the given group.
 *
 *	@param	InGroupName			Name of the group
 *	@param	OutParamNames		TArray filled with the parameter names
 *	@return	UBOOL				TRUE if group was valid, FALSE if not
 */
UBOOL UMaterialInterface::GetMobileScalarParameterNamesForGroup(FName& InGroupName, TArray<FName>& OutParamNames)
{
	OutParamNames.Empty();

	if (InGroupName == NAME_Base)
	{
		// No scalars... but valid group
		return TRUE;
	}
	else if (InGroupName == NAME_Specular)
	{
		OutParamNames.AddItem(NAME_MobileSpecularPower);
		return TRUE;
	}
	else if (InGroupName == NAME_Emissive)
	{
		// No scalars... but valid group
		return TRUE;
	}
	else if (InGroupName == NAME_Environment)
	{
		OutParamNames.AddItem(NAME_MobileEnvironmentAmount);
		OutParamNames.AddItem(NAME_MobileEnvironmentFresnelAmount);
		OutParamNames.AddItem(NAME_MobileEnvironmentFresnelExponent);
		return TRUE;
	}
	else if (InGroupName == NAME_RimLighting)
	{
		OutParamNames.AddItem(NAME_MobileRimLightingStrength);
		OutParamNames.AddItem(NAME_MobileRimLightingExponent);
		return TRUE;
	}
	else if (InGroupName == NAME_BumpOffset)
	{
		OutParamNames.AddItem(NAME_MobileBumpOffsetReferencePlane);
		OutParamNames.AddItem(NAME_MobileBumpOffsetHeightRatio);
		return TRUE;
	}
	else if (InGroupName == NAME_Masking)
	{
		OutParamNames.AddItem(NAME_MobileOpacityMultiplier);
		return TRUE;
	}
	else if (InGroupName == NAME_TextureBlending)
	{
		// No scalars... but valid group
		return TRUE;
	}
	else if (InGroupName == NAME_ColorBlending)
	{
		// No scalars... but valid group
		return TRUE;
	}
	else if (InGroupName == NAME_TextureTransform)
	{
		OutParamNames.AddItem(NAME_MobileTransformCenterX);
		OutParamNames.AddItem(NAME_MobileTransformCenterY);
		OutParamNames.AddItem(NAME_MobilePannerSpeedX);
		OutParamNames.AddItem(NAME_MobilePannerSpeedY);
		OutParamNames.AddItem(NAME_MobileRotateSpeed);
		OutParamNames.AddItem(NAME_MobileFixedScaleX);
		OutParamNames.AddItem(NAME_MobileFixedScaleY);
		OutParamNames.AddItem(NAME_MobileSineScaleX);
		OutParamNames.AddItem(NAME_MobileSineScaleY);
		OutParamNames.AddItem(NAME_MobileSineScaleFrequencyMultipler);
		OutParamNames.AddItem(NAME_MobileFixedOffsetX);
		OutParamNames.AddItem(NAME_MobileFixedOffsetY);
		return TRUE;
	}
	else if (InGroupName == NAME_VertexAnimation)
	{
		OutParamNames.AddItem(NAME_MobileTangentVertexFrequencyMultiplier);
		OutParamNames.AddItem(NAME_MobileVerticalFrequencyMultiplier);
		OutParamNames.AddItem(NAME_MobileMaxVertexMovementAmplitude);
		OutParamNames.AddItem(NAME_MobileSwayFrequencyMultiplier);
		OutParamNames.AddItem(NAME_MobileSwayMaxAngle);
		return TRUE;
	}
	
	// Unknown group!
	return FALSE;
}

/**
 *	Retrieve the list of mobile vector parameter names for the given group.
 *
 *	@param	InGroupName			Name of the group
 *	@param	OutParamNames		TArray filled with the parameter names
 *	@return	UBOOL				TRUE if group was valid, FALSE if not
 */
UBOOL UMaterialInterface::GetMobileVectorParameterNamesForGroup(FName& InGroupName, TArray<FName>& OutParamNames)
{
	OutParamNames.Empty();

	if (InGroupName == NAME_Base)
	{
		// No vectors... but valid group
		return TRUE;
	}
	else if (InGroupName == NAME_Specular)
	{
		OutParamNames.AddItem(NAME_MobileSpecularColor);
	}
	else if (InGroupName == NAME_Emissive)
	{
		OutParamNames.AddItem(NAME_MobileEmissiveColor);
	}
	else if (InGroupName == NAME_Environment)
	{
		OutParamNames.AddItem(NAME_MobileEnvironmentColor);
	}
	else if (InGroupName == NAME_RimLighting)
	{
		OutParamNames.AddItem(NAME_MobileRimLightingColor);
	}
	else if (InGroupName == NAME_BumpOffset)
	{
		// No vectors... but valid group
		return TRUE;
	}
	else if (InGroupName == NAME_Masking)
	{
		// No vectors... but valid group
		return TRUE;
	}
	else if (InGroupName == NAME_TextureBlending)
	{
		// No vectors... but valid group
		return TRUE;
	}
	else if (InGroupName == NAME_ColorBlending)
	{
		OutParamNames.AddItem(NAME_MobileDefaultUniformColor);
	}
	else if (InGroupName == NAME_TextureTransform)
	{
		// No vectors... but valid group
		return TRUE;
	}
	else if (InGroupName == NAME_VertexAnimation)
	{
		// No vectors... but valid group
		return TRUE;
	}

	// Unknown group!
	return FALSE;
}

/**
 *	Retrieve the list of mobile texture parameter names for the given group.
 *
 *	@param	InGroupName			Name of the group
 *	@param	OutParamNames		TArray filled with the parameter names
 *	@return	UBOOL				TRUE if group was valid, FALSE if not
 */
UBOOL UMaterialInterface::GetMobileTextureParameterNamesForGroup(FName& InGroupName, TArray<FName>& OutParamNames)
{
	OutParamNames.Empty();

	if (InGroupName == NAME_Base)
	{
		OutParamNames.AddItem(NAME_MobileBaseTexture);
		OutParamNames.AddItem(NAME_MobileNormalTexture);
		return TRUE;
	}
	else if (InGroupName == NAME_Specular)
	{
		// No textures... but valid group
		return TRUE;
	}
	else if (InGroupName == NAME_Emissive)
	{
		OutParamNames.AddItem(NAME_MobileEmissiveTexture);
		return TRUE;
	}
	else if (InGroupName == NAME_Environment)
	{
		OutParamNames.AddItem(NAME_MobileEnvironmentTexture);
		return TRUE;
	}
	else if (InGroupName == NAME_RimLighting)
	{
		// No textures... but valid group
		return TRUE;
	}
	else if (InGroupName == NAME_BumpOffset)
	{
		// No textures... but valid group
		return TRUE;
	}
	else if (InGroupName == NAME_Masking)
	{
		OutParamNames.AddItem(NAME_MobileMaskTexture);
		return TRUE;
	}
	else if (InGroupName == NAME_TextureBlending)
	{
		OutParamNames.AddItem(NAME_MobileDetailTexture);
		OutParamNames.AddItem(NAME_MobileDetailTexture2);
		OutParamNames.AddItem(NAME_MobileDetailTexture3);
		return TRUE;
	}
	else if (InGroupName == NAME_ColorBlending)
	{
		// No textures... but valid group
		return TRUE;
	}
	else if (InGroupName == NAME_TextureTransform)
	{
		// No textures... but valid group
		return TRUE;
	}
	else if (InGroupName == NAME_VertexAnimation)
	{
		// No textures... but valid group
		return TRUE;
	}

	// Unknown group!
	return FALSE;
}

/**
 *	See if the given mobile group is enabled for this material chain
 *
 *	@param	InGroupName		Name of the group
 *	@return	UBOOL			TRUE if it is enabled, FALSE if not
 */
UBOOL UMaterial::IsMobileGroupEnabled(FName& InGroupName)
{
	if (InGroupName == NAME_Base)
	{
		// this is always enabled...
		return TRUE;
	}
	else if (InGroupName == NAME_Specular)
	{
		return bUseMobileSpecular;
	}
	else if (InGroupName == NAME_Emissive)
	{
		return 
			(((MobileEmissiveColorSource == MECS_Constant) ||
			((MobileEmissiveColorSource == MECS_EmissiveTexture) && (MobileEmissiveTexture != NULL)) ||
			((MobileEmissiveColorSource == MECS_BaseTexture) && (MobileBaseTexture != NULL))) &&
			IsValidMobileValueSource((EMobileValueSource)MobileEmissiveMaskSource));
	}
	else if (InGroupName == NAME_Environment)
	{
		// Environment group - dependent on MobileEnvironmentMaskSource
		return 
			((MobileEnvironmentTexture != NULL) &&
			 IsValidMobileValueSource((EMobileValueSource)MobileEnvironmentMaskSource));
	}
	else if (InGroupName == NAME_RimLighting)
	{
		return 
			((MobileRimLightingStrength > KINDA_SMALL_NUMBER) &&
			IsValidMobileValueSource((EMobileValueSource)MobileRimLightingMaskSource));
	}
	else if (InGroupName == NAME_BumpOffset)
	{
		// BumpOffset group - dependent on bUseMobileBumpOffset
		return (bUseMobileBumpOffset && (MobileMaskTexture == NULL));
	}
	else if (InGroupName == NAME_Masking)
	{
		//@todo. Fix this up
		// Masking group - dependent on ???
		return TRUE;
	}
	else if (InGroupName == NAME_TextureBlending)
	{
		//@todo. Fix this up
		// TextureBlending group - dependent on MobileTextureBlendFactorSource
		return TRUE;
	}
	else if (InGroupName == NAME_ColorBlending)
	{
		// ColorBlending group - dependent on bUseMobileUniformColorMultiply || bUseMobileVertexColorMultiply
		return (bUseMobileUniformColorMultiply || bUseMobileVertexColorMultiply);
	}
	else if (InGroupName == NAME_TextureTransform)
	{
		// TextureTransform group - dependent on bBaseTextureTransformed || bEmissiveTextureTransformed || bNormalTextureTransformed || bMaskTextureTransformed || bDetailTextureTransformed
		return (bBaseTextureTransformed || bEmissiveTextureTransformed || bNormalTextureTransformed || bMaskTextureTransformed || bDetailTextureTransformed);
	}
	else if (InGroupName == NAME_VertexAnimation)
	{
		// VertexAnimation group - dependent on bUseMobileWaveVertexMovement
		return bUseMobileWaveVertexMovement;
	}

	// 
	return FALSE;
}

/** Helper function to accumulate all the material constants */
void GatherMaterialKeyData(FProgramKeyData& MaterialKeyData, const UMaterialInterface* MaterialInterface, const UWorld* InWorld)
{
	BYTE LightingModel = MLM_Unlit;
	BYTE BlendMode = BLEND_Opaque;

	//Make sure this isn't one of the material instances that was created in this function!!!
	// Find root material that has all the "real" settings
	//@todo MOBEMU Cast away const (temp)
	const UMaterialInterface* TextureMaterialInterface = MaterialInterface;
	const UMaterialInterface* ParamMaterialInterface = MaterialInterface;
	UMaterial* RootMaterial = const_cast<UMaterialInterface*>(MaterialInterface)->GetMaterial();
	if (RootMaterial != NULL)
	{
		LightingModel = RootMaterial->LightingModel;
		BlendMode = RootMaterial->BlendMode;
		ParamMaterialInterface = RootMaterial;
	}

	MaterialKeyData.AssignProgramKeyValue(FProgramKeyData::PKDT_IsLightingEnabled, (LightingModel != MLM_Unlit) );
	MaterialKeyData.AssignProgramKeyValue(FProgramKeyData::PKDT_BlendMode, (BlendMode));
	MaterialKeyData.AssignProgramKeyValue(FProgramKeyData::PKDT_BaseTextureTexCoordsSource, ParamMaterialInterface->MobileBaseTextureTexCoordsSource );
	MaterialKeyData.AssignProgramKeyValue(FProgramKeyData::PKDT_DetailTextureTexCoordsSource, ParamMaterialInterface->MobileDetailTextureTexCoordsSource );
	if (TextureMaterialInterface->MobileDetailTexture == NULL)
	{
		MaterialKeyData.OverrideProgramKeyValue(FProgramKeyData::PKDT_DetailTextureTexCoordsSource, 0);
	}
	MaterialKeyData.AssignProgramKeyValue(FProgramKeyData::PKDT_MaskTextureTexCoordsSource, ParamMaterialInterface->MobileMaskTextureTexCoordsSource );
	if (TextureMaterialInterface->MobileMaskTexture == NULL)
	{
		MaterialKeyData.OverrideProgramKeyValue(FProgramKeyData::PKDT_MaskTextureTexCoordsSource, 0);
	}

	MaterialKeyData.AssignProgramKeyValue(FProgramKeyData::PKDT_IsBaseTextureTransformed, ParamMaterialInterface->bBaseTextureTransformed);
	MaterialKeyData.AssignProgramKeyValue(FProgramKeyData::PKDT_IsEmissiveTextureTransformed, ParamMaterialInterface->bEmissiveTextureTransformed);
	MaterialKeyData.AssignProgramKeyValue(FProgramKeyData::PKDT_IsNormalTextureTransformed, ParamMaterialInterface->bNormalTextureTransformed);
	MaterialKeyData.AssignProgramKeyValue(FProgramKeyData::PKDT_IsMaskTextureTransformed, ParamMaterialInterface->bMaskTextureTransformed);
	MaterialKeyData.AssignProgramKeyValue(FProgramKeyData::PKDT_IsDetailTextureTransformed, ParamMaterialInterface->bDetailTextureTransformed);

	MaterialKeyData.AssignProgramKeyValue(FProgramKeyData::PKDT_IsSpecularEnabled, ParamMaterialInterface->bUseMobileSpecular );
	MaterialKeyData.AssignProgramKeyValue(FProgramKeyData::PKDT_IsDetailNormalEnabled, ParamMaterialInterface->bUseMobileDetailNormal );
	MaterialKeyData.AssignProgramKeyValue(FProgramKeyData::PKDT_IsPixelSpecularEnabled, ParamMaterialInterface->bUseMobilePixelSpecular );
	MaterialKeyData.AssignProgramKeyValue(FProgramKeyData::PKDT_IsNormalMappingEnabled, (TextureMaterialInterface->MobileNormalTexture != NULL) );

	const UBOOL bUseEnvironmentMapping = (TextureMaterialInterface->MobileEnvironmentTexture != NULL) && TextureMaterialInterface->IsValidMobileValueSource((EMobileValueSource)ParamMaterialInterface->MobileEnvironmentMaskSource);

	MaterialKeyData.AssignProgramKeyValue(FProgramKeyData::PKDT_IsEnvironmentMappingEnabled, bUseEnvironmentMapping );
	MaterialKeyData.AssignProgramKeyValue(FProgramKeyData::PKDT_MobileEnvironmentBlendMode, ParamMaterialInterface->MobileEnvironmentBlendMode);
	MaterialKeyData.AssignProgramKeyValue(FProgramKeyData::PKDT_IsMobileEnvironmentFresnelEnabled, (ParamMaterialInterface->MobileEnvironmentFresnelAmount != 0.0f) );

	if( ParamMaterialInterface->bUseMobileBumpOffset && TextureMaterialInterface->MobileMaskTexture == NULL )
	{
		warnf(NAME_Warning, TEXT( "Missing MobileMaskTexture for bump offset material: %s" ), *TextureMaterialInterface->GetName() );
	}
	const UBOOL bUseBumpOffset = ParamMaterialInterface->bUseMobileBumpOffset && TextureMaterialInterface->MobileMaskTexture != NULL;
	MaterialKeyData.AssignProgramKeyValue(FProgramKeyData::PKDT_IsBumpOffsetEnabled, bUseBumpOffset );

	MaterialKeyData.AssignProgramKeyValue(FProgramKeyData::PKDT_IsUsingOneDetailTexture, (TextureMaterialInterface->MobileDetailTexture != NULL) );
	MaterialKeyData.AssignProgramKeyValue(FProgramKeyData::PKDT_IsUsingTwoDetailTexture, (TextureMaterialInterface->MobileDetailTexture2 != NULL) );
	MaterialKeyData.AssignProgramKeyValue(FProgramKeyData::PKDT_IsUsingThreeDetailTexture, (TextureMaterialInterface->MobileDetailTexture3 != NULL) );
	// if there is a material, like water, that will be broken without this feature, force it to stay as desired and not be overwritten by system settings
	MaterialKeyData.LockProgramKeyValue(FProgramKeyData::PKDT_IsUsingOneDetailTexture, ParamMaterialInterface->bLockColorBlending);
	MaterialKeyData.LockProgramKeyValue(FProgramKeyData::PKDT_IsUsingTwoDetailTexture, ParamMaterialInterface->bLockColorBlending);
	MaterialKeyData.LockProgramKeyValue(FProgramKeyData::PKDT_IsUsingThreeDetailTexture, ParamMaterialInterface->bLockColorBlending);

	MaterialKeyData.AssignProgramKeyValue(FProgramKeyData::PKDT_TextureBlendFactorSource, static_cast<EMobileTextureBlendFactorSource>(ParamMaterialInterface->MobileTextureBlendFactorSource) );
	MaterialKeyData.AssignProgramKeyValue(FProgramKeyData::PKDT_IsWaveVertexMovementEnabled, ParamMaterialInterface->bUseMobileWaveVertexMovement );

	MaterialKeyData.AssignProgramKeyValue(FProgramKeyData::PKDT_SpecularMask, static_cast<EMobileSpecularMask>(MaterialInterface->MobileSpecularMask) );
	MaterialKeyData.AssignProgramKeyValue(FProgramKeyData::PKDT_AmbientOcclusionSource, ParamMaterialInterface->MobileAmbientOcclusionSource );
	MaterialKeyData.AssignProgramKeyValue(FProgramKeyData::PKDT_UseUniformColorMultiply, ParamMaterialInterface->bUseMobileUniformColorMultiply );
	MaterialKeyData.AssignProgramKeyValue(FProgramKeyData::PKDT_UseVertexColorMultiply, ParamMaterialInterface->bUseMobileVertexColorMultiply );

	MaterialKeyData.AssignProgramKeyValue(FProgramKeyData::PKDT_UseLandscapeMonochromeLayerBlending, ParamMaterialInterface->bUseMobileLandscapeMonochromeLayerBlending );

	EMobileColorMultiplySource FinalColorMultiplySource = (EMobileColorMultiplySource)ParamMaterialInterface->MobileColorMultiplySource;
	if(	( FinalColorMultiplySource >= MCMS_MaskTextureRed && FinalColorMultiplySource <= MCMS_MaskTextureAlpha && MaterialInterface->MobileMaskTexture == NULL ) )
	{
		FinalColorMultiplySource = MCMS_None;
	}
	MaterialKeyData.AssignProgramKeyValue(FProgramKeyData::PKDT_ColorMultiplySource, FinalColorMultiplySource );
	MaterialKeyData.AssignProgramKeyValue(FProgramKeyData::PKDT_UseFallbackStreamColor, 0 );

	const UBOOL bUseRimLighting = (ParamMaterialInterface->MobileRimLightingStrength > KINDA_SMALL_NUMBER) && TextureMaterialInterface->IsValidMobileValueSource((EMobileValueSource)ParamMaterialInterface->MobileRimLightingMaskSource);

	MaterialKeyData.AssignProgramKeyValue(FProgramKeyData::PKDT_IsRimLightingEnabled, bUseRimLighting);
	MaterialKeyData.AssignProgramKeyValue(FProgramKeyData::PKDT_RimLightingMaskSource, ParamMaterialInterface->MobileRimLightingMaskSource);

	if( !bUseRimLighting )
	{
		MaterialKeyData.OverrideProgramKeyValue(FProgramKeyData::PKDT_RimLightingMaskSource, 0 );
	}

	MaterialKeyData.AssignProgramKeyValue(FProgramKeyData::PKDT_EnvironmentMaskSource, ParamMaterialInterface->MobileEnvironmentMaskSource );
	if( !bUseEnvironmentMapping )
	{
		MaterialKeyData.OverrideProgramKeyValue(FProgramKeyData::PKDT_EnvironmentMaskSource, 0 );
	}

	const UBOOL bUseEmissive = (
		(ParamMaterialInterface->MobileEmissiveColorSource == MECS_Constant) ||
		((ParamMaterialInterface->MobileEmissiveColorSource == MECS_EmissiveTexture) && (ParamMaterialInterface->MobileEmissiveTexture != NULL)) ||
		((ParamMaterialInterface->MobileEmissiveColorSource == MECS_BaseTexture) && (ParamMaterialInterface->MobileBaseTexture != NULL))
	) && TextureMaterialInterface->IsValidMobileValueSource((EMobileValueSource)ParamMaterialInterface->MobileEmissiveMaskSource);

	MaterialKeyData.AssignProgramKeyValue(FProgramKeyData::PKDT_IsEmissiveEnabled, bUseEmissive ? 1 : 0 );
	MaterialKeyData.AssignProgramKeyValue(FProgramKeyData::PKDT_EmissiveColorSource, ParamMaterialInterface->MobileEmissiveColorSource );
	MaterialKeyData.AssignProgramKeyValue(FProgramKeyData::PKDT_EmissiveMaskSource, ParamMaterialInterface->MobileEmissiveMaskSource );
	MaterialKeyData.AssignProgramKeyValue(FProgramKeyData::PKDT_AlphaValueSource, ((TextureMaterialInterface->MobileMaskTexture != NULL) ? ParamMaterialInterface->MobileAlphaValueSource : MAVS_DiffuseTextureAlpha));
	
	if( !bUseEmissive )
	{
		MaterialKeyData.OverrideProgramKeyValue(FProgramKeyData::PKDT_EmissiveColorSource, 0 );
		MaterialKeyData.OverrideProgramKeyValue(FProgramKeyData::PKDT_EmissiveMaskSource, 0 );
	}

#if WITH_MOBILE_RHI
	UBOOL bUseGammaCorrection = GSystemSettings.bMobileGlobalGammaCorrection; 
	if (GSystemSettings.bMobileAllowGammaCorrectionLevelOverride)
	{
		AWorldInfo* WorldInfo = InWorld != NULL ? InWorld->GetWorldInfo() : NULL;
		bUseGammaCorrection = WorldInfo != NULL ? WorldInfo->bUseGammaCorrection : FALSE;
	}
	MaterialKeyData.AssignProgramKeyValue(FProgramKeyData::PKDT_UseGammaCorrection, bUseGammaCorrection);	
#else
	MaterialKeyData.AssignProgramKeyValue(FProgramKeyData::PKDT_UseGammaCorrection, FALSE);
#endif

#if WITH_MOBILE_RHI && WITH_GFx
	UBOOL bUseGfxGammaCorrection = GSystemSettings.bMobileGfxGammaCorrection;
	MaterialKeyData.AssignProgramKeyValue(FProgramKeyData::PKDT_IsGfxGammaCorrectionEnabled, bUseGfxGammaCorrection);
#else
	MaterialKeyData.AssignProgramKeyValue(FProgramKeyData::PKDT_IsGfxGammaCorrectionEnabled, FALSE);
#endif
}

/**
 * For UMaterials, this will return the flattened texture for platforms that don't 
 * have full material support
 *
 * @return the FTexture object that represents the flattened texture for this material (can be NULL)
 */
class FTexture* FMaterialResource::GetMobileTexture(const INT MobileTextureUnit) const
{
	UTexture* MobileTexture = Material->GetMobileTexture(MobileTextureUnit);
	return MobileTexture ? MobileTexture->Resource : NULL;
}
