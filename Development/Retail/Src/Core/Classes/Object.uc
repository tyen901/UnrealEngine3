class Object
	abstract
	native
	noexport;

struct Pointer
{
	var native const int Dummy;
};

struct {QWORD} QWord
{
	var native const int A, B;
};

var native const noexport Pointer VfTableObject;
var native const noexport int ObjectInternalInteger;
var native const QWord ObjectFlags;
var native const Pointer HashNext, HashOuterNext, StateFrame;
var native const noexport Object Linker;
var native const noexport Pointer LinkerIndex;
var native const noexport int NetIndex;
var native const Object Outer;
var() native const editconst name Name;
var native const class Class;
var() native const editconst Object ObjectArchetype;

struct {DOUBLE} Double
{
	var native const int A, B;
};

struct ThreadSafeCounter
{
	var native const int Value;
};

struct BitArray_Mirror
{
	var native const Pointer Data;
	var native const int NumBits, MaxBits, ReservedData[4];
};

struct SparseArray_Mirror
{
	var native const array<int> Elements, FreeElements;
	var native const BitArray_Mirror AllocationFlags;
};

struct Set_Mirror
{
	var native const SparseArray_Mirror Elements;
	var native const Pointer Hash;
	var native const int HashSize;
};

struct Map_Mirror
{
	var native const Set_Mirror Pairs;
};

struct MultiMap_Mirror
{
	var native const Set_Mirror Pairs;
};

struct LookupMap_Mirror extends MultiMap_Mirror
{
	var native const array<int> UniqueElements;
};

struct UntypedBulkData_Mirror
{
	var native const Pointer VfTable;
	var native const int BulkDataFlags, ElementCount, BulkDataOffsetInFile, BulkDataSizeOnDisk, SavedBulkDataFlags, SavedElementCount, SavedBulkDataOffsetInFile, SavedBulkDataSizeOnDisk;
	var native const Pointer BulkData;
	var native const int LockStatus;
	var native const Pointer AttachedAr;
};

struct TextureMipBulkData_Mirror extends UntypedBulkData_Mirror
{
	var native const int bShouldFreeOnEmtpy;
};

struct RenderCommandFence_Mirror
{
	var native const transient int NumPendingFences;
};

struct IndirectArray_Mirror
{
	var native const Pointer Data;
	var native const int ArrayNum, ArrayMax;
};

struct immutable Guid
{
	var int A, B, C, D;
};

struct immutable Vector
{
	var() float X, Y, Z;
};

struct immutable Vector4
{
	var() float X, Y, Z, W;
};

struct immutable Vector2D
{
	var() float X, Y;
};

struct immutable TwoVectors
{
	var() Vector v1, v2;
};

struct immutable Plane extends Vector
{
	var() float W;
};

struct immutable Rotator
{
	var() int Pitch, Yaw, Roll;
};

struct immutable Quat
{
	var() float X, Y, Z, W;
};

struct immutable IntPoint
{
	var() int X, Y;
};

struct SHVector
{
	var() float V[9];
};

struct SHVectorRGB
{
	var() SHVector R, G, B;
};

struct TPOV
{
	var() Vector Location;
	var() Rotator Rotation;
	var() float FOV;

	structdefaultproperties
	{
		FOV=90.0
	}
};

enum EAxis
{
	AXIS_NONE,
	AXIS_X,
	AXIS_Y,
	AXIS_BLANK,
	AXIS_Z
};

enum EInputEvent
{
	IE_Pressed,
	IE_Released,
	IE_Repeat,
	IE_DoubleClick,
	IE_Axis
};

struct immutable Color
{
	var() byte B, G, R, A;
};

struct immutable LinearColor
{
	var() float R, G, B, A;

	structdefaultproperties
	{
		A=1.0
	}
};

struct immutable Box
{
	var() Vector Min, Max;
	var byte IsValid;
};

struct BoxSphereBounds
{
	var Vector Origin, BoxExtent;
	var float SphereRadius;
};

