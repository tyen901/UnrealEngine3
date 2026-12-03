class UIString extends UIRoot within UIScreenObject
	native(UserInterface)
	transient;

var transient Vector2D StringExtent;
var transient UICombinedStyleData StringStyleData;
var native transient array<Pointer> Nodes;

native function bool SetValue(string InputString, bool bIgnoreMarkup);
native function string GetValue(optional bool bReturnProcessedText);
native function GetAutoScaleValue(Vector2D BoundingRegionSize, Vector2D StringSize, out Vector2D out_AutoScalePercent);
native function bool ContainsMarkup();
