class ScoreBoard extends HUD;

var bool bDisplayMessages;

function DrawHUD()
{
	UpdateGRI();
	UpdateScoreBoard();
}

function bool UpdateGRI()
{
	if (WorldInfo.GRI == None)
	{
		return false;
	}
	WorldInfo.GRI.SortPRIArray();
	return true;
}

function UpdateScoreBoard();

function ChangeState(bool bIsVisible);
