/*=============================================================================
	MaterialExpressionSampling.cpp - Material texture and animated UV graph nodes.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "EngineMaterialClasses.h"
#if UE3_RETAIL_TD
#include "RetailAuthoringShaders.h"
#endif

#if WITH_SUBSTANCE_AIR && !UE3_RETAIL_TD
namespace SubstanceAir
{
	struct FOutputInstance;
	struct FGraphInstance;
}
#include "SubstanceAirTextureClasses.h"
#endif

IMPLEMENT_CLASS(UMaterialExpressionTextureSample);
IMPLEMENT_CLASS(UMaterialExpressionTextureSampleParameter2D);
IMPLEMENT_CLASS(UMaterialExpressionTextureSampleParameter);
IMPLEMENT_CLASS(UMaterialExpressionBumpOffset);
IMPLEMENT_CLASS(UMaterialExpressionTextureSampleParameterCube);
IMPLEMENT_CLASS(UMaterialExpressionTextureCoordinate);
IMPLEMENT_CLASS(UMaterialExpressionTime);
IMPLEMENT_CLASS(UMaterialExpressionPanner);
IMPLEMENT_CLASS(UMaterialExpressionOneMinus);
IMPLEMENT_CLASS(UMaterialExpressionComment);
IMPLEMENT_CLASS(UMaterialExpressionRotator);
IMPLEMENT_CLASS(UMaterialExpressionParticleSubUV);
IMPLEMENT_CLASS(UMaterialExpressionMeshSubUV);

#if UE3_RETAIL_TD
IMPLEMENT_CLASS(UMaterialExpressionCompound);

static_assert(sizeof(UMaterialExpressionTextureSampleParameter) == 0x90);
static_assert(__builtin_offsetof(UMaterialExpressionTextureSampleParameter, ParameterName) == 0x78);
static_assert(__builtin_offsetof(UMaterialExpressionTextureSampleParameter, ExpressionGUID) == 0x80);
static_assert(sizeof(UMaterialExpressionTextureSampleParameter2D) == 0x90);
static_assert(sizeof(UMaterialExpressionTextureSampleParameterCube) == 0x90);
static_assert(sizeof(UMaterialExpressionBumpOffset) == 0x98);
static_assert(__builtin_offsetof(UMaterialExpressionBumpOffset, Coordinate) == 0x58);
static_assert(__builtin_offsetof(UMaterialExpressionBumpOffset, Height) == 0x74);
static_assert(__builtin_offsetof(UMaterialExpressionBumpOffset, HeightRatio) == 0x90);
static_assert(__builtin_offsetof(UMaterialExpressionBumpOffset, ReferencePlane) == 0x94);
static_assert(sizeof(UMaterialExpressionTextureSample) == 0x78);
static_assert(__builtin_offsetof(UMaterialExpressionTextureSample, Texture) == 0x58);
static_assert(__builtin_offsetof(UMaterialExpressionTextureSample, Coordinates) == 0x5c);
static_assert(sizeof(UMaterialExpressionTextureCoordinate) == 0x68);
static_assert(__builtin_offsetof(UMaterialExpressionTextureCoordinate, CoordinateIndex) == 0x58);
static_assert(__builtin_offsetof(UMaterialExpressionTextureCoordinate, Tiling_DEPRECATED) == 0x5c);
static_assert(__builtin_offsetof(UMaterialExpressionTextureCoordinate, UTiling) == 0x60);
static_assert(__builtin_offsetof(UMaterialExpressionTextureCoordinate, VTiling) == 0x64);
static_assert(sizeof(UMaterialExpressionTime) == 0x5c);
static_assert(sizeof(UMaterialExpressionPanner) == 0x98);
static_assert(sizeof(UMaterialExpressionParticleSubUV) == 0x78);
static_assert(sizeof(UMaterialExpressionMeshSubUV) == 0x78);
static_assert(sizeof(UMaterialExpressionRotator) == 0x9c);
static_assert(__builtin_offsetof(UMaterialExpressionRotator, Coordinate) == 0x58);
static_assert(__builtin_offsetof(UMaterialExpressionRotator, Time) == 0x74);
static_assert(__builtin_offsetof(UMaterialExpressionRotator, CenterX) == 0x90);
static_assert(__builtin_offsetof(UMaterialExpressionRotator, CenterY) == 0x94);
static_assert(__builtin_offsetof(UMaterialExpressionRotator, Speed) == 0x98);
static_assert(__builtin_offsetof(UMaterialExpressionPanner, Coordinate) == 0x58);
static_assert(__builtin_offsetof(UMaterialExpressionPanner, Time) == 0x74);
static_assert(__builtin_offsetof(UMaterialExpressionPanner, SpeedX) == 0x90);
static_assert(sizeof(UMaterialExpressionOneMinus) == 0x74);
static_assert(__builtin_offsetof(UMaterialExpressionOneMinus, Input) == 0x58);
static_assert(sizeof(UMaterialExpressionComment) == 0x74);
static_assert(__builtin_offsetof(UMaterialExpressionComment, Text) == 0x68);
static_assert(sizeof(UMaterialExpressionCompound) == 0x74);
static_assert(__builtin_offsetof(UMaterialExpressionCompound, MaterialExpressions) == 0x58);
static_assert(__builtin_offsetof(UMaterialExpressionCompound, Caption) == 0x64);

static void AddColorTextureOutputs(TArray<FExpressionOutput>& OutOutputs)
{
	OutOutputs.AddItem(FExpressionOutput(1, 1, 1, 1, 0));
	OutOutputs.AddItem(FExpressionOutput(1, 1, 0, 0, 0));
	OutOutputs.AddItem(FExpressionOutput(1, 0, 1, 0, 0));
	OutOutputs.AddItem(FExpressionOutput(1, 0, 0, 1, 0));
	OutOutputs.AddItem(FExpressionOutput(1, 0, 0, 0, 1));
}

void UMaterialExpressionTextureSample::GetOutputs(TArray<FExpressionOutput>& OutOutputs) const
{
	AddColorTextureOutputs(OutOutputs);
}

void UMaterialExpressionTextureCoordinate::Serialize(FArchive& Ar)
{
	Super::Serialize(Ar);
	if (Ar.IsLoading() && Ar.Ver() < VER_FONT_FORMAT_AND_UV_TILING_CHANGES)
	{
		UTiling = Tiling_DEPRECATED;
		VTiling = Tiling_DEPRECATED;
	}
}

FString UMaterialExpressionCompound::GetCaption() const
{
	return Caption.Len() > 0 ? FString(*Caption) : FString(TEXT("Compound Expression"));
}

void UMaterialExpressionCompound::SwapReferenceTo(UMaterialExpression* OldExpression, UMaterialExpression* NewExpression)
{
	for (INT Index = 0; Index < MaterialExpressions.Num(); ++Index)
	{
		if (MaterialExpressions(Index) == OldExpression)
		{
			MaterialExpressions(Index) = NewExpression;
		}
	}
	MaterialExpressions.RemoveItem(NULL);
}
#endif

namespace
{
INT CompileTextureRange(FMaterialCompiler* Compiler, const UTexture* Texture)
{
	const FLOAT* Min = Texture->UnpackMin;
	const FLOAT* Max = Texture->UnpackMax;
	return Compiler->Constant4(Max[0] - Min[0], Max[1] - Min[1], Max[2] - Min[2], Max[3] - Min[3]);
}

INT CompileTextureMinimum(FMaterialCompiler* Compiler, const UTexture* Texture)
{
	const FLOAT* Min = Texture->UnpackMin;
	return Compiler->Constant4(Min[0], Min[1], Min[2], Min[3]);
}

INT ApplyTextureUnpack(FMaterialCompiler* Compiler, INT Sample, INT Range, INT Minimum)
{
	return Compiler->Add(Compiler->Mul(Sample, Range), Minimum);
}
}

#if UE3_RETAIL_TD
INT UMaterialExpressionTextureSample::Compile(FMaterialCompiler* Compiler, INT OutputIndex)
{
	if (!Texture)
	{
		return Desc.Len() > 0
			? Compiler->Errorf(TEXT("%s> Missing input texture"), *Desc)
			: Compiler->Errorf(TEXT("TextureSample> Missing input texture"));
	}

	return CompileTexture(Compiler, Compiler->Texture(Texture));
}

INT UMaterialExpressionTextureSample::CompileTexture(FMaterialCompiler* Compiler, INT TextureIndex)
{
	const INT CoordinateIndex = Coordinates.Expression
		? Coordinates.Compile(Compiler)
		: Compiler->TextureCoordinate(0, FALSE, FALSE);
	const INT SampleIndex = Compiler->TextureSample(TextureIndex, CoordinateIndex);
	const INT RangeIndex = CompileTextureRange(Compiler, Texture);
	const INT MinIndex = CompileTextureMinimum(Compiler, Texture);
	return ApplyTextureUnpack(Compiler, SampleIndex, RangeIndex, MinIndex);
}
#endif

INT UMaterialExpressionTextureSample::GetWidth() const
{
	return ME_STD_THUMBNAIL_SZ + ME_STD_BORDER * 2;
}

FString UMaterialExpressionTextureSample::GetCaption() const
{
	return TEXT("Texture Sample");
}

void UMaterialExpressionTextureSample::SwapReferenceTo(UMaterialExpression* OldExpression,UMaterialExpression* NewExpression)
{
	Super::SwapReferenceTo( OldExpression, NewExpression );
	if (Coordinates.Expression == OldExpression)
	{
		Coordinates.Expression = NewExpression;
	}
}

INT UMaterialExpressionTextureCoordinate::Compile(FMaterialCompiler* Compiler, INT OutputIndex)
{
#if UE3_RETAIL_TD
	const INT ScaleIndex = Abs(static_cast<DOUBLE>(UTiling) - static_cast<DOUBLE>(VTiling)) > 1.e-8
		? Compiler->Constant2(UTiling, VTiling)
		: Compiler->Constant(UTiling);
	return Compiler->Mul(Compiler->TextureCoordinate(CoordinateIndex, FALSE, FALSE), ScaleIndex);
#else
	// Depending on whether we have U and V scale values that differ, we can perform a multiply by either
	// a scalar or a float2.  These tiling values are baked right into the shader node, so they're always
	// known at compile time.
	if( Abs( UTiling - VTiling ) > SMALL_NUMBER )
	{
		return Compiler->Mul(Compiler->TextureCoordinate(CoordinateIndex, UnMirrorU, UnMirrorV),Compiler->Constant2(UTiling, VTiling));
	}
	else
	{
		return Compiler->Mul(Compiler->TextureCoordinate(CoordinateIndex, UnMirrorU, UnMirrorV),Compiler->Constant(UTiling));
	}
#endif
}

FString UMaterialExpressionTextureCoordinate::GetCaption() const
{
	return TEXT("TexCoord");
}

INT UMaterialExpressionTime::Compile(FMaterialCompiler* Compiler, INT OutputIndex)
{
	return bIgnorePause ? Compiler->RealTime() : Compiler->GameTime();
}

FString UMaterialExpressionTime::GetCaption() const
{
	return TEXT("Time");
}

INT UMaterialExpressionPanner::Compile(FMaterialCompiler* Compiler, INT OutputIndex)
{
#if UE3_RETAIL_TD
	const INT XTime = Time.Expression ? Time.Compile(Compiler) : Compiler->GameTime();
	const INT XSpeed = Compiler->Constant(SpeedX);
	const INT X = Compiler->PeriodicHint(Compiler->Mul(XTime, XSpeed));
	const INT YTime = Time.Expression ? Time.Compile(Compiler) : Compiler->GameTime();
	const INT YSpeed = Compiler->Constant(SpeedY);
	const INT Y = Compiler->PeriodicHint(Compiler->Mul(YTime, YSpeed));
	const INT UV = Coordinate.Expression ? Coordinate.Compile(Compiler) : Compiler->TextureCoordinate(0, FALSE, FALSE);
	return Compiler->Add(Compiler->AppendVector(X, Y), UV);
#else
	INT Arg1 = Compiler->PeriodicHint(Compiler->Mul(Time.Expression ? Time.Compile(Compiler) : Compiler->GameTime(),Compiler->Constant(SpeedX)));
	INT Arg2 = Compiler->PeriodicHint(Compiler->Mul(Time.Expression ? Time.Compile(Compiler) : Compiler->GameTime(),Compiler->Constant(SpeedY)));
	INT Arg3 = Coordinate.Expression ? Coordinate.Compile(Compiler) : Compiler->TextureCoordinate(0, FALSE, FALSE);
	return Compiler->Add(
			Compiler->AppendVector(
				Arg1,
				Arg2
				),
			Arg3
			);
#endif
}

FString UMaterialExpressionPanner::GetCaption() const
{
	return TEXT("Panner");
}

void UMaterialExpressionPanner::SwapReferenceTo( UMaterialExpression* OldExpression, UMaterialExpression* NewExpression )
{
	Super::SwapReferenceTo( OldExpression, NewExpression );
	if (Coordinate.Expression == OldExpression)
	{
		Coordinate.Expression = NewExpression;
	}
	if (Time.Expression == OldExpression)
	{
		Time.Expression = NewExpression;
	}
}

INT UMaterialExpressionOneMinus::Compile(FMaterialCompiler* Compiler, INT OutputIndex)
{
#if UE3_RETAIL_TD
	if (!Input.Expression)
	{
		return Compiler->Errorf(TEXT("Missing 1-x input"));
	}
	const INT Value = Input.Compile(Compiler);
	return Compiler->Sub(Compiler->Constant(1.0f), Value);
#else
	if(!Input.Expression)
	{
		return Compiler->Errorf(TEXT("Missing 1-x input"));
	}
	return Compiler->Sub(Compiler->Constant(1.0f),Input.Compile(Compiler));
#endif
}

FString UMaterialExpressionOneMinus::GetCaption() const
{
	return TEXT("1-x");
}

void UMaterialExpressionOneMinus::SwapReferenceTo( UMaterialExpression* OldExpression, UMaterialExpression* NewExpression )
{
	Super::SwapReferenceTo( OldExpression, NewExpression );
	if (Input.Expression == OldExpression)
	{
		Input.Expression = NewExpression;
	}
}

FString UMaterialExpressionComment::GetCaption() const
{
	return TEXT("Comment");
}


#if UE3_RETAIL_TD
INT UMaterialExpressionTextureSampleParameter::Compile(FMaterialCompiler* Compiler, INT OutputIndex)
{
	if (!Texture || !TextureIsValid(Texture))
	{
		return CompilerError(Compiler, GetRequirements());
	}
	if (ParameterName.GetIndex() <= NAME_None || !ParameterName.IsValid())
	{
		return Super::Compile(Compiler, OutputIndex);
	}
	return CompileTexture(Compiler, Compiler->TextureParameter(ParameterName, Texture));
}
#endif

FString UMaterialExpressionTextureSampleParameter::GetCaption() const
{
#if UE3_RETAIL_TD
	return FString::Printf( TEXT("Parm '%s'"), *ParameterName.ToString() );
#else
	return FString::Printf( TEXT("Param '%s'"), *ParameterName.ToString() );
#endif
}

UBOOL UMaterialExpressionTextureSampleParameter::TextureIsValid( UTexture* /*InTexture*/ )
{
    return FALSE;
}

