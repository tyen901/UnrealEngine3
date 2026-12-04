/*=============================================================================
	RetailDxt5.cpp: Legacy PC floating-point DXT5 compression.
=============================================================================*/

#include "EnginePrivate.h"

#include <cfloat>
#include <cmath>

#if UE3_RETAIL_TD && UE3_RETAIL_NATIVE_LOOKUP

// The mode-71 alpha fitter compares the full 8- and 6-value ramps, and three
// 6-value ramps with exact black, white or both encoded as the fixed indices.
namespace
{
constexpr INT BlockTexelCount = 16;
constexpr INT AlphaIndexCount = 8;

struct FAlphaFit
{
	BYTE Endpoints[2] = {};
	BYTE Indices[BlockTexelCount] = {};
	INT Levels = AlphaIndexCount;
	DOUBLE Error = 0.0;
};

struct FAlphaRampProjection
{
	DOUBLE Low;
	DOUBLE High;
	DOUBLE Residual;
	DOUBLE ResidualScale;
};

FAlphaRampProjection ProjectAlphaRamp(INT Count, INT LastLevel, DOUBLE Mean,
	DOUBLE MeanIndex, DOUBLE IndexVariance, DOUBLE Covariance)
{
	const DOUBLE A = -MeanIndex;
	const DOUBLE B = LastLevel - MeanIndex;
	const DOUBLE AV = A * A * Count + IndexVariance;
	const DOUBLE BV = B * B * Count + IndexVariance;
	const DOUBLE ABV = A * B * Count + IndexVariance;
	const DOUBLE Product = AV * BV;
	const DOUBLE AOffset = A * Covariance;
	const DOUBLE BOffset = B * Covariance;
	const DOUBLE AMin = -Mean * IndexVariance - AOffset;
	const DOUBLE AMax = (1.0 - Mean) * IndexVariance - AOffset;
	const DOUBLE BMin = (-Mean * IndexVariance - BOffset) * AV;
	const DOUBLE BMax = ((1.0 - Mean) * IndexVariance - BOffset) * AV;
	const DOUBLE BProjection = Clamp(Clamp(0.0, AMin, AMax) * ABV, BMin, BMax);
	const DOUBLE AProjection = Clamp(BProjection * ABV, AMin * Product, AMax * Product);
	const DOUBLE BScaled = BProjection * BV;
	const DOUBLE Difference = AProjection - BScaled;
	const DOUBLE ProductDifference = A * BScaled - B * AProjection;
	const DOUBLE Scale = Product * Product * IndexVariance * LastLevel * LastLevel;

	FAlphaRampProjection Result;
	Result.Low = (AProjection / Product + AOffset) / IndexVariance;
	Result.High = (BScaled / Product + BOffset) / IndexVariance;
	Result.Residual = Difference * Difference * IndexVariance + ProductDifference * ProductDifference * Count
		- Covariance * Covariance * Scale;
	Result.ResidualScale = Scale * IndexVariance;
	return Result;
}

FAlphaFit FitAlphaRamp(const DOUBLE* Samples, INT Count, INT Levels)
{
	FAlphaFit Result;
	Result.Levels = Levels;
	if (!Count)
	{
		return Result;
	}

	DOUBLE Mean = 0.0;
	DOUBLE Low = Samples[0];
	DOUBLE High = Samples[0];
	for (INT Index = 0; Index < Count; ++Index)
	{
		Mean += Samples[Index];
		Low = Min(Low, Samples[Index]);
		High = Max(High, Samples[Index]);
	}
	const DOUBLE InvCount = 1.0 / Count;
	Mean *= InvCount;
	Low -= Mean;
	High -= Mean;

	DOUBLE Centered[BlockTexelCount];
	for (INT Index = 0; Index < Count; ++Index)
	{
		Centered[Index] = Samples[Index] - Mean;
	}

	// Refit against the current interval assignments, then try moving one
	// extreme sample across an adjacent interval when assignments stabilize.
	const INT LastLevel = Levels - 1;
	constexpr INT MaxRefits = 64;
	INT RefitsRemaining = MaxRefits;
	INT Indices[BlockTexelCount] = {};
	for (;;)
	{
		INT Counts[AlphaIndexCount] = {};
		DOUBLE MinValue[AlphaIndexCount] = {};
		DOUBLE MaxValue[AlphaIndexCount] = {};
		const DOUBLE Interval = (High - Low) / LastLevel;
		DOUBLE SumIndex = 0.0;
		DOUBLE SumIndexSquared = 0.0;
		DOUBLE Covariance = 0.0;
		UBOOL bUnchanged = TRUE;
		for (INT Texel = 0; Texel < Count; ++Texel)
		{
			const DOUBLE Sample = Centered[Texel];
			INT Level = 0;
			while (Level < LastLevel && Sample >= (Level + 0.5) * Interval + Low)
			{
				++Level;
			}

			if (Counts[Level]++ == 0)
			{
				MinValue[Level] = MaxValue[Level] = Sample;
			}
			else
			{
				MinValue[Level] = Min(MinValue[Level], Sample);
				MaxValue[Level] = Max(MaxValue[Level], Sample);
			}
			bUnchanged &= (Indices[Texel] == Level);
			Indices[Texel] = Level;
			SumIndex += Level;
			SumIndexSquared += Level * Level;
			Covariance += Sample * Level;
		}

		INT Occupied = 0;
		for (INT Level = 0; Level < Levels; ++Level)
		{
			Occupied += Counts[Level] != 0;
		}
		if (Occupied == 1)
		{
			break;
		}

		const DOUBLE MeanIndex = SumIndex * InvCount;
		const DOUBLE Variance = SumIndexSquared - Count * MeanIndex * MeanIndex;
		const FAlphaRampProjection Projection = ProjectAlphaRamp(Count, LastLevel, Mean, MeanIndex, Variance, Covariance);
		Low = Projection.Low;
		High = Projection.High;
		if (RefitsRemaining-- == 0)
		{
			break;
		}
		if (!bUnchanged)
		{
			continue;
		}

		UBOOL bImproved = FALSE;
		for (INT Direction = 1; Direction >= -1 && !bImproved; Direction -= 2)
		{
			const INT First = (Direction > 0) ? 0 : 1;
			for (INT Level = First; Level < First + LastLevel; ++Level)
			{
				if (Counts[Level] == 0 || (Counts[Level] == 1 && Occupied <= 2))
				{
					continue;
				}
				const DOUBLE Sample = Direction > 0 ? MaxValue[Level] : MinValue[Level];
				const FAlphaRampProjection Candidate = ProjectAlphaRamp(Count, LastLevel, Mean,
					MeanIndex + InvCount * Direction,
					Variance + 1.0 - 2.0 * Direction * MeanIndex - InvCount + 2.0 * Direction * Level,
					Covariance + Direction * Sample);
				if (Candidate.Residual * Projection.ResidualScale < Projection.Residual * Candidate.ResidualScale)
				{
					Low = Candidate.Low;
					High = Candidate.High;
					bImproved = TRUE;
					break;
				}
			}
		}
		if (!bImproved)
		{
			break;
		}
	}

	INT Ramp[AlphaIndexCount];
	constexpr DOUBLE AlphaMax = 255.0;
	Ramp[0] = Clamp(INT(std::floor((Low + Mean) * AlphaMax + 0.5)), 0, 255);
	Ramp[1] = Clamp(INT(std::floor((High + Mean) * AlphaMax + 0.5)), 0, 255);
	Result.Endpoints[0] = BYTE(Ramp[0]);
	Result.Endpoints[1] = BYTE(Ramp[1]);
	for (INT Level = 2; Level < Levels; ++Level)
	{
		Ramp[Level] = (Ramp[0] * (Levels - Level) + Ramp[1] * (Level - 1) + (Levels - 2) / 2) / LastLevel;
	}
	for (INT Texel = 0; Texel < Count; ++Texel)
	{
		const DOUBLE Source = Samples[Texel] * AlphaMax;
		INT Index = 0;
		for (INT Level = 1; Level < Levels; ++Level)
		{
			if (Abs(Ramp[Level] - Source) < Abs(Ramp[Index] - Source))
			{
				Index = Level;
			}
		}
		Result.Indices[Texel] = BYTE(Index);
		const DOUBLE Difference = Ramp[Index] - Source;
		Result.Error += Difference * Difference;
	}
	return Result;
}

void EncodeAlphaBlock(const FLOAT (&Alpha)[BlockTexelCount], BYTE* Dest)
{
	constexpr INT InterpolatedAlphaLevels = 6;
	FAlphaFit Best;
	for (INT Candidate = 0; Candidate < 5; ++Candidate)
	{
		const UBOOL bSkipZero = Candidate == 2 || Candidate == 4;
		const UBOOL bSkipOne = Candidate == 3 || Candidate == 4;
		DOUBLE Samples[BlockTexelCount];
		INT Count = 0;
		for (FLOAT Sample : Alpha)
		{
			if (!(bSkipZero && Sample == 0.0f) && !(bSkipOne && Sample == 1.0f))
			{
				Samples[Count++] = Sample;
			}
		}
		if (Candidate >= 2 && Count == BlockTexelCount)
		{
			continue;
		}
		FAlphaFit Fit = FitAlphaRamp(Samples, Count, Candidate == 0 ? AlphaIndexCount : InterpolatedAlphaLevels);
		if (Candidate == 0 || Fit.Error < Best.Error)
		{
			const FAlphaFit Source = Fit;
			INT SampleIndex = 0;
			for (INT Texel = 0; Texel < BlockTexelCount; ++Texel)
			{
				if (bSkipZero && Alpha[Texel] == 0.0f)
				{
					Fit.Indices[Texel] = 6;
				}
				else if (bSkipOne && Alpha[Texel] == 1.0f)
				{
					Fit.Indices[Texel] = 7;
				}
				else
				{
					Fit.Indices[Texel] = Source.Indices[SampleIndex++];
				}
			}
			Best = Fit;
		}
	}

	if (Best.Endpoints[0] == Best.Endpoints[1])
	{
		Best.Endpoints[1] = BYTE(Min(INT(Best.Endpoints[1]) + 1, 255));
		Best.Levels = InterpolatedAlphaLevels;
		appMemzero(Best.Indices, sizeof(Best.Indices));
	}

	const UBOOL bDescending = Best.Levels == AlphaIndexCount;
	const UBOOL bSwap = (Best.Endpoints[0] > Best.Endpoints[1]) != bDescending;
	Dest[0] = Best.Endpoints[bSwap ? 1 : 0];
	Dest[1] = Best.Endpoints[bSwap ? 0 : 1];
	QWORD Selectors = 0;
	for (INT Texel = 0; Texel < BlockTexelCount; ++Texel)
	{
		INT Index = Best.Indices[Texel];
		if (bSwap)
		{
			Index = Index <= 1 ? 1 - Index : (Index < Best.Levels ? Best.Levels + 1 - Index : Index);
		}
		Selectors |= QWORD(Index) << (3 * Texel);
	}
	for (INT ByteIndex = 0; ByteIndex < 6; ++ByteIndex)
	{
		Dest[ByteIndex + 2] = BYTE(Selectors >> (8 * ByteIndex));
	}
}
}