struct immutable Matrix
{
	var() Plane XPlane, YPlane, ZPlane, WPlane;
};

struct Cylinder
{
	var float Radius, Height;
};

enum EInterpCurveMode
{
	CIM_Linear,
	CIM_CurveAuto,
	CIM_Constant,
	CIM_CurveUser,
	CIM_CurveBreak
};

enum EInterpMethodType
{
	IMT_UseFixedTangentEval,
	IMT_UseBrokenTangentEval
};

struct InterpCurvePointFloat
{
	var() float InVal, OutVal, ArriveTangent, LeaveTangent;
	var() EInterpCurveMode InterpMode;
};

struct InterpCurveFloat
{
	var() array<InterpCurvePointFloat> Points;
	var EInterpMethodType InterpMethod;

	structdefaultproperties
	{
		InterpMethod=IMT_UseFixedTangentEval
	}
};

struct InterpCurvePointVector2D
{
	var() float InVal;
	var() Vector2D OutVal, ArriveTangent, LeaveTangent;
	var() EInterpCurveMode InterpMode;
};

struct InterpCurveVector2D
{
	var() array<InterpCurvePointVector2D> Points;
	var EInterpMethodType InterpMethod;

	structdefaultproperties
	{
		InterpMethod=IMT_UseFixedTangentEval
	}
};

struct InterpCurvePointVector
{
	var() float InVal;
	var() Vector OutVal, ArriveTangent, LeaveTangent;
	var() EInterpCurveMode InterpMode;
};

struct InterpCurveVector
{
	var() array<InterpCurvePointVector> Points;
	var EInterpMethodType InterpMethod;

	structdefaultproperties
	{
		InterpMethod=IMT_UseFixedTangentEval
	}
};

struct InterpCurvePointTwoVectors
{
	var() float InVal;
	var() TwoVectors OutVal, ArriveTangent, LeaveTangent;
	var() EInterpCurveMode InterpMode;
};

struct InterpCurveTwoVectors
{
	var() array<InterpCurvePointTwoVectors> Points;
	var EInterpMethodType InterpMethod;

	structdefaultproperties
	{
		InterpMethod=IMT_UseFixedTangentEval
	}
};

struct InterpCurvePointQuat
{
	var() float InVal;
	var() Quat OutVal, ArriveTangent, LeaveTangent;
	var() EInterpCurveMode InterpMode;
};

struct InterpCurveQuat
{
	var() array<InterpCurvePointQuat> Points;
	var EInterpMethodType InterpMethod;

	structdefaultproperties
	{
		InterpMethod=IMT_UseFixedTangentEval
	}
};

struct RawDistribution
{
	var byte Type, Op, LookupTableNumElements, LookupTableChunkSize;
	var array<float> LookupTable;
	var float LookupTableTimeScale, LookupTableStartTime;
};

struct RenderCommandFence
{
	var native const int NumPendingFences;
};

const MaxInt = 0x7fffffff;
const Pi = 3.1415926535897932;
const RadToDeg = 57.295779513082321600;
const DegToRad = 0.017453292519943296;
const UnrRotToRad = 0.00009587379924285;
const RadToUnrRot = 10430.3783504704527;
const INDEX_NONE = -1;

enum ETickingGroup
{
	TG_PreAsyncWork,
	TG_DuringAsyncWork,
	TG_PostAsyncWork,
	TG_PostUpdateWork
};