const TCHAR* UMaterialExpressionTextureSampleParameter::GetRequirements()
{
    return TEXT("Invalid texture type");
}

void UMaterialExpressionTextureSampleParameter::ConditionallyGenerateGUID(UBOOL bForceGeneration)
{
	// If we are in the editor, and we don't have a valid GUID yet, generate one.
	if(GIsEditor && !GIsGame)
	{
		if(bForceGeneration || ExpressionGUID.IsValid()==FALSE)
		{
			ExpressionGUID = appCreateGuid();
			MarkPackageDirty();
		}
	}
}

void UMaterialExpressionTextureSampleParameter::PostLoad()
{
	Super::PostLoad();

	ConditionallyGenerateGUID(FALSE);
}

void UMaterialExpressionTextureSampleParameter::PostDuplicate()
{
#if !UE3_RETAIL_TD
	Super::PostDuplicate();
#endif

	// We do not force a guid regen here because this function is used when the Material Editor makes a copy of a material to edit.
	// If we forced a GUID regen, it would cause all of the guids for a material to change everytime a material was edited.
	ConditionallyGenerateGUID(FALSE);
}

void UMaterialExpressionTextureSampleParameter::PostEditImport()
{
#if !UE3_RETAIL_TD
	Super::PostEditImport();
#endif

#if UE3_RETAIL_TD
	// Archive reconstruction retains authored parameter identities; editor paste still creates new ones.
	ConditionallyGenerateGUID(!GAuthoringMaterialResources);
#else
	ConditionallyGenerateGUID(TRUE);
#endif
}

