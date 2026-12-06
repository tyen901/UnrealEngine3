class SkyLightToggleable extends SkyLight
	native
	placeable
	hidecategories(Navigation);

defaultproperties
{
	begin object name="SkyLightComponent0"
	end object
	LightComponent=SkyLightComponent0
	bStatic=false
	bHardAttach=true
	begin object name="Sprite"
	end object
	Components(0)=Sprite
	Components(1)=SkyLightComponent0
	TickGroup=TG_DuringAsyncWork
}
