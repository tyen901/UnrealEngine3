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
	DOUBLE MeanIndex, DOUBLE IndexVariance, DOUBLE Covariance, DOUBLE Maximum = 1.0)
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
	const DOUBLE AMax = (Maximum - Mean) * IndexVariance - AOffset;
	const DOUBLE BMin = (-Mean * IndexVariance - BOffset) * AV;
	const DOUBLE BMax = ((Maximum - Mean) * IndexVariance - BOffset) * AV;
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

struct FPartitionColor
{
	DOUBLE Channels[3] = {};

	DOUBLE& operator[](INT Channel) { return Channels[Channel]; }
	DOUBLE operator[](INT Channel) const { return Channels[Channel]; }

	FPartitionColor operator-(const FPartitionColor& Other) const
	{
		return {{ Channels[0] - Other[0], Channels[1] - Other[1], Channels[2] - Other[2] }};
	}

	FPartitionColor operator*(DOUBLE Scale) const
	{
		return {{ Channels[0] * Scale, Channels[1] * Scale, Channels[2] * Scale }};
	}

	FPartitionColor& operator+=(const FPartitionColor& Other)
	{
		for (INT Channel = 0; Channel < 3; ++Channel)
		{
			Channels[Channel] += Other[Channel];
		}
		return *this;
	}

	DOUBLE Dot(const FPartitionColor& Other) const
	{
		return Channels[2] * Other[2] + Channels[1] * Other[1] + Channels[0] * Other[0];
	}

	UBOOL operator==(const FPartitionColor& Other) const
	{
		return Channels[0] == Other[0] && Channels[1] == Other[1] && Channels[2] == Other[2];
	}
};

constexpr FPartitionColor PartitionWeights = {{ RedWeight, GreenWeight, BlueWeight }};
constexpr INT ChannelBits[3] = { 5, 6, 5 };

FPartitionColor GetWeightedColor(const FLinearColor& Pixel)
{
	return {{ Pixel.R * PartitionWeights[0], Pixel.G * PartitionWeights[1], Pixel.B * PartitionWeights[2] }};
}

struct FPartitionSamples
{
	FPartitionColor Colors[BlockTexelCount];
	FPartitionColor CenteredSums[BlockTexelCount];
	FPartitionColor Mean;
	DOUBLE Frequencies[BlockTexelCount] = {};
	INT Count = 0;

	explicit FPartitionSamples(const FLinearColor (&Pixels)[BlockTexelCount])
	{
		for (const FLinearColor& Pixel : Pixels)
		{
			const FPartitionColor Color = GetWeightedColor(Pixel);
			Mean += Color;
			INT Index = 0;
			while (Index < Count && !(Colors[Index] == Color))
			{
				++Index;
			}
			if (Index == Count)
			{
				Colors[Count++] = Color;
			}
			Frequencies[Index] += 1.0;
		}

		constexpr DOUBLE PerTexel = 1.0 / BlockTexelCount;
		Mean = Mean * PerTexel;
		for (INT Index = 0; Index < Count; ++Index)
		{
			Frequencies[Index] *= PerTexel;
			CenteredSums[Index] = (Colors[Index] - Mean) * Frequencies[Index];
		}
	}
};

struct FPartitionEnds
{
	FPartitionColor Low;
	FPartitionColor High;
	FPartitionColor Axis;
	DOUBLE Score = 0.0;
};

struct FPartitionProjection
{
	INT Order[BlockTexelCount] = {};

	FPartitionProjection() = default;

	FPartitionProjection(const FPartitionSamples& Samples, const FPartitionColor& Axis, UBOOL bReverseTies)
	{
		DOUBLE Projections[BlockTexelCount];
		UBOOL bAvailable[BlockTexelCount];
		for (INT Index = 0; Index < Samples.Count; ++Index)
		{
			Projections[Index] = Samples.Colors[Index].Dot(Axis);
			bAvailable[Index] = TRUE;
		}
		for (INT Index = 0; Index < Samples.Count; ++Index)
		{
			INT Best = INDEX_NONE;
			for (INT Candidate = 0; Candidate < Samples.Count; ++Candidate)
			{
				if (bAvailable[Candidate] && (Best == INDEX_NONE ||
					Projections[Candidate] < Projections[Best] ||
					(bReverseTies && Projections[Candidate] == Projections[Best])))
				{
					Best = Candidate;
				}
			}
			Order[Index] = Best;
			bAvailable[Best] = FALSE;
		}
	}

