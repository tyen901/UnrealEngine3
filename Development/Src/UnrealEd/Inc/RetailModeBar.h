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
	virtual void SaveData() {}
	virtual void LoadData() {}

	DECLARE_EVENT_TABLE()
};

class WxModeBarDefault : public WxModeBar
{
public:
	WxModeBarDefault(wxWindow* Parent, wxWindowID Id);
	~WxModeBarDefault() override;

	DECLARE_EVENT_TABLE()
};

class WxModeBarTexture : public WxModeBar
{
public:
	WxModeBarTexture(wxWindow* Parent, wxWindowID Id);
	~WxModeBarTexture() override;

	DECLARE_EVENT_TABLE()
};

#if UE3_RETAIL_TD
class WxModeBarInterpEdit : public WxModeBar
{
public:
	WxModeBarInterpEdit(wxWindow* Parent, wxWindowID Id);
	~WxModeBarInterpEdit() override;
};
#endif