void UMaterialExpressionTextureSampleParameter::GetAllParameterNames(TArray<FName> &OutParameterNames, TArray<FGuid> &OutParameterIds)
{
	INT CurrentSize = OutParameterNames.Num();
	OutParameterNames.AddUniqueItem(ParameterName);

	if(CurrentSize != OutParameterNames.Num())
	{
		OutParameterIds.AddItem(ExpressionGUID);
	}
}

FString UMaterialExpressionTextureSampleParameter2D::GetCaption() const
{
#if UE3_RETAIL_TD
	return FString::Printf( TEXT("Parm2D '%s'"), *ParameterName.ToString() );
#else
	return FString::Printf( TEXT("Param2D '%s'"), *ParameterName.ToString() );
#endif
}

UBOOL UMaterialExpressionTextureSampleParameter2D::TextureIsValid( UTexture* InTexture )
{
#if UE3_RETAIL_TD
	return InTexture && (InTexture->GetClass() == UTexture2D::StaticClass()
		|| InTexture->IsA(UTextureRenderTarget2D::StaticClass()));
#else
	UBOOL Result=FALSE;
	if (InTexture)
    {
        if( InTexture->GetClass() == UTexture2D::StaticClass() )
		{
			Result = TRUE;
		}
#if WITH_SUBSTANCE_AIR
		if( InTexture->GetClass() == USubstanceAirTexture2D::StaticClass() )
		{
			Result = TRUE;
		}
#endif //WITH_SUBSTANCE_AIR
		if( InTexture->IsA(UTextureRenderTarget2D::StaticClass()) )
		{
			Result = TRUE;
		}
	}
    return Result;
#endif
}

