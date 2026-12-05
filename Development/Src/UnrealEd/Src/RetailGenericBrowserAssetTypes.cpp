#include "RetailEditorFrame.h"
#include "Properties.h"
#include "RetailGenericBrowserTypes.h"
#include "EngineAnimClasses.h"
#include "EngineAudioDeviceClassesProfile.h"
#include "EngineParticleClasses.h"
#include "EnginePhysicsClasses.h"
#include "UnFracturedStaticMesh.h"
#include "DockingParent.h"
#include "UnLinkedObjEditor.h"
#include "UnEdComponents.h"
#include "AnimTreeEditor.h"
#include "AnimSetViewer.h"
#include "FontPropertiesDlg.h"
#include "PhAT.h"
#include "PostProcessEditor.h"
#include "StaticMeshEditor.h"
#define ENABLE_DECLARECLASS_MACRO 1
#include "UnObjBas.h"
#undef ENABLE_DECLARECLASS_MACRO


namespace
{
enum EBrowserMenuId
{
	BrowserCopyReference = 0x205b,
	BrowserProperties = 0x205c,
	BrowserDelete = 0x205f,
	BrowserShowReferencers = 0x2060,
	BrowserExport = 0x2061,
	BrowserDuplicate = 0x2062,
	BrowserRename = 0x2063,
	BrowserDeleteWithReferences = 0x2064,
	BrowserShowReferences = 0x2065,
	BrowserExplore = 0x20d9,
	BrowserEditor = 0x392b
};

void AddObjectCommands(wxMenu& Menu)
{
	Menu.AppendSeparator();
	Menu.Append(BrowserCopyReference, *LocalizeUnrealEd(TEXT("CopyReference")));
	Menu.Append(BrowserExport, *LocalizeUnrealEd(TEXT("ExportFileE")));
	Menu.AppendSeparator();
	Menu.Append(BrowserDuplicate, *LocalizeUnrealEd(TEXT("Duplicate")));
	Menu.Append(BrowserRename, *LocalizeUnrealEd(TEXT("Rename")));
	Menu.Append(BrowserDelete, *LocalizeUnrealEd(TEXT("Delete")));
	Menu.Append(BrowserDeleteWithReferences, *LocalizeUnrealEd(TEXT("DeleteWithReferences")));
	Menu.AppendSeparator();
	Menu.Append(BrowserShowReferencers, *LocalizeUnrealEd(TEXT("ShowReferencers")));
	Menu.Append(BrowserShowReferences, *LocalizeUnrealEd(TEXT("ShowReferences")));
	Menu.AppendSeparator();
	Menu.Append(BrowserExplore, TEXT("Explore..."));
}

wxMenu* CreateObjectMenu(EBrowserMenuId PrimaryCommand, const TCHAR* CommandLabel)
{
	wxMenu* Menu = new wxMenu;
	Menu->Append(PrimaryCommand, *LocalizeUnrealEd(CommandLabel));
	AddObjectCommands(*Menu);
	return Menu;
}
}

