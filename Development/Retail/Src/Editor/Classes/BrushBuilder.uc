class BrushBuilder extends Object
	abstract
	native
	hidecategories(Object, BrushBuilder);

struct BuilderPoly
{
	var array<int> VertexIndices;
	var int Direction;
	var name Item;
	var int PolyFlags;

	structdefaultproperties
	{
		VertexIndices=none
		Direction=0
		Item="None"
		PolyFlags=0
	}
};

var() string BitmapFilename;
var() string ToolTip;
var private array<Vector> Vertices;
var private array<BuilderPoly> Polys;
var private name Group;
var private bool MergeCoplanars;

native function BeginBrush(bool InMergeCoplanars, name InGroup);

native function bool EndBrush();

native function int GetVertexCount();

native function Vector GetVertex(int I);

native function int GetPolyCount();

native function bool BadParameters(optional string msg);

native function int Vertexv(Vector V);

native function int Vertex3f(float X, float Y, float Z);

native function Poly3i(int Direction, int I, int J, int K, optional name ItemName, optional bool bIsTwoSidedNonSolid);

native function Poly4i(int Direction, int I, int J, int K, int L, optional name ItemName, optional bool bIsTwoSidedNonSolid);

native function PolyBegin(int Direction, optional name ItemName);

native function Polyi(int I);

native function PolyEnd();

event bool Build();

defaultproperties
{
	BitmapFilename="BBGeneric"
	ToolTip="Generic Builder"
}
