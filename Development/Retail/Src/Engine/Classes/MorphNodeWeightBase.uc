class MorphNodeWeightBase extends MorphNodeBase
	native(Anim)
	hidecategories(Object)
	abstract;

struct native MorphNodeConn
{
	var array<MorphNodeBase> ChildNodes;
	var name ConnName;
	var int DrawY;
};

var array<MorphNodeConn> NodeConns;
