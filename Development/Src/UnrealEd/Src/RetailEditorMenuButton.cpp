#include "RetailEditorFrame.h"
#include "RetailEditorResourceIds.h"

namespace Retail = UE3::RetailUnrealEd;

BEGIN_EVENT_TABLE(WxMenuButton, wxBitmapButton)
	EVT_COMMAND_RANGE(Retail::IDPB_DROPDOWN_START, Retail::IDPB_DROPDOWN_END,
		wxEVT_COMMAND_BUTTON_CLICKED, WxMenuButton::OnClick)
END_EVENT_TABLE()

WxMenuButton::WxMenuButton()
	: Menu(NULL)
{
}

WxMenuButton::WxMenuButton(wxWindow* Parent, wxWindowID Id, WxBitmap* Bitmap, wxMenu* Popup,
	const wxPoint& Position, const wxSize& Size)
	: wxBitmapButton(Parent, Id, *Bitmap, Position, Size), Menu(Popup)
{
}

void WxMenuButton::Create(wxWindow* Parent, wxWindowID Id, WxBitmap* Bitmap, wxMenu* Popup,
	const wxPoint& Position, const wxSize& Size)
{
	wxBitmapButton::Create(Parent, Id, *Bitmap, Position, Size);
	Menu = Popup;
}

void WxMenuButton::OnClick(wxCommandEvent&)
{
	PopupMenu(Menu, 0, GetRect().GetHeight());
}
