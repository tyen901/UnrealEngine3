class GamePlayerController extends PlayerController
	abstract
	native
	config(Game)
	hidecategories(Navigation);

native function GetChapterStrings(int eChapter, out string ChapterName, out string ActName);

simulated function DisplayChapterTitle(int DisplayChapter, float TotalDisplayTime, float TotalFadeTime)
{
	ClientDisplayChapterTitle(DisplayChapter, TotalDisplayTime, TotalFadeTime);
}

reliable client simulated function ClientDisplayChapterTitle(int DisplayChapter, float TotalDisplayTime, float TotalFadeTime)
{
	local string ChapterName, ActName;

	if(myHUD != none)
	{
		GetChapterStrings(DisplayChapter, ChapterName, ActName);
		GameHUD(myHUD).StartDrawingChapterTitle(ChapterName, ActName, TotalDisplayTime, TotalFadeTime);
	}
}

defaultproperties
{
	begin object name="CollisionCylinder"
	end object
	CylinderComponent=CollisionCylinder
	begin object name="Sprite"
	end object
	Components(0)=Sprite
	Components(1)=CollisionCylinder
	CollisionComponent=CollisionCylinder
}