namespace UE3::RetailTextureCompression
{
	// The partition search fits another pair of 565 endpoints from the same float texels.
	void FitPartitionedColorBlock(const FLinearColor (&Pixels)[BlockTexelCount], WORD (&Endpoints)[2]);
}

namespace
{
constexpr FLOAT RedWeight = 0.3086f;
constexpr FLOAT GreenWeight = 0.6094f;
constexpr FLOAT BlueWeight = 0.082f;
constexpr INT QuantizedRedMax = 31;
constexpr INT QuantizedGreenMax = 63;
constexpr INT QuantizedBlueMax = 31;
constexpr INT ColorIndexCount = 4;
constexpr DWORD OddSelectorBits = 0x55555555;

WORD Pack565(INT Red, INT Green, INT Blue)
{
	return WORD(((Red << 6) | Green) << 5 | Blue);
}

struct FColorScatter
{
	FLOAT RR = 0.0f;
	FLOAT RG = 0.0f;
	FLOAT RB = 0.0f;
	FLOAT GG = 0.0f;
	FLOAT GB = 0.0f;
	FLOAT BB = 0.0f;

	void Accumulate(const FVector& Value)
	{
		RR += Value.X * Value.X;
		RG += Value.X * Value.Y;
		RB += Value.Z * Value.X;
		GG += Value.Y * Value.Y;
		GB += Value.Y * Value.Z;
		BB += Value.Z * Value.Z;
	}

