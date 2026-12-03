/*=============================================================================
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#pragma once

#include "BrushBuilder.h"

namespace UE3::RetailEditor
{
class UCubeBuilder : public UBrushBuilder
{
public:
	FLOAT X;
	FLOAT Y;
	FLOAT Z;
	FLOAT WallThickness;
	FName GroupName;
	BITFIELD Hollow:1;
	BITFIELD Tessellated:1;
	SCRIPT_ALIGN;

	DECLARE_CLASS(UCubeBuilder,UBrushBuilder,0,Editor)
	NO_DEFAULT_CONSTRUCTOR(UCubeBuilder)
	static const TCHAR* StaticConfigName() { return TEXT("Engine"); }
};
}