	UBOOL Matches(const FPartitionProjection& Other, INT Count) const
	{
		UBOOL bEqual = TRUE;
		UBOOL bReverse = TRUE;
		for (INT Index = 0; Index < Count; ++Index)
		{
			bEqual &= Order[Index] == Other.Order[Index];
			bReverse &= Order[Index] == Other.Order[Count - 1 - Index];
		}
		return bEqual || bReverse;
	}
};

FPartitionColor FindPartitionAxis(const FLinearColor (&Pixels)[BlockTexelCount], const FPartitionColor& Mean)
{
	struct FScatter
	{
		DOUBLE Matrix[3][3] = {};
		FScatter Squared() const
		{
			FScatter Result;
			for (INT Row = 0; Row < 3; ++Row)
			{
				for (INT Column = Row; Column < 3; ++Column)
				{
					const DOUBLE Product = Matrix[Row][0] * Matrix[0][Column]
						+ Matrix[Row][1] * Matrix[1][Column] + Matrix[Row][2] * Matrix[2][Column];
					Result.Matrix[Row][Column] = Result.Matrix[Column][Row] = Product;
				}
			}
			return Result;
		}
	};

	FScatter Scatter;
	for (const FLinearColor& Pixel : Pixels)
	{
		const FPartitionColor Centered = GetWeightedColor(Pixel) - Mean;
		for (INT Row = 0; Row < 3; ++Row)
		{
			for (INT Column = Row; Column < 3; ++Column)
			{
				Scatter.Matrix[Row][Column] += Centered[Row] * Centered[Column];
				Scatter.Matrix[Column][Row] = Scatter.Matrix[Row][Column];
			}
		}
	}

	FScatter Penultimate;
	constexpr INT NormalizationPasses = 3;
	constexpr INT SquaresPerPass = 8;
	for (INT Pass = 0; Pass < NormalizationPasses; ++Pass)
	{
		const DOUBLE Trace = Scatter.Matrix[0][0] + Scatter.Matrix[1][1] + Scatter.Matrix[2][2];
		const DOUBLE Scale = 3.5 / Trace;
		for (INT Row = 0; Row < 3; ++Row)
		{
			for (INT Column = Row; Column < 3; ++Column)
			{
				Scatter.Matrix[Row][Column] *= Scale;
				Scatter.Matrix[Column][Row] = Scatter.Matrix[Row][Column];
			}
		}
		for (INT SquareIndex = 0; SquareIndex < SquaresPerPass - 1; ++SquareIndex)
		{
			Scatter = Scatter.Squared();
		}
		Penultimate = Scatter;
		Scatter = Scatter.Squared();
	}

	INT Axis = 0;
	for (INT Candidate = 1; Candidate < 3; ++Candidate)
	{
		if (Scatter.Matrix[Candidate][Candidate] >= Scatter.Matrix[Axis][Axis])
		{
			Axis = Candidate;
		}
	}
	const DOUBLE Scale = 1.0 / std::sqrt(Scatter.Matrix[Axis][Axis]);
	return {{ Penultimate.Matrix[Axis][0] * Scale, Penultimate.Matrix[Axis][1] * Scale,
		Penultimate.Matrix[Axis][2] * Scale }};
}

FPartitionColor FindLongestColorAxis(const FPartitionSamples& Samples)
{
	FPartitionColor Axis;
	DOUBLE Longest = 0.0;
	for (INT A = 0; A < Samples.Count; ++A)
	{
		for (INT B = A + 1; B < Samples.Count; ++B)
		{
			const FPartitionColor Difference = Samples.Colors[A] - Samples.Colors[B];
			const DOUBLE LengthSquared = Difference.Dot(Difference);
			if (LengthSquared > Longest)
			{
				Axis = Difference;
				Longest = LengthSquared;
			}
		}
	}
	return Axis * (1.0 / std::sqrt(Longest));
}

