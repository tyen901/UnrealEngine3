class DialogueManager extends Actor
	notplaceable
	hidecategories(Navigation);

function bool TriggerDialogueEvent(Class<SequenceEvent> InEventClass, Actor InInstigator, Actor InOriginator);

defaultproperties
{
	begin object name="Sprite" class=Engine.SpriteComponent
		HiddenGame=true
		AlwaysLoadOnClient=false
		AlwaysLoadOnServer=false
	end object
	Components(0)=Sprite
	TickGroup=TG_DuringAsyncWork
}