#define IMPLEMENT_ASSET_BROWSER(Name) \
	IMPLEMENT_CLASS(UGenericBrowserType_##Name); \
	static_assert(sizeof(UGenericBrowserType_##Name) == 0x58); \
	namespace UE3::RetailUnrealEd { UClass* StaticClassGenericBrowserType_##Name() { return UGenericBrowserType_##Name::StaticClass(); } }

class UGenericBrowserType_Archetype : public UGenericBrowserType
{
	DECLARE_CLASS(UGenericBrowserType_Archetype,UGenericBrowserType,0,UnrealEd)
	void Init() override
	{
		SupportInfo.AddItem(FGenericBrowserTypeInfo(UObject::StaticClass(), FColor(255,0,0), this,
			RF_ArchetypeObject, CreateObjectMenu(BrowserProperties, TEXT("PropertiesE"))));
	}
};

class UGenericBrowserType_Animation : public UGenericBrowserType
{
	DECLARE_CLASS(UGenericBrowserType_Animation,UGenericBrowserType,0,UnrealEd)
	void Init() override
	{
		SupportInfo.AddItem(FGenericBrowserTypeInfo(UAnimSet::StaticClass(), FColor(192,128,255), this, 0,
			CreateObjectMenu(BrowserEditor, TEXT("AnimSetViewer"))));
	}
	UBOOL ShowObjectEditor(UObject* Object) override
	{
		Cast<UAnimSet>(Object);
		return FALSE;
	}
};

class UGenericBrowserType_PhysXParticleSystem : public UGenericBrowserType
{
	DECLARE_CLASS(UGenericBrowserType_PhysXParticleSystem,UGenericBrowserType,0,UnrealEd)
	void Init() override
	{
		SupportInfo.AddItem(FGenericBrowserTypeInfo(UPhysXParticleSystem::StaticClass(), FColor(200,192,128), this, 0,
			CreateObjectMenu(BrowserProperties, TEXT("PropertiesE"))));
	}
	UBOOL ShowObjectEditor(UObject* Object) override
	{
		WxPropertyWindowFrame* Window = new WxPropertyWindowFrame;
		Window->Create(GApp->EditorFrame, wxID_ANY, FALSE);
		Window->SetAllowClose(TRUE);
		Window->GetPropertyWindow().SetObject(Object, TRUE, TRUE, TRUE, FALSE);
		Window->SetTitle(TEXT("PhysXParticleSystem"));
		Window->Show();
		return TRUE;
	}
};

class UGenericBrowserType_SpeechRecognition : public UGenericBrowserType
{
	DECLARE_CLASS(UGenericBrowserType_SpeechRecognition,UGenericBrowserType,0,UnrealEd)
	void Init() override
	{
		SupportInfo.AddItem(FGenericBrowserTypeInfo(USpeechRecognition::StaticClass(), FColor(0,0,255), this, 0,
			CreateObjectMenu(BrowserProperties, TEXT("PropertiesE"))));
	}
};

#define DECLARE_EDITOR_BROWSER(Name) \
class UGenericBrowserType_##Name : public UGenericBrowserType \
{ \
	DECLARE_CLASS(UGenericBrowserType_##Name,UGenericBrowserType,0,UnrealEd) \
	void Init() override; \
	UBOOL ShowObjectEditor(UObject* Object) override; \
};

DECLARE_EDITOR_BROWSER(AnimTree)
DECLARE_EDITOR_BROWSER(Font)
DECLARE_EDITOR_BROWSER(MorphTargetSet)
DECLARE_EDITOR_BROWSER(PhysicsAsset)
DECLARE_EDITOR_BROWSER(PostProcess)
DECLARE_EDITOR_BROWSER(StaticMesh)
#undef DECLARE_EDITOR_BROWSER

class UGenericBrowserType_FracturedStaticMesh : public UGenericBrowserType_StaticMesh
{
	DECLARE_CLASS(UGenericBrowserType_FracturedStaticMesh,UGenericBrowserType_StaticMesh,0,UnrealEd)
	void Init() override;
};

void UGenericBrowserType_AnimTree::Init()
{
	SupportInfo.AddItem(FGenericBrowserTypeInfo(UAnimTree::StaticClass(), FColor(255,128,192), this, 0,
		CreateObjectMenu(BrowserEditor, TEXT("AnimTreeEditor"))));
}

UBOOL UGenericBrowserType_AnimTree::ShowObjectEditor(UObject* Object)
{
	UAnimTree* Tree = Cast<UAnimTree>(Object);
	if (!Tree)
		return FALSE;
	if (Tree->bBeingEdited)
	{
		appMsgf(AMT_OK, *LocalizeUnrealEd(TEXT("Error_AnimTreeAlreadyBeingEdited")));
		return FALSE;
	}

	WxAnimTreeEditor* Window = new WxAnimTreeEditor(GApp->EditorFrame, wxID_ANY, Tree);
	Window->Show(TRUE);
	return TRUE;
}

void UGenericBrowserType_Font::Init()
{
	SupportInfo.AddItem(FGenericBrowserTypeInfo(UFont::StaticClass(), FColor(255,0,0), this));
}

UBOOL UGenericBrowserType_Font::ShowObjectEditor(UObject* Object)
{
	if (UFont* Font = Cast<UFont>(Object))
	{
		WxFontPropertiesDlg* Dialog = new WxFontPropertiesDlg;
		Dialog->Show(TRUE, Font);
	}
	return TRUE;
}

void UGenericBrowserType_MorphTargetSet::Init()
{
	SupportInfo.AddItem(FGenericBrowserTypeInfo(UMorphTargetSet::StaticClass(), FColor(192,128,0), this, 0,
		CreateObjectMenu(BrowserEditor, TEXT("AnimSetViewer"))));
}

UBOOL UGenericBrowserType_MorphTargetSet::ShowObjectEditor(UObject* Object)
{
	if (UMorphTargetSet* MorphSet = Cast<UMorphTargetSet>(Object))
	{
		WxAnimSetViewer* Window = new WxAnimSetViewer(GApp->EditorFrame, wxID_ANY, NULL, NULL, MorphSet);
		Window->Show(TRUE);
		return TRUE;
	}
	return FALSE;
}

void UGenericBrowserType_PhysicsAsset::Init()
{
	SupportInfo.AddItem(FGenericBrowserTypeInfo(UPhysicsAsset::StaticClass(), FColor(255,192,128), this, 0,
		CreateObjectMenu(BrowserEditor, TEXT("PhysicsAssetEditor"))));
}

UBOOL UGenericBrowserType_PhysicsAsset::ShowObjectEditor(UObject* Object)
{
	WxPhAT* Window = new WxPhAT(GApp->EditorFrame, wxID_ANY, CastChecked<UPhysicsAsset>(Object));
	Window->Show(TRUE);
	return TRUE;
}

void UGenericBrowserType_PostProcess::Init()
{
	SupportInfo.AddItem(FGenericBrowserTypeInfo(UPostProcessChain::StaticClass(), FColor(255,128,192), this, 0,
		CreateObjectMenu(BrowserEditor, TEXT("PostProcessEditor"))));
}

UBOOL UGenericBrowserType_PostProcess::ShowObjectEditor(UObject* Object)
{
	if (UPostProcessChain* Chain = Cast<UPostProcessChain>(Object))
	{
		WxPostProcessEditor* Window = new WxPostProcessEditor(GApp->EditorFrame, wxID_ANY, Chain);
		Window->Show(TRUE);
		return TRUE;
	}
	return FALSE;
}

void UGenericBrowserType_StaticMesh::Init()
{
	SupportInfo.AddItem(FGenericBrowserTypeInfo(UStaticMesh::StaticClass(), FColor(0,255,255), this, 0,
		CreateObjectMenu(BrowserEditor, TEXT("StaticMeshEditor"))));
}

UBOOL UGenericBrowserType_StaticMesh::ShowObjectEditor(UObject* Object)
{
	WxStaticMeshEditor* Window = new WxStaticMeshEditor(GApp->EditorFrame, wxID_ANY,
		CastChecked<UStaticMesh>(Object), FALSE);
	Window->Show(TRUE);
	return TRUE;
}

void UGenericBrowserType_FracturedStaticMesh::Init()
{
	SupportInfo.AddItem(FGenericBrowserTypeInfo(UFracturedStaticMesh::StaticClass(), FColor(96,200,255), this, 0,
		CreateObjectMenu(BrowserEditor, TEXT("StaticMeshEditor"))));
}

IMPLEMENT_ASSET_BROWSER(AnimTree)
IMPLEMENT_ASSET_BROWSER(Font)
IMPLEMENT_ASSET_BROWSER(FracturedStaticMesh)
IMPLEMENT_ASSET_BROWSER(MorphTargetSet)
IMPLEMENT_ASSET_BROWSER(PhysicsAsset)
IMPLEMENT_ASSET_BROWSER(PostProcess)
IMPLEMENT_ASSET_BROWSER(StaticMesh)

IMPLEMENT_ASSET_BROWSER(Archetype)
IMPLEMENT_ASSET_BROWSER(Animation)
IMPLEMENT_ASSET_BROWSER(PhysXParticleSystem)
IMPLEMENT_ASSET_BROWSER(SpeechRecognition)
#undef IMPLEMENT_ASSET_BROWSER
