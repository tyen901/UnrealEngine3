class FracturedStaticMeshComponent extends StaticMeshComponent
	native
	editinlinenew
	hidecategories(Object)
	autoexpandcategories(Collision,Rendering,Lighting);

struct native FracturedElementRanges
{
	var int BaseIndex;
	var int NumPrimitives;

	structdefaultproperties
	{
		BaseIndex=0
		NumPrimitives=0
	}
};

struct native FragmentGroup
{
	var array<int> FragmentIndices;
	var bool bGroupIsRooted;

	structdefaultproperties
	{
		FragmentIndices=none
		bGroupIsRooted=false
	}
};

var private native const IndirectArray_Mirror LODResources;
var private const array<byte> VisibleFragments;
var private const array<FracturedElementRanges> ElementRanges;
var private native const transient RenderCommandFence_Mirror ReleaseResourcesFence;
var bool bUseVisibleVertsForBounds;

native simulated function bool SetStaticMesh(StaticMesh NewMesh);

native simulated function SetVisibleFragments(array<byte> VisibilityFactors);

native simulated function array<byte> GetVisibleFragments();

native simulated function bool IsFragmentVisible(int FragmentIndex);

native simulated function bool IsFragmentDestroyable(int FragmentIndex);

native simulated function bool IsRootFragment(int FragmentIndex);

native function Box GetFragmentBox(int FragmentIndex);

native function Vector GetFragmentAverageExteriorNormal(int FragmentIndex);

native function int GetNumFragments();

native function int GetCoreFragmentIndex();

native simulated function array<FragmentGroup> GetFragmentGroups(array<int> IgnoreFragments, float MinConnectionArea);
