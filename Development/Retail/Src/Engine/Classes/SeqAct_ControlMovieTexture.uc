class SeqAct_ControlMovieTexture extends SequenceAction
	hidecategories(Object);

var() TextureMovie MovieTexture;

event Activated()
{
	if(MovieTexture != none)
	{
		if(InputLinks[0].bHasImpulse)
		{
			MovieTexture.Play();
		}
		else
		{
			if(InputLinks[1].bHasImpulse)
			{
				MovieTexture.Stop();
			}
			else
			{
				if(InputLinks[2].bHasImpulse)
				{
					MovieTexture.Pause();
				}
			}
		}
	}
}

defaultproperties
{
	bCallHandler=false
	InputLinks(0)=(LinkDesc="Play",bHasImpulse=false,bDisabled=false,bDisabledPIE=false,LinkedOp=none,DrawY=0,bHidden=false,ActivateDelay=0.0000000)
	InputLinks(1)=(LinkDesc="Stop",bHasImpulse=false,bDisabled=false,bDisabledPIE=false,LinkedOp=none,DrawY=0,bHidden=false,ActivateDelay=0.0000000)
	InputLinks(2)=(LinkDesc="Pause",bHasImpulse=false,bDisabled=false,bDisabledPIE=false,LinkedOp=none,DrawY=0,bHidden=false,ActivateDelay=0.0000000)
	VariableLinks=none
	ObjName="Control Movie Texture"
	ObjCategory="Cinematic"
}
