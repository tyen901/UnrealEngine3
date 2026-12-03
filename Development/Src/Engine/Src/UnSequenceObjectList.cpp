#include "EnginePrivate.h"
#include "EngineSequenceClassesProfile.h"

void USequence::RemoveObjects(const TArray<USequenceObject*>& InObjects)
{
	for(INT ObjIdx=0; ObjIdx<InObjects.Num(); ObjIdx++)
	{
		RemoveObject(InObjects(ObjIdx));
	}
}
