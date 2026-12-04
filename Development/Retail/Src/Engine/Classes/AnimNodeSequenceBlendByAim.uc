// Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.

class AnimNodeSequenceBlendByAim extends AnimNodeSequenceBlendBase
	native(Anim)
	hidecategories(Animations);

var() Vector2D Aim;
var() Vector2D HorizontalRange;
var() Vector2D VerticalRange;
var() Vector2D AngleOffset;
var() name AnimName_LU;
var() name AnimName_LC;
var() name AnimName_LD;
var() name AnimName_CU;
var() name AnimName_CC;
var() name AnimName_CD;
var() name AnimName_RU;
var() name AnimName_RC;
var() name AnimName_RD;

defaultproperties
{
	HorizontalRange=(X=-1,Y=1)
	VerticalRange=(X=-1,Y=1)
	Anims(0)=(Weight=1.0)
	Anims(1)=()
	Anims(2)=()
	Anims(3)=()
	Anims(4)=()
	Anims(5)=()
	Anims(6)=()
	Anims(7)=()
	Anims(8)=()
}