native(129) final static preoperator bool ! (bool A);
native(242) final static operator(24) bool == (bool A, bool B);
native(243) final static operator(26) bool != (bool A, bool B);
native(130) final static operator(30) bool && (bool A, skip bool B);
native(131) final static operator(30) bool ^^ (bool A, bool B);
native(132) final static operator(32) bool || (bool A, skip bool B);
native(133) final static operator(34) byte *= (out byte A, byte B);
native(198) final static operator(34) byte *= (out byte A, float B);
native(134) final static operator(34) byte /= (out byte A, byte B);
native(135) final static operator(34) byte += (out byte A, byte B);
native(136) final static operator(34) byte -= (out byte A, byte B);
native(137) final static preoperator byte ++ (out byte A);
native(138) final static preoperator byte -- (out byte A);
native(139) final static postoperator byte ++ (out byte A);
native(140) final static postoperator byte -- (out byte A);
native(141) final static preoperator int ~ (int A);
native(143) final static preoperator int - (int A);
native(144) final static operator(16) int * (int A, int B);
native(145) final static operator(16) int / (int A, int B);
native(146) final static operator(20) int + (int A, int B);
native(147) final static operator(20) int - (int A, int B);
native(148) final static operator(22) int << (int A, int B);
native(149) final static operator(22) int >> (int A, int B);
native(196) final static operator(22) int >>> (int A, int B);
native(150) final static operator(24) bool < (int A, int B);
native(151) final static operator(24) bool > (int A, int B);
native(152) final static operator(24) bool <= (int A, int B);
native(153) final static operator(24) bool >= (int A, int B);
native(154) final static operator(24) bool == (int A, int B);
native(155) final static operator(26) bool != (int A, int B);
native(156) final static operator(28) int & (int A, int B);
native(157) final static operator(28) int ^ (int A, int B);
native(158) final static operator(28) int | (int A, int B);
native(159) final static operator(34) int *= (out int A, float B);
native(160) final static operator(34) int /= (out int A, float B);
native(161) final static operator(34) int += (out int A, int B);
native(162) final static operator(34) int -= (out int A, int B);
native(163) final static preoperator int ++ (out int A);
native(164) final static preoperator int -- (out int A);
native(165) final static postoperator int ++ (out int A);
native(166) final static postoperator int -- (out int A);
native(167) final static function int Rand(int Max);
native(249) final static function int Min(int A, int B);
native(250) final static function int Max(int A, int B);
native(251) final static function int Clamp(int V, int A, int B);
native final static function string ToHex(int A);
native(169) final static preoperator float - (float A);
native(170) final static operator(12) float ** (float Base, float Exp);
native(171) final static operator(16) float * (float A, float B);
native(172) final static operator(16) float / (float A, float B);
native(173) final static operator(18) float % (float A, float B);
native(174) final static operator(20) float + (float A, float B);
native(175) final static operator(20) float - (float A, float B);
native(176) final static operator(24) bool < (float A, float B);
native(177) final static operator(24) bool > (float A, float B);
native(178) final static operator(24) bool <= (float A, float B);
native(179) final static operator(24) bool >= (float A, float B);
native(180) final static operator(24) bool == (float A, float B);
native(210) final static operator(24) bool ~= (float A, float B);
native(181) final static operator(26) bool != (float A, float B);
native(182) final static operator(34) float *= (out float A, float B);
native(183) final static operator(34) float /= (out float A, float B);
native(184) final static operator(34) float += (out float A, float B);
native(185) final static operator(34) float -= (out float A, float B);

final static operator(18) int % (int A, int B)
{
	return Round(float(A) % float(B));
}

native(186) final static function float Abs(float A);
native(187) final static function float Sin(float A);
native final static function float Asin(float A);
native(188) final static function float Cos(float A);
native final static function float Acos(float A);
native(189) final static function float Tan(float A);
native(190) final static function float Atan(float A, float B);
native(191) final static function float Exp(float A);
native(192) final static function float Loge(float A);
native(193) final static function float Sqrt(float A);
native(194) final static function float Square(float A);
native(195) final static function float FRand();
native(244) final static function float FMin(float A, float B);
native(245) final static function float FMax(float A, float B);
native(246) final static function float FClamp(float V, float A, float B);
native(247) final static function float Lerp(float A, float B, float Alpha);
native(199) final static function int Round(float A);
native final static function float FCubicInterp(float P0, float T0, float P1, float T1, float A);

final static function float FInterpEaseIn(float A, float B, float Alpha, float Exp)
{
	return Lerp(A, B, Alpha**Exp);
}

final static function float FInterpEaseOut(float A, float B, float Alpha, float Exp)
{
	return Lerp(A, B, Alpha**(1/Exp));
}

