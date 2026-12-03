#pragma once

class UEditorPlayer : public ULocalPlayer
{
	DECLARE_CLASS_INTRINSIC(UEditorPlayer, ULocalPlayer, 0, Editor)
	virtual UBOOL Exec(const TCHAR* Cmd, FOutputDevice& Ar) override;
};
