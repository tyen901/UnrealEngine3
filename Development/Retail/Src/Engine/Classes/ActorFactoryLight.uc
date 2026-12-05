class ActorFactoryLight extends ActorFactory
	native
	config(Editor)
	collapsecategories
	hidecategories(Object);

defaultproperties
{
	MenuName="Add Light (Point)"
	NewActorClass=class'Engine.PointLight'
}
