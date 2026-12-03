#pragma once

class WxModeBar : public wxPanel
{
public:
	WxModeBar(wxWindow* Parent, wxWindowID Id);
	WxModeBar(wxWindow* Parent, wxWindowID Id, FString PanelName);
	virtual ~WxModeBar();

	INT SavedHeight;
	wxPanel* Panel;

	virtual void Refresh();
	virtual void SaveData();
	virtual void LoadData();

	DECLARE_EVENT_TABLE()
};
