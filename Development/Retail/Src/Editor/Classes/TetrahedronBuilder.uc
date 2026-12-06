class TetrahedronBuilder extends BrushBuilder
	hidecategories(Object, BrushBuilder);

var() float Radius;
var() int SphereExtrapolation;
var() name GroupName;

function Extrapolate(int A, int B, int C, int Count, float InRadius)
{
	local int ab, bc, ca;

	if(Count > 1)
	{
		ab = Vertexv(InRadius * Normal((GetVertex(A)) + (GetVertex(B))));
		bc = Vertexv(InRadius * Normal((GetVertex(B)) + (GetVertex(C))));
		ca = Vertexv(InRadius * Normal((GetVertex(C)) + (GetVertex(A))));
		Extrapolate(A, ab, ca, Count - 1, InRadius);
		Extrapolate(B, bc, ab, Count - 1, InRadius);
		Extrapolate(C, ca, bc, Count - 1, InRadius);
		Extrapolate(ab, bc, ca, Count - 1, InRadius);
	}
	else
	{
		Poly3i(1, A, B, C);
	}
}

function BuildTetrahedron(float R, int InSphereExtrapolation)
{
	Vertex3f(R, 0.0000000, 0.0000000);
	Vertex3f(-R, 0.0000000, 0.0000000);
	Vertex3f(0.0000000, R, 0.0000000);
	Vertex3f(0.0000000, -R, 0.0000000);
	Vertex3f(0.0000000, 0.0000000, R);
	Vertex3f(0.0000000, 0.0000000, -R);
	Extrapolate(2, 1, 4, InSphereExtrapolation, Radius);
	Extrapolate(1, 3, 4, InSphereExtrapolation, Radius);
	Extrapolate(3, 0, 4, InSphereExtrapolation, Radius);
	Extrapolate(0, 2, 4, InSphereExtrapolation, Radius);
	Extrapolate(1, 2, 5, InSphereExtrapolation, Radius);
	Extrapolate(3, 1, 5, InSphereExtrapolation, Radius);
	Extrapolate(0, 3, 5, InSphereExtrapolation, Radius);
	Extrapolate(2, 0, 5, InSphereExtrapolation, Radius);
}

event bool Build()
{
	if((Radius <= float(0)) || SphereExtrapolation <= 0)
	{
		return BadParameters();
	}
	if(SphereExtrapolation > 5)
	{
		return BadParameters("Setting 'SphereExtrapolation' to more than 5 is invalid.  The resulting brush will have too many polygons to be useful.");
	}
	BeginBrush(false, GroupName);
	BuildTetrahedron(Radius, SphereExtrapolation);
	return EndBrush();
}

defaultproperties
{
	Radius=256.0000000
	SphereExtrapolation=1
	GroupName="Tetrahedron"
	BitmapFilename="Btn_Sphere"
	ToolTip="Tetrahedron (Sphere)"
}
