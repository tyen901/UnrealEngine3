#include "RetailEditorFrame.h"
#include "RetailUnrealEdEngine.h"
#include <wx/dcbuffer.h>
#include <wx/filedlg.h>
#include <wx/mstream.h>
#include <wx/xml/xml.h>

namespace
{
constexpr INT GraphMargin = 10;
constexpr INT GraphSize = 230;
constexpr FLOAT PointRadius = 4.f / GraphSize;

using FCurvePoints = TArray<FVector2D>;
enum ECurveChannel { Red, Green, Blue, All, NumChannels };
const TCHAR* const ChannelNames[NumChannels] = { TEXT("Red"), TEXT("Green"), TEXT("Blue"), TEXT("All") };

FCurvePoints& GetCurve(FCurveInfo& Data, INT Channel)
{
	switch (Channel)
	{
	case Red: return Data.ControlPointsR;
	case Green: return Data.ControlPointsG;
	case Blue: return Data.ControlPointsB;
	default: return Data.ControlPointsA;
	}
}

const FCurvePoints& GetCurve(const FCurveInfo& Data, INT Channel)
{
	switch (Channel)
	{
	case Red: return Data.ControlPointsR;
	case Green: return Data.ControlPointsG;
	case Blue: return Data.ControlPointsB;
	default: return Data.ControlPointsA;
	}
}

FLOAT EvaluateCurve(const FCurvePoints& Points, FLOAT X)
{
	for (INT Index = 1; Index < Points.Num(); ++Index)
	{
		const FVector2D& Next = Points(Index);
		if (X <= Next.X)
		{
			const FVector2D& Prev = Points(Index - 1);
			const FLOAT Alpha = (X - Prev.X) / (Next.X - Prev.X);
			return (1.f - Alpha) * Prev.Y + Alpha * Next.Y;
		}
	}
	return 0.f;
}

void RebuildInterpolants(FCurveInfo& Data)
{
	constexpr INT NumSamples = ARRAY_COUNT(FCurveInfo::Ms);
	constexpr FLOAT InvStep = NumSamples - 1;
	constexpr FLOAT Step = 1.f / InvStep;
	FVector Samples[NumSamples];
	for (INT Index = 0; Index < NumSamples; ++Index)
	{
		const FLOAT X = Index * Step;
		const FLOAT Master = EvaluateCurve(GetCurve(Data, All), X);
		Samples[Index] = FVector(
			Master + EvaluateCurve(GetCurve(Data, Red), X) - X,
			Master + EvaluateCurve(GetCurve(Data, Green), X) - X,
			Master + EvaluateCurve(GetCurve(Data, Blue), X) - X);
	}

	for (INT Index = 0; Index < NumSamples - 1; ++Index)
	{
		Data.Ms[Index] = (Samples[Index + 1] - Samples[Index]) * InvStep;
		Data.Bs[Index] = Samples[Index] - (FLOAT(Index) * Data.Ms[Index]) * Step;
	}
}

void EnsureCurveEndpoints(FCurvePoints& Points)
{
	if (!Points.Num() || (Points(0).X != 0.f && Points(0).Y != 0.f && Points(0).Y != 1.f))
	{
		Points.InsertItem(FVector2D(0.f, 0.f), 0);
	}
	const FVector2D& End = Points.Last();
	if (Points.Num() == 1 || (End.X != 1.f && End.Y != 1.f && End.Y != 0.f))
	{
		Points.AddItem(FVector2D(1.f, 1.f));
	}
}

// XMC stores the four channels as sibling XML fragments.
UBOOL LoadCurveFile(const TCHAR* Filename, FCurveInfo& Data)
{
	FString Text;
	if (!appLoadFileToString(Text, Filename))
	{
		return FALSE;
	}

	Text = Text.Trim();
	if (Text.StartsWith(TEXT("<?xml")))
	{
		const INT End = Text.InStr(TEXT("?>"));
		if (End == INDEX_NONE) return FALSE;
		Text = Text.Mid(End + 2);
	}
	Text = FString(TEXT("<Curves>")) + Text + TEXT("</Curves>");

	FTCHARToUTF8 Utf8(*Text);
	wxMemoryInputStream Input(static_cast<const ANSICHAR*>(Utf8), Utf8.Length());
	wxXmlDocument Document;
	if (!Document.Load(Input)) return FALSE;

	FCurveInfo Imported(Data);
	for (INT Channel = 0; Channel < NumChannels; ++Channel)
	{
		FCurvePoints& Points = GetCurve(Imported, Channel);
		Points.Empty();
		for (const wxXmlNode* Group = Document.GetRoot()->GetChildren(); Group; Group = Group->GetNext())
		{
			if (Group->GetName() != ChannelNames[Channel]) continue;
			for (const wxXmlNode* Node = Group->GetChildren(); Node; Node = Node->GetNext())
			{
				if (Node->GetName() != TEXT("ControlPoint")) continue;
				double X, Y;
				if (!Node->GetPropVal(TEXT("X"), wxEmptyString).ToDouble(&X)
					|| !Node->GetPropVal(TEXT("Y"), wxEmptyString).ToDouble(&Y)
					|| !(X >= 0.0 && X <= 1.0 && Y >= 0.0 && Y <= 1.0)
					|| (Points.Num() && X <= Points.Last().X))
				{
					return FALSE;
				}
				Points.AddItem(FVector2D(static_cast<FLOAT>(X), static_cast<FLOAT>(Y)));
			}
			break;
		}
		EnsureCurveEndpoints(Points);
	}
	Data = Imported;
	return TRUE;
}

UBOOL SaveCurveFile(const TCHAR* Filename, const FCurveInfo& Data)
{
	FString Text;
	for (INT Channel = 0; Channel < NumChannels; ++Channel)
	{
		const TCHAR* Name = ChannelNames[Channel];
		Text += FString::Printf(TEXT("<%s>") LINE_TERMINATOR, Name);
		const FCurvePoints& Points = GetCurve(Data, Channel);
		for (INT Index = 0; Index < Points.Num(); ++Index)
		{
			const FVector2D& Point = Points(Index);
			Text += FString::Printf(TEXT("    <ControlPoint X=\"%.8f\" Y=\"%.8f\" />") LINE_TERMINATOR, Point.X, Point.Y);
		}
		Text += FString::Printf(TEXT("</%s>") LINE_TERMINATOR, Name);
	}
	return appSaveStringToFile(Text, Filename);
}

enum
{
	ID_CurveGraph = wxID_HIGHEST + 1,
	ID_CurveChannels,
	ID_CurveRevert,
	ID_CurveSave,
	ID_CurveLoad,
	ID_CurvePreview,
	ID_CurveInterpolants,
	ID_CurveShowAll,
};

class WxPropertyCurveEditor : public wxDialog
{
public:
	WxPropertyCurveEditor(wxWindow* Parent, FCurveInfo& InData, UProperty* InProperty, UObject* InObject)
		: wxDialog(Parent, wxID_ANY, *LocalizeUnrealEd("LBO_LightingBuildOptions"),
			wxDefaultPosition, wxSize(350, 350), wxDEFAULT_DIALOG_STYLE)
		, Data(InData)
		, Original(InData)
		, Working(InData)
		, Property(InProperty)
		, Object(InObject)
	{
		for (INT Channel = 0; Channel < NumChannels; ++Channel)
		{
			EnsureCurveEndpoints(GetCurve(Working, Channel));
		}

		wxPanel* Panel = new wxPanel(this, wxID_ANY);
		auto* Layout = new wxBoxSizer(wxHORIZONTAL);
		const INT GraphExtent = GraphSize + 2 * GraphMargin;
		Graph = new wxPanel(Panel, ID_CurveGraph, wxDefaultPosition, wxSize(GraphExtent, GraphExtent));
		Graph->SetBackgroundStyle(wxBG_STYLE_CUSTOM);
		Layout->Add(Graph, 0, wxALL, GraphMargin);

		auto* Controls = new wxBoxSizer(wxVERTICAL);
		const wxString Labels[NumChannels] = { ChannelNames[Red], ChannelNames[Green], ChannelNames[Blue], ChannelNames[All] };
		Channels = new wxRadioBox(Panel, ID_CurveChannels, wxEmptyString, wxDefaultPosition,
			wxDefaultSize, NumChannels, Labels, 1, wxRA_SPECIFY_COLS);
		Channels->SetSelection(All);
		Controls->Add(Channels, 0, wxEXPAND);
		AddButton(Panel, Controls, wxID_OK, TEXT("&OK"));
		AddButton(Panel, Controls, wxID_CANCEL, TEXT("&Cancel"));
		AddButton(Panel, Controls, ID_CurveRevert, TEXT("Revert"));
		AddButton(Panel, Controls, ID_CurveSave, TEXT("Save XML"));
		AddButton(Panel, Controls, ID_CurveLoad, TEXT("Load XML"));
		Preview = AddCheckBox(Panel, Controls, ID_CurvePreview, TEXT("Preview"), TRUE);
		ShowInterpolants = AddCheckBox(Panel, Controls, ID_CurveInterpolants, TEXT("Interpolants"), FALSE);
		ShowAll = AddCheckBox(Panel, Controls, ID_CurveShowAll, TEXT("Show All"), TRUE);
		Layout->Add(Controls, 0, wxALL, GraphMargin);
		Panel->SetSizerAndFit(Layout);
		auto* FrameLayout = new wxBoxSizer(wxVERTICAL);
		FrameLayout->Add(Panel, 1, wxEXPAND);
		SetSizerAndFit(FrameLayout);

		Graph->Connect(wxEVT_PAINT, wxPaintEventHandler(WxPropertyCurveEditor::OnPaint), NULL, this);
		Graph->Connect(wxEVT_LEFT_DOWN, wxMouseEventHandler(WxPropertyCurveEditor::OnMouse), NULL, this);
		Graph->Connect(wxEVT_LEFT_UP, wxMouseEventHandler(WxPropertyCurveEditor::OnMouse), NULL, this);
		Graph->Connect(wxEVT_RIGHT_UP, wxMouseEventHandler(WxPropertyCurveEditor::OnMouse), NULL, this);
		Graph->Connect(wxEVT_MOTION, wxMouseEventHandler(WxPropertyCurveEditor::OnMouse), NULL, this);
	}