FPartitionEnds FitOrderedColorGroups(const FPartitionSamples& Samples,
	const FPartitionProjection& Projection, UBOOL bConstrainEndpoints)
{
	FPartitionColor PrefixColors[BlockTexelCount + 1];
	DOUBLE PrefixWeights[BlockTexelCount + 1] = {};
	for (INT Index = 0; Index < Samples.Count; ++Index)
	{
		const INT Entry = Projection.Order[Index];
		PrefixColors[Index + 1] = PrefixColors[Index];
		PrefixColors[Index + 1] += Samples.CenteredSums[Entry];
		PrefixWeights[Index + 1] = PrefixWeights[Index] + Samples.Frequencies[Entry];
	}

	FPartitionEnds Best;
	DOUBLE BestNumerator = 0.0;
	DOUBLE BestDenominator = 1.0;
	for (INT First = Samples.Count; First > 0; --First)
	{
		for (INT Second = Samples.Count; Second >= First; --Second)
		{
			for (INT Third = Samples.Count; Third >= Second; --Third)
			{
				const DOUBLE W0 = PrefixWeights[First];
				const DOUBLE W1 = PrefixWeights[Second] - W0;
				const DOUBLE W2 = PrefixWeights[Third] - PrefixWeights[Second];
				const DOUBLE W3 = 1.0 - PrefixWeights[Third];
				const DOUBLE MeanIndex = W1 + 2.0 * W2 + 3.0 * W3;
				const DOUBLE Variance = W1 + 4.0 * W2 + 9.0 * W3 - MeanIndex * MeanIndex;
				if (Variance == 0.0)
				{
					continue;
				}

				const INT LastLevel = 1 + (Second < Samples.Count) + (Third < Samples.Count);
				FPartitionColor Axis = (PrefixColors[Second] - PrefixColors[First]);
				Axis += (PrefixColors[Third] - PrefixColors[Second]) * 2.0;
				Axis += (PrefixColors[Samples.Count] - PrefixColors[Third]) * 3.0;
				const DOUBLE Numerator = -Axis.Dot(Axis);
				DOUBLE Denominator = Variance;
				DOUBLE BoundedScore = 0.0;
				FPartitionEnds Candidate;
				Candidate.Axis = Axis;
				for (INT Channel = 0; Channel < 3; ++Channel)
				{
					if (bConstrainEndpoints)
					{
						const FAlphaRampProjection Fit = ProjectAlphaRamp(1, LastLevel,
							Samples.Mean[Channel], MeanIndex, Variance, Axis[Channel], PartitionWeights[Channel]);
						Candidate.Low[Channel] = Fit.Low + Samples.Mean[Channel];
						Candidate.High[Channel] = Fit.High + Samples.Mean[Channel];
						BoundedScore += Fit.Residual / Fit.ResidualScale;
					}
					else
					{
						Candidate.Low[Channel] = Samples.Mean[Channel] - MeanIndex * Axis[Channel] / Variance;
						Candidate.High[Channel] = Samples.Mean[Channel]
							+ (LastLevel - MeanIndex) * Axis[Channel] / Variance;
					}
				}
				const DOUBLE ScoreNumerator = bConstrainEndpoints ? BoundedScore : Numerator;
				if (bConstrainEndpoints)
				{
					Denominator = 1.0;
				}
				if (ScoreNumerator * BestDenominator <= BestNumerator * Denominator)
				{
					BestNumerator = ScoreNumerator;
					BestDenominator = Denominator;
					Candidate.Score = BestNumerator / BestDenominator;
					Best = Candidate;
				}
			}
		}
	}
	return Best;
}

INT ExpandEndpointComponent(INT Component, INT Bits)
{
	const INT Shift = 8 - Bits;
	return (Component << Shift) | (Component >> (Bits - Shift));
}

void FindByteEndpointNeighbors(DOUBLE Value, INT Bits, INT (&Choices)[2])
{
	const INT Maximum = (1 << Bits) - 1;
	const INT Shift = 8 - Bits;
	INT Below = Clamp(INT(std::floor(Value)), 0, 255) >> Shift;
	if (Below && ExpandEndpointComponent(Below, Bits) > Value)
	{
		--Below;
	}
	Choices[0] = Below;
	Choices[1] = Min(Below + 1, Maximum);
}

