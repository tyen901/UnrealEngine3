class Canvas extends Object
	native
	noexport
	transient;

struct native CanvasIcon
{
	var Texture2D Texture;
	var float U, V, UL, VL;
};

var Font Font;
var float OrgX, OrgY, ClipX, ClipY, CurX, CurY, CurYL;
var Color DrawColor;
var bool bCenter, bNoSmooth;
var const int SizeX, SizeY;
var const native Pointer Canvas, SceneView;
var Plane ColorModulate;
var Texture2D DefaultTexture;

native final function DrawTile(Texture2D Tex, float XL, float YL, float U, float V, float UL, float VL);

native final function DrawMaterialTile(
	MaterialInterface Mat,
	float XL,
	float YL,
	optional float U,
	optional float V,
	optional float UL = 1.0,
	optional float VL = 1.0
);

native final function DrawMaterialTileClipped(
	MaterialInterface Mat,
	float XL,
	float YL,
	optional float U,
	optional float V,
	optional float UL = 1.0,
	optional float VL = 1.0
);

native final function StrLen(coerce string String, out float XL, out float YL);

native final function TextSize(coerce string String, out float XL, out float YL);

native final function DrawText(coerce string Text, optional bool CR = true, optional float XScale = 1.0, optional float YScale = 1.0);

native final function DrawTextClipped(
	coerce string Text,
	optional bool bCheckHotKey = false,
	optional float XScale = 1.0,
	optional float YScale = 1.0
);

final function DrawTextRA(coerce string Text, optional bool CR)
{
	local float XL;
	local float YL;

	TextSize(Text, XL, YL);
	SetPos((CurX - XL), CurY);
	DrawText(Text, CR);
}

native(468) final function DrawTileClipped(Texture2D Tex, float XL, float YL, float U, float V, float UL, float VL);

native final function Vector Project(Vector Location);

native final function PushTranslationMatrix(Vector TranslationVector);

native final function PopTransform();

native final function DrawTileStretched(
	Texture2D Tex,
	float XL,
	float YL,
	float U,
	float V,
	float UL,
	float VL,
	LinearColor LColor,
	optional bool bStretchHorizontally = true,
	optional bool bStretchVertically = true,
	optional float ScalingFactor = 1.0
);

native final function DrawColorizedTile(
	Texture2D Tex,
	float XL,
	float YL,
	float U,
	float V,
	float UL,
	float VL,
	LinearColor LColor
);

event Reset(optional bool bKeepOrigin)
{
	Font = default.Font;
	if (!bKeepOrigin)
	{
		OrgX = default.OrgX;
		OrgY = default.OrgY;
	}
	CurX = default.CurX;
	CurY = default.CurY;
	DrawColor = default.DrawColor;
	CurYL = default.CurYL;
	bCenter = false;
	bNoSmooth = false;
}

native final function SetPos(float PosX, float PosY);

final function SetOrigin(float X, float Y)
{
	OrgX = X;
	OrgY = Y;
}

final function SetClip(float X, float Y)
{
	ClipX = X;
	ClipY = Y;
}

final function DrawTexture(Texture2D Tex, float Scale)
{
	if (Tex != None)
	{
		DrawTile(Tex, (float(Tex.SizeX) * Scale), (float(Tex.SizeY) * Scale), 0.0, 0.0, float(Tex.SizeX), float(Tex.SizeY));
	}
}

final function CanvasIcon MakeIcon(
	Texture2D Texture,
	optional float U,
	optional float V,
	optional float UL,
	optional float VL
)
{
	local CanvasIcon Icon;

	if (Texture != None)
	{
		Icon.Texture = Texture;
		Icon.U = U;
		Icon.V = V;
		Icon.UL = ((UL != 0.0) ? UL : float(Texture.SizeX));
		Icon.VL = ((VL != 0.0) ? VL : float(Texture.SizeY));
	}
	return Icon;
}