	~WxPropertyCurveEditor()
	{
		if (!bAccepted && bPreviewApplied)
		{
			RestoreOriginalCurve();
		}
	}

private:
	static void AddButton(wxWindow* Parent, wxSizer* Sizer, INT Id, const TCHAR* Label)
	{
		Sizer->Add(new wxButton(Parent, Id, Label), 0, wxTOP | wxEXPAND, 2);
	}

	static wxCheckBox* AddCheckBox(wxWindow* Parent, wxSizer* Sizer, INT Id, const TCHAR* Label, UBOOL bChecked)
	{
		auto* Check = new wxCheckBox(Parent, Id, Label);
		Check->SetValue(bChecked != FALSE);
		Sizer->Add(Check, 0, wxTOP | wxEXPAND, 2);
		return Check;
	}

	void NotifyEditedObject()
	{
		FPropertyChangedEvent Event(Property);
		Object->PostEditChangeProperty(Event);
		GUnrealEd->RedrawLevelEditingViewports(FALSE);
	}

	void RefreshCurves()
	{
		RebuildInterpolants(Working);
		if (Preview->GetValue())
		{
			for (INT Index = 0; Index < ARRAY_COUNT(Data.Ms); ++Index)
			{
				Data.Ms[Index] = Working.Ms[Index];
				Data.Bs[Index] = Working.Bs[Index];
			}
			bPreviewApplied = TRUE;
			NotifyEditedObject();
		}
		Graph->Refresh();
	}

