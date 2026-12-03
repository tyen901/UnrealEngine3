#include "RetailEditorFrame.h"
#include "RetailEditorFrameMenus.h"
#include "RetailEditorResourceIds.h"
#include "RetailUnrealEdEngine.h"
#include "MRUList.h"

using namespace UE3::RetailUnrealEd;

namespace
{
void AddMenuItem(wxMenu& Menu, EResourceId Id, const ANSICHAR* Label, const ANSICHAR* Tip = NULL)
{
	Menu.Append(Id, *LocalizeUnrealEd(Label), Tip ? wxString(*LocalizeUnrealEd(Tip)) : wxString());
}

wxMenuItem* AddCheckItem(wxMenu& Menu, EResourceId Id, const ANSICHAR* Label, const ANSICHAR* Tip)
{
	return Menu.AppendCheckItem(Id, *LocalizeUnrealEd(Label), *LocalizeUnrealEd(Tip));
}

void AddSubmenu(wxMenu& Parent, EResourceId Id, const ANSICHAR* Label, wxMenu* Menu)
{
	Parent.Append(Id, *LocalizeUnrealEd(Label), Menu);
}

struct FVolumeClassNameOrder
{
	static INT Compare(UClass* A, UClass* B)
	{
		return appStricmp(*B->GetName(), *A->GetName());
	}
};
}

