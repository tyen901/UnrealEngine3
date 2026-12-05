#include "RetailEditorFrame.h"
#include "RetailAssetEditorLaunch.h"
#include "RetailEditorOptions.h"
#include "RetailGenericBrowserTypes.h"
#include "RetailUnrealEdEngine.h"
#include "FSerializableObject.h"
#include "ImageUtils.h"
#include "LensFlare.h"
#include "PreviewScene.h"
#include "Properties.h"
#include "ScopedTransaction.h"
#include "wx/listbox.h"

namespace
{
class FLensFlareEditorViewport : public FEditorLevelViewportClient
{
public:
	explicit FLensFlareEditorViewport(ULensFlare& InFlare)
		: Flare(InFlare), Component(ConstructObject<ULensFlareComponent>(ULensFlareComponent::StaticClass()))
	{
		const ULensFlareEditorOptions* Options = GetDefault<ULensFlareEditorOptions>();
		bAllowMayaCam = TRUE;
		Background = Options->LFED_BackgroundColor;
		if (Options->PostProcessChainName.Len())
			PostProcess = LoadObject<UPostProcessChain>(NULL, *Options->PostProcessChainName, NULL, LOAD_None, NULL);
		ShowFlags = SHOW_DefaultGame;
		ShowFlags &= ~SHOW_Lighting;
		if (Options->bShowGrid)
			ShowFlags |= SHOW_Grid;
		if (!Options->ShowPPFlags)
			ShowFlags &= ~SHOW_PostProcess;
		ViewLocation = FVector(-200.f, 0.f, 0.f);
		ViewRotation = FRotator(0, 0, 0);
		SetRealtime(TRUE);
		Component->SetTemplate(&Flare);
		Preview.AddComponent(Component, FMatrix::Identity);
	}

	~FLensFlareEditorViewport() override { Preview.RemoveComponent(Component); }

	FLinearColor GetBackgroundColor() override { return Background; }
	FSceneInterface* GetScene() override { return Preview.GetScene(); }

	FSceneView* CalcSceneView(FSceneViewFamily* ViewFamily) override
	{
		FSceneView* View = FEditorLevelViewportClient::CalcSceneView(ViewFamily);
		if (View && PostProcess)
			View->PostProcessChain = PostProcess;
		return View;
	}

	void Draw(FViewport* RenderViewport, FCanvas* Canvas) override
	{
		FEditorLevelViewportClient::Draw(RenderViewport, Canvas);
		if (bCaptureThumbnail && RenderViewport)
		{
			bCaptureThumbnail = FALSE;
			TArray<FColor> Pixels;
			const INT Width = RenderViewport->GetSizeX();
			const INT Height = RenderViewport->GetSizeY();
			if (!Width || !Height || !RenderViewport->ReadPixels(Pixels) || Pixels.Num() != Width * Height)
				return;
			constexpr INT ThumbnailSize = 512;
			TArray<FColor> Resized;
			FImageUtils::ImageResize(Width, Height, Pixels, ThumbnailSize, ThumbnailSize, Resized, TRUE);
			const FScopedTransaction Transaction(*LocalizeUnrealEd(TEXT("SaveCameraPosition")));
			Flare.Modify();
			Flare.ThumbnailImage = FImageUtils::CreateTexture2D(ThumbnailSize, ThumbnailSize, Resized,
				&Flare, TEXT("ThumbnailTexture"), RF_NotForClient | RF_NotForServer, FCreateTexture2DParameters());
			Flare.ThumbnailAngle = ViewRotation;
			Flare.ThumbnailDistance = ViewLocation.Size();
			Flare.ThumbnailImageOutOfDate = FALSE;
		}
	}

	void ReloadFlare()
	{
		Preview.RemoveComponent(Component);
		Component->SetTemplate(NULL);
		Component->SetTemplate(&Flare);
		Preview.AddComponent(Component, FMatrix::Identity);
		if (Viewport)
			Viewport->Invalidate();
	}

