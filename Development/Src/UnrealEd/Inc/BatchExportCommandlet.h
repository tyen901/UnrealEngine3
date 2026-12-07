/*=============================================================================
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#pragma once

#if UE3_RETAIL_TD
BEGIN_COMMANDLET(BatchExport,Editor)
	void CreateCustomEngine() override;
#else
BEGIN_COMMANDLET(BatchExport,UnrealEd)
#endif
END_COMMANDLET
