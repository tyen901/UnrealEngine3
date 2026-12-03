/*=============================================================================
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "RetailPhysXAvailability.h"
#include "../Inc/CookPackagesOptions.h"

class UCookPackagesCommandlet : public UCommandlet
{
	DECLARE_CLASS_INTRINSIC(UCookPackagesCommandlet,UCommandlet,CLASS_Transient,Editor);

	void StaticConstructor();
	void CreateCustomEngine() override;
	INT Main(const FString& Params) override;
};

void UCookPackagesCommandlet::StaticConstructor()
{
	IsServer = IsClient = IsEditor = ShowErrorCount = TRUE;
	LogToConsole = FALSE;
}

void UCookPackagesCommandlet::CreateCustomEngine()
{
	if (UE3::RetailPhysics::IsSdkDisabledForBringup())
	{
		return;
	}

	UE3::RetailEditor::FCookPackagesOptions Options;
	Options.SelectPlatform(appCmdLine());
	GIsCooking = TRUE;
	GCookingTarget = Options.Platform;
	appSetCompatibilityLevel(FCompatibilityLevelInfo(5, 5, 5), FALSE);
}

INT UCookPackagesCommandlet::Main(const FString& Params)
{
	using UE3::RetailEditor::FCookPackagesOptions;

	if (UE3::RetailPhysics::IsSdkDisabledForBringup())
	{
		warnf(NAME_Error, TEXT("Retail package cooking requires PhysX; this Faithful bring-up build has it disabled."));
		return 1;
	}

	FCookPackagesOptions Options;
	if (!Options.SelectPlatform(*Params))
	{
		warnf(NAME_Error, TEXT("CookPackages requires a recognized PLATFORM."));
		return 1;
	}
	Options.ParseCommandLine(Params);

	if (Options.Platform != UE3::PLATFORM_Windows || !Options.GeneratesJobs())
	{
		warnf(NAME_Error, TEXT("Only PC distributed job generation is implemented; retail package cooking is unavailable."));
		return 1;
	}
	return Options.PrepareOutput(Params) == FCookPackagesOptions::EInitialization::GeneratedJobs ? 0 : 1;
}

IMPLEMENT_CLASS(UCookPackagesCommandlet)

namespace UE3::RetailEditor
{
UClass* StaticClassCookPackagesCommandlet()
{
	return UCookPackagesCommandlet::StaticClass();
}
}
