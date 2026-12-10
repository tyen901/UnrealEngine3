/*=============================================================================
	MaterialExpressionScene.cpp - Scene inputs and depth-aware material graph nodes.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "EngineMaterialClasses.h"

IMPLEMENT_CLASS(UMaterialExpressionDepthBiasedAlpha);
IMPLEMENT_CLASS(UMaterialExpressionDepthBiasedBlend);
IMPLEMENT_CLASS(UMaterialExpressionDestColor);
IMPLEMENT_CLASS(UMaterialExpressionDestDepth);
IMPLEMENT_CLASS(UMaterialExpressionMeshEmitterVertexColor);
IMPLEMENT_CLASS(UMaterialExpressionPixelDepth);
IMPLEMENT_CLASS(UMaterialExpressionReflectionVector);
IMPLEMENT_CLASS(UMaterialExpressionSceneDepth);
IMPLEMENT_CLASS(UMaterialExpressionSceneTexture);
IMPLEMENT_CLASS(UMaterialExpressionScreenPosition);

#if UE3_RETAIL_TD
IMPLEMENT_CLASS(UMaterialExpressionDepthBiasBlend);

static_assert(sizeof(UMaterialExpressionDepthBiasBlend) == 0x9c);
static_assert(__builtin_offsetof(UMaterialExpressionDepthBiasBlend, BiasScale) == 0x7c);
static_assert(__builtin_offsetof(UMaterialExpressionDepthBiasBlend, Bias) == 0x80);
static_assert(sizeof(UMaterialExpressionDepthBiasedAlpha) == 0x98);
static_assert(__builtin_offsetof(UMaterialExpressionDepthBiasedAlpha, BiasScale) == 0x5c);
static_assert(__builtin_offsetof(UMaterialExpressionDepthBiasedAlpha, Alpha) == 0x60);
static_assert(__builtin_offsetof(UMaterialExpressionDepthBiasedAlpha, Bias) == 0x7c);
static_assert(sizeof(UMaterialExpressionDepthBiasedBlend) == 0xb4);
static_assert(__builtin_offsetof(UMaterialExpressionDepthBiasedBlend, BiasScale) == 0x5c);
static_assert(__builtin_offsetof(UMaterialExpressionDepthBiasedBlend, RGB) == 0x60);
static_assert(__builtin_offsetof(UMaterialExpressionDepthBiasedBlend, Alpha) == 0x7c);
static_assert(__builtin_offsetof(UMaterialExpressionDepthBiasedBlend, Bias) == 0x98);
static_assert(sizeof(UMaterialExpressionDestColor) == 0x58);
static_assert(sizeof(UMaterialExpressionDestDepth) == 0x5c);
static_assert(sizeof(UMaterialExpressionMeshEmitterVertexColor) == 0x58);
static_assert(sizeof(UMaterialExpressionPixelDepth) == 0x5c);
static_assert(sizeof(UMaterialExpressionReflectionVector) == 0x58);
static_assert(sizeof(UMaterialExpressionSceneDepth) == 0x78);
static_assert(__builtin_offsetof(UMaterialExpressionSceneDepth, Coordinates) == 0x58);
static_assert(sizeof(UMaterialExpressionSceneTexture) == 0x7c);
static_assert(__builtin_offsetof(UMaterialExpressionSceneTexture, Coordinates) == 0x58);
static_assert(__builtin_offsetof(UMaterialExpressionSceneTexture, SceneTextureType) == 0x74);
static_assert(sizeof(UMaterialExpressionScreenPosition) == 0x5c);
static_assert(SceneTex_Lighting == 0 && SceneTex_Downsampled8 == 1);
#endif

namespace
{
void SwapSceneInput(FExpressionInput& Input, UMaterialExpression* OldExpression, UMaterialExpression* NewExpression)
{
	if (Input.Expression == OldExpression)
	{
		Input.Expression = NewExpression;
	}
}

#if UE3_RETAIL_TD
void AddSceneColorOutputs(TArray<FExpressionOutput>& OutOutputs)
{
	OutOutputs.AddItem(FExpressionOutput(1, 1, 1, 1, 0));
	OutOutputs.AddItem(FExpressionOutput(1, 1, 0, 0, 0));
	OutOutputs.AddItem(FExpressionOutput(1, 0, 1, 0, 0));
	OutOutputs.AddItem(FExpressionOutput(1, 0, 0, 1, 0));
	OutOutputs.AddItem(FExpressionOutput(1, 0, 0, 0, 1));
}
#endif
}

#if UE3_RETAIL_TD
INT UMaterialExpressionDepthBiasBlend::Compile(FMaterialCompiler* Compiler, INT OutputIndex)
{
	if (!Texture)
	{
		return Desc.Len() ? Compiler->Errorf(TEXT("%s> Missing input texture"), *Desc)
			: Compiler->Errorf(TEXT("TextureSample> Missing input texture"));
	}

	const INT TextureCode = Compiler->Texture(Texture);
	const INT UVs = Coordinates.Expression ? Coordinates.Compile(Compiler) : Compiler->TextureCoordinate(0, FALSE, FALSE);
	const INT Sample = Compiler->TextureSample(TextureCode, UVs);
	const FLOAT* Min = Texture->UnpackMin;
	const FLOAT* Max = Texture->UnpackMax;
	const INT UnpackRange = Compiler->Constant4(Max[0] - Min[0], Max[1] - Min[1], Max[2] - Min[2], Max[3] - Min[3]);
	const INT UnpackBase = Compiler->Constant4(Min[0], Min[1], Min[2], Min[3]);
	const INT SourceColor = Compiler->Add(Compiler->Mul(Sample, UnpackRange), UnpackBase);
	const INT DestColor = Compiler->DestColor();
	const INT SourceDepth = Compiler->PixelDepth(bNormalize);
	const INT DestDepth = Compiler->DestDepth(bNormalize);

	const INT Zero = Compiler->Constant(0.0f);
	const INT One = Compiler->Constant(1.0f);
	const INT InverseBias = Bias.Expression ? Compiler->Sub(One, Bias.Compile(Compiler)) : One;
	const INT Scale = Compiler->Constant(BiasScale);
	const INT ScaledBias = Compiler->Mul(InverseBias, Scale);
	const INT BiasedDestDepth = Compiler->Sub(DestDepth, ScaledBias);
	const INT DepthDifference = Compiler->Sub(DestDepth, SourceDepth);
	const INT Weight = Compiler->Clamp(Compiler->Div(DepthDifference, ScaledBias), Zero, One);
	const INT BlendedColor = Compiler->Lerp(DestColor, SourceColor, Weight);
	const INT DestSide = Compiler->If(DestDepth, SourceDepth, BlendedColor, BlendedColor, DestColor);
	return Compiler->If(SourceDepth, BiasedDestDepth, DestSide, DestSide, SourceColor);
}

void UMaterialExpressionDepthBiasBlend::GetOutputs(TArray<FExpressionOutput>& OutOutputs) const
{
	OutOutputs.AddItem(FExpressionOutput(1, 1, 1, 1, 0));
	OutOutputs.AddItem(FExpressionOutput(1, 1, 0, 0, 0));
	OutOutputs.AddItem(FExpressionOutput(1, 0, 1, 0, 0));
	OutOutputs.AddItem(FExpressionOutput(1, 0, 0, 1, 0));
}

INT UMaterialExpressionDepthBiasBlend::GetWidth() const
{
	return ME_STD_THUMBNAIL_SZ + ME_STD_BORDER * 2;
}

FString UMaterialExpressionDepthBiasBlend::GetCaption() const
{
	return TEXT("DepthBiasBlend");
}

void UMaterialExpressionDepthBiasBlend::SwapReferenceTo(UMaterialExpression* OldExpression, UMaterialExpression* NewExpression)
{
	Super::SwapReferenceTo(OldExpression, NewExpression);
	SwapSceneInput(Bias, OldExpression, NewExpression);
}
#endif

INT UMaterialExpressionDepthBiasedAlpha::Compile(FMaterialCompiler* Compiler, INT OutputIndex)
{
	INT ResultIdx = INDEX_NONE;

	// source alpha input
	INT Arg_SourceA = Alpha.Expression ? Alpha.Compile(Compiler) : Compiler->Constant(1.0f);
	// bias input
	INT Arg_Bias = Bias.Expression ? Bias.Compile(Compiler) : Compiler->Constant(0.5f);
	// bias scale
	INT Arg_BiasScale = Compiler->Constant(BiasScale);

	// make sure source alpha is 1 component
	EMaterialValueType Type_SourceA = Compiler->GetType(Arg_SourceA);
	if (!(Type_SourceA & MCT_Float1))
	{
		Arg_SourceA = Compiler->ComponentMask(Arg_SourceA, 1, 0, 0, 0);
	}

	// add depth bias alpha code chunk
	ResultIdx = Compiler->DepthBiasedAlpha(Arg_SourceA, Arg_Bias, Arg_BiasScale);

	return ResultIdx;
}

FString UMaterialExpressionDepthBiasedAlpha::GetCaption() const
{
	return TEXT("DepthBiasedAlpha");
}

INT UMaterialExpressionDepthBiasedAlpha::GetWidth() const
{
	return ME_STD_THUMBNAIL_SZ + ME_STD_BORDER * 2;
}

void UMaterialExpressionDepthBiasedAlpha::SwapReferenceTo( UMaterialExpression* OldExpression, UMaterialExpression* NewExpression )
{
	Super::SwapReferenceTo(OldExpression,NewExpression);
	SwapSceneInput(Bias, OldExpression, NewExpression);
	SwapSceneInput(Alpha, OldExpression, NewExpression);
}

INT UMaterialExpressionDepthBiasedBlend::Compile(FMaterialCompiler* Compiler, INT OutputIndex)
{
	INT ResultIdx = INDEX_NONE;

	// source RGB color input
	INT	Arg_SourceRGB	= RGB.Expression	? RGB.Compile( Compiler ) : Compiler->Constant3( 0.f, 0.f, 0.f );
	// source Alpha input
	INT	Arg_SourceA		= Alpha.Expression	? Alpha.Compile( Compiler )	: Compiler->Constant( 1.0f );
	// bias input
	INT Arg_Bias = Bias.Compile( Compiler );
	// bias scale property
	INT Arg_BiasScale = Compiler->Constant( BiasScale );

	// make sure source Alpha is 1 component
	EMaterialValueType Type_SourceA = Compiler->GetType( Arg_SourceA );
	if( !(Type_SourceA & MCT_Float1) )
	{
		return Compiler->Errorf( TEXT("Alpha input must be float1") );
	}
	// make sure source RGB is 3 components
	EMaterialValueType Type_SourceRGB = Compiler->GetType( Arg_SourceRGB );
	if( Type_SourceRGB == MCT_Float4 )
	{
		Arg_SourceRGB = Compiler->ComponentMask( Arg_SourceRGB, 1, 1, 1, 0 );
	}

	// add depth bias blend code chunk
	INT	Arg_RGB_Component	= Compiler->DepthBiasedBlend( Arg_SourceRGB, Arg_Bias, Arg_BiasScale );
	// append the alpha to RGB for a 4 component result
	ResultIdx =  Compiler->AppendVector(Arg_RGB_Component, Arg_SourceA);

	return ResultIdx;
}

FString UMaterialExpressionDepthBiasedBlend::GetCaption() const
{
	return TEXT("DepthBiasedBlend");
}

INT UMaterialExpressionDepthBiasedBlend::GetWidth() const
{
	return ME_STD_THUMBNAIL_SZ + ME_STD_BORDER * 2;
}

void UMaterialExpressionDepthBiasedBlend::SwapReferenceTo(UMaterialExpression* OldExpression,UMaterialExpression* NewExpression)
{
	Super::SwapReferenceTo(OldExpression,NewExpression);
	SwapSceneInput(Bias, OldExpression, NewExpression);
	SwapSceneInput(Alpha, OldExpression, NewExpression);
	SwapSceneInput(RGB, OldExpression, NewExpression);
}

INT UMaterialExpressionDestColor::Compile(FMaterialCompiler* Compiler, INT OutputIndex)
{
	return Compiler->DestColor();
}

FString UMaterialExpressionDestColor::GetCaption() const
{
	return TEXT("DestColor");
}

#if UE3_RETAIL_TD
void UMaterialExpressionDestColor::GetOutputs(TArray<FExpressionOutput>& OutOutputs) const
{
	AddSceneColorOutputs(OutOutputs);
}
#endif

INT UMaterialExpressionDestDepth::Compile(FMaterialCompiler* Compiler, INT OutputIndex)
{
	return Compiler->DestDepth(bNormalize);
}

FString UMaterialExpressionDestDepth::GetCaption() const
{
	return TEXT("DestDepth");
}

INT UMaterialExpressionMeshEmitterVertexColor::Compile(FMaterialCompiler* Compiler, INT OutputIndex)
{
	return Compiler->VectorParameter(FName(TEXT("MeshEmitterVertexColor")),FLinearColor::White);
}

FString UMaterialExpressionMeshEmitterVertexColor::GetCaption() const
{
	return TEXT("MeshEmit VertColor");
}

INT UMaterialExpressionPixelDepth::Compile(FMaterialCompiler* Compiler, INT OutputIndex)
{
	return Compiler->PixelDepth(bNormalize);
}

FString UMaterialExpressionPixelDepth::GetCaption() const
{
	return TEXT("PixelDepth");
}

INT UMaterialExpressionReflectionVector::Compile(FMaterialCompiler* Compiler, INT OutputIndex)
{
	return Compiler->ReflectionVector();
}

FString UMaterialExpressionReflectionVector::GetCaption() const
{
	return TEXT("Reflection Vector");
}

INT UMaterialExpressionSceneDepth::Compile( FMaterialCompiler* Compiler, INT OutputIndex )
{
	// resulting index to compiled code chunk
	INT Result=INDEX_NONE;
	// resulting index to compiled code for the tex coordinates if available
	INT CoordIdx = INDEX_NONE;
	// if there are valid texture coordinate inputs then compile them
	if( Coordinates.Expression )
	{
		CoordIdx = Coordinates.Compile(Compiler);
	}
	// add the code chunk for the scene depth sample
	Result = Compiler->SceneTextureDepth( bNormalize, CoordIdx );
	return Result;
}

FString UMaterialExpressionSceneDepth::GetCaption() const
{
	return TEXT("Scene Depth");
}

void UMaterialExpressionSceneDepth::SwapReferenceTo( UMaterialExpression* OldExpression, UMaterialExpression* NewExpression )
{
	Super::SwapReferenceTo( OldExpression, NewExpression );
	SwapSceneInput(Coordinates, OldExpression, NewExpression);
}

INT UMaterialExpressionSceneTexture::Compile( FMaterialCompiler* Compiler, INT OutputIndex )
{
	// resulting index to compiled code chunk
	INT Result=INDEX_NONE;
	// resulting index to compiled code for the tex coordinates if available
	INT CoordIdx = INDEX_NONE;
	// if there are valid texture coordinate inputs then compile them
	if( Coordinates.Expression )
	{
		CoordIdx = Coordinates.Compile(Compiler);
	}
    // add the code chunk for the scene texture sample
	Result = Compiler->SceneTextureSample( SceneTextureType, CoordIdx, ScreenAlign );
	return Result;
}

FString UMaterialExpressionSceneTexture::GetCaption() const
{
	return TEXT("Scene Texture Sample");
}

void UMaterialExpressionSceneTexture::SwapReferenceTo( UMaterialExpression* OldExpression, UMaterialExpression* NewExpression )
{
	Super::SwapReferenceTo( OldExpression, NewExpression );
	SwapSceneInput(Coordinates, OldExpression, NewExpression);
}

INT UMaterialExpressionScreenPosition::Compile(FMaterialCompiler* Compiler, INT OutputIndex)
{
	return Compiler->ScreenPosition( ScreenAlign );
}

FString UMaterialExpressionScreenPosition::GetCaption() const
{
	return TEXT("ScreenPos");
}

#if UE3_RETAIL_TD
void UMaterialExpressionDepthBiasedBlend::GetOutputs(TArray<FExpressionOutput>& OutOutputs) const
{
	AddSceneColorOutputs(OutOutputs);
}

void UMaterialExpressionDestDepth::GetOutputs(TArray<FExpressionOutput>& OutOutputs) const
{
	OutOutputs.AddItem(FExpressionOutput(1, 1, 0, 0, 0));
}

void UMaterialExpressionPixelDepth::GetOutputs(TArray<FExpressionOutput>& OutOutputs) const
{
	OutOutputs.AddItem(FExpressionOutput(1, 1, 0, 0, 0));
}

void UMaterialExpressionSceneDepth::GetOutputs(TArray<FExpressionOutput>& OutOutputs) const
{
	OutOutputs.AddItem(FExpressionOutput(1, 1, 0, 0, 0));
}

void UMaterialExpressionSceneTexture::GetOutputs(TArray<FExpressionOutput>& OutOutputs) const
{
	AddSceneColorOutputs(OutOutputs);
}
#endif

IMPLEMENT_CLASS(UMaterialExpressionCameraWorldPosition);

#if UE3_RETAIL_TD
static_assert(sizeof(UMaterialExpressionCameraWorldPosition) == 0x58);
#endif

INT UMaterialExpressionCameraWorldPosition::Compile(FMaterialCompiler* Compiler, INT OutputIndex)
{
	return Compiler->CameraWorldPosition();
}

FString UMaterialExpressionCameraWorldPosition::GetCaption() const
{
	return TEXT("Camera World Position");
}

IMPLEMENT_CLASS(UMaterialExpressionWorldPosition);

#if UE3_RETAIL_TD
static_assert(sizeof(UMaterialExpressionWorldPosition) == 0x58);
#endif

INT UMaterialExpressionWorldPosition::Compile(FMaterialCompiler* Compiler, INT OutputIndex)
{
	return Compiler->WorldPosition();
}

FString UMaterialExpressionWorldPosition::GetCaption() const
{
	return TEXT("World Position");
}

void UMaterialExpressionWorldPosition::SwapReferenceTo( UMaterialExpression* OldExpression, UMaterialExpression* NewExpression )
{
	Super::SwapReferenceTo( OldExpression, NewExpression );
}

IMPLEMENT_CLASS(UMaterialExpressionLensFlareIntensity);

#if UE3_RETAIL_TD
static_assert(sizeof(UMaterialExpressionLensFlareIntensity) == 0x58);
#endif

INT UMaterialExpressionLensFlareIntensity::Compile(FMaterialCompiler* Compiler, INT OutputIndex)
{
	return Compiler->LensFlareIntesity();
}

INT UMaterialExpressionLensFlareIntensity::GetWidth() const
{
	return ME_STD_THUMBNAIL_SZ+(ME_STD_BORDER*2);
}

FString UMaterialExpressionLensFlareIntensity::GetCaption() const
{
	return TEXT("LensFlare Intensity");
}

IMPLEMENT_CLASS(UMaterialExpressionLensFlareOcclusion);

#if UE3_RETAIL_TD
static_assert(sizeof(UMaterialExpressionLensFlareOcclusion) == 0x58);
#endif

INT UMaterialExpressionLensFlareOcclusion::Compile(FMaterialCompiler* Compiler, INT OutputIndex)
{
#if UE3_RETAIL_TD
	return Compiler->LensFlareOcclusion();
#else
	return Compiler->OcclusionPercentage();
#endif
}

INT UMaterialExpressionLensFlareOcclusion::GetWidth() const
{
	return ME_STD_THUMBNAIL_SZ+(ME_STD_BORDER*2);
}

FString UMaterialExpressionLensFlareOcclusion::GetCaption() const
{
	return TEXT("LensFlare Occlusion");
}

IMPLEMENT_CLASS(UMaterialExpressionLensFlareRadialDistance);

#if UE3_RETAIL_TD
static_assert(sizeof(UMaterialExpressionLensFlareRadialDistance) == 0x58);
#endif

INT UMaterialExpressionLensFlareRadialDistance::Compile(FMaterialCompiler* Compiler, INT OutputIndex)
{
	return Compiler->LensFlareRadialDistance();
}

INT UMaterialExpressionLensFlareRadialDistance::GetWidth() const
{
	return ME_STD_THUMBNAIL_SZ+(ME_STD_BORDER*2);
}

FString UMaterialExpressionLensFlareRadialDistance::GetCaption() const
{
	return TEXT("LensFlare RadialDist");
}

IMPLEMENT_CLASS(UMaterialExpressionLensFlareRayDistance);

#if UE3_RETAIL_TD
static_assert(sizeof(UMaterialExpressionLensFlareRayDistance) == 0x58);
#endif

INT UMaterialExpressionLensFlareRayDistance::Compile(FMaterialCompiler* Compiler, INT OutputIndex)
{
	return Compiler->LensFlareRayDistance();
}

INT UMaterialExpressionLensFlareRayDistance::GetWidth() const
{
	return ME_STD_THUMBNAIL_SZ+(ME_STD_BORDER*2);
}

FString UMaterialExpressionLensFlareRayDistance::GetCaption() const
{
	return TEXT("LensFlare RayDist");
}

/**
 *	LensFlareSourceDistance
 */
/**
 *	Compile this expression with the given compiler.
 *
 *	@return	INT			The code index for this expression.
 */
INT UMaterialExpressionLensFlareSourceDistance::Compile(FMaterialCompiler* Compiler, INT OutputIndex)
{
	return Compiler->LensFlareSourceDistance();
}

/**
 *	Get the width required by this expression (in the material editor).
 *
 *	@return	INT			The width in pixels.
 */
INT UMaterialExpressionLensFlareSourceDistance::GetWidth() const
{
	return ME_STD_THUMBNAIL_SZ+(ME_STD_BORDER*2);
}

IMPLEMENT_CLASS(UMaterialExpressionLensFlareSourceDistance);

#if UE3_RETAIL_TD
static_assert(sizeof(UMaterialExpressionLensFlareSourceDistance) == 0x58);
#endif

FString UMaterialExpressionLensFlareSourceDistance::GetCaption() const
{
	return TEXT("LensFlare SourceDist");
}
