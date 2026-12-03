#pragma once

class WxDragGridMenu : public wxMenu
{
public:
	WxDragGridMenu();
};

class WxRotationGridMenu : public wxMenu
{
public:
	WxRotationGridMenu();
};

class WxAutoSaveOptionsMenu : public wxMenu
{
public:
	WxAutoSaveOptionsMenu();
	void SelectInterval(INT Minutes);
};

class WxScaleGridMenu : public wxMenu
{
public:
	WxScaleGridMenu();
};