void QuantizePartition(const FPartitionSamples& Samples, const FPartitionEnds& Ends, WORD (&Packed)[2])
{
	INT Choices[3][2][2];
	for (INT Channel = 0; Channel < 3; ++Channel)
	{
		FindByteEndpointNeighbors(Ends.Low[Channel] * 255.0 / PartitionWeights[Channel],
			ChannelBits[Channel], Choices[Channel][0]);
		FindByteEndpointNeighbors(Ends.High[Channel] * 255.0 / PartitionWeights[Channel],
			ChannelBits[Channel], Choices[Channel][1]);
	}

	// Each channel supplies the four lower/upper endpoint pairs. The native
	// unrolled scoreboard walks red first, then green, then blue.
	constexpr INT EndpointPairsPerChannel = 4;
	DOUBLE BestError = DBL_MAX;
	for (INT Candidate = 0; Candidate < EndpointPairsPerChannel * EndpointPairsPerChannel * EndpointPairsPerChannel;
		++Candidate)
	{
		INT Quantized[2][3];
		FPartitionColor Ramp[ColorIndexCount];
		for (INT Channel = 0; Channel < 3; ++Channel)
		{
			const INT Pair = (Candidate >> (2 * Channel)) & (EndpointPairsPerChannel - 1);
			const INT A = Choices[Channel][0][Pair >> 1];
			const INT B = Choices[Channel][1][Pair & 1];
			Quantized[0][Channel] = A;
			Quantized[1][Channel] = B;
			const INT ByteA = ExpandEndpointComponent(A, ChannelBits[Channel]);
			const INT ByteB = ExpandEndpointComponent(B, ChannelBits[Channel]);
			const DOUBLE Scale = PartitionWeights[Channel] / 255.0;
			Ramp[0][Channel] = ByteA * Scale;
			Ramp[1][Channel] = ByteB * Scale;
			Ramp[2][Channel] = ((2 * ByteA + ByteB + 1) / 3) * Scale;
			Ramp[3][Channel] = ((ByteA + 2 * ByteB + 1) / 3) * Scale;
		}

		DOUBLE Error = 0.0;
		for (INT Index = 0; Index < Samples.Count; ++Index)
		{
			DOUBLE Best = DBL_MAX;
			for (const FPartitionColor& Color : Ramp)
			{
				const FPartitionColor Delta = Samples.Colors[Index] - Color;
				Best = Min(Best, Delta.Dot(Delta));
			}
			Error += Best * Samples.Frequencies[Index];
		}
		if (Error < BestError)
		{
			BestError = Error;
			Packed[0] = Pack565(Quantized[0][0], Quantized[0][1], Quantized[0][2]);
			Packed[1] = Pack565(Quantized[1][0], Quantized[1][1], Quantized[1][2]);
		}
	}
}

struct FSolidDimEndpoints
{
	BYTE A;
	BYTE B;
	UBOOL bValid;
};

constexpr INT ColorByteCount = 256;