final function DrawIcon(CanvasIcon Icon, float X, float Y, optional float Scale)
{
	if (Icon.Texture != None)
	{
		if (Scale <= 0.0)
		{
			Scale = 1.0;
		}
		if (Icon.UL == 0.0)
		{
			Icon.UL = float(Icon.Texture.SizeX);
		}
		if (Icon.VL == 0.0)
		{
			Icon.VL = float(Icon.Texture.SizeY);
		}
		CurX = X;
		CurY = Y;
		DrawTile(Icon.Texture, (Icon.UL * Scale), (Icon.VL * Scale), Icon.U, Icon.V, Icon.UL, Icon.VL);
	}
}

final function DrawIconSection(
	CanvasIcon Icon,
	float X,
	float Y,
	float UStartPct,
	float VStartPct,
	float UEndPct,
	float VEndPct,
	optional float Scale
)
{
	if (Icon.Texture != None)
	{
		if (Scale <= 0.0)
		{
			Scale = 1.0;
		}
		if (Icon.UL == 0.0)
		{
			Icon.UL = float(Icon.Texture.SizeX);
		}
		if (Icon.VL == 0.0)
		{
			Icon.VL = float(Icon.Texture.SizeY);
		}
		CurX = (X + ((UStartPct * Icon.UL) * Scale));
		CurY = (Y + ((VStartPct * Icon.VL) * Scale));
		DrawTile(Icon.Texture, ((Icon.UL * UEndPct) * Scale), ((Icon.VL * VEndPct) * Scale), (Icon.U + (UStartPct * Icon.UL)), (Icon.V + (VStartPct * Icon.VL)), (Icon.UL * UEndPct), (Icon.VL * VEndPct));
	}
}

final function DrawRect(float RectX, float RectY, optional Texture2D Tex = DefaultTexture)
{
	DrawTile(Tex, RectX, RectY, 0.0, 0.0, float(Tex.SizeX), float(Tex.SizeY));
}

final simulated function DrawBox(float Width, float Height)
{
	local int X;
	local int Y;

	X = int(CurX);
	Y = int(CurY);
	SetPos(float(X), float(Y));
	DrawRect(2.0, Height);
	SetPos(((float(X) + Width) - 2.0), float(Y));
	DrawRect(2.0, Height);
	SetPos(float((X + 2)), float(Y));
	DrawRect((Width - 4.0), 2.0);
	SetPos(float((X + 2)), ((float(Y) + Height) - 2.0));
	DrawRect((Width - 4.0), 2.0);
	SetPos(float(X), float(Y));
}

native final function SetDrawColor(byte R, byte G, byte B, optional byte A = 255);

native final function DrawRotatedTile(
	Texture2D Tex,
	Rotator Rotation,
	float XL,
	float YL,
	float U,
	float V,
	float UL,
	float VL,
	optional float AnchorX = 0.5,
	optional float AnchorY = 0.5
);

native final function DrawRotatedMaterialTile(
	MaterialInterface Mat,
	Rotator Rotation,
	float XL,
	float YL,
	optional float U,
	optional float V,
	optional float UL = 0.0,
	optional float VL = 0.0,
	optional float AnchorX = 0.5,
	optional float AnchorY = 0.5
);

native final function Draw2DLine(float X1, float Y1, float X2, float Y2, Color LineColor);

native final function DrawTextureLine(
	Vector StartPoint,
	Vector EndPoint,
	float Perc,
	float Width,
	Color LineColor,
	Texture2D LineTexture,
	float U,
	float V,
	float UL,
	float VL
);

native final function DrawTextureDoubleLine(
	Vector StartPoint,
	Vector EndPoint,
	float Perc,
	float Spacing,
	float Width,
	Color LineColor,
	Color AltLineColor,
	Texture2D Tex,
	float U,
	float V,
	float UL,
	float VL
);

defaultproperties
{
	Font=Font'EngineFonts.SmallFont'
	DrawColor=(R=127,G=127,B=127,A=255)
	ColorModulate=(X=1,Y=1,Z=1,W=1)
	DefaultTexture=Texture2D'EngineResources.WhiteSquareTexture'
}
