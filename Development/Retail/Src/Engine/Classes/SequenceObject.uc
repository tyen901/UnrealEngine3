class SequenceObject extends Object
	native(Sequence)
	abstract
	hidecategories(Object);

var const int ObjClassVersion;
var const int ObjInstanceVersion;
var const noimport Sequence ParentSequence;
var int ObjPosX;
var int ObjPosY;
var string ObjName;
var string ObjCategory;
var Color ObjColor;
var() string ObjComment;
var bool bDeletable;
var bool bDrawFirst;
var bool bDrawLast;
var() bool bOutputObjCommentToScreen;
var() bool bSuppressAutoComment;
var int DrawWidth;
var int DrawHeight;

native final function ScriptLog(string LogText, optional bool bWarning);

native final function WorldInfo GetWorldInfo();

event bool IsValidLevelSequenceObject()
{
	return true;
}

event bool IsValidUISequenceObject(optional UIScreenObject TargetObject)
{
	return false;
}

defaultproperties
{
	ObjClassVersion=1
	ObjName="Undefined"
	ObjColor=(B=255,G=255,R=255,A=255)
	bDeletable=True
	bSuppressAutoComment=True
}