	void RequestThumbnail()
	{
		if (Viewport)
		{
			bCaptureThumbnail = TRUE;
			Viewport->Invalidate();
		}
	}

	void SerializePreview(FArchive& Ar)
	{
		Ar << Preview;
		Ar << PostProcess;
	}

private:
	ULensFlare& Flare;
	FPreviewScene Preview;
	ULensFlareComponent* Component;
	UPostProcessChain* PostProcess = NULL;
	FLinearColor Background;
	UBOOL bCaptureThumbnail = FALSE;
};

class WxLensFlarePreview : public WxViewportHolder
{
public:
	WxLensFlarePreview(wxWindow* Parent, ULensFlare& Flare)
		: WxViewportHolder(Parent, wxID_ANY, FALSE), Client(Flare)
	{
		Client.Viewport = GEngine->Client->CreateWindowChildViewport(&Client, GetHandle());
		if (Client.Viewport)
		{
			SetViewport(Client.Viewport);
			Client.Viewport->CaptureJoystickInput(FALSE);
		}
	}

	~WxLensFlarePreview() override { CloseViewport(); }

	void CloseViewport()
	{
		if (Client.Viewport)
		{
			SetViewport(NULL);
			GEngine->Client->CloseViewport(Client.Viewport);
			Client.Viewport = NULL;
		}
	}

	FLensFlareEditorViewport Client;
};

enum
{
	LensFlareElements = wxID_HIGHEST + 943,
	LensFlareCurves,
	LensFlareAdd,
	LensFlareDuplicate,
	LensFlareDelete,
	LensFlareEnable,
	LensFlareReset,
	LensFlareCapture,
	LensFlareAssetProperties
};

class WxLensFlareEditor : public wxFrame, public FSerializableObject, public FNotifyHook
{
public:
	WxLensFlareEditor(wxWindow* Parent, ULensFlare& InFlare)
		: wxFrame(Parent, wxID_ANY, *FString::Printf(*LocalizeUnrealEd(TEXT("LensFlareEditorCaption_F")), *InFlare.GetName()),
			wxDefaultPosition, wxDefaultSize, wxDEFAULT_FRAME_STYLE | wxFRAME_FLOAT_ON_PARENT | wxFRAME_NO_TASKBAR,
			*InFlare.GetPathName()),
		Flare(&InFlare)
	{
		Flare->SetFlags(RF_Transactional);
		wxSplitterWindow* Splitter = new wxSplitterWindow(this, wxID_ANY);
		Preview = new WxLensFlarePreview(Splitter, InFlare);
		wxPanel* Tools = new wxPanel(Splitter);
		Elements = new wxListBox(Tools, LensFlareElements);
		Curves = new wxChoice(Tools, LensFlareCurves);
		Properties = new WxPropertyWindow;
		Properties->Create(Tools, this);
		Properties->SetObject(Flare, TRUE, TRUE, TRUE, FALSE);

		wxBoxSizer* ToolLayout = new wxBoxSizer(wxVERTICAL);
		ToolLayout->Add(Elements, 0, wxEXPAND);
		ToolLayout->Add(Curves, 0, wxEXPAND);
		ToolLayout->Add(Properties, 1, wxEXPAND);
		Tools->SetSizer(ToolLayout);
		Splitter->SplitVertically(Preview, Tools, 500);
		wxBoxSizer* Layout = new wxBoxSizer(wxVERTICAL);
		Layout->Add(Splitter, 1, wxEXPAND);
		SetSizer(Layout);

		wxMenu* Commands = new wxMenu;
		Commands->Append(LensFlareAdd, *LocalizeUnrealEd(TEXT("LensFlareEditor_ElementAdd")));
		Commands->Append(LensFlareDuplicate, *LocalizeUnrealEd(TEXT("LensFlareEditor_ElementDuplicate")));
		Commands->Append(LensFlareDelete, *LocalizeUnrealEd(TEXT("LensFlareEditor_DeleteElement")));
		Commands->Append(LensFlareEnable, *LocalizeUnrealEd(TEXT("LensFlareEditor_EnableElement")));
		Commands->Append(LensFlareReset, *LocalizeUnrealEd(TEXT("LensFlareEditor_ResetElement")));
		Commands->AppendSeparator();
		Commands->Append(LensFlareCapture, *LocalizeUnrealEd(TEXT("SaveCameraPosition")));
		Commands->Append(LensFlareAssetProperties, *LocalizeUnrealEd(TEXT("LensFlareEditor_SelectLensFlare")));
		wxMenuBar* Menus = new wxMenuBar;
		Menus->Append(Commands, *LocalizeUnrealEd(TEXT("EditMenu")));
		SetMenuBar(Menus);
		FWindowUtil::LoadPosSize(TEXT("LensFlareEditorEditor"), this, 256, 256, 1024, 768);
		RefreshElements(0);
	}

