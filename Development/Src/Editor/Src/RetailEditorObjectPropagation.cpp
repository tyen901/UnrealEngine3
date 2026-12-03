#include "../../UnrealEd/Inc/Editor.h"
#include "UnConsoleSupportContainer.h"

void UEditorEngine::SetObjectPropagationDestination(INT Destination)
{
	GConfig->SetInt(TEXT("ObjectPropagation"), TEXT("Destination"), Destination, GEditorIni);
	if (Destination == OPD_None)
	{
		FObjectPropagator::ClearPropagator();
		return;
	}

	FObjectPropagator::SetPropagator(RemotePropagator);
	if (Destination == OPD_LocalStandalone)
	{
		const DWORD Loopback = 0x7f000001;
		GObjectPropagator->AddTarget(INVALID_TARGETHANDLE, Loopback, TRUE);
		return;
	}

	FConsoleSupport* Platform = FConsoleSupportContainer::GetConsoleSupportContainer()->GetConsoleSupport(
		Destination - OPD_ConsoleStart);
	const UBOOL bIntelByteOrder = Platform->GetIntelByteOrder();
	GObjectPropagator->AddTarget(INVALID_TARGETHANDLE, Platform->GetIPAddress(INVALID_TARGETHANDLE), bIntelByteOrder);
}
