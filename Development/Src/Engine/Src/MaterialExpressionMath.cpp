/*=============================================================================
	MaterialExpressionMath.cpp - Scalar and vector material graph operations.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "EngineMaterialClasses.h"

IMPLEMENT_CLASS(UMaterialExpressionAbs);
IMPLEMENT_CLASS(UMaterialExpressionAdd);
IMPLEMENT_CLASS(UMaterialExpressionAppendVector);
IMPLEMENT_CLASS(UMaterialExpressionComponentMask);
IMPLEMENT_CLASS(UMaterialExpressionConstant);
IMPLEMENT_CLASS(UMaterialExpressionConstant2Vector);
IMPLEMENT_CLASS(UMaterialExpressionConstant3Vector);
IMPLEMENT_CLASS(UMaterialExpressionConstant4Vector);
IMPLEMENT_CLASS(UMaterialExpressionConstantClamp);
IMPLEMENT_CLASS(UMaterialExpressionDivide);
IMPLEMENT_CLASS(UMaterialExpressionLinearInterpolate);
IMPLEMENT_CLASS(UMaterialExpressionMultiply);
IMPLEMENT_CLASS(UMaterialExpressionSubtract);
IMPLEMENT_CLASS(UMaterialExpressionSine);
IMPLEMENT_CLASS(UMaterialExpressionSquareRoot);
IMPLEMENT_CLASS(UMaterialExpressionIf);

#if UE3_RETAIL_TD
static_assert(sizeof(UMaterialExpressionAbs) == 0x74);
static_assert(__builtin_offsetof(UMaterialExpressionAbs, Input) == 0x58);
static_assert(sizeof(UMaterialExpressionAdd) == 0x90);
static_assert(sizeof(UMaterialExpressionSine) == 0x78);
static_assert(__builtin_offsetof(UMaterialExpressionSine, Input) == 0x58);
static_assert(__builtin_offsetof(UMaterialExpressionSine, Period) == 0x74);
static_assert(sizeof(UMaterialExpressionSquareRoot) == 0x74);
static_assert(__builtin_offsetof(UMaterialExpressionSquareRoot, Input) == 0x58);
static_assert(sizeof(UMaterialExpressionIf) == 0xe4);
static_assert(__builtin_offsetof(UMaterialExpressionIf, A) == 0x58);
static_assert(__builtin_offsetof(UMaterialExpressionIf, B) == 0x74);
static_assert(__builtin_offsetof(UMaterialExpressionIf, AGreaterThanB) == 0x90);
static_assert(__builtin_offsetof(UMaterialExpressionIf, AEqualsB) == 0xac);
static_assert(__builtin_offsetof(UMaterialExpressionIf, ALessThanB) == 0xc8);
static_assert(__builtin_offsetof(UMaterialExpressionAdd, A) == 0x58);
static_assert(__builtin_offsetof(UMaterialExpressionAdd, B) == 0x74);
static_assert(sizeof(UMaterialExpressionAppendVector) == 0x90);
static_assert(__builtin_offsetof(UMaterialExpressionAppendVector, A) == 0x58);
static_assert(__builtin_offsetof(UMaterialExpressionAppendVector, B) == 0x74);
static_assert(sizeof(UMaterialExpressionComponentMask) == 0x78);
static_assert(__builtin_offsetof(UMaterialExpressionComponentMask, Input) == 0x58);
static_assert(sizeof(UMaterialExpressionConstant) == 0x5c);
static_assert(__builtin_offsetof(UMaterialExpressionConstant, R) == 0x58);
static_assert(sizeof(UMaterialExpressionConstant2Vector) == 0x60);
static_assert(__builtin_offsetof(UMaterialExpressionConstant2Vector, R) == 0x58);
static_assert(__builtin_offsetof(UMaterialExpressionConstant2Vector, G) == 0x5c);
static_assert(sizeof(UMaterialExpressionConstant3Vector) == 0x64);
static_assert(__builtin_offsetof(UMaterialExpressionConstant3Vector, R) == 0x58);
static_assert(__builtin_offsetof(UMaterialExpressionConstant3Vector, B) == 0x60);
static_assert(sizeof(UMaterialExpressionConstant4Vector) == 0x68);
static_assert(__builtin_offsetof(UMaterialExpressionConstant4Vector, R) == 0x58);
static_assert(__builtin_offsetof(UMaterialExpressionConstant4Vector, A) == 0x64);
static_assert(sizeof(UMaterialExpressionConstantClamp) == 0x7c);
static_assert(__builtin_offsetof(UMaterialExpressionConstantClamp, Input) == 0x58);
static_assert(__builtin_offsetof(UMaterialExpressionConstantClamp, Min) == 0x74);
static_assert(__builtin_offsetof(UMaterialExpressionConstantClamp, Max) == 0x78);
static_assert(sizeof(UMaterialExpressionDivide) == 0x90);
static_assert(__builtin_offsetof(UMaterialExpressionDivide, A) == 0x58);
static_assert(__builtin_offsetof(UMaterialExpressionDivide, B) == 0x74);
static_assert(sizeof(UMaterialExpressionLinearInterpolate) == 0xac);
static_assert(__builtin_offsetof(UMaterialExpressionLinearInterpolate, A) == 0x58);
static_assert(__builtin_offsetof(UMaterialExpressionLinearInterpolate, B) == 0x74);
static_assert(__builtin_offsetof(UMaterialExpressionLinearInterpolate, Alpha) == 0x90);
static_assert(sizeof(UMaterialExpressionMultiply) == 0x90);
static_assert(__builtin_offsetof(UMaterialExpressionMultiply, A) == 0x58);
static_assert(__builtin_offsetof(UMaterialExpressionMultiply, B) == 0x74);
static_assert(sizeof(UMaterialExpressionSubtract) == 0x90);
static_assert(__builtin_offsetof(UMaterialExpressionSubtract, A) == 0x58);
static_assert(__builtin_offsetof(UMaterialExpressionSubtract, B) == 0x74);
#endif

namespace
{
void SwapExpressionReference(FExpressionInput& Input, UMaterialExpression* OldExpression, UMaterialExpression* NewExpression)
{
	if (Input.Expression == OldExpression)
	{
		Input.Expression = NewExpression;
	}
}
}

/**
 * Creates the new shader code chunk needed for the Abs expression
 *
 * @param	Compiler - Material compiler that knows how to handle this expression
 * @return	Index to the new FMaterialCompiler::CodeChunk entry for this expression
 */
