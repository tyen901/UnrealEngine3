class GameHUD extends HUD
	abstract
	transient
	native
	config(Game)
	hidecategories(Navigation);

enum EGameHUDColor
{
	GHD_WHITE,
	GHD_BLACK
};

var float TotalTitleDrawTime;
var float TotalTitleFadeTime;
var float TitleDrawStartTime;
var string ChapterTitleString;
var string ActTitleString;

function SetHUDDrawColor(GameHUD.EGameHUDColor eColor, optional byte Alpha = 255)
{
	switch(eColor)
	{
		case 0:
			Canvas.SetDrawColor(240, 240, 240, Alpha);
			break;
		case 1:
			Canvas.SetDrawColor(0, 0, 0, Alpha);
			break;
		default:
			break;
	}
}

simulated function StartDrawingChapterTitle(string ChapterName, string ActName, float TotalDrawTime, float TotalFadeTime)
{
	TotalTitleDrawTime = TotalDrawTime;
	TotalTitleFadeTime = TotalFadeTime;
	TitleDrawStartTime = WorldInfo.TimeSeconds;
	ChapterTitleString = ChapterName;
	ActTitleString = ActName;
}

simulated function StopDrawingChapterTitle()
{
	TotalTitleDrawTime = 0.0000000;
	TitleDrawStartTime = 0.0000000;
}