	~WxLensFlareEditor() override
	{
		Properties->NotifyHook = NULL;
		Preview->CloseViewport();
		FWindowUtil::SavePosSize(TEXT("LensFlareEditorEditor"), this);
	}

	void Serialize(FArchive& Ar) override
	{
		Ar << Flare;
		Preview->Client.SerializePreview(Ar);
	}

	void NotifyPreChange(void*, UProperty* Property) override
	{
		if (Property && !Properties->GetObjects().ContainsItem(Flare))
			Flare->Modify();
	}

	void NotifyPostChange(void*, UProperty*) override
	{
		Flare->ThumbnailImageOutOfDate = TRUE;
		Flare->MarkPackageDirty();
		Preview->Client.ReloadFlare();
		RefreshElements(Elements->GetSelection());
	}

	void NotifyExec(void* Source, const TCHAR* Command) override { GUnrealEd->NotifyExec(Source, Command); }

private:
	void RefreshElements(INT Selection)
	{
		Elements->Clear();
		Elements->Append(*LocalizeUnrealEd(TEXT("LensFlareEditor_Source")));
		for (INT Index = 0; Index < Flare->Reflections.Num(); ++Index)
		{
			const FLensFlareElement& Reflection = Flare->Reflections(Index);
			Elements->Append(*Reflection.ElementName.ToString());
		}
		Elements->SetSelection(Clamp(Selection, 0, static_cast<INT>(Elements->GetCount()) - 1));
		RefreshCurves();
	}

	void RefreshCurves()
	{
		Curves->Clear();
		TArray<FLensFlareElementCurvePair> CurveObjects;
		if (Elements->GetSelection() == 0)
			Flare->GetCurveObjects(CurveObjects);
		const INT Index = Elements->GetSelection() - 1;
		if (FLensFlareElement* Element = Index == -1 ? &Flare->SourceElement
			: Flare->Reflections.IsValidIndex(Index) ? &Flare->Reflections(Index) : NULL)
		{
			TArray<FLensFlareElementCurvePair> ElementCurves;
			Element->GetCurveObjects(ElementCurves);
			CurveObjects.Append(ElementCurves);
		}
		SelectedCurves.Empty();
		for (INT CurveIndex = 0; CurveIndex < CurveObjects.Num(); ++CurveIndex)
		{
			const FLensFlareElementCurvePair& Curve = CurveObjects(CurveIndex);
			if (Curve.CurveObject)
			{
				SelectedCurves.AddItem(Curve.CurveObject);
				Curves->Append(*Curve.CurveName);
			}
		}
	}

	void OnSelectElement(wxCommandEvent&)
	{
		Properties->SetObject(Flare, TRUE, TRUE, TRUE, FALSE);
		RefreshCurves();
	}

	void OnSelectCurve(wxCommandEvent& Event)
	{
		if (SelectedCurves.IsValidIndex(Event.GetSelection()))
			Properties->SetObject(SelectedCurves(Event.GetSelection()), TRUE, TRUE, TRUE, FALSE);
	}