	void RestoreOriginalCurve()
	{
		FCurveInfo Restored(Original);
		for (INT Channel = 0; Channel < NumChannels; ++Channel)
		{
			EnsureCurveEndpoints(GetCurve(Restored, Channel));
		}
		RebuildInterpolants(Restored);
		for (INT Index = 0; Index < ARRAY_COUNT(Data.Ms) - 1; ++Index)
		{
			Data.Ms[Index] = Restored.Ms[Index];
			Data.Bs[Index] = Restored.Bs[Index];
		}
		bPreviewApplied = FALSE;
		NotifyEditedObject();
	}

	void OnOptions(wxCommandEvent&)
	{
		if (!Preview->GetValue() && bPreviewApplied)
		{
			RestoreOriginalCurve();
		}
		RefreshCurves();
	}

	void OnAccept(wxCommandEvent&)
	{
		RebuildInterpolants(Working);
		Data = Original;
		GUnrealEd->BeginTransaction(*LocalizeUnrealEd("EditProperties"));
		Object->PreEditChange(Property);
		Object->Modify();
		Data = Working;
		NotifyEditedObject();
		GUnrealEd->EndTransaction();
		Object->MarkPackageDirty();
		bAccepted = TRUE;
		AcceptAndClose();
	}

	void OnCancel(wxCommandEvent& Event)
	{
		if (!bAccepted)
		{
			RestoreOriginalCurve();
		}
		EndDialog(Event.GetId());
	}

