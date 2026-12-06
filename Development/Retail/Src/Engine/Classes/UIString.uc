class UIString extends UIRoot within UIScreenObject
	native(UserInterface)
	transient;

var native transient array<Pointer> Nodes;
var transient UICombinedStyleData StringStyleData;
var transient Vector2D StringExtent;

native final function bool SetValue(string InputString, bool bIgnoreMarkup);
native final function string GetValue(optional bool bReturnProcessedText);
native final function GetAutoScaleValue(Vector2D BoundingRegionSize, Vector2D StringSize, out Vector2D out_AutoScalePercent);
native final function bool ContainsMarkup();
