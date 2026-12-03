#include "RetailEditorFrame.h"

static_assert(sizeof(FViewportConfig_Viewport) == 0x18);
static_assert(offsetof(FViewportConfig_Viewport, ShowFlags) == 0x08);
static_assert(offsetof(FViewportConfig_Viewport, bSetListenerPosition) == 0x14);
static_assert(sizeof(FViewportConfig_Template) == 0x74);
static_assert(offsetof(FViewportConfig_Template, ViewportTemplates) == 0x14);

namespace
{
constexpr QWORD DefaultBrushWireframeFlags = 0x16a617d913008b1eULL;
constexpr QWORD DefaultLitFlags = 0x16a63fd91300335eULL;

void SetViewport(FViewportConfig_Viewport& View, ELevelViewportType Type)
{
	View.bEnabled = TRUE;
	View.ViewportType = Type;
	View.ShowFlags = Type == LVT_Perspective ? DefaultLitFlags : DefaultBrushWireframeFlags;
	if (Type == LVT_Perspective)
	{
		View.bSetListenerPosition = TRUE;
	}
}
}

FViewportConfig_Viewport::FViewportConfig_Viewport()
	: ViewportType(LVT_Perspective)
	, ShowFlags(DefaultBrushWireframeFlags)
	, bEnabled(FALSE)
	, bSetListenerPosition(FALSE)
{
}

FViewportConfig_Viewport::~FViewportConfig_Viewport() = default;
FViewportConfig_Template::FViewportConfig_Template() = default;
FViewportConfig_Template::~FViewportConfig_Template() = default;

void FViewportConfig_Template::Set(EViewportConfig InViewportConfig)
{
	ViewportConfig = InViewportConfig;
	switch (ViewportConfig)
	{
	case VC_2_2_Split:
		Desc = LocalizeUnrealEd("2x2Split");
		SetViewport(ViewportTemplates[0], LVT_OrthoXY);
		SetViewport(ViewportTemplates[1], LVT_OrthoXZ);
		SetViewport(ViewportTemplates[2], LVT_OrthoYZ);
		SetViewport(ViewportTemplates[3], LVT_Perspective);
		break;
	case VC_1_2_Split:
		Desc = LocalizeUnrealEd("1x2Split");
		SetViewport(ViewportTemplates[0], LVT_Perspective);
		SetViewport(ViewportTemplates[1], LVT_OrthoXY);
		SetViewport(ViewportTemplates[2], LVT_OrthoXZ);
		break;
	case VC_1_1_SplitH:
	case VC_1_1_SplitV:
		Desc = ViewportConfig == VC_1_1_SplitH ? LocalizeUnrealEd("1x1SplitH") : LocalizeUnrealEd("1x1SplitV");
		SetViewport(ViewportTemplates[0], LVT_Perspective);
		SetViewport(ViewportTemplates[1], LVT_OrthoXY);
		break;
	default:
		check(0);
		break;
	}
}