// Native four-color fit for a solid neutral gray, indexed by 8-bit intensity.
constexpr WORD GrayColorEndpoints[ColorByteCount][2] =
{
	{ 0x0000, 0x0000 }, { 0x0000, 0x0020 }, { 0x0000, 0x0841 }, { 0x0000, 0x0841 },
	{ 0x0000, 0x1062 }, { 0x0000, 0x0841 }, { 0x0000, 0x10a2 }, { 0x0000, 0x0841 },
	{ 0x0000, 0x0841 }, { 0x0000, 0x18e3 }, { 0x0000, 0x1082 }, { 0x0000, 0x2104 },
	{ 0x0000, 0x2124 }, { 0x0000, 0x2945 }, { 0x0000, 0x2965 }, { 0x0000, 0x1082 },
	{ 0x0000, 0x1082 }, { 0x0000, 0x31a6 }, { 0x0801, 0x18e3 }, { 0x0000, 0x39c7 },
	{ 0x0000, 0x39e7 }, { 0x0801, 0x3206 }, { 0x0020, 0x2104 }, { 0x0000, 0x4228 },
	{ 0x0000, 0x18c3 }, { 0x0000, 0x4a69 }, { 0x0000, 0x2945 }, { 0x0000, 0x528a },
	{ 0x0000, 0x52aa }, { 0x1002, 0x3ac7 }, { 0x0080, 0x59eb }, { 0x0000, 0x5aeb },
	{ 0x0000, 0x3186 }, { 0x0000, 0x632c }, { 0x00c0, 0x61cc }, { 0x0000, 0x6b4d },
	{ 0x0000, 0x6b6d }, { 0x0000, 0x39c7 }, { 0x0020, 0x39c7 }, { 0x0000, 0x73ae },
	{ 0x0801, 0x39e7 }, { 0x0000, 0x7bef }, { 0x0120, 0x79cf }, { 0x0801, 0x740e },
	{ 0x0000, 0x8430 }, { 0x0040, 0x83d0 }, { 0x0000, 0x8c51 }, { 0x0000, 0x8c71 },
	{ 0x0000, 0x3186 }, { 0x0060, 0x93f2 }, { 0x0000, 0x94b2 }, { 0x1002, 0x7ccf },
	{ 0x0000, 0x9cf3 }, { 0x00a0, 0x9bd3 }, { 0x0000, 0x528a }, { 0x0000, 0xa534 },
	{ 0x0000, 0x39c7 }, { 0x00c0, 0xabf5 }, { 0x0000, 0xad75 }, { 0x0000, 0x5acb },
	{ 0x0000, 0xb5b6 }, { 0x0100, 0xb3d6 }, { 0x0801, 0x5aeb }, { 0x0000, 0xbdf7 },
	{ 0x0020, 0xbdd7 }, { 0x0801, 0xb616 }, { 0x0000, 0xc638 }, { 0x0000, 0x632c },
	{ 0x0040, 0xcdf9 }, { 0x0000, 0xce79 }, { 0x0000, 0x6b4d }, { 0x0000, 0xd6ba },
	{ 0x0000, 0x6b6d }, { 0x1002, 0xbed7 }, { 0x0000, 0xdefb }, { 0x0000, 0x738e },
	{ 0x0020, 0x738e }, { 0x0000, 0xe73c }, { 0x0000, 0xe75c }, { 0x0000, 0xef7d },
	{ 0x00e0, 0xeddd }, { 0x0000, 0x528a }, { 0x0000, 0xf7be }, { 0x0000, 0x7bef },
	{ 0x0821, 0x7bef }, { 0x0000, 0xffff }, { 0x0020, 0xffdf }, { 0x0821, 0xf7fe },
	{ 0x0020, 0x8410 }, { 0x0000, 0x5acb }, { 0x0821, 0x8430 }, { 0x0861, 0xffdf },
	{ 0x0000, 0x8c51 }, { 0x0020, 0x8c51 }, { 0x0000, 0x8c71 }, { 0x1082, 0xffff },
	{ 0x0821, 0x8c71 }, { 0x0000, 0x9492 }, { 0x0020, 0x9492 }, { 0x20c4, 0xe7dc },
	{ 0x0801, 0x94b2 }, { 0x0821, 0x94b2 }, { 0x0801, 0x94d2 }, { 0x01e0, 0x9bf3 },
	{ 0x0020, 0x9cd3 }, { 0x0000, 0x9cf3 }, { 0x0821, 0x9cf3 }, { 0x2124, 0xffdf },
	{ 0x1002, 0x9d13 }, { 0x1022, 0x9d13 }, { 0x0000, 0xa534 }, { 0x0200, 0xa434 },
	{ 0x0821, 0xa534 }, { 0x0801, 0xa554 }, { 0x0020, 0xad55 }, { 0x0220, 0xac55 },
	{ 0x0000, 0xad75 }, { 0x2825, 0x9d73 }, { 0x0801, 0xad95 }, { 0x0200, 0xb496 },
	{ 0x0020, 0xb596 }, { 0x2004, 0xa5b4 }, { 0x0821, 0xb5b6 }, { 0x0a21, 0xb4b6 },
	{ 0x0801, 0xb5d6 }, { 0x0020, 0xbdd7 }, { 0x0000, 0xbdf7 }, { 0x0200, 0xbcf7 },
	{ 0x0821, 0xbdf7 }, { 0x2845, 0xadf5 }, { 0x1002, 0xbe17 }, { 0x1022, 0xbe17 },
	{ 0x0000, 0xc638 }, { 0x00a0, 0xc5f8 }, { 0x0821, 0xc638 }, { 0x0801, 0xc658 },
	{ 0x0020, 0xce59 }, { 0x0100, 0xcdf9 }, { 0x0000, 0xce79 }, { 0x2825, 0xbe77 },
	{ 0x0801, 0xce99 }, { 0x0160, 0xd5fa }, { 0x0020, 0xd69a }, { 0x2004, 0xc6b8 },
	{ 0x0821, 0xd6ba }, { 0x09c1, 0xd5fa }, { 0x0801, 0xd6da }, { 0x0020, 0xdedb },
	{ 0x0000, 0xdefb }, { 0x0220, 0xddfb }, { 0x0821, 0xdefb }, { 0x2805, 0xcf19 },
	{ 0x1022, 0xdf1b }, { 0x1222, 0xde1b }, { 0x0000, 0xe73c }, { 0x0020, 0xe73c },
	{ 0x0801, 0xe75c }, { 0x0a01, 0xe65c }, { 0x0020, 0xef5d }, { 0x0000, 0xef7d },
	{ 0x0020, 0xef7d }, { 0x2a25, 0xde7b }, { 0x0801, 0xef9d }, { 0x0020, 0xf79e },
	{ 0x0000, 0xf7be }, { 0x2204, 0xe6bc }, { 0x0000, 0xa534 }, { 0x0801, 0xf7de },
	{ 0x0821, 0xf7de }, { 0x0220, 0xfedf }, { 0x0000, 0xffff }, { 0x0020, 0xffff },
	{ 0x0841, 0xffff }, { 0x2a05, 0xef1d }, { 0x0000, 0xad75 }, { 0x1082, 0xffff },
	{ 0x40a8, 0xe7fc }, { 0x1a23, 0xff3f }, { 0x18c3, 0xffff }, { 0x18e3, 0xffff },
	{ 0x2104, 0xffff }, { 0x2204, 0xff7f }, { 0x0000, 0xb5b6 }, { 0x2945, 0xffff },
	{ 0x4969, 0xeffd }, { 0x3226, 0xff9f }, { 0x3186, 0xffff }, { 0x61ac, 0xe7fc },
	{ 0x39c7, 0xffff }, { 0x3a07, 0xffdf }, { 0x0000, 0xbdf7 }, { 0x4208, 0xffff },
	{ 0x4408, 0xfeff }, { 0x4228, 0xffff }, { 0x4a49, 0xffff }, { 0x6a6d, 0xeffd },
	{ 0x542a, 0xff1f }, { 0x528a, 0xffff }, { 0x82b0, 0xe7fc }, { 0x0000, 0xc638 },
	{ 0x5c0b, 0xff5f }, { 0x5aeb, 0xffff }, { 0x630c, 0xffff }, { 0x632c, 0xffff },
	{ 0x642c, 0xff7f }, { 0x6b4d, 0xffff }, { 0x8b71, 0xeffd }, { 0x0000, 0xce79 },
	{ 0x740e, 0xffbf }, { 0xa3b4, 0xe7fc }, { 0x7bcf, 0xffff }, { 0x7bef, 0xffff },
	{ 0x7c2f, 0xffdf }, { 0x8410, 0xffff }, { 0x8430, 0xffff }, { 0x0000, 0xd6ba },
	{ 0x8c51, 0xffff }, { 0xac75, 0xeffd }, { 0x9492, 0xffff }, { 0x9612, 0xff3f },
	{ 0xc4b8, 0xe7fc }, { 0x9cd3, 0xffff }, { 0x9cf3, 0xffff }, { 0x0000, 0xdefb },
	{ 0xa514, 0xffff }, { 0xa534, 0xffff }, { 0xa554, 0xffff }, { 0xae15, 0xff9f },
	{ 0xcd79, 0xeffd }, { 0xb596, 0xffff }, { 0xb5b6, 0xffff }, { 0x0000, 0xe73c },
	{ 0xbdd7, 0xffff }, { 0xbdf7, 0xffff }, { 0xbdf7, 0xffff }, { 0xc618, 0xffff },
	{ 0xc638, 0xffff }, { 0xc658, 0xffff }, { 0xce59, 0xffff }, { 0x0000, 0xef7d },
	{ 0xd69a, 0xffff }, { 0xd6ba, 0xffff }, { 0xd6ba, 0xffff }, { 0xdedb, 0xffff },
	{ 0xdefb, 0xffff }, { 0xdf1b, 0xffff }, { 0x0000, 0xf7be }, { 0x0000, 0xf7be },
	{ 0xe75c, 0xffff }, { 0xef7d, 0xffff }, { 0xef7d, 0xffff }, { 0xf79e, 0xffff },
	{ 0xf7be, 0xffff }, { 0xf7de, 0xffff }, { 0x0000, 0xffff }, { 0x0000, 0xffff },
};


