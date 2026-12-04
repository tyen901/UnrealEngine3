class MeshComponent extends PrimitiveComponent
	native(Mesh)
	noexport
	abstract;

var(Rendering) const array<MaterialInterface> Materials;

native function MaterialInterface GetMaterial(int ElementIndex);
native function SetMaterial(int ElementIndex, MaterialInterface Material);
native function int GetNumElements();

function MaterialInstanceConstant CreateAndSetMaterialInstanceConstant(int ElementIndex)
{
	local MaterialInstanceConstant Instance;

	Instance = new(Outer) class'MaterialInstanceConstant';
	Instance.SetParent(GetMaterial(ElementIndex));
	SetMaterial(ElementIndex, Instance);
	return Instance;
}

function MaterialInstanceTimeVarying CreateAndSetMaterialInstanceTimeVarying(int ElementIndex)
{
	local MaterialInstanceTimeVarying Instance;

	Instance = new(Outer) class'MaterialInstanceTimeVarying';
	Instance.SetParent(GetMaterial(ElementIndex));
	SetMaterial(ElementIndex, Instance);
	return Instance;
}

function array<MaterialInstanceConstant> InitLOIMtrlInstances()
{
	local int I;
	local array<MaterialInstanceConstant> LOIMaterialInstances;

	for (I = 0; I < GetNumElements(); ++I)
	{
		LOIMaterialInstances[I] = CreateAndSetMaterialInstanceConstant(I);
	}
	return LOIMaterialInstances;
}

defaultproperties
{
	bUseAsOccluder=True
	CastShadow=True
	bAcceptsLights=True
	bCullModulatedShadowOnBackfaces=True
}
