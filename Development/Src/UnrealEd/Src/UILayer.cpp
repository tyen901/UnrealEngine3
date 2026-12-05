#include "EnginePrivate.h"
#include "UILayerBase.h"
#include "UnCoreNative.h"
#define ENABLE_DECLARECLASS_MACRO 1
#include "UnObjBas.h"
#undef ENABLE_DECLARECLASS_MACRO

class UUILayer;
class UUIScene;

struct FUILayerNode
{
	BITFIELD bLocked : 1;
	BITFIELD bVisible : 1;
	UObject* LayerObject;
	UUILayer* ParentLayer;
};


class UUILayer : public UUILayerBase
{
	DECLARE_CLASS(UUILayer, UUILayerBase, 0, UnrealEd)

	FStringNoInit LayerName;
	TArrayNoInit<FUILayerNode> LayerNodes;

	INT FindNodeIndex(const UObject* NodeObject) const
	{
		for (INT Index = 0; Index < LayerNodes.Num(); ++Index)
		{
			if (LayerNodes(Index).LayerObject == NodeObject)
			{
				return Index;
			}
		}
		return INDEX_NONE;
	}

	UBOOL RemoveNode(const FUILayerNode& ExistingNode)
	{
		const INT Index = FindNodeIndex(ExistingNode.LayerObject);
		if (Index == INDEX_NONE)
		{
			return FALSE;
		}
		LayerNodes.Remove(Index);
		return TRUE;
	}

	UBOOL InsertNode(const FUILayerNode& Node, INT Index)
	{
		if (Index == INDEX_NONE)
		{
			Index = LayerNodes.Num();
		}
		if (Index < 0 || Index > LayerNodes.Num())
		{
			return FALSE;
		}
		LayerNodes.InsertItem(Node, Index);
		return TRUE;
	}

	DECLARE_FUNCTION(execFindNodeIndex)
	{
		P_GET_OBJECT(UObject, NodeObject);
		P_FINISH;
		*(INT*)Result = FindNodeIndex(NodeObject);
	}

	DECLARE_FUNCTION(execRemoveNode)
	{
		P_GET_STRUCT_REF(FUILayerNode, ExistingNode);
		P_FINISH;
		*(UBOOL*)Result = RemoveNode(ExistingNode);
	}

	DECLARE_FUNCTION(execInsertNode)
	{
		P_GET_STRUCT_REF(FUILayerNode, Node);
		P_GET_INT_OPTX(Index, INDEX_NONE);
		P_FINISH;
		*(UBOOL*)Result = InsertNode(Node, Index);
	}
};

class UUILayerRoot : public UUILayer
{
	DECLARE_CLASS(UUILayerRoot, UUILayer, 0, UnrealEd)
	UUIScene* Scene;
};

static_assert(sizeof(FUILayerNode) == 0xc);
static_assert(sizeof(UUIRoot) == 0x3c && sizeof(UUILayerBase) == 0x3c);
static_assert(offsetof(UUILayer, LayerNodes) == 0x48);
static_assert(sizeof(UUILayer) == 0x54 && sizeof(UUILayerRoot) == 0x58);

IMPLEMENT_CLASS(UUILayer);
IMPLEMENT_CLASS(UUILayerRoot);

namespace UE3::RetailUnrealEd
{
	UClass* StaticClassUILayerRoot() { return UUILayerRoot::StaticClass(); }
}

namespace
{
	const Native* FindUILayerNative(const TCHAR* Name)
	{
		static const struct { const TCHAR* Name; Native Function; } Entries[] =
		{
			{ TEXT("intUUILayerexecFindNodeIndex"), static_cast<Native>(&UUILayer::execFindNodeIndex) },
			{ TEXT("intUUILayerexecRemoveNode"), static_cast<Native>(&UUILayer::execRemoveNode) },
			{ TEXT("intUUILayerexecInsertNode"), static_cast<Native>(&UUILayer::execInsertNode) },
		};
		for (const auto& Entry : Entries)
		{
			if (appStrcmp(Name, Entry.Name) == 0)
			{
				return &Entry.Function;
			}
		}
		return nullptr;
	}
}

void InitializeRetailUILayerRegistrant(INT& Lookup)
{
	UUILayer::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindUILayerNative);
}