native final static function float FInterpEaseInOut(float A, float B, float Alpha, float Exp);

final static simulated function float RandRange(float InMin, float InMax)
{
	return InMin + (InMax - InMin) * FRand();
}

final static simulated function float FPctByRange(float Value, float InMin, float InMax)
{
	return (Value - InMin) / (InMax - InMin);
}

native final static function float FInterpTo(float Current, float Target, float DeltaTime, float InterpSpeed);
native(211) final static preoperator Vector - (Vector A);
native(212) final static operator(16) Vector * (Vector A, float B);
native(213) final static operator(16) Vector * (float A, Vector B);
native(296) final static operator(16) Vector * (Vector A, Vector B);
native(214) final static operator(16) Vector / (Vector A, float B);
native(215) final static operator(20) Vector + (Vector A, Vector B);
native(216) final static operator(20) Vector - (Vector A, Vector B);
native(275) final static operator(22) Vector << (Vector A, Rotator B);
native(276) final static operator(22) Vector >> (Vector A, Rotator B);
native(217) final static operator(24) bool == (Vector A, Vector B);
native(218) final static operator(26) bool != (Vector A, Vector B);
native(219) final static operator(16) float Dot (Vector A, Vector B);
native(220) final static operator(16) Vector Cross (Vector A, Vector B);
native(221) final static operator(34) Vector *= (out Vector A, float B);
native(297) final static operator(34) Vector *= (out Vector A, Vector B);
native(222) final static operator(34) Vector /= (out Vector A, float B);
native(223) final static operator(34) Vector += (out Vector A, Vector B);
native(224) final static operator(34) Vector -= (out Vector A, Vector B);
native(225) final static function float VSize(Vector A);
native final static function float VSize2D(Vector A);
native final static function float VSizeSq(Vector A);
native final static function float VSizeSq2D(Vector A);
native(226) final static function Vector Normal(Vector A);
native final static function Vector VLerp(Vector A, Vector B, float Alpha);
native final static function Vector VSmerp(Vector A, Vector B, float Alpha);
native(252) final static function Vector VRand();
native(300) final static function Vector MirrorVectorByNormal(Vector InVect, Vector InNormal);
native(1500) final static function Vector ProjectOnTo(Vector X, Vector Y);
native(1501) final static function bool IsZero(Vector A);
native final static function Vector VInterpTo(Vector Current, Vector Target, float DeltaTime, float InterpSpeed);
native final static function Vector ClampLength(Vector V, float MaxLength);
native(142) final static operator(24) bool == (Rotator A, Rotator B);
native(203) final static operator(26) bool != (Rotator A, Rotator B);
native(287) final static operator(16) Rotator * (Rotator A, float B);
native(288) final static operator(16) Rotator * (float A, Rotator B);
native(289) final static operator(16) Rotator / (Rotator A, float B);
native(290) final static operator(34) Rotator *= (out Rotator A, float B);
native(291) final static operator(34) Rotator /= (out Rotator A, float B);
native(316) final static operator(20) Rotator + (Rotator A, Rotator B);
native(317) final static operator(20) Rotator - (Rotator A, Rotator B);
native(318) final static operator(34) Rotator += (out Rotator A, Rotator B);
native(319) final static operator(34) Rotator -= (out Rotator A, Rotator B);
native final static operator(24) bool ClockwiseFrom (int A, int B);
native(229) final static function GetAxes(Rotator A, out Vector X, out Vector Y, out Vector Z);
native(230) final static function GetUnAxes(Rotator A, out Vector X, out Vector Y, out Vector Z);
native(320) final static function Rotator RotRand(optional bool bRoll);
native final static function Rotator OrthoRotation(Vector X, Vector Y, Vector Z);
native final static function Rotator Normalize(Rotator Rot);
native final static function Rotator RLerp(Rotator A, Rotator B, float Alpha, optional bool bShortestPath);
native final static function Rotator RSmerp(Rotator A, Rotator B, float Alpha, optional bool bShortestPath);
native final static function Rotator RInterpTo(Rotator Current, Rotator Target, float DeltaTime, float InterpSpeed);
native final static function int NormalizeRotAxis(int Angle);
native final static function float RDiff(Rotator A, Rotator B);