template<INT Bits>
struct FSolidDimTable
{
	FSolidDimEndpoints Pair[3][ColorByteCount] = {};

	FSolidDimTable()
	{
		constexpr INT Shift = 8 - Bits;
		constexpr INT Maximum = (1 << Bits) - 1;
		for (INT A = Maximum; A >= 0; --A)
		{
			const INT ByteA = ExpandEndpointComponent(A, Bits);
			for (INT B = Maximum; B >= 0; --B)
			{
				const INT ByteB = ExpandEndpointComponent(B, Bits);
				const INT Values[] = { ByteA, (ByteA + ByteB) / 2, (ByteA + 2 * ByteB + 1) / 3 };
				for (INT Mode = 0; Mode < ARRAY_COUNT(Values); ++Mode)
				{
					FSolidDimEndpoints& Entry = Pair[Mode][Values[Mode]];
					if (!Entry.bValid || Abs(ByteB - ByteA) < Abs((Entry.B << Shift) - (Entry.A << Shift)))
					{
						Entry.A = BYTE(A);
						Entry.B = BYTE(B);
						Entry.bValid = TRUE;
					}
				}
			}
		}
	}
};

void FitSolidColor(const FLinearColor& Color, WORD (&Endpoints)[2])
{
	const FPartitionColor Unweighted = {{ Color.R, Color.G, Color.B }};
	const INT RoundedRed = INT(Unweighted[0] * 255.0 + 0.5);
	const INT RoundedGreen = INT(Unweighted[1] * 255.0 + 0.5);
	const INT RoundedBlue = INT(Unweighted[2] * 255.0 + 0.5);
	if (RoundedRed == RoundedGreen && RoundedGreen == RoundedBlue)
	{
		Endpoints[0] = GrayColorEndpoints[RoundedRed][0];
		Endpoints[1] = GrayColorEndpoints[RoundedRed][1];
		return;
	}

	static const FSolidDimTable<5> Table5;
	static const FSolidDimTable<6> Table6;
	constexpr INT ForcedColorModes[] = { 0, 2 };
	DOUBLE BestError = DBL_MAX;
	for (const INT Mode : ForcedColorModes)
	{
		INT A[3];
		INT B[3];
		DOUBLE Error = 0.0;
		for (INT Channel = 0; Channel < 3; ++Channel)
		{
			const FSolidDimEndpoints* Table = Channel == 1 ? Table6.Pair[Mode] : Table5.Pair[Mode];
			const DOUBLE Desired = Unweighted[Channel] * 255.0;
			const INT Rounded = Clamp(INT(std::floor(Desired + 0.5)), 0, 255);
			INT Selected = Rounded;
			DOUBLE ChannelError = DBL_MAX;
			for (INT Direction = 1; Direction >= -1; Direction -= 2)
			{
				INT Candidate = Rounded;
				if (!Table[Candidate].bValid || (Desired - Rounded) * Direction > 0.0)
				{
					Candidate = Clamp(Candidate + Direction, 0, 255);
					while (!Table[Candidate].bValid)
					{
						Candidate += Direction;
					}
				}
				const DOUBLE Difference = (Candidate - Desired) * PartitionWeights[Channel];
				const DOUBLE CandidateError = Difference * Difference;
				if (CandidateError < ChannelError || (CandidateError == ChannelError && (Rounded & 1) == 0))
				{
					Selected = Candidate;
					ChannelError = CandidateError;
				}
			}
			A[Channel] = Table[Selected].A;
			B[Channel] = Table[Selected].B;
			Error += ChannelError;
		}

		if (Error < BestError)
		{
			BestError = Error;
			Endpoints[0] = Pack565(A[0], A[1], A[2]);
			Endpoints[1] = Pack565(B[0], B[1], B[2]);
		}
	}
}

