#pragma once

class UUIScreenObject;
class wxWindow;

namespace UE3::RetailUnrealEd
{
class WxUIKismet;

class FUIKismetWindows
{
public:
	~FUIKismetWindows();
	void Open(wxWindow& Parent, UUIScreenObject& Widget);
	void CloseAll();
	void CloseForWidget(UUIScreenObject& Widget);
	void RefreshHierarchy();

private:
	friend class WxUIKismet;
	TArray<WxUIKismet*> Windows;
};
}