final static function float RSize(Rotator R)
{
	local int PitchNorm, YawNorm, RollNorm;

	PitchNorm = NormalizeRotAxis(R.Pitch);
	YawNorm = NormalizeRotAxis(R.Yaw);
	RollNorm = NormalizeRotAxis(R.Roll);

	return Sqrt(float(PitchNorm * PitchNorm + YawNorm * YawNorm + RollNorm * RollNorm));
}

final static simulated function ClampRotAxis(int ViewAxis, out int out_DeltaViewAxis, int MaxLimit, int MinLimit)
{
	local int	DesiredViewAxis;

	ViewAxis		= NormalizeRotAxis( ViewAxis );
	DesiredViewAxis = ViewAxis + out_DeltaViewAxis;

	if( DesiredViewAxis > MaxLimit )
	{
		DesiredViewAxis = MaxLimit;
	}

	if( DesiredViewAxis < MinLimit )
	{
		DesiredViewAxis = MinLimit;
	}

	out_DeltaViewAxis = DesiredViewAxis - ViewAxis;
}

final static simulated function int ClampRotAxisFromBase(int Current, int Center, int MaxDelta)
{
	local int DeltaFromCenter;

	DeltaFromCenter = NormalizeRotAxis(Current - Center);

	if( DeltaFromCenter > MaxDelta )
	{
		Current	= Center + MaxDelta;
	}
	else if( DeltaFromCenter < -MaxDelta )
	{
		Current	= Center - MaxDelta;
	}

	return Current;
}

final static simulated function int ClampRotAxisFromRange(int Current, int Min, int Max)
{
	local int Delta, Center;

	Delta = NormalizeRotAxis(Max - Min);
	Center = NormalizeRotAxis(Max + Min) / 2;

	return ClampRotAxisFromBase(Current, Center, Delta);
}

final static simulated function bool SClampRotAxis(float DeltaTime, int ViewAxis, out int out_DeltaViewAxis, int MaxLimit, int MinLimit, float InterpolationSpeed)
{
	local bool bClamped;

	out_DeltaViewAxis	= NormalizeRotAxis( out_DeltaViewAxis );
	ViewAxis			= NormalizeRotAxis( ViewAxis );

	if( ViewAxis <= MaxLimit && (ViewAxis + out_DeltaViewAxis) >= MaxLimit )
	{
		out_DeltaViewAxis = MaxLimit - ViewAxis;
		bClamped = TRUE;
	}
	else if( ViewAxis > MaxLimit )
	{

		if( out_DeltaViewAxis > 0 )
		{
			out_DeltaViewAxis = 0.f;
		}

		if( (ViewAxis + out_DeltaViewAxis) > MaxLimit )
		{
			out_DeltaViewAxis = FInterpTo(ViewAxis, MaxLimit, DeltaTime, InterpolationSpeed ) - ViewAxis - 1;
		}
	}

	else if( ViewAxis >= MinLimit && (ViewAxis + out_DeltaViewAxis) <= MinLimit )
	{
		out_DeltaViewAxis = MinLimit - ViewAxis;
		bClamped = TRUE;
	}
	else if( ViewAxis < MinLimit )
	{

		if( out_DeltaViewAxis < 0 )
		{
			out_DeltaViewAxis = 0.f;
		}

		if( (ViewAxis + out_DeltaViewAxis) < MinLimit )
		{
			out_DeltaViewAxis += FInterpTo(ViewAxis, MinLimit, DeltaTime, InterpolationSpeed ) - ViewAxis + 1;
		}
	}
	return bClamped;
}

