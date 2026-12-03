/*=============================================================================
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#pragma once

#if UE3_RETAIL_TD
BEGIN_COMMANDLET(AnalyzeScript,Editor)
#else
BEGIN_COMMANDLET(AnalyzeScript,UnrealEd)
#endif
	static UFunction* FindSuperFunction(UFunction* evilFunc);
END_COMMANDLET
