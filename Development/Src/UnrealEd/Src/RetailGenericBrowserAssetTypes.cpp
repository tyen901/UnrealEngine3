#include "RetailEditorFrame.h"
class WxPropertyWindowHost;
#include "PropertyWindow.h"
#include "RetailGenericBrowserTypes.h"
#include "EngineAnimClasses.h"
#include "EngineAudioDeviceClassesProfile.h"
#include "EngineParticleClasses.h"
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
		Window->Create(GApp->EditorFrame, wxID_ANY);
		Window->AllowClose();
		Window->SetObject(Object, EPropertyWindowFlags::Sorted | EPropertyWindowFlags::ShouldShowCategories);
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

IMPLEMENT_ASSET_BROWSER(Archetype)
IMPLEMENT_ASSET_BROWSER(Animation)
IMPLEMENT_ASSET_BROWSER(PhysXParticleSystem)
IMPLEMENT_ASSET_BROWSER(SpeechRecognition)
#undef IMPLEMENT_ASSET_BROWSER
