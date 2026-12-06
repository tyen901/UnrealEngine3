class KismetBindings extends Object
	native
	config(Editor);

struct native KismetKeyBind
{
	var config name Key;
	var config bool bControl;
	var config bool bShift;
	var config name SeqObjClassName;

	structdefaultproperties
	{
		Key="None"
		bControl=false
		bShift=false
		SeqObjClassName="None"
	}
};

struct native KismetCommentPreset
{
	var config name PresetName;
	var config int BorderWidth;
	var config Color BorderColor;
	var config bool bFilled;
	var config Color FillColor;

	structdefaultproperties
	{
		PresetName="None"
		BorderWidth=0
		BorderColor=(R=0,G=0,B=0,A=0)
		bFilled=false
		FillColor=(R=0,G=0,B=0,A=0)
	}
};

var config array<config KismetKeyBind> Bindings;
var config array<config KismetCommentPreset> CommentPresets;