native(112) final static operator(40) string $ (coerce string A, coerce string B);
native(168) final static operator(40) string @ (coerce string A, coerce string B);
native(115) final static operator(24) bool < (string A, string B);
native(116) final static operator(24) bool > (string A, string B);
native(120) final static operator(24) bool <= (string A, string B);
native(121) final static operator(24) bool >= (string A, string B);
native(122) final static operator(24) bool == (string A, string B);
native(123) final static operator(26) bool != (string A, string B);
native(124) final static operator(24) bool ~= (string A, string B);
native(322) final static operator(44) string $= (out string A, coerce string B);
native(323) final static operator(44) string @= (out string A, coerce string B);
native(324) final static operator(45) string -= (out string A, coerce string B);
native(125) final static function int Len(coerce string S);
native(126) final static function int InStr(coerce string S, coerce string T, optional bool bSearchFromRight);
native(127) final static function string Mid(coerce string S, int I, optional int J);
native(128) final static function string Left(coerce string S, int I);
native(234) final static function string Right(coerce string S, int I);
native(235) final static function string Caps(coerce string S);
native(238) final static function string Locs(coerce string S);
native(236) final static function string Chr(int I);
native(237) final static function int Asc(string S);
native(201) final static function string Repl(coerce string Src, coerce string Match, coerce string With, optional bool bCaseSensitive);

final static function string Split(coerce string Text, coerce string SplitStr, optional bool bOmitSplitStr)
{
	local int pos;
	pos = InStr(Text,SplitStr);
	if (pos != -1)
	{
		if (bOmitSplitStr)
		{
			return Mid(Text,pos+Len(SplitStr));
		}
		return Mid(Text,pos);
	}
	else
	{
		return Text;
	}
}

final static function string GetRightMost(coerce string Text)
{
	local int Idx;
	Idx = InStr(Text,"_");
	while (Idx != -1)
	{
		Text = Mid(Text,Idx+1,Len(Text));
		Idx = InStr(Text,"_");
	}
	return Text;
}

final static function JoinArray(array<string> StringArray, out string out_Result, optional string delim = ",", optional bool bIgnoreBlanks = true)
{
	local int I;

	out_Result = "";
	for (I = 0; I < StringArray.Length; I++)
	{
		if ( (StringArray[I] != "") || (!bIgnoreBlanks) )
		{
			if (out_Result != "" || (!bIgnoreBlanks && I > 0) )
				out_Result $= delim;

			out_Result $= StringArray[I];
		}
	}
}

native final static function ParseStringIntoArray(string BaseString, out array<string> Pieces, string delim, bool bCullEmpty);
native final static function string PathName(Object CheckObject);
native(114) final static operator(24) bool == (Object A, Object B);
native(119) final static operator(26) bool != (Object A, Object B);
native final static operator(24) bool == (Interface A, Interface B);
native final static operator(26) bool != (Interface A, Interface B);
native(258) final static function bool ClassIsChildOf(class TestClass, class ParentClass);
native(197) final function bool IsA(name ClassName);
native(254) final static operator(24) bool == (name A, name B);
native(255) final static operator(26) bool != (name A, name B);
native final static operator(34) Matrix * (Matrix A, Matrix B);
native final static function Vector TransformVector(Matrix TM, Vector A);
native final static function Vector InverseTransformVector(Matrix TM, Vector A);
native final static function Vector TransformNormal(Matrix TM, Vector A);
native final static function Vector InverseTransformNormal(Matrix TM, Vector A);
native final static function Matrix MakeRotationTranslationMatrix(Vector Translation, Rotator Rotation);
native final static function Rotator MatrixGetRotator(Matrix TM);
native final static function Vector MatrixGetOrigin(Matrix TM);
native final static function Quat QuatProduct(Quat A, Quat B);
native final static function float QuatDot(Quat A, Quat B);
native final static function Quat QuatInvert(Quat A);
native final static function Vector QuatRotateVector(Quat A, Vector B);
native final static function Quat QuatFindBetween(Vector A, Vector B);
native final static function Quat QuatFromAxisAndAngle(Vector Axis, float Angle);
native final static function Quat QuatFromRotator(Rotator A);
native final static function Rotator QuatToRotator(Quat A);
native final static function Quat QuatSlerp(Quat A, Quat B, float Alpha, optional bool bShortestPath);
native(270) final static operator(16) Quat + (Quat A, Quat B);
native(271) final static operator(16) Quat - (Quat A, Quat B);

