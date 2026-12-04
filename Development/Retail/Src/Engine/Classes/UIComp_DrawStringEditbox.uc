class UIComp_DrawStringEditbox extends UIComp_DrawString
	within UIEditBox
	native(UIPrivate)
	config(UI)
	editinlinenew;

struct native UIStringSelectionRegion
{
	var int SelectionStartCharIndex;
	var int SelectionEndCharIndex;
};

var transient string UserText;
var() UIStringCaretParameters StringCaret;
var transient UIStringSelectionRegion SelectionRegion;
var config LinearColor SelectionTextColor;
var config LinearColor SelectionBackgroundColor;
var native transient const pointer CaretNode;
var transient const int FirstCharacterPosition;
var transient const bool bRecalculateFirstCharacter;
var transient const float CaretOffset;

native final function bool SetUserText(string NewValue);
native final function int GetUserTextLength();
native final function bool SetSelectionRange(int StartIndex, int EndIndex);
native final function bool SetSelectionStart(int StartIndex);
native final function bool SetSelectionEnd(int EndIndex);
native final function bool ClearSelection();
native final function bool GetSelectionRange(out int out_StartIndex, out int out_EndIndex);
native final function string GetSelectedText();

defaultproperties
{
	StringCaret=(bDisplayCaret=false,CaretType=UIPEN_White,CaretWidth=1.0,CaretStyle=DefaultCaretStyle,CaretPosition=0,CaretMaterial=None)
	SelectionRegion=(SelectionStartCharIndex=-1,SelectionEndCharIndex=-1)
	SelectionTextColor=(R=1.0,G=1.0,B=1.0,A=1.0)
	SelectionBackgroundColor=(R=0.0,G=0.0,B=0.0,A=1.0)
	StringClass=class'UIEditboxString'
	TextStyleCustomization=(ClipMode=CLIP_Normal,ClipAlignment=UIALIGN_Right,bOverrideClipMode=true,bOverrideClipAlignment=true)
	StringStyle=(DefaultStyleTag=DefaultEditboxStyle)
}