struct FPartitionHistory
{
	static constexpr INT MaxOrders = 16;
	FPartitionProjection Orders[MaxOrders];
	INT Next = 0;
	INT Count = 0;

	UBOOL FindNew(const FPartitionSamples& Samples, const FPartitionColor& Axis, FPartitionProjection& Order)
	{
		for (INT TieOrder = 0; TieOrder < 2; ++TieOrder)
		{
			Order = FPartitionProjection(Samples, Axis, TieOrder != 0);
			UBOOL bSeen = FALSE;
			for (INT Index = 0; Index < Count; ++Index)
			{
				if (Order.Matches(Orders[Index], Samples.Count))
				{
					bSeen = TRUE;
					break;
				}
			}
			if (!bSeen)
			{
				return TRUE;
			}
		}
		return FALSE;
	}

	void Remember(const FPartitionProjection& Order)
	{
		Orders[Next] = Order;
		Next = (Next + 1) % MaxOrders;
		Count = Min(Count + 1, MaxOrders);
	}
};

FPartitionEnds FollowPartitionAxis(const FPartitionSamples& Samples, FPartitionHistory& History,
	FPartitionProjection& Order, INT Remaining, UBOOL bConstrainEndpoints)
{
	FPartitionEnds Endpoints;
	for (;;)
	{
		History.Remember(Order);
		Endpoints = FitOrderedColorGroups(Samples, Order, bConstrainEndpoints);
		if (Remaining-- == 0 || !History.FindNew(Samples, Endpoints.Axis, Order))
		{
			return Endpoints;
		}
	}
}