INT UMaterialExpressionAbs::Compile( FMaterialCompiler* Compiler, INT OutputIndex )
{
	INT Result=INDEX_NONE;

	if( !Input.Expression )
	{
		// an input expression must exist
		Result = Compiler->Errorf( TEXT("Missing Abs input") );
	}
	else
	{
		// evaluate the input expression first and use that as
		// the parameter for the Abs expression
		Result = Compiler->Abs( Input.Compile(Compiler) );
	}

	return Result;
}

/**
 * Textual description for this material expression
 *
 * @return	Caption text
 */
FString UMaterialExpressionAbs::GetCaption() const
{
	return TEXT("Abs");
}

void UMaterialExpressionAbs::SwapReferenceTo( UMaterialExpression* OldExpression, UMaterialExpression* NewExpression )
{
#if !UE3_RETAIL_TD
	Super::SwapReferenceTo( OldExpression, NewExpression );
#endif
	SwapExpressionReference( Input, OldExpression, NewExpression );
}

INT UMaterialExpressionAdd::Compile(FMaterialCompiler* Compiler, INT OutputIndex)
{
	if (!A.Expression)
	{
		return Compiler->Errorf(TEXT("Missing Add input A"));
	}
	else if (!B.Expression)
	{
		return Compiler->Errorf(TEXT("Missing Add input B"));
	}
	else
	{
		INT Arg1 = A.Compile(Compiler);
		INT Arg2 = B.Compile(Compiler);
		return Compiler->Add(Arg1, Arg2);
	}
}

FString UMaterialExpressionAdd::GetCaption() const
{
	return TEXT("Add");
}

void UMaterialExpressionAdd::SwapReferenceTo(UMaterialExpression* OldExpression, UMaterialExpression* NewExpression)
{
	Super::SwapReferenceTo(OldExpression, NewExpression);
	SwapExpressionReference(A, OldExpression, NewExpression);
	SwapExpressionReference(B, OldExpression, NewExpression);
}