	void OnClose(wxCloseEvent& Event)
	{
		if (!bAccepted && bPreviewApplied)
		{
			RestoreOriginalCurve();
		}
		Event.Skip();
	}

	void OnRevert(wxCommandEvent&)
	{
		Working = Original;
		for (INT Channel = 0; Channel < NumChannels; ++Channel)
		{
			EnsureCurveEndpoints(GetCurve(Working, Channel));
		}
		RefreshCurves();
	}

	void OnSave(wxCommandEvent&)
	{
		wxFileDialog Dialog(this, TEXT("Save Curve!"), wxEmptyString, TEXT("Untitled.xmc"),
			TEXT("*.xmc"), wxFD_SAVE | wxFD_OVERWRITE_PROMPT);
		if (Dialog.ShowModal() == wxID_OK && !SaveCurveFile(Dialog.GetPath().c_str(), Working))
		{
			appMsgf(AMT_OK, TEXT("Could not save %s"), Dialog.GetPath().c_str());
		}
	}

	void OnLoad(wxCommandEvent&)
	{
		wxFileDialog Dialog(this, TEXT("Load Curve!"), wxEmptyString, wxEmptyString,
			TEXT("*.xmc"), wxFD_OPEN | wxFD_FILE_MUST_EXIST);
		if (Dialog.ShowModal() != wxID_OK) return;
		if (!LoadCurveFile(Dialog.GetPath().c_str(), Working))
		{
			appMsgf(AMT_OK, TEXT("Could not read %s"), Dialog.GetPath().c_str());
			return;
		}
		RefreshCurves();
	}

	static wxPoint ToGraph(FVector2D Point)
	{
		return wxPoint(GraphMargin + appRound(Point.X * GraphSize),
			GraphMargin + appRound((1.f - Point.Y) * GraphSize));
	}

	static INT FindPoint(const FCurvePoints& Points, FVector2D Position)
	{
		for (INT Index = 0; Index < Points.Num(); ++Index)
		{
			const FVector2D Delta = Position - Points(Index);
			if (Abs(Delta.X) <= PointRadius && Abs(Delta.Y) <= PointRadius)
			{
				return Index;
			}
		}
		return INDEX_NONE;
	}

	void OnMouse(wxMouseEvent& Event)
	{
		const FVector2D Point(
			(Event.GetX() - GraphMargin) / FLOAT(GraphSize),
			1.f - (Event.GetY() - GraphMargin) / FLOAT(GraphSize));
		const UBOOL bInside = Point.X >= 0.f && Point.X <= 1.f && Point.Y >= 0.f && Point.Y <= 1.f;
		FCurvePoints& Points = GetCurve(Working, Channels->GetSelection());
		if (Event.LeftDown())
		{
			Dragged = FindPoint(Points, Point);
			bDragged = FALSE;
			Graph->CaptureMouse();
		}
		else if (Event.Dragging() && Event.LeftIsDown() && Dragged != INDEX_NONE)
		{
			FLOAT X = Points(Dragged).X;
			if (Dragged > 0 && Dragged + 1 < Points.Num())
			{
				X = Clamp(Point.X, Points(Dragged - 1).X + PointRadius, Points(Dragged + 1).X - PointRadius);
			}
			Points(Dragged) = FVector2D(X, Clamp(Point.Y, 0.f, 1.f));
			bDragged = TRUE;
			RefreshCurves();
		}
		else if (Event.LeftUp())
		{
			if (Graph->HasCapture()) Graph->ReleaseMouse();
			if (!bDragged && bInside && FindPoint(Points, Point) == INDEX_NONE
				&& Point.X > PointRadius * 0.5f && Point.X < 1.f - PointRadius * 0.5f)
			{
				INT Index = 1;
				while (Index < Points.Num() && Points(Index).X < Point.X) ++Index;
				Points.InsertItem(Point, Index);
				RefreshCurves();
			}
			Dragged = INDEX_NONE;
		}
		else if (Event.RightUp() && bInside)
		{
			const INT Index = FindPoint(Points, Point);
			if (Index > 0 && Index + 1 < Points.Num())
			{
				Points.Remove(Index);
				RefreshCurves();
			}
		}
	}