const TCHAR* UMaterialExpressionTextureSampleParameter2D::GetRequirements()
{
    return TEXT("Requires Texture2D");
}

INT UMaterialExpressionRotator::Compile(FMaterialCompiler* Compiler, INT OutputIndex)
{
#if UE3_RETAIL_TD
	const INT CosineTime = Time.Expression ? Time.Compile(Compiler) : Compiler->GameTime();
	const INT CosineSpeed = Compiler->Constant(Speed);
	const INT Cosine = Compiler->Cosine(Compiler->Mul(CosineTime, CosineSpeed));
	const INT SineTime = Time.Expression ? Time.Compile(Compiler) : Compiler->GameTime();
	const INT SineSpeed = Compiler->Constant(Speed);
	const INT Sine = Compiler->Sine(Compiler->Mul(SineTime, SineSpeed));
	const INT RowX = Compiler->AppendVector(Cosine, Compiler->Mul(Compiler->Constant(-1.0f), Sine));
	const INT RowY = Compiler->AppendVector(Sine, Cosine);
	const INT Origin = Compiler->Constant2(CenterX, CenterY);
	const INT UV = Coordinate.Expression ? Coordinate.Compile(Compiler) : Compiler->TextureCoordinate(0, FALSE, FALSE);

	// The original graph emits the masked XY operations before checking the input width.
	const INT MaskedX = Compiler->Dot(RowX,
		Compiler->Sub(Compiler->ComponentMask(UV, TRUE, TRUE, FALSE, FALSE), Origin));
	const INT MaskedY = Compiler->Dot(RowY,
		Compiler->Sub(Compiler->ComponentMask(UV, TRUE, TRUE, FALSE, FALSE), Origin));
	if (Compiler->GetType(UV) == MCT_Float3)
	{
		const INT Z = Compiler->ComponentMask(UV, FALSE, FALSE, TRUE, FALSE);
		const INT XY = Compiler->Add(Compiler->AppendVector(MaskedX, MaskedY), Origin);
		return Compiler->AppendVector(XY, Z);
	}

	const INT X = Compiler->Dot(RowX, Compiler->Sub(UV, Origin));
	const INT Y = Compiler->Dot(RowY, Compiler->Sub(UV, Origin));
	return Compiler->Add(Compiler->AppendVector(X, Y), Origin);
#else
	INT	Cosine = Compiler->Cosine(Compiler->Mul(Time.Expression ? Time.Compile(Compiler) : Compiler->GameTime(),Compiler->Constant(Speed))),
		Sine = Compiler->Sine(Compiler->Mul(Time.Expression ? Time.Compile(Compiler) : Compiler->GameTime(),Compiler->Constant(Speed))),
		RowX = Compiler->AppendVector(Cosine,Compiler->Mul(Compiler->Constant(-1.0f),Sine)),
		RowY = Compiler->AppendVector(Sine,Cosine),
		Origin = Compiler->Constant2(CenterX,CenterY),
		BaseCoordinate = Coordinate.Expression ? Coordinate.Compile(Compiler) : Compiler->TextureCoordinate(0, FALSE, FALSE);

	const INT Arg1 = Compiler->Dot(RowX,Compiler->Sub(Compiler->ComponentMask(BaseCoordinate,1,1,0,0),Origin));
	const INT Arg2 = Compiler->Dot(RowY,Compiler->Sub(Compiler->ComponentMask(BaseCoordinate,1,1,0,0),Origin));

	if(Compiler->GetType(BaseCoordinate) == MCT_Float3)
		return Compiler->AppendVector(
				Compiler->Add(
					Compiler->AppendVector(
						Arg1,
						Arg2
						),
					Origin
					),
				Compiler->ComponentMask(BaseCoordinate,0,0,1,0)
				);
	else
	{
		const INT ArgOne = Compiler->Dot(RowX,Compiler->Sub(BaseCoordinate,Origin));
		const INT ArgTwo = Compiler->Dot(RowY,Compiler->Sub(BaseCoordinate,Origin));

		return Compiler->Add(
				Compiler->AppendVector(
					ArgOne,
					ArgTwo
					),
				Origin
				);
	}
#endif
}