INT UMaterialExpressionAppendVector::Compile(FMaterialCompiler* Compiler, INT OutputIndex)
{
	if (!A.Expression)
	{
		return Compiler->Errorf(TEXT("Missing AppendVector input A"));
	}
	else if (!B.Expression)
	{
		return Compiler->Errorf(TEXT("Missing AppendVector input B"));
	}
	else
	{
		INT Arg1 = A.Compile(Compiler);
		INT Arg2 = B.Compile(Compiler);
		return Compiler->AppendVector(Arg1, Arg2);
	}
}

FString UMaterialExpressionAppendVector::GetCaption() const
{
	return TEXT("Append");
}

void UMaterialExpressionAppendVector::SwapReferenceTo(UMaterialExpression* OldExpression, UMaterialExpression* NewExpression)
{
	Super::SwapReferenceTo(OldExpression, NewExpression);
	SwapExpressionReference(A, OldExpression, NewExpression);
	SwapExpressionReference(B, OldExpression, NewExpression);
}

INT UMaterialExpressionComponentMask::Compile(FMaterialCompiler* Compiler, INT OutputIndex)
{
	if (!Input.Expression)
	{
		return Compiler->Errorf(TEXT("Missing ComponentMask input"));
	}

	return Compiler->ComponentMask(Input.Compile(Compiler), R, G, B, A);
}

FString UMaterialExpressionComponentMask::GetCaption() const
{
	FString Str(TEXT("Mask ("));
	if ( R ) Str += TEXT(" R");
	if ( G ) Str += TEXT(" G");
	if ( B ) Str += TEXT(" B");
	if ( A ) Str += TEXT(" A");
	Str += TEXT(" )");
	return Str;
}

void UMaterialExpressionComponentMask::SwapReferenceTo(UMaterialExpression* OldExpression, UMaterialExpression* NewExpression)
{
	Super::SwapReferenceTo(OldExpression, NewExpression);
	SwapExpressionReference(Input, OldExpression, NewExpression);
}

INT UMaterialExpressionConstant::Compile(FMaterialCompiler* Compiler, INT OutputIndex)
{
	return Compiler->Constant(R);
}

FString UMaterialExpressionConstant::GetCaption() const
{
	return FString::Printf( TEXT("%.4g"), R );
}

INT UMaterialExpressionConstant2Vector::Compile(FMaterialCompiler* Compiler, INT OutputIndex)
{
	return Compiler->Constant2(R, G);
}

FString UMaterialExpressionConstant2Vector::GetCaption() const
{
	return FString::Printf( TEXT("%.3g,%.3g"), R, G );
}

INT UMaterialExpressionConstant3Vector::Compile(FMaterialCompiler* Compiler, INT OutputIndex)
{
	return Compiler->Constant3(R, G, B);
}

FString UMaterialExpressionConstant3Vector::GetCaption() const
{
	return FString::Printf( TEXT("%.3g,%.3g,%.3g"), R, G, B );
}

INT UMaterialExpressionConstant4Vector::Compile(FMaterialCompiler* Compiler, INT OutputIndex)
{
	return Compiler->Constant4(R, G, B, A);
}

FString UMaterialExpressionConstant4Vector::GetCaption() const
{
	return FString::Printf( TEXT("%.2g,%.2g,%.2g,%.2g"), R, G, B, A );
}

INT UMaterialExpressionConstantClamp::Compile(FMaterialCompiler* Compiler, INT OutputIndex)
{
#if UE3_RETAIL_TD
	const INT MaxIndex = Compiler->Constant(Max);
	const INT MinIndex = Compiler->Constant(Min);
	const INT InputIndex = Input.Compile(Compiler);
	return Compiler->Clamp(InputIndex, MinIndex, MaxIndex);
#else
	return Compiler->Clamp( Input.Compile(Compiler), Compiler->Constant(this->Min), Compiler->Constant(this->Max) );
#endif
}

FString UMaterialExpressionConstantClamp::GetCaption() const
{
	return TEXT("Constant Clamp");
}

void UMaterialExpressionConstantClamp::SwapReferenceTo(UMaterialExpression* OldExpression, UMaterialExpression* NewExpression)
{
	Super::SwapReferenceTo(OldExpression, NewExpression);
	SwapExpressionReference(Input, OldExpression, NewExpression);
}

