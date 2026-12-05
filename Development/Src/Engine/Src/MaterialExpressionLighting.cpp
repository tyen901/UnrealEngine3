/*=============================================================================
	MaterialExpressionLighting.cpp - Color and normal graph operations.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "EngineMaterialClasses.h"

namespace
{
void ReplaceExpressionInput(FExpressionInput& Input, UMaterialExpression* OldExpression, UMaterialExpression* NewExpression)
{
	if (Input.Expression == OldExpression)
	{
		Input.Expression = NewExpression;
	}
}
}

IMPLEMENT_CLASS(UMaterialExpressionVertexColor);
IMPLEMENT_CLASS(UMaterialExpressionPower);
IMPLEMENT_CLASS(UMaterialExpressionClamp);
IMPLEMENT_CLASS(UMaterialExpressionDesaturation);
IMPLEMENT_CLASS(UMaterialExpressionDotProduct);
IMPLEMENT_CLASS(UMaterialExpressionCameraVector);
IMPLEMENT_CLASS(UMaterialExpressionLightVector);
IMPLEMENT_CLASS(UMaterialExpressionNormalize);
IMPLEMENT_CLASS(UMaterialExpressionFresnel);
IMPLEMENT_CLASS(UMaterialExpressionTransform);

#if UE3_RETAIL_TD
static_assert(sizeof(UMaterialExpressionVertexColor) == 0x58);
static_assert(sizeof(UMaterialExpressionPower) == 0x90);
static_assert(__builtin_offsetof(UMaterialExpressionPower, Base) == 0x58);
static_assert(__builtin_offsetof(UMaterialExpressionPower, Exponent) == 0x74);
static_assert(sizeof(UMaterialExpressionClamp) == 0xac);
static_assert(__builtin_offsetof(UMaterialExpressionClamp, Input) == 0x58);
static_assert(__builtin_offsetof(UMaterialExpressionClamp, Min) == 0x74);
static_assert(__builtin_offsetof(UMaterialExpressionClamp, Max) == 0x90);
static_assert(sizeof(UMaterialExpressionDesaturation) == 0xa0);
static_assert(__builtin_offsetof(UMaterialExpressionDesaturation, Input) == 0x58);
static_assert(__builtin_offsetof(UMaterialExpressionDesaturation, Percent) == 0x74);
static_assert(__builtin_offsetof(UMaterialExpressionDesaturation, LuminanceFactors) == 0x90);
static_assert(sizeof(UMaterialExpressionDotProduct) == 0x90);
static_assert(__builtin_offsetof(UMaterialExpressionDotProduct, A) == 0x58);
static_assert(__builtin_offsetof(UMaterialExpressionDotProduct, B) == 0x74);
static_assert(sizeof(UMaterialExpressionCameraVector) == 0x58);
static_assert(sizeof(UMaterialExpressionLightVector) == 0x58);
static_assert(sizeof(UMaterialExpressionNormalize) == 0x74);
static_assert(__builtin_offsetof(UMaterialExpressionNormalize, VectorInput) == 0x58);
static_assert(sizeof(UMaterialExpressionFresnel) == 0x78);
static_assert(__builtin_offsetof(UMaterialExpressionFresnel, Exponent) == 0x58);
static_assert(__builtin_offsetof(UMaterialExpressionFresnel, Normal) == 0x5c);
static_assert(sizeof(UMaterialExpressionTransform) == 0x78);
static_assert(__builtin_offsetof(UMaterialExpressionTransform, Input) == 0x58);
static_assert(__builtin_offsetof(UMaterialExpressionTransform, TransformType) == 0x74);
#endif

namespace
{
void SwapLightingInput(FExpressionInput& Input, UMaterialExpression* OldExpression, UMaterialExpression* NewExpression)
{
	if (Input.Expression == OldExpression)
	{
		Input.Expression = NewExpression;
	}
}
}

INT UMaterialExpressionVertexColor::Compile(FMaterialCompiler* Compiler, INT OutputIndex)
{
	return Compiler->VertexColor();
}

FString UMaterialExpressionVertexColor::GetCaption() const
{
	return TEXT("Vertex Color");
}

INT UMaterialExpressionPower::Compile(FMaterialCompiler* Compiler, INT OutputIndex)
{
	if(!Base.Expression)
	{
		return Compiler->Errorf(TEXT("Missing Power Base input"));
	}
	if(!Exponent.Expression)
	{
		return Compiler->Errorf(TEXT("Missing Power Exponent input"));
	}

	INT Arg1 = Base.Compile(Compiler);
	INT Arg2 = Exponent.Compile(Compiler);
	return Compiler->Power(
		Arg1,
		Arg2
		);
}

FString UMaterialExpressionPower::GetCaption() const
{
	return TEXT("Power");
}

void UMaterialExpressionPower::SwapReferenceTo(UMaterialExpression* OldExpression, UMaterialExpression* NewExpression)
{
	Super::SwapReferenceTo(OldExpression, NewExpression);
	ReplaceExpressionInput(Base, OldExpression, NewExpression);
	ReplaceExpressionInput(Exponent, OldExpression, NewExpression);
}

INT UMaterialExpressionClamp::Compile(FMaterialCompiler* Compiler, INT OutputIndex)
{
	if(!Input.Expression)
	{
		return Compiler->Errorf(TEXT("Missing Clamp input"));
	}
	else
	{
		if(!Min.Expression && !Max.Expression)
			return Input.Compile(Compiler);
		else if(!Min.Expression)
		{
			INT Arg1 = Input.Compile(Compiler);
			INT Arg2 = Max.Compile(Compiler);
			return Compiler->Min(
				Arg1,
				Arg2
				);
		}
		else if(!Max.Expression)
		{
			INT Arg1 = Input.Compile(Compiler);
			INT Arg2 = Min.Compile(Compiler);
			return Compiler->Max(
				Arg1,
				Arg2
				);
		}
		else
		{
			INT Arg1 = Input.Compile(Compiler);
			INT Arg2 = Min.Compile(Compiler);
			INT Arg3 = Max.Compile(Compiler);
			return Compiler->Clamp(
				Arg1,
				Arg2,
				Arg3
				);
		}
	}
}

FString UMaterialExpressionClamp::GetCaption() const
{
	return TEXT("Clamp");
}

void UMaterialExpressionClamp::SwapReferenceTo(UMaterialExpression* OldExpression, UMaterialExpression* NewExpression)
{
	Super::SwapReferenceTo(OldExpression, NewExpression);
	ReplaceExpressionInput(Input, OldExpression, NewExpression);
	ReplaceExpressionInput(Min, OldExpression, NewExpression);
	ReplaceExpressionInput(Max, OldExpression, NewExpression);
}

INT UMaterialExpressionDesaturation::Compile(FMaterialCompiler* Compiler, INT OutputIndex)
{
#if UE3_RETAIL_TD
	if (!Input.Expression)
	{
		return Compiler->Errorf(TEXT("Missing Desaturation input"));
	}
	const INT Color = Input.Compile(Compiler);
	const INT Factors = Compiler->Constant3(LuminanceFactors.R, LuminanceFactors.G, LuminanceFactors.B);
	const INT Grey = Compiler->Dot(Color, Factors);
	return Percent.Expression ? Compiler->Lerp(Color, Grey, Percent.Compile(Compiler)) : Grey;
#else
	if(!Input.Expression)
		return Compiler->Errorf(TEXT("Missing Desaturation input"));

	INT	Color = Compiler->ForceCast(Input.Compile(Compiler), MCT_Float3,TRUE,TRUE),
		Grey = Compiler->Dot(Color,Compiler->Constant3(LuminanceFactors.R,LuminanceFactors.G,LuminanceFactors.B));

	if(Percent.Expression)
		return Compiler->Lerp(Color,Grey,Percent.Compile(Compiler));
	else
		return Grey;
#endif
}

void UMaterialExpressionDesaturation::SwapReferenceTo(UMaterialExpression* OldExpression, UMaterialExpression* NewExpression)
{
	Super::SwapReferenceTo(OldExpression, NewExpression);
	ReplaceExpressionInput(Input, OldExpression, NewExpression);
	ReplaceExpressionInput(Percent, OldExpression, NewExpression);
}

INT UMaterialExpressionDotProduct::Compile(FMaterialCompiler* Compiler, INT OutputIndex)
{
	if(!A.Expression)
	{
		return Compiler->Errorf(TEXT("Missing DotProduct input A"));
	}
	else if(!B.Expression)
	{
		return Compiler->Errorf(TEXT("Missing DotProduct input B"));
	}
	else
	{
		INT Arg1 = A.Compile(Compiler);
		INT Arg2 = B.Compile(Compiler);
		return Compiler->Dot(
			Arg1,
			Arg2
			);
	}
}

FString UMaterialExpressionDotProduct::GetCaption() const
{
	return TEXT("Dot");
}

void UMaterialExpressionDotProduct::SwapReferenceTo(UMaterialExpression* OldExpression, UMaterialExpression* NewExpression)
{
	Super::SwapReferenceTo(OldExpression, NewExpression);
	ReplaceExpressionInput(A, OldExpression, NewExpression);
	ReplaceExpressionInput(B, OldExpression, NewExpression);
}

INT UMaterialExpressionCameraVector::Compile(FMaterialCompiler* Compiler, INT OutputIndex)
{
	return Compiler->CameraVector();
}

FString UMaterialExpressionCameraVector::GetCaption() const
{
	return TEXT("Camera Vector");
}

INT UMaterialExpressionNormalize::Compile(FMaterialCompiler* Compiler, INT OutputIndex)
{
	if(!VectorInput.Expression)
		return Compiler->Errorf(TEXT("Missing Normalize input"));

	INT	V = VectorInput.Compile(Compiler);

	return Compiler->Div(V,Compiler->SquareRoot(Compiler->Dot(V,V)));
}

void UMaterialExpressionNormalize::SwapReferenceTo(UMaterialExpression* OldExpression, UMaterialExpression* NewExpression)
{
	Super::SwapReferenceTo(OldExpression, NewExpression);
	ReplaceExpressionInput(VectorInput, OldExpression, NewExpression);
}

INT UMaterialExpressionFresnel::Compile(FMaterialCompiler* Compiler, INT OutputIndex)
{
#if UE3_RETAIL_TD
	const INT NormalIndex = Normal.Expression ? Normal.Compile(Compiler) : Compiler->Constant3(0.0f, 0.0f, 1.0f);
	const INT Cosine = Compiler->Dot(NormalIndex, Compiler->CameraVector());
	const INT Clamped = Compiler->Max(Cosine, Compiler->Constant(0.0f));
	const INT Base = Compiler->Sub(Compiler->Constant(1.0f), Clamped);
	return Compiler->Power(Base, Compiler->Constant(Exponent));
#else
	// pow(1 - max(0,Normal dot Camera),Exponent)
	//
	// Force the Normal input to a 3-component for GLSL since CameraVector is a float3 and it won't like the
	// implicit float3-->float1 conversion. We do not replicate the value when forcing it as DX HLSL will do
	// the implicit float3-->float1 conversion.
	INT NormalArg = Normal.Expression ? Compiler->ForceCast(Normal.Compile(Compiler), MCT_Float3, TRUE, TRUE) : Compiler->Constant3(0.f,0.f,1.f);
	INT DotArg = Compiler->Dot(NormalArg,Compiler->CameraVector());
	INT MaxArg = Compiler->Max(Compiler->Constant(0.f),DotArg);
	INT MinusArg = Compiler->Sub(Compiler->Constant(1.f),MaxArg);
	INT PowArg = Compiler->Power(MinusArg,Compiler->Constant(Exponent));
	return PowArg;
#endif
}

void UMaterialExpressionFresnel::SwapReferenceTo(UMaterialExpression* OldExpression, UMaterialExpression* NewExpression)
{
	Super::SwapReferenceTo(OldExpression, NewExpression);
	ReplaceExpressionInput(Normal, OldExpression, NewExpression);
}

INT UMaterialExpressionTransform::Compile(FMaterialCompiler* Compiler, INT OutputIndex)
{
#if UE3_RETAIL_TD
	if (!Input.Expression)
	{
		return Compiler->Errorf(TEXT("Missing Transform input vector"));
	}
	return Compiler->TransformVector(TRANSFORMSOURCE_Tangent, TransformType, Input.Compile(Compiler));
#else
	INT Result=INDEX_NONE;

	if( !Input.Expression )
	{
		Result = Compiler->Errorf(TEXT("Missing Transform input vector"));
	}
	else
	{
		INT VecInputIdx = Input.Compile(Compiler);
		Result = Compiler->TransformVector( TransformSourceType, TransformType, VecInputIdx );
	}

	return Result;
#endif
}

#if UE3_RETAIL_TD
IMPLEMENT_CLASS(UMaterialExpressionTransformPosition);

static_assert(sizeof(UMaterialExpressionTransformPosition) == 0x78);
static_assert(__builtin_offsetof(UMaterialExpressionTransformPosition, Input) == 0x58);
static_assert(__builtin_offsetof(UMaterialExpressionTransformPosition, TransformType) == 0x74);

INT UMaterialExpressionTransformPosition::Compile(FMaterialCompiler* Compiler, INT OutputIndex)
{
	if (!Input.Expression)
	{
		return Compiler->Errorf(TEXT("Missing Transform Position input vector"));
	}
	return Compiler->TransformPosition(TransformType, Input.Compile(Compiler));
}

FString UMaterialExpressionTransformPosition::GetCaption() const
{
	return TEXT("Position Transform");
}

void UMaterialExpressionTransformPosition::SwapReferenceTo(UMaterialExpression* OldExpression, UMaterialExpression* NewExpression)
{
	ReplaceExpressionInput(Input, OldExpression, NewExpression);
}
#endif

FString UMaterialExpressionTransform::GetCaption() const
{
	return TEXT("Vector Transform");
}

void UMaterialExpressionTransform::SwapReferenceTo(UMaterialExpression* OldExpression, UMaterialExpression* NewExpression)
{
	Super::SwapReferenceTo(OldExpression, NewExpression);
	ReplaceExpressionInput(Input, OldExpression, NewExpression);
}

#if UE3_RETAIL_TD
void UMaterialExpressionVertexColor::GetOutputs(TArray<FExpressionOutput>& OutOutputs) const
{
	OutOutputs.AddItem(FExpressionOutput(1, 1, 1, 1, 0));
	OutOutputs.AddItem(FExpressionOutput(1, 1, 0, 0, 0));
	OutOutputs.AddItem(FExpressionOutput(1, 0, 1, 0, 0));
	OutOutputs.AddItem(FExpressionOutput(1, 0, 0, 1, 0));
	OutOutputs.AddItem(FExpressionOutput(1, 0, 0, 0, 1));
}
#endif

INT UMaterialExpressionLightVector::Compile(FMaterialCompiler* Compiler, INT OutputIndex)
{
	return Compiler->LightVector();
}

FString UMaterialExpressionLightVector::GetCaption() const
{
	return TEXT("Light Vector");
}