	void OnCommand(wxCommandEvent& Event)
	{
		const INT Command = Event.GetId();
		if (Command == LensFlareCapture)
		{
			Preview->Client.RequestThumbnail();
			return;
		}
		if (Command == LensFlareAssetProperties)
		{
			Properties->SetObject(Flare, TRUE, TRUE, TRUE, FALSE);
			return;
		}

		INT Index = Elements->GetSelection() - 1;
		const FLensFlareElement* Current = Flare->GetElement(Index);
		if (Command != LensFlareAdd && (!Current || (Command == LensFlareDelete && Index < 0)))
			return;
		const FScopedTransaction Transaction(*LocalizeUnrealEd(TEXT("LensFlareEditor")));
		Flare->Modify();
		Flare->PreEditChange(NULL);

		switch (Command)
		{
		case LensFlareAdd:
			Index = Flare->Reflections.AddZeroed();
			Flare->InitializeElement(Index);
			break;
		case LensFlareDuplicate:
			{
				const FLensFlareElement Source = *Current;
				Index = Flare->Reflections.AddZeroed();
				Flare->Reflections(Index).DuplicateFromSource(Source, Flare);
			}
			break;
		case LensFlareDelete:
			Flare->Reflections.Remove(Index);
			--Index;
			break;
		case LensFlareEnable:
			Flare->SetElementEnabled(Index, !Current->bIsEnabled);
			break;
		case LensFlareReset:
			Flare->InitializeElement(Index);
			break;
		}

		Properties->SetObject(Flare, TRUE, TRUE, TRUE, FALSE);
		Flare->PostEditChange();
		Flare->ThumbnailImageOutOfDate = TRUE;
		Preview->Client.ReloadFlare();
		RefreshElements(Index + 1);
	}

	ULensFlare* Flare;
	WxLensFlarePreview* Preview;
	WxPropertyWindow* Properties;
	wxListBox* Elements;
	wxChoice* Curves;
	TArray<UObject*> SelectedCurves;
	DECLARE_EVENT_TABLE()
};

BEGIN_EVENT_TABLE(WxLensFlareEditor, wxFrame)
	EVT_LISTBOX(LensFlareElements, WxLensFlareEditor::OnSelectElement)
	EVT_CHOICE(LensFlareCurves, WxLensFlareEditor::OnSelectCurve)
	EVT_MENU_RANGE(LensFlareAdd, LensFlareAssetProperties, WxLensFlareEditor::OnCommand)
END_EVENT_TABLE()
}

#define ENABLE_DECLARECLASS_MACRO 1
#include "UnObjBas.h"
#undef ENABLE_DECLARECLASS_MACRO

class UGenericBrowserType_LensFlare : public UGenericBrowserType
{
	DECLARE_CLASS(UGenericBrowserType_LensFlare,UGenericBrowserType,0,UnrealEd)

	void Init() override
	{
		SupportInfo.AddItem(FGenericBrowserTypeInfo(ULensFlare::StaticClass(), FColor(0,255,0), this, 0,
			UE3::RetailUnrealEd::CreateAssetEditorMenu(*LocalizeUnrealEd(TEXT("LensFlareEditor")))));
	}

	UBOOL ShowObjectEditor(UObject* Object) override
	{
		ULensFlare* Flare = Cast<ULensFlare>(Object);
		if (!Flare)
			return FALSE;
		WxEditorFrame* Parent = GApp->EditorFrame;
		for (auto Child = Parent->GetChildren().GetFirst(); Child; Child = Child->GetNext())
		{
			wxWindow* Window = Child->GetData();
			if (Window->IsKindOf(CLASSINFO(wxFrame)) && appStricmp(Window->GetName(), *Flare->GetPathName()) == 0)
			{
				Window->Show();
				Window->Raise();
				return FALSE;
			}
		}
		(new WxLensFlareEditor(Parent, *Flare))->Show();
		return TRUE;
	}
};

IMPLEMENT_CLASS(UGenericBrowserType_LensFlare);
static_assert(sizeof(UGenericBrowserType_LensFlare) == 0x58);

namespace UE3::RetailUnrealEd
{
UClass* StaticClassGenericBrowserType_LensFlare() { return UGenericBrowserType_LensFlare::StaticClass(); }
}