final static simulated function float GetRangeValueByPct(Vector2D Range, float Pct)
{
	return Range.X + (Range.Y - Range.X) * Pct;
}

final static simulated function float GetRangePctByValue(Vector2D Range, float Value)
{
	return (Value - Range.X) / (Range.Y - Range.X);
}

final static function Vector2D vect2d(float InX, float InY)
{
	local vector2d	NewVect2d;

	NewVect2d.X = InX;
	NewVect2d.Y = InY;
	return NewVect2d;
}

final static operator(20) Color - (Color A, Color B)
{
	A.R -= B.R;
	A.G -= B.G;
	A.B -= B.B;
	return A;
}

final static operator(16) Color * (float A, Color B)
{
	B.R *= A;
	B.G *= A;
	B.B *= A;
	return B;
}

final static operator(16) Color * (Color A, float B)
{
	A.R *= B;
	A.G *= B;
	A.B *= B;
	return A;
}

final static operator(20) Color + (Color A, Color B)
{
	A.R += B.R;
	A.G += B.G;
	A.B += B.B;
	return A;
}

final static function Color MakeColor(byte R, byte G, byte B, optional byte A)
{
	local Color C;

	C.R = R;
	C.G = G;
	C.B = B;
	C.A = A;
	return C;
}

final static function LinearColor MakeLinearColor(float R, float G, float B, float A)
{
	local LinearColor	LC;

	LC.R = R;
	LC.G = G;
	LC.B = B;
	LC.A = A;
	return LC;
}

final static function LinearColor ColorToLinearColor(Color OldColor)
{
	return MakeLinearColor(float(OldColor.R) / 255.0, float(OldColor.G) / 255.0, float(OldColor.B) / 255.0, float(OldColor.A) / 255.0);
}

final static operator(16) LinearColor * (LinearColor LC, float Mult)
{
	LC.R *= Mult;
	LC.G *= Mult;
	LC.B *= Mult;
	return LC;
}

final static operator(20) LinearColor - (LinearColor A, LinearColor B)
{
	A.R -= B.R;
	A.G -= B.G;
	A.B -= B.B;
	return A;
}

native(231) private final static function LogInternal(coerce string S, optional name Tag);
native(232) private final static function WarnInternal(coerce string S);
native static function string Localize(string SectionName, string KeyName, string PackageName);
native final static function ScriptTrace();
native final static function string ScriptTraceString();
native final static function name GetFuncName();
native final static function SetUTracing(bool bShouldUTrace);
native final static function bool IsUTracing();
native(113) final function GotoState(optional name NewState, optional name Label, optional bool bForceEvents, optional bool bKeepStack);
native(281) final function bool IsInState(name TestState, optional bool bTestStateStack);
native final function string GetStateStack();
native final function int GetStateStackSize();
native final function bool IsChildState(name TestState, name TestParentState);
native(284) final function name GetStateName();
native final function PushState(name NewState, optional name NewLabel);
native final function PopState(optional bool bPopAll);
native final function DumpStateStack();
event BeginState(name PreviousStateName);
event EndState(name NextStateName);
event PushedState();
event PoppedState();
event PausedState();
event ContinuedState();
native(117) final function Enable(name ProbeFunc);
native(118) final function Disable(name ProbeFunc);
native final static function name GetEnum(Object E, coerce int I);
native final static function Object DynamicLoadObject(string ObjectName, class ObjectClass, optional bool MayFail);
native final static function Object FindObject(string ObjectName, class ObjectClass);
native(536) final function SaveConfig();
native final static function StaticSaveConfig();
native final static function bool GetPerObjectConfigSections(class SearchClass, out array<string> out_SectionNames, optional Object ObjectOuter, optional int MaxResults);
native final function float PointDistToLine(Vector Point, Vector Line, Vector Origin, optional out Vector OutClosestPoint);