	FColorScatter Square() const
	{
		FColorScatter Result;
		Result.RR = RB * RB + RR * RR + RG * RG;
		Result.RG = RB * GB + RR * RG + GG * RG;
		Result.RB = RB * BB + RB * RR + GB * RG;
		Result.GG = GG * GG + RG * RG + GB * GB;
		Result.GB = BB * GB + GG * GB + RB * RG;
		Result.BB = GB * GB + RB * RB + BB * BB;
		return Result;
	}

	FLOAT Trace() const
	{
		return GG + RR + BB;
	}

	void Scale(FLOAT Scale)
	{
		RR *= Scale;
		RG *= Scale;
		RB *= Scale;
		GG *= Scale;
		GB *= Scale;
		BB *= Scale;
	}

	FVector DominantAxis() const
	{
		FVector Row(RR, RG, RB);
		FLOAT Diagonal = RR;
		if (GG > Diagonal)
		{
			Row = FVector(RG, GG, GB);
			Diagonal = GG;
		}
		if (BB > Diagonal)
		{
			Row = FVector(RB, GB, BB);
			Diagonal = BB;
		}
		constexpr FLOAT MinDiagonal = 1.1920929e-07f;
		return Diagonal < MinDiagonal ? FVector(0, 0, 0) : Row * (1.0f / appSqrt(Diagonal));
	}
};

INT RoundPositiveEven(FLOAT Value)
{
	const INT Whole = INT(Value);
	const FLOAT Fraction = Value - FLOAT(Whole);
	return Whole + (Fraction > 0.5f || (Fraction == 0.5f && (Whole & 1)));
}

void QuantizeEndpointChannel(FLOAT Low, FLOAT High, INT MaxValue, INT& QuantizedLow, INT& QuantizedHigh)
{
	const FLOAT ScaledLow = Clamp(Low, 0.0f, 1.0f) * MaxValue;
	const FLOAT ScaledHigh = Clamp(High, 0.0f, 1.0f) * MaxValue;
	QuantizedLow = RoundPositiveEven(ScaledLow);
	QuantizedHigh = RoundPositiveEven(ScaledHigh);
	if (QuantizedLow == QuantizedHigh)
	{
		QuantizedLow = INT(std::floor(ScaledLow));
		QuantizedHigh = INT(std::ceil(ScaledHigh));
	}
}

void ClipEndpointPair(FVector& Low, FVector& High, FLOAT Boundary, INT Channel, UBOOL bUpper)
{
	const FLOAT A = Low.Component(Channel);
	const FLOAT B = High.Component(Channel);
	const UBOOL bFirstOutside = bUpper ? A > Boundary : A < Boundary;
	const UBOOL bSecondOutside = bUpper ? B > Boundary : B < Boundary;
	if (bFirstOutside != bSecondOutside)
	{
		const FLOAT Fraction = (Boundary - A) / (B - A);
		const FVector Difference = High - Low;
		if (bFirstOutside)
		{
			Low += Difference * Fraction;
		}
		else
		{
			High += Difference * (Fraction - 1.0f);
		}
	}
}

void FitPrincipalAxisColorBlock(const FLinearColor (&Pixels)[BlockTexelCount], WORD (&Endpoints)[2])
{
	const FVector Weight(RedWeight, GreenWeight, BlueWeight);
	FVector Center(0, 0, 0);
	FVector Samples[BlockTexelCount];
	UBOOL bConstant = TRUE;
	for (INT Texel = 0; Texel < BlockTexelCount; ++Texel)
	{
		const FLinearColor& Pixel = Pixels[Texel];
		bConstant &= Pixel.R == Pixels[0].R && Pixel.G == Pixels[0].G && Pixel.B == Pixels[0].B;
		Samples[Texel] = FVector(Pixel.R * Weight.X, Pixel.G * Weight.Y, Pixel.B * Weight.Z);
		Center += Samples[Texel];
	}
	Center *= 1.0f / BlockTexelCount;

	FColorScatter Scatter;
	if (!bConstant)
	{
		for (FVector& Sample : Samples)
		{
			Sample -= Center;
			Scatter.Accumulate(Sample);
		}

		constexpr INT CovarianceRefits = 9;
		for (INT Pass = 0; Pass < CovarianceRefits; ++Pass)
		{
			Scatter = Scatter.Square().Square();
			const FLOAT Trace = Scatter.Trace();
			if (Trace == 0.0f)
			{
				break;
			}

			const FLOAT InvSqrtTrace = 1.0f / appSqrt(Trace);
			Scatter.Scale(InvSqrtTrace * 3.0f * InvSqrtTrace);
		}
	}
	const FVector Axis = Scatter.DominantAxis();
	const FLOAT AxisSquared = Axis.Z * Axis.Z + Axis.Y * Axis.Y + Axis.X * Axis.X;
	if (AxisSquared == 0.0f)
	{
		Endpoints[0] = Endpoints[1] = Pack565(INT(Pixels[0].R * QuantizedRedMax + 0.5f),
			INT(Pixels[0].G * QuantizedGreenMax + 0.5f), INT(Pixels[0].B * QuantizedBlueMax + 0.5f));
		return;
	}

	constexpr FLOAT ProjectionBias = 128.0f;
	const FLOAT InvAxisSquared = 1.0f / AxisSquared;
	FLOAT MinProjection = FLT_MAX;
	FLOAT MaxProjection = -FLT_MAX;
	for (const FVector& Sample : Samples)
	{
		const FLOAT Projection = (Sample | Axis) * InvAxisSquared + ProjectionBias;
		MinProjection = Min(MinProjection, Projection);
		MaxProjection = Max(MaxProjection, Projection);
	}
	FVector Low = Center + Axis * (MinProjection - ProjectionBias);
	FVector High = Center + Axis * (MaxProjection - ProjectionBias);
	for (INT Channel = 0; Channel < 3; ++Channel)
	{
		ClipEndpointPair(Low, High, 0.0f, Channel, FALSE);
		ClipEndpointPair(Low, High, Weight.Component(Channel), Channel, TRUE);
	}

	INT LowRed, HighRed, LowGreen, HighGreen, LowBlue, HighBlue;
	QuantizeEndpointChannel(Low.X / RedWeight, High.X / RedWeight, QuantizedRedMax, LowRed, HighRed);
	QuantizeEndpointChannel(Low.Y / GreenWeight, High.Y / GreenWeight, QuantizedGreenMax, LowGreen, HighGreen);
	QuantizeEndpointChannel(Low.Z / BlueWeight, High.Z / BlueWeight, QuantizedBlueMax, LowBlue, HighBlue);
	const WORD A = Pack565(LowRed, LowGreen, LowBlue);
	const WORD B = Pack565(HighRed, HighGreen, HighBlue);
	Endpoints[0] = Max(A, B);
	Endpoints[1] = Min(A, B);
}

struct FRgb8
{
	INT R;
	INT G;
	INT B;
};

FRgb8 Expand565(WORD Color)
{
	const INT R = (Color >> 11) & QuantizedRedMax;
	const INT G = (Color >> 5) & QuantizedGreenMax;
	const INT B = Color & QuantizedBlueMax;
	return { (R << 3) | (R >> 2), (G << 2) | (G >> 4), (B << 3) | (B >> 2) };
}

FRgb8 InterpolateColor(const FRgb8& A, const FRgb8& B)
{
	return { (2 * A.R + B.R) / 3, (2 * A.G + B.G) / 3, (2 * A.B + B.B) / 3 };
}

DOUBLE ColorRampError(const FLinearColor (&Pixels)[BlockTexelCount], const WORD (&Endpoints)[2], DWORD& Selectors)
{
	FRgb8 Ramp[ColorIndexCount];
	Ramp[0] = Expand565(Endpoints[0]);
	Ramp[1] = Expand565(Endpoints[1]);
	Ramp[2] = InterpolateColor(Ramp[0], Ramp[1]);
	Ramp[3] = InterpolateColor(Ramp[1], Ramp[0]);

	DOUBLE Error = 0.0;
	Selectors = 0;
	for (INT Texel = 0; Texel < BlockTexelCount; ++Texel)
	{
		const FLinearColor& Pixel = Pixels[Texel];
		DOUBLE BestError = FLT_MAX;
		DWORD Best = 0;
		for (DWORD Index = 0; Index < ColorIndexCount; ++Index)
		{
			const FRgb8& Candidate = Ramp[Index];
			const DOUBLE Red = (DOUBLE(Pixel.R) * 255.0 - Candidate.R) * RedWeight;
			const DOUBLE Green = (DOUBLE(Pixel.G) * 255.0 - Candidate.G) * GreenWeight;
			const DOUBLE Blue = (DOUBLE(Pixel.B) * 255.0 - Candidate.B) * BlueWeight;
			const DOUBLE Distance = Blue * Blue + Green * Green + Red * Red;
			if (Distance < BestError)
			{
				BestError = Distance;
				Best = Index;
			}
		}
		Error += BestError;
		Selectors |= Best << (2 * Texel);
	}
	return Error;
}

void EncodeColorBlock(const FLinearColor (&Pixels)[BlockTexelCount], BYTE* Dest)
{
	WORD Endpoints[2];
	DWORD Selectors;
	FitPrincipalAxisColorBlock(Pixels, Endpoints);
	const DOUBLE PrincipalError = ColorRampError(Pixels, Endpoints, Selectors);

	WORD PartitionEndpoints[2];
	DWORD PartitionSelectors;
	UE3::RetailTextureCompression::FitPartitionedColorBlock(Pixels, PartitionEndpoints);
	const DOUBLE PartitionError = ColorRampError(Pixels, PartitionEndpoints, PartitionSelectors);
	if (PartitionError <= PrincipalError)
	{
		Endpoints[0] = PartitionEndpoints[0];
		Endpoints[1] = PartitionEndpoints[1];
		Selectors = PartitionSelectors;
	}

	if (Endpoints[0] == Endpoints[1])
	{
		++Endpoints[0];
		Selectors = OddSelectorBits;
	}
	if (Endpoints[0] < Endpoints[1])
	{
		Exchange(Endpoints[0], Endpoints[1]);
		Selectors ^= OddSelectorBits;
	}

	Dest[0] = BYTE(Endpoints[0]);
	Dest[1] = BYTE(Endpoints[0] >> 8);
	Dest[2] = BYTE(Endpoints[1]);
	Dest[3] = BYTE(Endpoints[1] >> 8);
	for (INT ByteIndex = 0; ByteIndex < 4; ++ByteIndex)
	{
		Dest[4 + ByteIndex] = BYTE(Selectors >> (8 * ByteIndex));
	}
}
}