FString UMaterialExpressionRotator::GetCaption() const
{
	return TEXT("Rotator");
}

void UMaterialExpressionRotator::SwapReferenceTo( UMaterialExpression* OldExpression, UMaterialExpression* NewExpression )
{
	Super::SwapReferenceTo( OldExpression, NewExpression );
	if (Coordinate.Expression == OldExpression)
	{
		Coordinate.Expression = NewExpression;
	}
	if (Time.Expression == OldExpression)
	{
		Time.Expression = NewExpression;
	}
}

INT UMaterialExpressionParticleSubUV::GetWidth() const
{
	return ME_STD_THUMBNAIL_SZ+(ME_STD_BORDER*2);
}

FString UMaterialExpressionParticleSubUV::GetCaption() const
{
	return TEXT("Particle SubUV");
}

INT UMaterialExpressionMeshSubUV::GetWidth() const
{
	return ME_STD_THUMBNAIL_SZ+(ME_STD_BORDER*2);
}

FString UMaterialExpressionMeshSubUV::GetCaption() const
{
	return TEXT("Mesh SubUV");
}

#if UE3_RETAIL_TD
static INT CompileSubUVFrames(FMaterialCompiler* Compiler, const UTexture* Texture, INT TextureA, INT TextureB)
{
	const INT Alpha = Compiler->ComponentMask(Compiler->TextureCoordinate(2, FALSE, FALSE), TRUE, FALSE, FALSE, FALSE);

	const INT MinimumB = CompileTextureMinimum(Compiler, Texture);
	const INT RangeB = CompileTextureRange(Compiler, Texture);
	const INT SampleB = Compiler->TextureSample(TextureB, Compiler->TextureCoordinate(1, FALSE, FALSE));
	const INT ColorB = ApplyTextureUnpack(Compiler, SampleB, RangeB, MinimumB);

	const INT MinimumA = CompileTextureMinimum(Compiler, Texture);
	const INT RangeA = CompileTextureRange(Compiler, Texture);
	const INT SampleA = Compiler->TextureSample(TextureA, Compiler->TextureCoordinate(0, FALSE, FALSE));
	const INT ColorA = ApplyTextureUnpack(Compiler, SampleA, RangeA, MinimumA);
	return Compiler->Lerp(ColorA, ColorB, Alpha);
}

INT UMaterialExpressionParticleSubUV::Compile(FMaterialCompiler* Compiler, INT OutputIndex)
{
	if (!Texture)
	{
		return Compiler->Errorf(TEXT("Missing ParticleSubUV input texture"));
	}

	const INT TextureA = Compiler->Texture(Texture);
	const INT TextureB = Compiler->Texture(Texture);
	return CompileSubUVFrames(Compiler, Texture, TextureA, TextureB);
}

