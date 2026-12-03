#include "XWindow.h"
#include <wx/checklst.h>
#include "Editor.h"
#include "Utils.h"
#include "DlgColladaResource.h"

class wxWindow* GetEditorFrame(void);

namespace UnCollada
{
namespace
{
class WxDlgCOLLADAResourceList : public wxDialog
{
public:
    WxDlgCOLLADAResourceList(wxWindow* Parent, const std::vector<FMeshChoice>& Choices)
        : wxDialog(Parent, wxID_ANY, wxT("COLLADA"), wxDefaultPosition, wxDefaultSize,
            wxDEFAULT_DIALOG_STYLE | wxRESIZE_BORDER)
    {
        wxBoxSizer* LayoutSizer = new wxBoxSizer(wxVERTICAL);
        SetSizer(LayoutSizer);

        Resources = new wxCheckListBox(this, wxID_ANY);
        Resources->Freeze();
        for (auto Choice = Choices.rbegin(); Choice != Choices.rend(); ++Choice)
        {
            Resources->Append(wxString(Choice->EntityName.c_str()));
        }
        Resources->Thaw();
        LayoutSizer->Add(Resources, wxSizerFlags(1).Expand().Border());

        wxBoxSizer* SelectionSizer = new wxBoxSizer(wxHORIZONTAL);
        wxButton* SelectAll = new wxButton(this, wxID_ANY, *LocalizeUnrealEd("SelectAll"));
        wxButton* SelectNone = new wxButton(this, wxID_ANY, *LocalizeUnrealEd("SelectNone"));
        SelectionSizer->Add(SelectAll, wxSizerFlags().Border());
        SelectionSizer->Add(SelectNone, wxSizerFlags().Border());
        LayoutSizer->Add(SelectionSizer, wxSizerFlags().Expand());
        LayoutSizer->Add(CreateStdDialogButtonSizer(wxOK | wxCANCEL), wxSizerFlags().Expand().Border());

        Connect(SelectAll->GetId(), wxEVT_COMMAND_BUTTON_CLICKED,
            wxCommandEventHandler(WxDlgCOLLADAResourceList::OnSelectAll));
        Connect(SelectNone->GetId(), wxEVT_COMMAND_BUTTON_CLICKED,
            wxCommandEventHandler(WxDlgCOLLADAResourceList::OnSelectNone));

        FWindowUtil::LoadPosSize(TEXT("DlgCOLLADAResourceList"), this);
        wxRect Placement = GetRect();
        Placement.SetWidth(300);
        Placement.SetHeight(500);
        SetSize(Placement, wxSIZE_AUTO);
        Layout();
    }

    ~WxDlgCOLLADAResourceList()
    {
        FWindowUtil::SavePosSize(TEXT("DlgCOLLADAResourceList"), this);
    }

    void ReadCheckedResources(std::vector<std::wstring>& Selected) const
    {
        for (unsigned Index = 0; Index < Resources->GetCount(); ++Index)
        {
            if (Resources->IsChecked(Index))
            {
                Selected.emplace_back(Resources->GetString(Index).c_str());
            }
        }
    }

private:
    void OnSelectAll(wxCommandEvent&)
    {
        SetAllChecks(true);
    }

    void OnSelectNone(wxCommandEvent&)
    {
        SetAllChecks(false);
    }

    void SetAllChecks(bool Checked)
    {
        Resources->Freeze();
        for (unsigned Index = 0; Index < Resources->GetCount(); ++Index)
        {
            Resources->Check(Index, Checked);
        }
        Resources->Thaw();
    }

    wxCheckListBox* Resources;
};
}

bool ChooseImportResources(const std::vector<FMeshChoice>& Choices, std::vector<std::wstring>& Selected)
{
    Selected.clear();
    if (Choices.empty())
    {
        return false;
    }

    WxDlgCOLLADAResourceList Dialog(GetEditorFrame(), Choices);
    if (Dialog.ShowModal() != wxID_OK)
    {
        return false;
    }
    Dialog.ReadCheckedResources(Selected);
    return !Selected.empty();
}
}
