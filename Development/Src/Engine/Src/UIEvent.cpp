#include "EnginePrivate.h"
#include "UIEvent.h"
#include "UISequence.h"

#if UE3_RETAIL_TD
IMPLEMENT_CLASS(UUIEvent)

UUIScreenObject* UUIEvent::GetOwner()
{
	UUISequence* UISequence = Cast<UUISequence>(ParentSequence);
	return UISequence ? UISequence->GetOwner() : NULL;
}

void UUIEvent::execGetOwner(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	*static_cast<UUIScreenObject**>(Result) = GetOwner();
}
#endif