UBOOL ExceedsColorBounds(const FPartitionEnds& Endpoints)
{
	for (INT Channel = 0; Channel < 3; ++Channel)
	{
		if (Endpoints.Low[Channel] < 0.0 || Endpoints.High[Channel] < 0.0
			|| Endpoints.Low[Channel] > PartitionWeights[Channel]
			|| Endpoints.High[Channel] > PartitionWeights[Channel])
		{
			return TRUE;
		}
	}
	return FALSE;
}

void FitPartitionedColorBlock(const FLinearColor (&Pixels)[BlockTexelCount], WORD (&Packed)[2])
{
	const FPartitionSamples Samples(Pixels);
	if (Samples.Count == 1)
	{
		FitSolidColor(Pixels[0], Packed);
		return;
	}
	if (Samples.Count == 2)
	{
		FPartitionEnds Pair;
		Pair.Low = Samples.Colors[0];
		Pair.High = Samples.Colors[1];
		QuantizePartition(Samples, Pair, Packed);
		return;
	}

	FPartitionHistory History;
	constexpr INT UnconstrainedBudget = 16;
	constexpr INT ConstrainedBudget = 8;
	FPartitionProjection Principal(Samples, FindPartitionAxis(Pixels, Samples.Mean), FALSE);
	FPartitionEnds Winner = FollowPartitionAxis(Samples, History, Principal, UnconstrainedBudget, FALSE);
	FPartitionProjection WinningOrder = Principal;
	FPartitionProjection Diameter;
	if (History.FindNew(Samples, FindLongestColorAxis(Samples), Diameter))
	{
		const FPartitionEnds Candidate = FollowPartitionAxis(Samples, History, Diameter, UnconstrainedBudget - 1, FALSE);
		if (Candidate.Score <= Winner.Score)
		{
			Winner = Candidate;
			WinningOrder = Diameter;
		}
	}
	if (ExceedsColorBounds(Winner))
	{
		History = FPartitionHistory();
		Winner = FollowPartitionAxis(Samples, History, WinningOrder, ConstrainedBudget, TRUE);
	}

	QuantizePartition(Samples, Winner, Packed);
}

void EncodeColorBlock(const FLinearColor (&Pixels)[BlockTexelCount], BYTE* Dest)
{
	WORD Endpoints[2];
	DWORD Selectors;
	FitPrincipalAxisColorBlock(Pixels, Endpoints);
	const DOUBLE PrincipalError = ColorRampError(Pixels, Endpoints, Selectors);

	WORD PartitionEndpoints[2];
	DWORD PartitionSelectors;
	FitPartitionedColorBlock(Pixels, PartitionEndpoints);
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
