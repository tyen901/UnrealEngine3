#include "SequenceRemoteEvents.h"

namespace UE3::Engine
{
void SeqActActivateRemoteEvent::Activated(SequenceContext& Context)
{
    auto* Originator = World.GetWorldInfo();
    if (!Instigator)
        Instigator = Originator;

    auto* Root = ParentSequence;
    while (Root->ParentSequence)
        Root = Root->ParentSequence;
    std::vector<SequenceObject*> RemoteEvents;
    Root->FindSeqObjectsByClass(&SeqEventRemoteEvent::Class, RemoteEvents, true, World.IsGame());
    for (auto* Object : RemoteEvents)
    {
        auto& Event = static_cast<SeqEventRemoteEvent&>(*Object);
        if (Event.Enabled && Event.EventName == EventName)
            Event.CheckActivate(Originator, Instigator, Context);
    }
}
}
