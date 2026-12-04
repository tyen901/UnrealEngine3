/*=============================================================================
	MaterialExpressionMath.cpp - Scalar and vector material graph operations.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "EngineMaterialClasses.h"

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

#if UE3_RETAIL_TD
static_assert(sizeof(UMaterialExpressionAdd) == 0x90);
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
