class UILayer extends UILayerBase
	native
	hidecategories(Object, UIRoot);

struct native UILayerNode
{
	var private const bool bLocked;
	var private const bool bVisible;
	var private const Object LayerObject;
	var private const UILayer ParentLayer;

	structdefaultproperties
	{
		bLocked=false
		bVisible=true
		LayerObject=none
		ParentLayer=none
	}
};

var string LayerName;
var array<UILayerNode> LayerNodes;

native final function bool InsertNode(const out UILayerNode NodeToInsert, optional int InsertIndex);

native final function bool RemoveNode(const out UILayerNode ExistingNode);

native final function int FindNodeIndex(const Object NodeObject);
