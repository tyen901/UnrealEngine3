#include "RetailEditorFrame.h"
#include "RetailEditorModes.h"
#include "RetailEditorResourceIds.h"
#include "RetailModeBar.h"
#include "RetailUnrealEdEngine.h"
#include "ButtonBar.h"

class WxPropertyWindowHost;
struct FEditorCommand;

#include "DlgActorFactory.h"
#include "DlgActorSearch.h"
#include "DlgBuildProgress.h"
#include "DlgMapCheck.h"
#include "Dialogs.h"
#include "FileHelpers.h"
#include "StartupTipDialog.h"
#include "UnTexAlignTools.h"
#include "SplashScreen.h"
#include <wx/tooltip.h>

namespace UE3::RetailUnrealEd
{
void SetToolTipDisplayTime(long Milliseconds);
}

WxDlgAddSpecial* GDlgAddSpecial;

namespace
{
struct FLastDirectorySetting
{
	ELastDir Directory;
	const TCHAR* Key;
};

constexpr FLastDirectorySetting LastDirectorySettings[] =
{
	{LD_UNR, TEXT("UNR")},
	{LD_BRUSH, TEXT("BRUSH")},
	{LD_2DS, TEXT("2DS")},
	{LD_PSA, TEXT("PSA")},
	{LD_COLLADA_ANIM, TEXT("COLLADAAnim")},
	{LD_GENERIC_IMPORT, TEXT("GenericImport")},
	{LD_GENERIC_EXPORT, TEXT("GenericExport")},
	{LD_GENERIC_OPEN, TEXT("GenericOpen")},
	{LD_GENERIC_SAVE, TEXT("GenericSave")},
};
static_assert(ARRAY_COUNT(LastDirectorySettings) == NUM_LAST_DIRECTORIES);

constexpr ECallbackEventType AppStartupCallbacks[] =
{
	CALLBACK_SelChange,
	CALLBACK_SurfProps,
	CALLBACK_SelectedProps,
	CALLBACK_ActorPropertiesChange,
	CALLBACK_ObjectPropertyChanged,
	CALLBACK_ForcePropertyWindowRebuild,
	CALLBACK_RefreshPropertyWindows,
	CALLBACK_DeferredRefreshPropertyWindows,
	CALLBACK_DisplayLoadErrors,
	CALLBACK_RedrawAllViewports,
	CALLBACK_UpdateUI,
	CALLBACK_Undo,
	CALLBACK_MapChange,
	CALLBACK_RefreshEditor,
	CALLBACK_ChangeEditorMode,
	CALLBACK_EditorModeEnter,
	CALLBACK_PackageSaved,
};
}

void WxUnrealEdApp::LoadMaterialEditorResources()
{
	struct FResource
	{
		UTexture2D** Texture;
		const TCHAR* Name;
	};
	const FResource Resources[] =
	{
		{&MaterialEditor_RightHandleOn, TEXT("EngineResources.MaterialEditor_RightHandleOn")},
		{&MaterialEditor_RightHandle, TEXT("EngineResources.MaterialEditor_RightHandle")},
		{&MaterialEditor_RGBA, TEXT("EngineResources.MaterialEditor_RGBA")},
		{&MaterialEditor_R, TEXT("EngineResources.MaterialEditor_R")},
		{&MaterialEditor_G, TEXT("EngineResources.MaterialEditor_G")},
		{&MaterialEditor_B, TEXT("EngineResources.MaterialEditor_B")},
		{&MaterialEditor_A, TEXT("EngineResources.MaterialEditor_A")},
		{&MaterialEditor_LeftHandle, TEXT("EngineResources.MaterialEditor_LeftHandle")},
		{&MaterialEditor_ControlPanelFill, TEXT("EngineResources.MaterialEditor_ControlPanelFill")},
		{&MaterialEditor_ControlPanelCap, TEXT("EngineResources.MaterialEditor_ControlPanelCap")},
		{&UpArrow, TEXT("EngineResources.MaterialEditor_Up")},
		{&DownArrow, TEXT("EngineResources.MaterialEditor_Down")},
		{&MaterialEditor_LabelBackground, TEXT("EngineResources.MaterialEditor_LabelBackground")},
		{&MaterialEditor_Delete, TEXT("EngineResources.MaterialEditor_Delete")},
	};

	for (const FResource& Resource : Resources)
	{
		*Resource.Texture = CastChecked<UTexture2D>(
			UObject::StaticFindObject(UTexture2D::StaticClass(), ANY_PACKAGE, Resource.Name));
	}

	if (UClass* ExpressionClass = UMaterialExpression::StaticClass())
	{
		INT Id = UE3::RetailUnrealEd::IDM_NEW_SHADER_EXPRESSION_START;
		for (TObjectIterator<UClass> It; It; ++It)
		{
			if (It->IsChildOf(ExpressionClass) && !(It->ClassFlags & CLASS_Abstract))
			{
				ShaderExpressionMap.Set(Id++, *It);
			}
		}
	}
}

