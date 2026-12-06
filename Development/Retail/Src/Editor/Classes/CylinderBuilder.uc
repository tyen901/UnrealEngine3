class CylinderBuilder extends BrushBuilder
	hidecategories(Object, BrushBuilder);

var() float Z;
var() float OuterRadius;
var() float InnerRadius;
var() int Sides;
var() name GroupName;
var() bool AlignToSide;
var() bool Hollow;

function BuildCylinder(int Direction, bool InAlignToSide, int InSides, float InZ, float Radius)
{
	local int N, I, J, Ofs;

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
		J = -1;
		J0x58:
		if(J < 2)
		{
			Vertex3f(Radius * Sin((((2.0000000 * float(I)) + float(Ofs)) * 3.1415927) / float(InSides)), Radius * Cos((((2.0000000 * float(I)) + float(Ofs)) * 3.1415927) / float(InSides)), (float(J) * InZ) / float(2));
			J += 2;
			goto J0x58;
		}
		I++;
		goto J0x3E;
	}
	I = 0;
	J0xFF:
	if(I < InSides)
	{
		Poly4i(Direction, N + (I * 2), (N + (I * 2)) + 1, N + ((I * 2) + 3 % 2 * InSides), N + ((I * 2) + 2 % 2 * InSides), 'Wall');
		I++;
		goto J0xFF;
	}
}

event bool Build()
{
	local int I, J;

	if(Sides < 3)
	{
		return BadParameters();
	}
	if((Z <= float(0)) || OuterRadius <= float(0))
	{
		return BadParameters();
	}
	if(Hollow && (InnerRadius <= float(0) || InnerRadius >= OuterRadius))
	{
		return BadParameters();
	}
	BeginBrush(false, GroupName);
	BuildCylinder(1, AlignToSide, Sides, Z, OuterRadius);
	if(Hollow)
	{
		BuildCylinder(-1, AlignToSide, Sides, Z, InnerRadius);
		J = -1;
		J0xDD:
		if(J < 2)
		{
			I = 0;
			J0xF0:
			if(I < Sides)
			{
				Poly4i(J, (I * 2) + ((1 - J) / 2), ((I + 1 % Sides) * 2) + ((1 - J) / 2), (((I + 1 % Sides) * 2) + ((1 - J) / 2)) + (Sides * 2), ((I * 2) + ((1 - J) / 2)) + (Sides * 2), 'Cap');
				I++;
				goto J0xF0;
			}
			J += 2;
			goto J0xDD;
		}
	}
	else
	{
		J = -1;
		J0x1CA:
		if(J < 2)
		{
			PolyBegin(J, 'Cap');
			I = 0;
			J0x1F5:
			if(I < Sides)
			{
				Polyi((I * 2) + ((1 - J) / 2));
				I++;
				goto J0x1F5;
			}
			PolyEnd();
			J += 2;
			goto J0x1CA;
		}
	}
	return EndBrush();
}

defaultproperties
{
	Z=256.0000000
	OuterRadius=512.0000000
	InnerRadius=384.0000000
	Sides=8
	GroupName="Cylinder"
	AlignToSide=true
	BitmapFilename="Btn_Cylinder"
	ToolTip="Cylinder"
}