INT UMaterialExpressionMeshSubUV::Compile(FMaterialCompiler* Compiler, INT OutputIndex)
{
	if (!Texture)
	{
		return Compiler->Errorf(TEXT("%s missing texture"), *GetCaption());
	}

	const INT TextureIndex = Compiler->Texture(Texture);
	const INT UV = Coordinates.Expression ? Coordinates.Compile(Compiler) : Compiler->TextureCoordinate(0, FALSE, FALSE);
	const INT Minimum = CompileTextureMinimum(Compiler, Texture);
	const INT Range = CompileTextureRange(Compiler, Texture);
	const INT Offset = Compiler->ComponentMask(
		Compiler->VectorParameter(NAME_TextureOffsetParameter, FLinearColor::Black), TRUE, TRUE, FALSE, FALSE);
	const INT Scale = Compiler->ComponentMask(
		Compiler->VectorParameter(NAME_TextureScaleParameter, FLinearColor::White), TRUE, TRUE, FALSE, FALSE);
	const INT Sample = Compiler->TextureSample(TextureIndex, Compiler->Add(Compiler->Mul(UV, Scale), Offset));
	return ApplyTextureUnpack(Compiler, Sample, Range, Minimum);
}
#endif

//
//	UMaterialExpressionBumpOffset::Compile
//

INT UMaterialExpressionBumpOffset::Compile(FMaterialCompiler* Compiler, INT OutputIndex)
{
#if UE3_RETAIL_TD
	if (!Height.Expression)
	{
		return Compiler->Errorf(TEXT("Missing Height input"));
	}
	const INT UV = Coordinate.Expression ? Coordinate.Compile(Compiler) : Compiler->TextureCoordinate(0, FALSE, FALSE);
	const INT Plane = Compiler->Constant(-0.0f - (ReferencePlane * HeightRatio));
	const INT HeightValue = Compiler->ForceCast(Height.Compile(Compiler), MCT_Float1);
	const INT Ratio = Compiler->Constant(HeightRatio);
	const INT OffsetHeight = Compiler->Add(Compiler->Mul(Ratio, HeightValue), Plane);
	const INT CameraXY = Compiler->ComponentMask(Compiler->CameraVector(), TRUE, TRUE, FALSE, FALSE);
	return Compiler->Add(Compiler->Mul(CameraXY, OffsetHeight), UV);
#else
	if(!Height.Expression)
	{
		return Compiler->Errorf(TEXT("Missing Height input"));
	}

	return Compiler->Add(
			Compiler->Mul(
				Compiler->ComponentMask(Compiler->CameraVector(),1,1,0,0),
				Compiler->Add(
					Compiler->Mul(
						HeightRatioInput.Expression ? Compiler->ForceCast(HeightRatioInput.Compile(Compiler),MCT_Float1) : Compiler->Constant(HeightRatio),
						Compiler->ForceCast(Height.Compile(Compiler),MCT_Float1)
						),
					HeightRatioInput.Expression ? Compiler->Mul(Compiler->Constant(-ReferencePlane), Compiler->ForceCast(HeightRatioInput.Compile(Compiler),MCT_Float1)) : Compiler->Constant(-ReferencePlane * HeightRatio)
					)
				),
			Coordinate.Expression ? Coordinate.Compile(Compiler) : Compiler->TextureCoordinate(0, FALSE, FALSE)
			);
#endif
}

//
//	UMaterialExpressionBumpOffset::GetCaption
//

FString UMaterialExpressionBumpOffset::GetCaption() const
{
	return TEXT("BumpOffset");
}

void UMaterialExpressionBumpOffset::SwapReferenceTo(UMaterialExpression* OldExpression, UMaterialExpression* NewExpression)
{
#if !UE3_RETAIL_TD
	Super::SwapReferenceTo(OldExpression, NewExpression);
#endif
	if (Height.Expression == OldExpression)
	{
		Height.Expression = NewExpression;
	}
	if (Coordinate.Expression == OldExpression)
	{
		Coordinate.Expression = NewExpression;
	}
}

FString UMaterialExpressionTextureSampleParameterCube::GetCaption() const
{
#if UE3_RETAIL_TD
	return FString::Printf(TEXT("ParmCube'%s'"), *ParameterName.ToString());
#else
	return FString::Printf( TEXT("ParamCube'%s'"), *ParameterName.ToString() );
#endif
}

UBOOL UMaterialExpressionTextureSampleParameterCube::TextureIsValid( UTexture* InTexture )
{
	UBOOL Result=false;
    if (InTexture)
    {
		if( InTexture->GetClass() == UTextureCube::StaticClass() ) {
			Result = true;
		}
		if( InTexture->IsA(UTextureRenderTargetCube::StaticClass()) ) {
			Result = true;
		}
    }
    return Result;
}

const TCHAR* UMaterialExpressionTextureSampleParameterCube::GetRequirements()
{
    return TEXT("Requires TextureCube");
}

/**
 *	Sets the default texture if none is set
 */