void UE3::RetailTextureCompression::EncodeLinearDxt5Mip(const FLinearColor* Pixels,
	INT SizeX, INT SizeY, TArray<BYTE>& Encoded)
{
	constexpr INT Side = 4;
	constexpr INT AlphaBlockBytes = 8;
	constexpr INT BlockBytes = 16;
	static_assert(BlockTexelCount == Side * Side);
	check(SizeX > 0 && SizeY > 0 && SizeX % Side == 0 && SizeY % Side == 0);
	const INT Start = Encoded.Add((SizeX / Side) * (SizeY / Side) * BlockBytes);
	BYTE* Dest = Encoded.GetData() + Start;
	for (INT Y = 0; Y < SizeY; Y += Side)
	{
		for (INT X = 0; X < SizeX; X += Side)
		{
			FLinearColor Block[BlockTexelCount];
			FLOAT Alpha[BlockTexelCount];
			for (INT Row = 0; Row < Side; ++Row)
			{
				for (INT Column = 0; Column < Side; ++Column)
				{
					const INT Index = Row * Side + Column;
					Block[Index] = Pixels[(Y + Row) * SizeX + X + Column];
					Alpha[Index] = Block[Index].A;
				}
			}
			EncodeAlphaBlock(Alpha, Dest);
			EncodeColorBlock(Block, Dest + AlphaBlockBytes);
			Dest += BlockBytes;
		}
	}
}
#endif