WxMainMenu::WxMainMenu()
{
	FileMenu = new wxMenu;
	MRUMenu = new wxMenu;
	ImportMenu = new wxMenu;
	ExportMenu = new wxMenu;
	EditMenu = new wxMenu;
	ViewMenu = new wxMenu;
	BrowserMenu = new wxMenu;
	ViewportConfigMenu = new wxMenu;
	OpenNewFloatingViewportMenu = new wxMenu;
	DetailModeMenu = new wxMenu;
	BrushMenu = new wxMenu;
	BuildMenu = new wxMenu;
	ToolsMenu = new wxMenu;
	HelpMenu = new wxMenu;
	VolumeMenu = new wxMenu;
	PropertyWindowMenu = new wxMenu;

	AddMenuItem(*ImportMenu, IDM_FILE_IMPORT_NEW, "IntoNewMapE", "ToolTip_76");
	AddMenuItem(*ImportMenu, IDM_FILE_IMPORT_MERGE, "IntoExistingMapE", "ToolTip_77");
	AddMenuItem(*ExportMenu, IDM_FILE_EXPORT_ALL, "AllE", "ToolTip_78");
	AddMenuItem(*ExportMenu, IDM_FILE_EXPORT_SELECTED, "SelectedOnlyE", "ToolTip_79");
	AddMenuItem(*FileMenu, IDM_FILE_NEW, "&New", "ToolTip_80");
	AddMenuItem(*FileMenu, IDM_FILE_OPEN, "&OpenE", "ToolTip_81");
	FileMenu->AppendSeparator();
	AddMenuItem(*FileMenu, IDM_FILE_SAVE, "&SaveCurrentLevel", "ToolTip_82");
	AddMenuItem(*FileMenu, IDM_FILE_SAVE_AS, "Save&AsE", "ToolTip_83");
	AddMenuItem(*FileMenu, IDM_FILE_SAVE_ALL, "SaveA&ll", "ToolTip_84");
	AddMenuItem(*FileMenu, IDM_FILE_FORCE_SAVE_ALL, "ForceSaveAll", "ToolTip_ForceSaveAll");
	FileMenu->AppendSeparator();
	AddSubmenu(*FileMenu, IDM_FILE_IMPORT, "&Import", ImportMenu);
	AddSubmenu(*FileMenu, IDM_FILE_EXPORT, "&Export", ExportMenu);
	FileMenu->AppendSeparator();
	AddSubmenu(*FileMenu, IDM_FILE_RECENT, "&Recent", MRUMenu);
	FileMenu->AppendSeparator();
	AddMenuItem(*FileMenu, IDM_FILE_EXIT, "E&xit", "ToolTip_85");
	Append(FileMenu, *LocalizeUnrealEd("File"));

	AddMenuItem(*EditMenu, IDM_EDIT_UNDO, "Undo", "ToolTip_86");
	AddMenuItem(*EditMenu, IDM_EDIT_REDO, "Redo", "ToolTip_87");
	EditMenu->AppendSeparator();
	AddCheckItem(*EditMenu, IDM_WIDGET_SHOW, "ShowWidget", "ToolTip_88");
	AddCheckItem(*EditMenu, IDM_WIDGET_TRANSLATE, "Translate", "ToolTip_89");
	AddCheckItem(*EditMenu, IDM_WIDGET_ROTATE, "Rotate", "ToolTip_90");
	AddCheckItem(*EditMenu, IDM_WIDGET_SCALE, "Scale", "ToolTip_91");
	EditMenu->AppendSeparator();
	AddMenuItem(*EditMenu, IDM_EDIT_SEARCH, "Search", "ToolTip_92");
	EditMenu->AppendSeparator();
	AddMenuItem(*EditMenu, IDM_EDIT_CUT, "Cut", "ToolTip_93");
	AddMenuItem(*EditMenu, IDM_EDIT_COPY, "Copy", "ToolTip_94");
	AddMenuItem(*EditMenu, IDM_EDIT_PASTE, "Paste", "ToolTip_95");
	AddMenuItem(*EditMenu, IDM_EDIT_DUPLICATE, "Duplicate", "ToolTip_96");
	EditMenu->AppendSeparator();
	AddMenuItem(*EditMenu, IDM_EDIT_DELETE, "Delete", "ToolTip_97");
	EditMenu->AppendSeparator();
	AddMenuItem(*EditMenu, IDM_EDIT_SELECT_NONE, "SelectNone", "ToolTip_98");
	AddMenuItem(*EditMenu, IDM_EDIT_SELECT_ALL, "SelectAll", "ToolTip_99");
	AddMenuItem(*EditMenu, IDM_EDIT_SELECT_INVERT, "InvertSelections", "ToolTip_100");
	AddMenuItem(*EditMenu, IDM_EDIT_SELECT_BY_PROPERTY, "SelectByProperty", "ToolTip_SelectByProperty");
	Append(EditMenu, *LocalizeUnrealEd("Edit"));

	WxEditorFrame& Frame = *GApp->EditorFrame;
	GUnrealEd->GetBrowserManager()->InitializeBrowserMenu(BrowserMenu);
	BrowserMenu->AppendSeparator();
	AddMenuItem(*BrowserMenu, IDM_WINDOW_KISMET, "Kismet", "ToolTip_107");

	for (INT Index = 0; Index < Frame.ViewportConfigTemplates.Num(); ++Index)
	{
		const FString& Name = Frame.ViewportConfigTemplates(Index)->Desc;
		ViewportConfigMenu->AppendCheckItem(IDM_VIEW_VIEWPORT_CONFIG_START + Index, *Name,
			*FString::Printf(LocalizeSecure(LocalizeUnrealEd("ToolTip_108"), *Name)));
	}

	AddMenuItem(*OpenNewFloatingViewportMenu, IDM_VIEW_FLOATING_PERSPECTIVE,
		"OpenNewFloatingViewport_Perspective", "OpenNewFloatingViewport_Perspective_Desc");
	AddMenuItem(*OpenNewFloatingViewportMenu, IDM_VIEW_FLOATING_XY,
		"OpenNewFloatingViewport_OrthoXY", "OpenNewFloatingViewport_OrthoXY_Desc");
	AddMenuItem(*OpenNewFloatingViewportMenu, IDM_VIEW_FLOATING_XZ,
		"OpenNewFloatingViewport_OrthoXZ", "OpenNewFloatingViewport_OrthoXZ_Desc");
	AddMenuItem(*OpenNewFloatingViewportMenu, IDM_VIEW_FLOATING_YZ,
		"OpenNewFloatingViewport_OrthoYZ", "OpenNewFloatingViewport_OrthoYZ_Desc");

	AddCheckItem(*DetailModeMenu, IDM_VIEW_DETAIL_LOW, "Low", "Low");
	AddCheckItem(*DetailModeMenu, IDM_VIEW_DETAIL_MEDIUM, "Medium", "Medium");
	AddCheckItem(*DetailModeMenu, IDM_VIEW_DETAIL_HIGH, "High", "High");

	UBOOL bPropertyOption = TRUE;
	GConfig->GetBool(TEXT("EditorFrame"), TEXT("ShowAllPropertyItemButtons"), bPropertyOption, GEditorUserSettingsIni);
	AddCheckItem(*PropertyWindowMenu, IDM_VIEW_ALL_PROPERTY_BUTTONS,
		"ShowAllPropertyItemButtons", "ToolTip_ShowAllPropertyItemButtons")->Check(bPropertyOption != FALSE);
	GConfig->GetBool(TEXT("EditorFrame"), TEXT("ShowModifiedProperties"), bPropertyOption, GEditorUserSettingsIni);
	AddCheckItem(*PropertyWindowMenu, IDM_VIEW_MODIFIED_PROPERTIES,
		"ShowModifiedProperties", "ToolTip_ShowModifiedProperties")->Check(bPropertyOption != FALSE);

	AddSubmenu(*ViewMenu, IDM_VIEW_BROWSERS, "BrowserWindows", BrowserMenu);
	AddSubmenu(*ViewMenu, IDM_VIEW_PROPERTY_OPTIONS, "PropertyWindowMenu", PropertyWindowMenu);
	ViewMenu->AppendSeparator();
	AddMenuItem(*ViewMenu, IDM_VIEW_ACTOR_PROPERTIES, "ActorProperties", "ToolTip_109");
	AddMenuItem(*ViewMenu, IDM_VIEW_SURFACE_PROPERTIES, "SurfaceProperties", "ToolTip_110");
	AddMenuItem(*ViewMenu, IDM_VIEW_WORLD_PROPERTIES, "WorldProperties", "ToolTip_111");
	ViewMenu->AppendSeparator();
	AddSubmenu(*ViewMenu, IDM_VIEW_DRAG_GRID, "DragGrid", Frame.GetDragGridMenu());
	AddSubmenu(*ViewMenu, IDM_VIEW_ROTATION_GRID, "RotationGrid", Frame.GetRotationGridMenu());
	AddSubmenu(*ViewMenu, IDM_VIEW_AUTOSAVE_INTERVAL, "AutoSaveInterval", Frame.GetAutoSaveOptionsMenu());
	AddSubmenu(*ViewMenu, IDM_VIEW_SCALE_GRID, "ScaleGrid", Frame.GetScaleGridMenu());
	AddSubmenu(*ViewMenu, IDM_VIEW_DETAIL_MODE, "DetailMode", DetailModeMenu);
	ViewMenu->AppendSeparator();
	AddCheckItem(*ViewMenu, IDM_VIEW_BRUSH_MARKERS, "BrushMarkerPolys", "ToolTip_112");
	AddCheckItem(*ViewMenu, IDM_VIEW_LOCK_PREFABS, "TogglePrefabLock", "TogglePrefabLock");
	ViewMenu->AppendSeparator();
	AddCheckItem(*ViewMenu, IDM_VIEW_KEEP_LIGHTING, "ToggleKeepLighting", "ToggleKeepLighting");
	ViewMenu->AppendSeparator();
	AddSubmenu(*ViewMenu, IDM_VIEW_FLOATING_VIEWPORT, "OpenNewFloatingViewport", OpenNewFloatingViewportMenu);
	AddSubmenu(*ViewMenu, IDM_VIEW_VIEWPORT_CONFIG, "ViewportConfiguration", ViewportConfigMenu);
	AddCheckItem(*ViewMenu, IDM_VIEW_RESIZE_TOGETHER,
		"ResizeTopAndBottomViewportsTogether", "ToolTip_ResizeTopAndBottomViewportsTogether");
	AddCheckItem(*ViewMenu, IDM_VIEW_FULLSCREEN, "Fullscreen", "ToolTip_113");
	Append(ViewMenu, *LocalizeUnrealEd("View"));

	AddMenuItem(*BrushMenu, IDM_BRUSH_CSG_ADD, "Add", "ToolTip_114");
	AddMenuItem(*BrushMenu, IDM_BRUSH_CSG_SUBTRACT, "Subtract", "ToolTip_115");
	AddMenuItem(*BrushMenu, IDM_BRUSH_CSG_INTERSECT, "Intersect", "ToolTip_116");
	AddMenuItem(*BrushMenu, IDM_BRUSH_CSG_DEINTERSECT, "Deintersect", "ToolTip_117");
	BrushMenu->AppendSeparator();
	AddMenuItem(*BrushMenu, IDM_BRUSH_MOVER, "AddMover", "ToolTip_118");
	AddMenuItem(*BrushMenu, IDM_BRUSH_SPECIAL, "AddSpecial", "ToolTip_120");
	BrushMenu->AppendSeparator();
	AddMenuItem(*BrushMenu, IDM_BRUSH_IMPORT_MESH, "ImportE", "ToolTip_121");
	AddMenuItem(*BrushMenu, IDM_BRUSH_EXPORT_MESH, "ExportE", "ToolTip_122");
	Append(BrushMenu, *LocalizeUnrealEd("Brush"));

	BrushMenu->AppendSeparator();
	TArray<UClass*> VolumeClasses;
	Frame.GetSortedVolumeClasses(&VolumeClasses);
	for (INT Index = 0; Index < VolumeClasses.Num(); ++Index)
	{
		VolumeMenu->Insert(0, IDM_VOLUME_CLASSES_START + Index, *VolumeClasses(Index)->GetName());
	}
	AddSubmenu(*BrushMenu, IDM_BRUSH_VOLUMES, "AddVolumePopUp", VolumeMenu);

	AddMenuItem(*BuildMenu, IDM_BUILD_GEOMETRY_ALL, "Geometry", "ToolTip_123");
	AddMenuItem(*BuildMenu, IDM_BUILD_GEOMETRY_VISIBLE, "BuildVisibleGeometry", "BuildVisibleGeometry_HelpText");
	AddMenuItem(*BuildMenu, IDM_BUILD_LIGHTS, "Lighting", "ToolTip_124");
	AddMenuItem(*BuildMenu, IDM_BUILD_PATHS, "AIPaths", "ToolTip_125");
	if (!appStricmp(appGetGameName(), TEXT("War")))
	{
		AddMenuItem(*BuildMenu, IDM_BUILD_COVER, "BuildCover", "ToolTip_126");
	}
	BuildMenu->AppendSeparator();
	AddMenuItem(*BuildMenu, IDM_BUILD_EVERYTHING, "BuildAll", "ToolTip_127");
	BuildMenu->AppendSeparator();
	AddMenuItem(*BuildMenu, IDM_BUILD_PLAY_LEVEL, "PlayLevel", "ToolTip_128");
	Append(BuildMenu, *LocalizeUnrealEd("Build"));

	AddMenuItem(*ToolsMenu, IDM_TOOLS_NEW_TERRAIN, "NewTerrainE", "ToolTip_132");
	AddMenuItem(*ToolsMenu, IDM_TOOLS_CHECK_MAP, "CheckMapForErrorsE", "ToolTip_133");
	ToolsMenu->AppendSeparator();
	AddMenuItem(*ToolsMenu, IDM_TOOLS_CLEAN_BSP_MATERIALS, "CleanBSPMaterials");
	ToolsMenu->AppendSeparator();
	AddMenuItem(*ToolsMenu, IDM_TOOLS_REPLACE_SKELETAL_ACTORS, "ReplaceSkeletalMeshActors");
	ToolsMenu->AppendSeparator();
	AddMenuItem(*ToolsMenu, IDM_TOOLS_ADD_PICKUP_LIGHTS, "AddPickupLights");
	Append(ToolsMenu, *LocalizeUnrealEd("Tools"));

	FString GameName, GameNameShort;
	GConfig->GetString(TEXT("URL"), TEXT("GameName"), GameName, GEngineIni);
	GConfig->GetString(TEXT("URL"), TEXT("GameNameShort"), GameNameShort, GEngineIni);
	HelpMenu->Append(IDM_HELP_ABOUT,
		*FString::Printf(LocalizeSecure(LocalizeUnrealEd("AboutUnrealEdE"), *GameName, *GameNameShort)),
		*FString::Printf(LocalizeSecure(LocalizeUnrealEd("ToolTip_134"), *GameName, *GameNameShort)));
	AddMenuItem(*HelpMenu, IDM_HELP_ONLINE, "OnlineHelp", "ToolTip_OnlineHelp");
	AddMenuItem(*HelpMenu, IDM_HELP_TIP_OF_DAY, "DlgTipOfTheDay_TipOfTheDay", "DlgTipOfTheDay_HelpText_TipOfTheDay");
	Append(HelpMenu, *LocalizeUnrealEd("Help"));

	MRUFiles = new FMRUList(LocalizeUnrealEd("MRU"), MRUMenu);
}

WxMainMenu::~WxMainMenu()
{
	MRUFiles->WriteToINI();
	delete MRUFiles;
}

wxMenu* WxEditorFrame::GetMRUMenu()
{
	return MainMenuBar->MRUMenu;
}

void WxEditorFrame::GetSortedVolumeClasses(TArray<UClass*>* VolumeClasses)
{
	for (TObjectIterator<UClass> It; It; ++It)
	{
		if (It->IsChildOf(AVolume::StaticClass()) &&
			!(It->ClassFlags & (CLASS_Deprecated | CLASS_Abstract)) &&
			(It->ClassFlags & CLASS_Placeable))
		{
			VolumeClasses->AddUniqueItem(*It);
		}
	}
	Sort<UClass*, FVolumeClassNameOrder>(VolumeClasses->GetData(), VolumeClasses->Num());
}