void UMaterialExpressionTextureSampleParameterCube::SetDefaultTexture()
{
	Texture = LoadObject<UTextureCube>(NULL, TEXT("EngineResources.DefaultTextureCube"), NULL, LOAD_None, NULL);
}

IMPLEMENT_CLASS(UMaterialExpressionTextureSampleParameterMovie);

#if UE3_RETAIL_TD
static_assert(sizeof(UMaterialExpressionTextureSampleParameterMovie) == 0x90);
#endif

FString UMaterialExpressionTextureSampleParameterMovie::GetCaption() const
{
	return FString::Printf( TEXT("ParamMovie '%s'"), *ParameterName.ToString() );
}

UBOOL UMaterialExpressionTextureSampleParameterMovie::TextureIsValid( UTexture* InTexture )
{
	return InTexture && InTexture->GetClass() == UTextureMovie::StaticClass();
}

const TCHAR* UMaterialExpressionTextureSampleParameterMovie::GetRequirements()
{
    return TEXT("Requires TextureMovie");
}

IMPLEMENT_CLASS(UMaterialExpressionTextureSampleParameterSubUV);

#if UE3_RETAIL_TD
static_assert(sizeof(UMaterialExpressionTextureSampleParameterSubUV) == 0x90);
#endif

#if UE3_RETAIL_TD
INT UMaterialExpressionTextureSampleParameterSubUV::Compile(FMaterialCompiler* Compiler, INT OutputIndex)
{
	if (!Texture || !TextureIsValid(Texture))
	{
		return CompilerError(Compiler, GetRequirements());
	}
	if (ParameterName.GetIndex() <= NAME_None || !ParameterName.IsValid())
	{
		return UMaterialExpressionTextureSample::Compile(Compiler, OutputIndex);
	}
	const INT TextureIndex = Compiler->TextureParameter(ParameterName, Texture);
	return CompileSubUVFrames(Compiler, Texture, TextureIndex, TextureIndex);
}
#endif

FString UMaterialExpressionTextureSampleParameterSubUV::GetCaption() const
{
	return TEXT("Parameter SubUV");
}

UBOOL UMaterialExpressionTextureSampleParameterSubUV::TextureIsValid( UTexture* InTexture )
{
	return UMaterialExpressionTextureSampleParameter2D::TextureIsValid(InTexture);
}

const TCHAR* UMaterialExpressionTextureSampleParameterSubUV::GetRequirements()
{
	return UMaterialExpressionTextureSampleParameter2D::GetRequirements();
}

IMPLEMENT_CLASS(UMaterialExpressionFlipBookSample);

#if UE3_RETAIL_TD
static_assert(sizeof(UMaterialExpressionFlipBookSample) == 0x78);
#endif

#if UE3_RETAIL_TD
INT UMaterialExpressionFlipBookSample::Compile(FMaterialCompiler* Compiler, INT OutputIndex)
{
	if (!Texture)
	{
		return Desc.Len() > 0 ? Compiler->Errorf(TEXT("%s> Missing input texture"), *Desc)
			: Compiler->Errorf(TEXT("TextureSample> Missing input texture"));
	}
	UTextureFlipBook* FlipBook = Cast<UTextureFlipBook>(Texture);
	if (!FlipBook)
	{
		return Compiler->Errorf(TEXT("FlipBookSample> Texture is not a FlipBook"));
	}
	FlipBook->ConditionalPostLoad();
	const INT TextureIndex = Compiler->Texture(FlipBook);
	FVector Scale;
	FlipBook->GetFlipBookScale(Scale);
	const INT ScaleIndex = Compiler->Constant2(Scale.X, Scale.Y);
	const INT UV = Coordinates.Expression ? Coordinates.Compile(Compiler) : Compiler->TextureCoordinate(0, FALSE, FALSE);
	const INT ScaledUV = Compiler->Mul(ScaleIndex, UV);
	const INT Offset = Compiler->ComponentMask(Compiler->FlipBookOffset(FlipBook), TRUE, TRUE, FALSE, FALSE);
	const INT Sample = Compiler->TextureSample(TextureIndex, Compiler->Add(ScaledUV, Offset));
	const INT Range = CompileTextureRange(Compiler, Texture);
	const INT Minimum = CompileTextureMinimum(Compiler, Texture);
	return ApplyTextureUnpack(Compiler, Sample, Range, Minimum);
}
#endif

FString UMaterialExpressionFlipBookSample::GetCaption() const
{
    return TEXT("FlipBook");
}


IMPLEMENT_CLASS(UMaterialExpressionFontSample);
IMPLEMENT_CLASS(UMaterialExpressionFontSampleParameter);

#if UE3_RETAIL_TD
static_assert(sizeof(UMaterialExpressionFontSample) == 0x60);
static_assert(offsetof(UMaterialExpressionFontSample, FontTexturePage) == 0x5c);
static_assert(sizeof(UMaterialExpressionFontSampleParameter) == 0x78);
static_assert(offsetof(UMaterialExpressionFontSampleParameter, ExpressionGUID) == 0x68);

void UMaterialExpressionFontSample::GetOutputs(TArray<FExpressionOutput>& OutOutputs) const
{
	AddColorTextureOutputs(OutOutputs);
}
#endif