final simulated function float PointDistToPlane(Vector Point, Rotator Orientation, Vector Origin, optional out Vector out_ClosestPoint)
{
	local vector	AxisX, AxisY, AxisZ, PointNoZ, OriginNoZ;
	local float		fPointZ, fProjDistToAxis;

	GetAxes(Orientation, AxisX, AxisY, AxisZ);

	fPointZ		= Point dot AxisZ;
	PointNoZ	= Point - fPointZ * AxisZ;

	OriginNoZ	= Origin - (Origin dot AxisZ) * AxisZ;

	fProjDistToAxis		= (PointNoZ - OriginNoZ) Dot AxisX;
	out_ClosestPoint	= OriginNoZ + fProjDistToAxis * AxisX + fPointZ * AxisZ;

	return VSize(out_ClosestPoint-Point);
}

final static function bool PointInBox(Vector Point, Vector Location, Vector Extent)
{
	local vector MinBox, MaxBox;

	MinBox = Location - Extent;
	MaxBox = Location + Extent;
	if (Point.X >= MinBox.X && Point.X <= MaxBox.X)
	{
		if (Point.Y >= MinBox.Y && Point.Y <= MaxBox.Y)
		{
			if (Point.Z >= MinBox.Z && Point.Z <= MaxBox.Z)
			{
				return true;
			}
		}
	}
	return false;
}

native final static function bool GetDotDistance(out Vector2D OutDotDist, Vector Direction, Vector AxisX, Vector AxisY, Vector AxisZ);
native final static function bool GetAngularDistance(out Vector2D OutAngularDist, Vector Direction, Vector AxisX, Vector AxisY, Vector AxisZ);
native final static function GetAngularFromDotDist(out Vector2D OutAngDist, Vector2D DotDist);

final static simulated function GetAngularDegreesFromRadians(out Vector2D OutFOV)
{
	OutFOV.X = OutFOV.X*RadToDeg;
	OutFOV.Y = OutFOV.Y*RadToDeg;
}

final static simulated function float GetHeadingAngle(Vector Dir)
{
	local float Angle;

	Angle = Acos( FClamp( Dir.X, -1.f, 1.f ) );
	if( Dir.Y < 0.f )
	{
		Angle *= -1.f;
	}

	return Angle;
}

final static simulated function float FindDeltaAngle(float A1, float A2)
{
	local float Delta;

	Delta = A2 - A1;

	if( Delta > PI )
	{

		Delta = Delta - (PI * 2.f);
	}
	else if( Delta < -PI )
	{

		Delta = Delta + (PI * 2.f);
	}

	return Delta;
}

final static simulated function float UnwindHeading(float A)
{
	while( a > PI )
	{
		a -= (PI * 2.0f);
	}

	while( a < -PI )
	{
		a += (PI * 2.0f);
	}

	return a;
}

final simulated function byte FloatToByte(float inputFloat, optional bool bSigned)
{
	if (bSigned)
	{
		if (inputFloat > 0.98f)
		{
			return 255;
		}
		else if (inputFloat < -0.98f)
		{
			return 0;
		}
		else
		{
			return byte((inputFloat + 1.f) * 128.f);
		}
	}
	else
	{
		if (inputFloat > 0.98f)
		{
			return 255;
		}
		else if (inputFloat < 0.02f)
		{
			return 0;
		}
		else
		{
			return byte(inputFloat * 255.f);
		}
	}
}

final simulated function float ByteToFloat(byte inputByte, optional bool bSigned)
{
	if( bSigned )
	{
		return ((float(inputByte)/128.f)-1.f);
	}
	else
	{
		return (float(inputByte)/255.f);
	}
}

native final function bool IsPendingKill();

final function name GetPackageName()
{
	local Object O;

	O = self;
	while (O.Outer != None)
	{
		O = O.Outer;
	}
	return O.Name;
}

native final function Vector TransformVectorByRotation(Rotator SourceRotation, Vector SourceVector, optional bool bInverse);