	void OnPaint(wxPaintEvent&)
	{
		wxAutoBufferedPaintDC DC(Graph);
		DC.SetBackground(*wxBLACK_BRUSH);
		DC.Clear();
		DC.SetPen(*wxMEDIUM_GREY_PEN);
		DC.SetBrush(*wxTRANSPARENT_BRUSH);
		DC.DrawRectangle(GraphMargin, GraphMargin, GraphSize + 1, GraphSize + 1);
		DC.DrawLine(ToGraph(FVector2D(0.f, 0.f)), ToGraph(FVector2D(1.f, 1.f)));

		const wxColour Colors[NumChannels] = { wxColour(255,0,0), wxColour(0,255,0), wxColour(0,0,255), *wxWHITE };
		const INT Current = Channels->GetSelection();
		for (INT Channel = 0; Channel < NumChannels; ++Channel)
		{
			if (Channel != Current && !ShowAll->GetValue()) continue;
			DC.SetPen(wxPen(Colors[Channel], 1));
			const FCurvePoints& Points = GetCurve(Working, Channel);
			for (INT Index = 1; Index < Points.Num(); ++Index)
			{
				DC.DrawLine(ToGraph(Points(Index - 1)), ToGraph(Points(Index)));
			}
			if (Channel == Current)
			{
				for (INT Index = 0; Index < Points.Num(); ++Index)
				{
					const wxPoint Point = ToGraph(Points(Index));
					DC.DrawRectangle(Point.x - 2, Point.y - 2, 5, 5);
				}
			}
		}

		if (ShowInterpolants->GetValue())
		{
			constexpr INT Segments = ARRAY_COUNT(FCurveInfo::Ms) - 1;
			for (INT Channel = 0; Channel < 3; ++Channel)
			{
				DC.SetPen(wxPen(Colors[Channel], 1, wxDOT));
				for (INT Index = 0; Index < Segments; ++Index)
				{
					const FLOAT X0 = Index / FLOAT(Segments);
					const FLOAT X1 = (Index + 1) / FLOAT(Segments);
					const FLOAT M = Working.Ms[Index].Component(Channel);
					const FLOAT B = Working.Bs[Index].Component(Channel);
					DC.DrawLine(ToGraph(FVector2D(X0, M * X0 + B)), ToGraph(FVector2D(X1, M * X1 + B)));
				}
			}
		}
	}

	FCurveInfo& Data;
	FCurveInfo Original, Working;
	UProperty* Property;
	UObject* Object;
	wxPanel* Graph;
	wxRadioBox* Channels;
	wxCheckBox* Preview;
	wxCheckBox* ShowInterpolants;
	wxCheckBox* ShowAll;
	INT Dragged = INDEX_NONE;
	UBOOL bDragged = FALSE;
	UBOOL bAccepted = FALSE;
	UBOOL bPreviewApplied = FALSE;

	DECLARE_EVENT_TABLE();
};

BEGIN_EVENT_TABLE(WxPropertyCurveEditor, wxDialog)
	EVT_BUTTON(wxID_OK, WxPropertyCurveEditor::OnAccept)
	EVT_BUTTON(wxID_CANCEL, WxPropertyCurveEditor::OnCancel)
	EVT_BUTTON(ID_CurveRevert, WxPropertyCurveEditor::OnRevert)
	EVT_BUTTON(ID_CurveSave, WxPropertyCurveEditor::OnSave)
	EVT_BUTTON(ID_CurveLoad, WxPropertyCurveEditor::OnLoad)
	EVT_RADIOBOX(ID_CurveChannels, WxPropertyCurveEditor::OnOptions)
	EVT_CHECKBOX(ID_CurvePreview, WxPropertyCurveEditor::OnOptions)
	EVT_CHECKBOX(ID_CurveInterpolants, WxPropertyCurveEditor::OnOptions)
	EVT_CHECKBOX(ID_CurveShowAll, WxPropertyCurveEditor::OnOptions)
	EVT_CLOSE(WxPropertyCurveEditor::OnClose)
END_EVENT_TABLE()
}

wxDialog* OpenPropertyCurveEditor(wxWindow* Parent, FCurveInfo& Curves, UProperty* Property, UObject* Object)
{
	return new WxPropertyCurveEditor(Parent, Curves, Property, Object);
}
