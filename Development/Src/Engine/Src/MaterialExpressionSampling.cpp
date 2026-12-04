/*=============================================================================
	MaterialExpressionSampling.cpp - Material texture and animated UV graph nodes.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "EngineMaterialClasses.h"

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
IMPLEMENT_CLASS(UMaterialExpressionTextureCoordinate);
IMPLEMENT_CLASS(UMaterialExpressionTime);
IMPLEMENT_CLASS(UMaterialExpressionPanner);
IMPLEMENT_CLASS(UMaterialExpressionOneMinus);
IMPLEMENT_CLASS(UMaterialExpressionComment);

#if UE3_RETAIL_TD
IMPLEMENT_CLASS(UMaterialExpressionCompound);

static_assert(sizeof(UMaterialExpressionTextureSampleParameter) == 0x90);
static_assert(__builtin_offsetof(UMaterialExpressionTextureSampleParameter, ParameterName) == 0x78);
static_assert(__builtin_offsetof(UMaterialExpressionTextureSampleParameter, ExpressionGUID) == 0x80);
static_assert(sizeof(UMaterialExpressionTextureSampleParameter2D) == 0x90);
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

void UMaterialExpressionTextureSample::GetOutputs(TArray<FExpressionOutput>& OutOutputs) const
{
	OutOutputs.AddItem(FExpressionOutput(1, 1, 1, 1, 0));
	OutOutputs.AddItem(FExpressionOutput(1, 1, 0, 0, 0));
	OutOutputs.AddItem(FExpressionOutput(1, 0, 1, 0, 0));
	OutOutputs.AddItem(FExpressionOutput(1, 0, 0, 1, 0));
	OutOutputs.AddItem(FExpressionOutput(1, 0, 0, 0, 1));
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
	const FLOAT* Min = Texture->UnpackMin;
	const FLOAT* Max = Texture->UnpackMax;
	const INT RangeIndex = Compiler->Constant4(Max[0] - Min[0], Max[1] - Min[1], Max[2] - Min[2], Max[3] - Min[3]);
	const INT MinIndex = Compiler->Constant4(Min[0], Min[1], Min[2], Min[3]);
	return Compiler->Add(Compiler->Mul(SampleIndex, RangeIndex), MinIndex);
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
	return FString::Printf( TEXT("Parm '%s'"), *ParmeterName.ToString() );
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

	ConditionallyGenerateGUID(TRUE);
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
