class SheetBuilder extends BrushBuilder
	hidecategories(Object, BrushBuilder);

enum ESheetAxis
{
	AX_Horizontal,
	AX_XAxis,
	AX_YAxis
};

var() int X;
var() int Y;
var() int XSegments;
var() int YSegments;
var() SheetBuilder.ESheetAxis Axis;
var() name GroupName;

event bool Build()
{
	local int I, J, XStep, YStep, Count;

	if((((Y <= 0) || X <= 0) || XSegments <= 0) || YSegments <= 0)
	{
		return BadParameters();
	}
	BeginBrush(false, GroupName);
	XStep = X / XSegments;
	YStep = Y / YSegments;
	Count = 0;
	I = 0;
	J0x80:
	if(I < XSegments)
	{
		J = 0;
		J0x96:
		if(J < YSegments)
		{
			if(int(Axis) == int(0))
			{
				Vertex3f(float((I * XStep) - (X / 2)), float((J * YStep) - (Y / 2)), 0.0000000);
				Vertex3f(float((I * XStep) - (X / 2)), float(((J + 1) * YStep) - (Y / 2)), 0.0000000);
				Vertex3f(float(((I + 1) * XStep) - (X / 2)), float(((J + 1) * YStep) - (Y / 2)), 0.0000000);
				Vertex3f(float(((I + 1) * XStep) - (X / 2)), float((J * YStep) - (Y / 2)), 0.0000000);
			}
			else
			{
				if(int(Axis) == int(1))
				{
					Vertex3f(0.0000000, float((I * XStep) - (X / 2)), float((J * YStep) - (Y / 2)));
					Vertex3f(0.0000000, float((I * XStep) - (X / 2)), float(((J + 1) * YStep) - (Y / 2)));
					Vertex3f(0.0000000, float(((I + 1) * XStep) - (X / 2)), float(((J + 1) * YStep) - (Y / 2)));
					Vertex3f(0.0000000, float(((I + 1) * XStep) - (X / 2)), float((J * YStep) - (Y / 2)));
				}
				else
				{
					Vertex3f(float((I * XStep) - (X / 2)), 0.0000000, float((J * YStep) - (Y / 2)));
					Vertex3f(float((I * XStep) - (X / 2)), 0.0000000, float(((J + 1) * YStep) - (Y / 2)));
					Vertex3f(float(((I + 1) * XStep) - (X / 2)), 0.0000000, float(((J + 1) * YStep) - (Y / 2)));
					Vertex3f(float(((I + 1) * XStep) - (X / 2)), 0.0000000, float((J * YStep) - (Y / 2)));
				}
			}
			Poly4i(1, Count, Count + 1, Count + 2, Count + 3, 'Sheet', true);
			Count = GetVertexCount();
			J++;
			goto J0x96;
		}
		I++;
		goto J0x80;
	}
	return EndBrush();
}

defaultproperties
{
	X=256
	Y=256
	XSegments=1
	YSegments=1
	GroupName="Sheet"
	BitmapFilename="Btn_Sheet"
	ToolTip="Sheet"
}