INT UMaterialExpressionDivide::Compile(FMaterialCompiler* Compiler, INT OutputIndex)
{
	if (!A.Expression)
	{
		return Compiler->Errorf(TEXT("Missing Divide input A"));
	}
	else if (!B.Expression)
	{
		return Compiler->Errorf(TEXT("Missing Divide input B"));
	}
	else
	{
		INT Arg1 = A.Compile(Compiler);
		INT Arg2 = B.Compile(Compiler);
		return Compiler->Div(Arg1, Arg2);
	}
}

FString UMaterialExpressionDivide::GetCaption() const
{
	return TEXT("Divide");
}

void UMaterialExpressionDivide::SwapReferenceTo(UMaterialExpression* OldExpression, UMaterialExpression* NewExpression)
{
	Super::SwapReferenceTo(OldExpression, NewExpression);
	SwapExpressionReference(A, OldExpression, NewExpression);
	SwapExpressionReference(B, OldExpression, NewExpression);
}

INT UMaterialExpressionLinearInterpolate::Compile(FMaterialCompiler* Compiler, INT OutputIndex)
{
	if (!A.Expression)
	{
		return Compiler->Errorf(TEXT("Missing LinearInterpolate input A"));
	}
	else if (!B.Expression)
	{
		return Compiler->Errorf(TEXT("Missing LinearInterpolate input B"));
	}
	else if (!Alpha.Expression)
	{
		return Compiler->Errorf(TEXT("Missing LinearInterpolate input Alpha"));
	}
	else
	{
		INT Arg1 = A.Compile(Compiler);
		INT Arg2 = B.Compile(Compiler);
		INT Arg3 = Alpha.Compile(Compiler);
		return Compiler->Lerp(Arg1, Arg2, Arg3);
	}
}

FString UMaterialExpressionLinearInterpolate::GetCaption() const
{
	return TEXT("Lerp");
}

void UMaterialExpressionLinearInterpolate::SwapReferenceTo(UMaterialExpression* OldExpression, UMaterialExpression* NewExpression)
{
	Super::SwapReferenceTo(OldExpression, NewExpression);
	SwapExpressionReference(A, OldExpression, NewExpression);
	SwapExpressionReference(B, OldExpression, NewExpression);
	SwapExpressionReference(Alpha, OldExpression, NewExpression);
}

INT UMaterialExpressionMultiply::Compile(FMaterialCompiler* Compiler, INT OutputIndex)
{
	if (!A.Expression)
	{
		return Compiler->Errorf(TEXT("Missing Multiply input A"));
	}
	else if (!B.Expression)
	{
		return Compiler->Errorf(TEXT("Missing Multiply input B"));
	}
	else
	{
		INT Arg1 = A.Compile(Compiler);
		INT Arg2 = B.Compile(Compiler);
		return Compiler->Mul(Arg1, Arg2);
	}
}

FString UMaterialExpressionMultiply::GetCaption() const
{
	return TEXT("Multiply");
}

void UMaterialExpressionMultiply::SwapReferenceTo(UMaterialExpression* OldExpression, UMaterialExpression* NewExpression)
{
	Super::SwapReferenceTo(OldExpression, NewExpression);
	SwapExpressionReference(A, OldExpression, NewExpression);
	SwapExpressionReference(B, OldExpression, NewExpression);
}

INT UMaterialExpressionSubtract::Compile(FMaterialCompiler* Compiler, INT OutputIndex)
{
	if (!A.Expression)
	{
		return Compiler->Errorf(TEXT("Missing Subtract input A"));
	}
	else if (!B.Expression)
	{
		return Compiler->Errorf(TEXT("Missing Subtract input B"));
	}
	else
	{
		INT Arg1 = A.Compile(Compiler);
		INT Arg2 = B.Compile(Compiler);
		return Compiler->Sub(Arg1, Arg2);
	}
}

FString UMaterialExpressionSubtract::GetCaption() const
{
	return TEXT("Subtract");
}

void UMaterialExpressionSubtract::SwapReferenceTo(UMaterialExpression* OldExpression, UMaterialExpression* NewExpression)
{
	Super::SwapReferenceTo(OldExpression, NewExpression);
	SwapExpressionReference(A, OldExpression, NewExpression);
	SwapExpressionReference(B, OldExpression, NewExpression);
}

