class ConeBuilder extends BrushBuilder
	hidecategories(Object, BrushBuilder);

var() float Z;
var() float CapZ;
var() float OuterRadius;
var() float InnerRadius;
var() int Sides;
var() name GroupName;
var() bool AlignToSide;
var() bool Hollow;

function BuildCone(int Direction, bool InAlignToSide, int InSides, float InZ, float Radius, name Item)
{
	local int N, I, Ofs;

	N = GetVertexCount();
	if(InAlignToSide)
	{
		Radius /= Cos(3.1415927 / float(InSides));
		Ofs = 1;
	}
	I = 0;
	J0x3E:
	if(I < InSides)
	{
		Vertex3f(Radius * Sin((((2.0000000 * float(I)) + float(Ofs)) * 3.1415927) / float(InSides)), Radius * Cos((((2.0000000 * float(I)) + float(Ofs)) * 3.1415927) / float(InSides)), 0.0000000);
		I++;
		goto J0x3E;
	}
	Vertex3f(0.0000000, 0.0000000, InZ);
	I = 0;
	J0xE6:
	if(I < InSides)
	{
		Poly3i(Direction, N + I, N + InSides, N + (I + 1 % InSides), Item);
		I++;
		goto J0xE6;
	}
}

event bool Build()
{
	local int I;

	if(Sides < 3)
	{
		return BadParameters();
	}
	if((Z <= float(0)) || OuterRadius <= float(0))
	{
		return BadParameters();
	}
	if(Hollow && (InnerRadius <= float(0)) || InnerRadius >= OuterRadius)
	{
		return BadParameters();
	}
	if(Hollow && CapZ > Z)
	{
		return BadParameters();
	}
	if(Hollow && (CapZ == Z) && InnerRadius == OuterRadius)
	{
		return BadParameters();
	}
	BeginBrush(false, GroupName);
	BuildCone(1, AlignToSide, Sides, Z, OuterRadius, 'Top');
	if(Hollow)
	{
		BuildCone(-1, AlignToSide, Sides, CapZ, InnerRadius, 'Cap');
		if(OuterRadius != InnerRadius)
		{
			I = 0;
			J0x157:
			if(I < Sides)
			{
				Poly4i(1, I, (I + 1 % Sides), (Sides + 1) + (I + 1 % Sides), (Sides + 1) + I, 'Bottom');
				I++;
				goto J0x157;
			}
		}
	}
	else
	{
		PolyBegin(1, 'Bottom');
		I = 0;
		J0x1E7:
		if(I < Sides)
		{
			Polyi(I);
			I++;
			goto J0x1E7;
		}
		PolyEnd();
	}
	return EndBrush();
}

defaultproperties
{
	Z=256.0000000
	CapZ=256.0000000
	OuterRadius=512.0000000
	InnerRadius=384.0000000
	Sides=8
	GroupName="Cone"
	AlignToSide=true
	BitmapFilename="Btn_Cone"
	ToolTip="Cone"
}