bool WxUnrealEdApp::OnInit()
{
	namespace Retail = UE3::RetailUnrealEd;
	GApp = this;
	EditorFrame = NULL;
	if (!WxLaunchApp::OnInit())
	{
		appHideSplash();
		return false;
	}

	for (ECallbackEventType Callback : AppStartupCallbacks)
	{
		GCallbackEvent->Register(Callback, this);
	}

	TerrainEditor = NULL;
	DlgGeometryTools = NULL;
	DlgActorSearch = NULL;
	DlgStaticMeshTools = NULL;
	EditorFrame = CreateEditorFrame();
	check(EditorFrame);

	Retail::FEditorModeTools& Modes = Retail::GEditorModeTools();
	Modes.Init();
	Modes.SetModeBar(Retail::EM_Default, new WxModeBarDefault(EditorFrame, wxID_ANY));
	Modes.SetModeBar(Retail::EM_Geometry, new WxModeBarDefault(EditorFrame, wxID_ANY));
	Modes.SetModeBar(Retail::EM_Texture, new WxModeBarTexture(EditorFrame, wxID_ANY));
	Modes.SetModeBar(Retail::EM_CoverEdit, new WxModeBarDefault(EditorFrame, wxID_ANY));
	Modes.AddInterpEditMode();
	Modes.SetModeBar(Retail::EM_InterpEdit, new WxModeBarInterpEdit(EditorFrame, wxID_ANY));

	GDlgAddSpecial = new WxDlgAddSpecial();
	for (const FLastDirectorySetting& Setting : LastDirectorySettings)
	{
		LastDir[Setting.Directory] = GConfig->GetStr(TEXT("Directories"), Setting.Key, GEditorIni);
	}
	for (FString& Directory : LastDir)
	{
		Directory = GFileManager->ConvertAbsolutePathToUserPath(*GFileManager->ConvertToAbsolutePath(*Directory));
		Directory = Directory.Replace(TEXT("\\Content\\"), TEXT("\\CookedPC\\"), TRUE);
	}

	if (!GConfig->GetString(TEXT("URL"), TEXT("MapExt"), DefaultMapExt, GEngineIni))
	{
		appErrorf(*LocalizeUnrealEd("Error_MapExtUndefined"));
	}
	Modes.SetCurrentMode(Retail::EM_Default);
	GUnrealEd->Exec(*FString::Printf(TEXT("MODE MAPEXT=%s"), *DefaultMapExt), *GLog);

	bCancelBuild = FALSE;
	GTexAlignTools.Init();
	EditorFrame->ButtonBar = new WxButtonBar;
	EditorFrame->ButtonBar->Create(EditorFrame, wxID_ANY);
	EditorFrame->ButtonBar->Show();

	DlgActorSearch = new WxDlgActorSearch(EditorFrame);
	DlgActorSearch->Show(false);
	DlgMapCheck = new WxDlgMapCheck(EditorFrame);
	DlgMapCheck->Show(false);
	DlgActorFactory = new WxDlgActorFactory;
	DlgActorFactory->Show(false);
	DlgBuildProgress = new WxDlgBuildProgress(EditorFrame);
	DlgBuildProgress->Show(false);
	CreateTransformDialog();

	AutoConvexHelper = new FAutoConvexCollision;
	DlgAutoConvexCollision = new WxConvexDecompOptions(AutoConvexHelper, EditorFrame, TRUE, TRUE);
	DlgAutoConvexCollision->Show(false);

	GenerateWxToUnrealKeyMap();
	DlgBindHotkeys = new WxDlgBindHotkeys(EditorFrame);
	DlgBindHotkeys->Show(false);
	GWarn->winEditorFrame = reinterpret_cast<PTRINT>(EditorFrame);
	GWarn->hWndEditorFrame = reinterpret_cast<PTRINT>(EditorFrame->GetHandle());
	DlgLoadErrors = new WxDlgLoadErrors(EditorFrame);
	DlgSurfaceProperties = new WxDlgSurfaceProperties;
	ObjectPropertyWindow = NULL;
	EditorFrame->OptionProxyInit();
	LoadMaterialEditorResources();

	INT ToolTipDelay = -1;
	INT ToolTipDuration = 20000;
	GConfig->GetInt(TEXT("ToolTips"), TEXT("DelayInMS"), ToolTipDelay, GEditorUserSettingsIni);
	GConfig->GetInt(TEXT("ToolTips"), TEXT("DurationInMS"), ToolTipDuration, GEditorUserSettingsIni);
	wxToolTip::SetDelay(ToolTipDelay);
	Retail::SetToolTipDisplayTime(ToolTipDuration);
	GConfig->SetInt(TEXT("ToolTips"), TEXT("DelayInMS"), ToolTipDelay, GEditorUserSettingsIni);
	GConfig->SetInt(TEXT("ToolTips"), TEXT("DurationInMS"), ToolTipDuration, GEditorUserSettingsIni);

	EditorFrame->SetUp();
	appHideSplash();
	EditorFrame->Show();

	EditorFrame->ViewportConfigData = new FViewportConfig_Data;
	if (!EditorFrame->ViewportConfigData->LoadFromINI())
	{
		EditorFrame->ViewportConfigData->SetTemplate(VC_2_2_Split);
		EditorFrame->ViewportConfigData->Apply(EditorFrame->ViewportContainer);
	}
	Modes.SetCurrentMode(Retail::EM_Default);

	StartupTipDialog = new WxStartupTipDialog(EditorFrame);
	const TCHAR* CommandLine = appCmdLine();
	check(GEngine && GEngine->Client);
	GEngine->Client->Tick(0.0f);

	FString InitialMapName;
	if (ParseToken(CommandLine, InitialMapName, FALSE))
	{
		FFilename InitialMap;
		if (GPackageFileCache->FindPackageFile(*InitialMapName, NULL, InitialMap)
			&& !appStricmp(*InitialMap.GetExtension(), *DefaultMapExt))
		{
			FEditorFileUtils::LoadMap(InitialMap);
		}
	}
	if (StartupTipDialog->GetShowAtStartup())
	{
		StartupTipDialog->Show();
	}

	GWarn->MapCheck_ShowConditionally();
	return true;
}