INT UMaterialExpressionSine::Compile(FMaterialCompiler* Compiler, INT OutputIndex)
{
	if(!Input.Expression)
	{
		return Compiler->Errorf(TEXT("Missing Sine input"));
	}

	return Compiler->Sine(Period > 0.0f ? Compiler->Mul(Input.Compile(Compiler),Compiler->Constant(2.0f * (FLOAT)PI / Period)) : Input.Compile(Compiler));
}

FString UMaterialExpressionSine::GetCaption() const
{
	return TEXT("Sine");
}

void UMaterialExpressionSine::SwapReferenceTo( UMaterialExpression* OldExpression, UMaterialExpression* NewExpression )
{
	Super::SwapReferenceTo( OldExpression, NewExpression );
	SwapExpressionReference( Input, OldExpression, NewExpression );
}

INT UMaterialExpressionSquareRoot::Compile(FMaterialCompiler* Compiler, INT OutputIndex)
{
	if(!Input.Expression)
	{
		return Compiler->Errorf(TEXT("Missing square root input"));
	}
	return Compiler->SquareRoot(Input.Compile(Compiler));
}

FString UMaterialExpressionSquareRoot::GetCaption() const
{
	return TEXT("Sqrt");
}

void UMaterialExpressionSquareRoot::SwapReferenceTo( UMaterialExpression* OldExpression, UMaterialExpression* NewExpression )
{
	Super::SwapReferenceTo( OldExpression, NewExpression );
	SwapExpressionReference( Input, OldExpression, NewExpression );
}

INT UMaterialExpressionIf::Compile(FMaterialCompiler* Compiler, INT OutputIndex)
{
	if(!A.Expression)
	{
		return Compiler->Errorf(TEXT("Missing If A input"));
	}
	if(!B.Expression)
	{
		return Compiler->Errorf(TEXT("Missing If B input"));
	}
	if(!AGreaterThanB.Expression)
	{
		return Compiler->Errorf(TEXT("Missing If AGreaterThanB input"));
	}
	if(!AEqualsB.Expression)
	{
		return Compiler->Errorf(TEXT("Missing If AEqualsB input"));
	}
	if(!ALessThanB.Expression)
	{
		return Compiler->Errorf(TEXT("Missing If ALessThanB input"));
	}

	INT CompiledA = A.Compile(Compiler);
	INT CompiledB = B.Compile(Compiler);

	if(Compiler->GetType(CompiledA) != MCT_Float)
	{
		return Compiler->Errorf(TEXT("If input A must be of type float."));
	}

	if(Compiler->GetType(CompiledB) != MCT_Float)
	{
		return Compiler->Errorf(TEXT("If input B must be of type float."));
	}

	INT Arg3 = AGreaterThanB.Compile(Compiler);
	INT Arg4 = AEqualsB.Compile(Compiler);
	INT Arg5 = ALessThanB.Compile(Compiler);

	return Compiler->If(CompiledA,CompiledB,Arg3, Arg4, Arg5);
}

FString UMaterialExpressionIf::GetCaption() const
{
	return TEXT("If");
}

void UMaterialExpressionIf::SwapReferenceTo( UMaterialExpression* OldExpression, UMaterialExpression* NewExpression )
{
	Super::SwapReferenceTo( OldExpression, NewExpression );
	SwapExpressionReference( A, OldExpression, NewExpression );
	SwapExpressionReference( B, OldExpression, NewExpression );
	SwapExpressionReference( AGreaterThanB, OldExpression, NewExpression );
	SwapExpressionReference( AEqualsB, OldExpression, NewExpression );
	SwapExpressionReference( ALessThanB, OldExpression, NewExpression );
}

IMPLEMENT_CLASS(UMaterialExpressionCrossProduct);

#if UE3_RETAIL_TD
static_assert(sizeof(UMaterialExpressionCrossProduct) == 0x90);
#endif

INT UMaterialExpressionCrossProduct::Compile(FMaterialCompiler* Compiler, INT OutputIndex)
{
	if(!A.Expression)
	{
		return Compiler->Errorf(TEXT("Missing CrossProduct input A"));
	}
	else if(!B.Expression)
	{
		return Compiler->Errorf(TEXT("Missing CrossProduct input B"));
	}
	else
	{
		INT Arg1 = A.Compile(Compiler);
		INT Arg2 = B.Compile(Compiler);
		return Compiler->Cross(
			Arg1,
			Arg2
			);
	}
}

