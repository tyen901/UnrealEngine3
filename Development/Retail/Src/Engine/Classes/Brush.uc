class Brush extends Actor
	native
	hidecategories(Object, Movement, Display);

enum ECsgOper
{
	CSG_Active,
	CSG_Add,
	CSG_Subtract,
	CSG_Intersect,
	CSG_Deintersect
};

struct native export GeomSelection
{
	var int Type;
	var int Index;
	var int SelectionIndex;
	var float SelStrength;
};

var() ECsgOper CsgOper;
var() color BrushColor;
var int PolyFlags;
var() bool bColored;
var bool bSolidWhenSelected;
var const export Model Brush;
var const export editconst editinline BrushComponent BrushComponent;
var array<GeomSelection> SavedSelections;

cpptext
{
	virtual void PostLoad();
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent);
	virtual void PostEditBrush();
	virtual UBOOL IsABrush() const;
	virtual void Modify(UBOOL bAlwaysMarkDirty=FALSE);
	virtual void Serialize(FArchive& Ar);
	virtual UBOOL IsABuilderBrush() const;
	virtual UBOOL IsCurrentBuilderBrush() const;
	virtual void CopyPosRotScaleFrom(ABrush* Other);
	virtual void InitPosRotScale();

#if WITH_EDITOR
	virtual void CheckForErrors();
#endif

	virtual FColor GetWireColor() const;
}

defaultproperties
{
	Begin Object Class=BrushComponent Name=BrushComponent0
	End Object
	BrushComponent=BrushComponent0
	CollisionComponent=BrushComponent0
	Components.Add(BrushComponent0)
	bStatic=True
	bHidden=True
	bNoDelete=True
	bEdShouldSnap=True
	TickGroup=TG_DuringAsyncWork
}