static INT CompileFontPage(FMaterialCompiler* Compiler, UTexture* Texture, const FName* Parameter)
{
	if (!Texture)
	{
		Texture = GWorld->GetWorldInfo()->DefaultTexture;
	}
	check(Texture);
	const INT TextureIndex = Parameter ? Compiler->TextureParameter(*Parameter, Texture) : Compiler->Texture(Texture);
	const INT Sample = Compiler->TextureSample(TextureIndex, Compiler->TextureCoordinate(0, FALSE, FALSE));
	const INT Range = CompileTextureRange(Compiler, Texture);
	const INT Minimum = CompileTextureMinimum(Compiler, Texture);
	return ApplyTextureUnpack(Compiler, Sample, Range, Minimum);
}

INT UMaterialExpressionFontSample::Compile(FMaterialCompiler* Compiler, INT OutputIndex)
{
#if EXCEPTIONS_DISABLED && !UE3_RETAIL_TD
	if( !Font )
	{
		debugf(TEXT("Using default font instead of real font!"));
		Font = GEngine->GetMediumFont();
		FontTexturePage = 0;
	}
	else if( !Font->Textures.IsValidIndex(FontTexturePage) )
	{
		debugf(TEXT("Invalid font page %d. Max allowed is %d"),FontTexturePage,Font->Textures.Num());
		FontTexturePage = 0;
	}
#endif
	if (!Font)
	{
		return CompilerError(Compiler, TEXT("Missing input Font"));
	}
	if (!Font->Textures.IsValidIndex(FontTexturePage))
	{
		return CompilerError(Compiler, *FString::Printf(TEXT("Invalid font page %d. Max allowed is %d"), FontTexturePage, Font->Textures.Num()));
	}
	return CompileFontPage(Compiler, Font->Textures(FontTexturePage), NULL);
}

INT UMaterialExpressionFontSample::GetWidth() const
{
	return ME_STD_THUMBNAIL_SZ+(ME_STD_BORDER*2);
}

FString UMaterialExpressionFontSample::GetCaption() const
{
	return TEXT("Font Sample");
}

#if !UE3_RETAIL_TD
UBOOL UMaterialExpressionFontSample::MatchesSearchQuery( const TCHAR* SearchQuery )
{
	if( Font!=NULL && Font->GetName().InStr(SearchQuery, FALSE, TRUE) != -1 )
	{
		return TRUE;
	}

	return Super::MatchesSearchQuery(SearchQuery);
}
#endif

INT UMaterialExpressionFontSampleParameter::Compile(FMaterialCompiler* Compiler, INT OutputIndex)
{
	if (!ParameterName.IsValid() || ParameterName.GetIndex() == NAME_None || !Font || !Font->Textures.IsValidIndex(FontTexturePage))
	{
		return Super::Compile(Compiler, OutputIndex);
	}
	return CompileFontPage(Compiler, Font->Textures(FontTexturePage), &ParameterName);
}

FString UMaterialExpressionFontSampleParameter::GetCaption() const
{
	return FString::Printf( TEXT("FontParam '%s'"), *ParameterName.ToString() );
}

void UMaterialExpressionFontSampleParameter::SetDefaultFont()
{
	GEngine->GetMediumFont();
}

void UMaterialExpressionFontSampleParameter::ConditionallyGenerateGUID(UBOOL bForceGeneration)
{
	if(GIsEditor && !GIsGame)
	{
		if(bForceGeneration || ExpressionGUID.IsValid()==FALSE)
		{
			ExpressionGUID = appCreateGuid();
			MarkPackageDirty();
		}
	}
}

void UMaterialExpressionFontSampleParameter::PostLoad()
{
	Super::PostLoad();

	ConditionallyGenerateGUID(FALSE);
}

void UMaterialExpressionFontSampleParameter::PostDuplicate()
{
	Super::PostDuplicate();

	ConditionallyGenerateGUID(FALSE);
}

void UMaterialExpressionFontSampleParameter::PostEditImport()
{
	Super::PostEditImport();

#if UE3_RETAIL_TD
	// Archive reconstruction retains authored parameter identities; editor paste still creates new ones.
	ConditionallyGenerateGUID(!GAuthoringMaterialResources);
#else
	ConditionallyGenerateGUID(TRUE);
#endif
}

#if !UE3_RETAIL_TD
UBOOL UMaterialExpressionFontSampleParameter::MatchesSearchQuery( const TCHAR* SearchQuery )
{
	if( ParameterName.ToString().InStr(SearchQuery, FALSE, TRUE) != -1 )
	{
		return TRUE;
	}

	return Super::MatchesSearchQuery(SearchQuery);
}
#endif

void UMaterialExpressionFontSampleParameter::GetAllParameterNames(TArray<FName> &OutParameterNames, TArray<FGuid> &OutParameterIds)
{
	INT CurrentSize = OutParameterNames.Num();
	OutParameterNames.AddUniqueItem(ParameterName);

	if(CurrentSize != OutParameterNames.Num())
	{
		OutParameterIds.AddItem(ExpressionGUID);
	}
}