FString UMaterialExpressionCrossProduct::GetCaption() const
{
	return TEXT("Cross");
}

void UMaterialExpressionCrossProduct::SwapReferenceTo( UMaterialExpression* OldExpression, UMaterialExpression* NewExpression )
{
	Super::SwapReferenceTo( OldExpression, NewExpression );
	SwapExpressionReference( A, OldExpression, NewExpression );
	SwapExpressionReference( B, OldExpression, NewExpression );
}

IMPLEMENT_CLASS(UMaterialExpressionCosine);

#if UE3_RETAIL_TD
static_assert(sizeof(UMaterialExpressionCosine) == 0x78);
#endif

INT UMaterialExpressionCosine::Compile(FMaterialCompiler* Compiler, INT OutputIndex)
{
	if(!Input.Expression)
	{
		return Compiler->Errorf(TEXT("Missing Cosine input"));
	}

	return Compiler->Cosine(Compiler->Mul(Input.Compile(Compiler),Period > 0.0f ? Compiler->Constant(2.0f * (FLOAT)PI / Period) : 0));
}

void UMaterialExpressionCosine::SwapReferenceTo( UMaterialExpression* OldExpression, UMaterialExpression* NewExpression )
{
	Super::SwapReferenceTo( OldExpression, NewExpression );
	SwapExpressionReference( Input, OldExpression, NewExpression );
}

FString UMaterialExpressionCosine::GetCaption() const
{
	return TEXT("Cosine");
}

IMPLEMENT_CLASS(UMaterialExpressionFloor);

#if UE3_RETAIL_TD
static_assert(sizeof(UMaterialExpressionFloor) == 0x74);
#endif

INT UMaterialExpressionFloor::Compile(FMaterialCompiler* Compiler, INT OutputIndex)
{
	if(!Input.Expression)
	{
		return Compiler->Errorf(TEXT("Missing Floor input"));
	}

	return Compiler->Floor(Input.Compile(Compiler));
}

FString UMaterialExpressionFloor::GetCaption() const
{
	return TEXT("Floor");
}

void UMaterialExpressionFloor::SwapReferenceTo( UMaterialExpression* OldExpression, UMaterialExpression* NewExpression )
{
	Super::SwapReferenceTo( OldExpression, NewExpression );
	SwapExpressionReference( Input, OldExpression, NewExpression );
}

IMPLEMENT_CLASS(UMaterialExpressionCeil);

#if UE3_RETAIL_TD
static_assert(sizeof(UMaterialExpressionCeil) == 0x74);
#endif

INT UMaterialExpressionCeil::Compile(FMaterialCompiler* Compiler, INT OutputIndex)
{
	if(!Input.Expression)
	{
		return Compiler->Errorf(TEXT("Missing Ceil input"));
	}
	return Compiler->Ceil(Input.Compile(Compiler));
}

void UMaterialExpressionCeil::SwapReferenceTo( UMaterialExpression* OldExpression, UMaterialExpression* NewExpression )
{
	Super::SwapReferenceTo( OldExpression, NewExpression );
	SwapExpressionReference( Input, OldExpression, NewExpression );
}

FString UMaterialExpressionCeil::GetCaption() const
{
	return TEXT("Ceil");
}

IMPLEMENT_CLASS(UMaterialExpressionFrac);

#if UE3_RETAIL_TD
static_assert(sizeof(UMaterialExpressionFrac) == 0x74);
#endif

INT UMaterialExpressionFrac::Compile(FMaterialCompiler* Compiler, INT OutputIndex)
{
	if(!Input.Expression)
	{
		return Compiler->Errorf(TEXT("Missing Frac input"));
	}

	return Compiler->Frac(Input.Compile(Compiler));
}

void UMaterialExpressionFrac::SwapReferenceTo( UMaterialExpression* OldExpression, UMaterialExpression* NewExpression )
{
	Super::SwapReferenceTo( OldExpression, NewExpression );
	SwapExpressionReference( Input, OldExpression, NewExpression );
}

FString UMaterialExpressionFrac::GetCaption() const
{
	return TEXT("Frac");
}
