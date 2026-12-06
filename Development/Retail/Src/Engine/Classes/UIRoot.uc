class UIRoot extends Object
	native(UserInterface)
	hidecategories(Object, UIRoot)
	abstract
	dependson(WorldInfo);

const DEFAULT_SIZE_X = 1024;
const DEFAULT_SIZE_Y = 768;
const SCENE_DATASTORE_TAG = 'SceneData';
const MAX_SUPPORTED_GAMEPADS = 4;

enum EScreenInputMode
{
	INPUTMODE_None,
	INPUTMODE_Locked,
	INPUTMODE_MatchingOnly,
	INPUTMODE_ActiveOnly,
	INPUTMODE_Free,
	INPUTMODE_Simultaneous
};

enum ESplitscreenRenderMode
{
	SPLITRENDER_Fullscreen,
	SPLITRENDER_PlayerOwner
};

enum EUIDockPaddingEvalType
{
	UIPADDINGEVAL_Pixels,
	UIPADDINGEVAL_PercentTarget,
	UIPADDINGEVAL_PercentOwner,
	UIPADDINGEVAL_PercentScene,
	UIPADDINGEVAL_PercentViewport
};

enum ERotationAnchor
{
	RA_Absolute,
	RA_Center,
	RA_PivotLeft,
	RA_PivotRight,
	RA_PivotTop,
	RA_PivotBottom,
	RA_UpperLeft,
	RA_UpperRight,
	RA_LowerLeft,
	RA_LowerRight
};

enum EMaterialAdjustmentType
{
	ADJUST_None,
	ADJUST_Normal,
	ADJUST_Justified,
	ADJUST_Bound,
	ADJUST_Stretch
};

enum EPositionEvalType
{
	EVALPOS_None,
	EVALPOS_PixelViewport,
	EVALPOS_PixelScene,
	EVALPOS_PixelOwner,
	EVALPOS_PercentageViewport,
	EVALPOS_PercentageOwner,
	EVALPOS_PercentageScene
};

enum EUIAutoSizeConstraintType
{
	UIAUTOSIZEREGION_Minimum,
	UIAUTOSIZEREGION_Maximum
};

enum EUIAspectRatioConstraint
{
	UIASPECTRATIO_AdjustNone,
	UIASPECTRATIO_AdjustWidth,
	UIASPECTRATIO_AdjustHeight
};

enum EUIExtentEvalType
{
	UIEXTENTEVAL_Pixels,
	UIEXTENTEVAL_PercentSelf,
	UIEXTENTEVAL_PercentOwner,
	UIEXTENTEVAL_PercentScene,
	UIEXTENTEVAL_PercentViewport
};

enum EUIDefaultPenColor
{
	UIPEN_White,
	UIPEN_Black,
	UIPEN_Grey
};

enum ETextClipMode
{
	CLIP_None,
	CLIP_Normal,
	CLIP_Ellipsis,
	CLIP_Wrap
};

enum ETextAutoScaleMode
{
	UIAUTOSCALE_None,
	UIAUTOSCALE_Normal,
	UIAUTOSCALE_Justified,
	UIAUTOSCALE_ResolutionBased
};

enum EUIAlignment
{
	UIALIGN_Left,
	UIALIGN_Center,
	UIALIGN_Right,
	UIALIGN_Default
};

enum EUIOrientation
{
	UIORIENT_Horizontal,
	UIORIENT_Vertical
};

enum EColumnHeaderState
{
	COLUMNHEADER_Normal,
	COLUMNHEADER_PrimarySort,
	COLUMNHEADER_SecondarySort
};

enum EUIWidgetFace
{
	UIFACE_Left,
	UIFACE_Top,
	UIFACE_Right,
	UIFACE_Bottom
};

enum ENavigationLinkType
{
	NAVLINK_Automatic,
	NAVLINK_Manual
};

enum EUIDataProviderFieldType
{
	DATATYPE_Property,
	DATATYPE_Provider,
	DATATYPE_RangeProperty,
	DATATYPE_Collection,
	DATATYPE_ProviderCollection
};

struct native UIStringCaretParameters
{
	var() bool bDisplayCaret;
	var() EUIDefaultPenColor CaretType;
	var() float CaretWidth;
	var() name CaretStyle;
	var transient int CaretPosition;
	var transient MaterialInterface CaretMaterial;

	structdefaultproperties
	{
		bDisplayCaret=false
		CaretType=UIPEN_White
		CaretWidth=1.0
		CaretStyle=DefaultCaretStyle
		CaretPosition=0
		CaretMaterial=None
	}
};

struct native atomic WIDGET_ID extends Guid
{
};

struct native atomic STYLE_ID extends Guid
{
};

struct native UIRangeData
{
	var(Range) float CurrentValue;
	var(Range) float MinValue;
	var(Range) float MaxValue;
	var(Range) float NudgeValue;
	var(Range) bool bIntRange;
};

struct native UIProviderScriptFieldValue
{
	var const name PropertyTag;
	var EUIDataProviderFieldType PropertyType;
	var string StringValue;
	var Surface ImageValue;
	var array<int> ArrayValue;
	var UIRangeData RangeValue;
};

struct native UIProviderFieldValue extends UIProviderScriptFieldValue
{
	var native const transient Pointer CustomStringNode;
};

struct native UIStyleReference
{
	var name DefaultStyleTag;
	var const class<UIStyle_Data> RequiredStyleClass;
	var const STYLE_ID AssignedStyleID;
	var const transient UIStyle ResolvedStyle;
};

struct native UIScreenValue
{
	var() float Value;
	var() EPositionEvalType ScaleType;
	var() EUIOrientation Orientation;

	structdefaultproperties
	{
		Value=0.0
		ScaleType=EVALPOS_PixelViewport
		Orientation=UIORIENT_Horizontal
	}
};

struct native UIScreenValue_Extent
{
	var() float Value;
	var() EUIExtentEvalType ScaleType;
	var() EUIOrientation Orientation;

	structdefaultproperties
	{
		ScaleType=UIEXTENTEVAL_Pixels
		Orientation=UIORIENT_Horizontal
	}
};

struct native UIScreenValue_Position
{
	var() float Value[2];
	var() EPositionEvalType ScaleType[2];

	structdefaultproperties
	{
		ScaleType(0)=EVALPOS_PixelOwner
		ScaleType(1)=EVALPOS_PixelOwner
	}
};

struct native UIScreenValue_Bounds
{
	var() editconst float Value[4];
	var() editconst EPositionEvalType ScaleType[4];
	var transient byte bInvalidated[4];
	var() EUIAspectRatioConstraint AspectRatioMode;

	structdefaultproperties
	{
		Value(2)=1.0
		Value(3)=1.0
		ScaleType(0)=EVALPOS_PercentageOwner
		ScaleType(1)=EVALPOS_PercentageOwner
		ScaleType(2)=EVALPOS_PercentageOwner
		ScaleType(3)=EVALPOS_PercentageOwner
		bInvalidated(0)=1
		bInvalidated(1)=1
		bInvalidated(2)=1
		bInvalidated(3)=1
		AspectRatioMode=UIASPECTRATIO_AdjustNone
	}
};

struct native transient PlayerInteractionData
{
	var UIObject FocusedControl;
	var UIObject LastFocusedControl;
};

struct native UIFocusPropagationData
{
	var() const transient editconst UIObject FirstFocusTarget;
	var() const transient editconst UIObject LastFocusTarget;
	var() const transient editconst UIObject NextFocusTarget;
	var() const transient editconst UIObject PrevFocusTarget;
	var transient bool bPendingReceiveFocus;
};

struct native UIAnchorPosition extends UIScreenValue_Position
{
	var() float ZDepth;
};

struct native UIScreenValue_DockPadding
{
	var() editconst float PaddingValue[4];
	var() editconst EUIDockPaddingEvalType PaddingScaleType[4];
};

struct native UINavigationData
{
	var() transient editconst UIObject NavigationTarget[4];
	var() editconst UIObject ForcedNavigationTarget[4];
	var() byte bNullOverride[4];
};

struct native UIDockingSet
{
	var const UIObject OwnerWidget;
	var() editconst UIObject TargetWidget[4];
	var() editconst UIScreenValue_DockPadding DockPadding;
	var() bool bLockWidthWhenDocked;
	var() bool bLockHeightWhenDocked;
	var() editconst EUIWidgetFace TargetFace[4];
	var transient byte bResolved[4];
	var transient byte bLinking[4];

	structdefaultproperties
	{
		TargetFace(0)=UIFACE_MAX
		TargetFace(1)=UIFACE_MAX
		TargetFace(2)=UIFACE_MAX
		TargetFace(3)=UIFACE_MAX
	}
};

struct native UIDockingNode
{
	var() UIObject Widget;
	var() EUIWidgetFace Face;

	structdefaultproperties
	{
		Face=UIFACE_Left
	}
};

struct native UIRotation
{
	var() Rotator Rotation;
	var transient Matrix TransformMatrix;
	var() UIAnchorPosition AnchorPosition;
	var() ERotationAnchor AnchorType;

	structdefaultproperties
	{
		TransformMatrix=(XPlane=(X=1.0),YPlane=(Y=1.0),ZPlane=(Z=1.0),WPlane=(W=1.0))
		AnchorType=RA_Center
	}
};

struct native UIDataStoreBinding
{
	var const transient UIDataStoreSubscriber Subscriber;
	var() const editconst EUIDataProviderFieldType RequiredFieldType;
	var() const string MarkupString;
	var const transient int BindingIndex;
	var const transient name DataStoreName;
	var const transient name DataStoreField;
	var const transient UIDataStore ResolvedDataStore;

	structdefaultproperties
	{
		RequiredFieldType=DATATYPE_MAX
		BindingIndex=-1
	}
};

struct native ScreenPositionRange extends UIScreenValue_Position
{
	structdefaultproperties
	{
		ScaleType(0)=EVALPOS_None
		ScaleType(1)=EVALPOS_None
	}
};

struct native UIScreenValue_AutoSizeRegion
{
	var() float Value[2];
	var() EUIExtentEvalType EvalType[2];
};

struct native transient InputEventParameters
{
	var const transient int PlayerIndex;
	var const transient int ControllerId;
	var const transient name InputKeyName;
	var const transient EInputEvent EventType;
	var const transient float InputDelta;
	var const transient float DeltaTime;
	var const transient bool bAltPressed;
	var const transient bool bCtrlPressed;
	var const transient bool bShiftPressed;
};

struct native transient SubscribedInputEventParameters extends InputEventParameters
{
	var const transient name InputAliasName;
};

struct native UIAxisEmulationDefinition
{
	var name AxisInputKey;
	var name AdjacentAxisInputKey;
	var bool bEmulateButtonPress;
	var name InputKeyToEmulate[2];
};

struct native export RawInputKeyEventData
{
	var name InputKeyName;
	var byte ModifierKeyFlags;
};

struct native export UIInputActionAlias
{
	var name InputAliasName;
	var array<RawInputKeyEventData> LinkedInputKeys;
};

struct native export transient UIInputAliasValue
{
	var byte ModifierFlagMask;
	var name InputAliasName;
};

struct native export UIInputAliasMap
{
	var const native transient MultiMap_Mirror InputAliasLookupTable{TMultiMap<FName,FUIInputAliasValue>};
};

struct native export UIInputAliasStateMap
{
	var string StateClassName;
	var class<UIState> State;
	var array<UIInputActionAlias> StateInputAliases;
};

struct native UIInputAliasClassMap
{
	var string WidgetClassName;
	var class<UIScreenObject> WidgetClass;
	var array<UIInputAliasStateMap> WidgetStates;
	var const native transient map{UClass*,FUIInputAliasMap} StateLookupTable;
	var const native transient map{UClass*,TArray<FUIInputAliasStateMap*>} StateReverseLookupTable;
};

struct native transient InputEventSubscription
{
	var name KeyName;
	var array<UIScreenObject> Subscribers;
};

struct native DefaultEventSpecification
{
	var UIEvent EventTemplate;
	var class<UIState> EventState;
};

struct native InputKeyAction
{
	var() name InputKeyName;
	var() EInputEvent InputKeyState;
	var() array<SequenceAction> ActionsToExecute;

	structdefaultproperties
	{
		InputKeyState=IE_Released
	}
};

struct native StateInputKeyAction extends InputKeyAction
{
	var() class<UIState> Scope;

	structdefaultproperties
	{
		Scope=class'UIState_Enabled'
		InputKeyState=IE_Pressed
	}
};

struct native UITextAttributes
{
	var() bool Bold, Italic, Underline, Shadow, Strikethrough;
};

struct native UIImageAdjustmentData
{
	var() ScreenPositionRange ProtectedRegion;
	var() EMaterialAdjustmentType AdjustmentType;
	var() EUIAlignment Alignment;

	structdefaultproperties
	{
		ProtectedRegion=(ScaleType(0)=EVALPOS_PixelOwner,ScaleType(1)=EVALPOS_PixelOwner)
		AdjustmentType=ADJUST_Normal
	}
};

enum EUIListElementState
{
	ELEMENT_Normal,
	ELEMENT_Active,
	ELEMENT_Selected,
	ELEMENT_UnderCursor
};

struct native TextureCoordinates
{
	var() float U, V, UL, VL;
};

struct native transient UIStyleSubscriberReference
{
	var init name SubscriberId;
	var init UIStyleResolver Subscriber;
};

struct native transient StyleReferenceId
{
	var init name StyleReferenceTag;
	var init Property StyleProperty;
};

struct native transient RenderParameters
{
	var init float DrawX, DrawY, DrawXL, DrawYL;
	var init Vector2D Scaling;
	var init Font DrawFont;
	var init EUIAlignment TextAlignment[EUIOrientation];
	var init Vector2D ImageExtent;
	var init TextureCoordinates DrawCoords;
	var init Vector2D SpacingAdjust;
	var init float ViewportHeight;
	var init bool bForcePixelAlignment, bForceRenderColor;
	var init LinearColor ForcedColor;

	structdefaultproperties
	{
		TextAlignment[0]=UIALIGN_Left
		TextAlignment[1]=UIALIGN_Left
		ForcedColor=(A=1.0)
	}
};

struct native UIStyleOverride
{
	var() LinearColor DrawColor;
	var() float Opacity;
	var() float Padding[2];
	var bool bOverrideDrawColor, bOverrideOpacity, bOverridePadding;

	structdefaultproperties
	{
		DrawColor=(R=1,G=1,B=1,A=1)
		Opacity=1
	}
};

struct native UIImageStyleOverride extends UIStyleOverride
{
	var() TextureCoordinates Coordinates;
	var() UIImageAdjustmentData Formatting[2];
	var bool bOverrideCoordinates, bOverrideFormatting;
};

struct native TextAutoScaleValue
{
	var() float MinScale;
	var() ETextAutoScaleMode AutoScaleMode;

	structdefaultproperties
	{
		MinScale=0.6
	}
};

struct native UITextStyleOverride extends UIStyleOverride
{
	var() Font DrawFont;
	var() UITextAttributes TextAttributes;
	var() EUIAlignment TextAlignment[2];
	var() ETextClipMode ClipMode;
	var() EUIAlignment ClipAlignment;
	var() TextAutoScaleValue AutoScaling;
	var() float DrawScale[2], SpacingAdjust[2];
	var bool bOverrideDrawFont, bOverrideAttributes, bOverrideAlignment;
	var bool bOverrideClipMode, bOverrideClipAlignment, bOverrideAutoScale, bOverrideScale, bOverrideSpacingAdjust;

	structdefaultproperties
	{
		DrawColor=(R=0,G=0,B=0,A=0)
		Opacity=0
		DrawScale[0]=1
		DrawScale[1]=1
	}
};

struct native AutoSizePadding
{
	var() float Value[2];
	var() EUIExtentEvalType EvalType[2];
};

struct native AutoSizeData
{
	var() UIScreenValue_AutoSizeRegion Extent;
	var() AutoSizePadding Padding;
	var() bool bAutoSizeEnabled;
};

struct native UIRenderingSubregion
{
	var() UIScreenValue_Extent ClampRegionSize;
	var() UIScreenValue_Extent ClampRegionOffset;
	var() EUIAlignment ClampRegionAlignment;
	var() bool bSubregionEnabled;

	structdefaultproperties
	{
		ClampRegionSize=(Value=1,ScaleType=UIEXTENTEVAL_PercentSelf)
		ClampRegionOffset=(ScaleType=UIEXTENTEVAL_PercentSelf)
		ClampRegionAlignment=UIALIGN_Default
	}
};

struct native transient UICombinedStyleData
{
	var init LinearColor TextColor, ImageColor;
	var init float TextPadding[2], ImagePadding[2];
	var init Font DrawFont;
	var init Surface FallbackImage;
	var init TextureCoordinates AtlasCoords;
	var init UITextAttributes TextAttributes;
	var init EUIAlignment TextAlignment[2];
	var init ETextClipMode TextClipMode;
	var init EUIAlignment TextClipAlignment;
	var init UIImageAdjustmentData AdjustmentType[2];
	var init TextAutoScaleValue TextAutoScaling;
	var init Vector2D TextScale, TextSpacingAdjust;
	var const init bool bInitialized;

	structdefaultproperties
	{
		TextColor=(A=1.0)
		ImageColor=(A=1.0)
		TextScale=(X=1.0,Y=1.0)
	}
};

struct native transient UIStringNodeModifier
{
	struct native transient ModifierData
	{
		var init const transient UIStyle_Data Style;
		var init const transient array<Font> InlineFontStack;
	};

	var init const transient UICombinedStyleData CustomStyleData;
	var init const transient UICombinedStyleData BaseStyleData;
	var init private const transient array<ModifierData> ModifierStack;
	var init private const transient UIState CurrentMenuState;
};

struct native transient UIStringNode
{
	var init native const noexport transient Pointer VfTable;
	var init const transient UIDataStore NodeDataStore;
	var init native const transient Pointer ParentNode;
	var() init string SourceText;
	var() init Vector2D Extent;
	var() init Vector2D Scaling;
	var init bool bForceWrap;

	structdefaultproperties
	{
		Scaling=(X=1.0,Y=1.0)
	}
};

struct native transient UIStringNode_Text extends UIStringNode
{
	var() init string RenderedText;
	var init UICombinedStyleData NodeStyleParameters;

	structdefaultproperties
	{
		Scaling=(X=0.0,Y=0.0)
	}
};

struct native transient UIStringNode_Image extends UIStringNode
{
	var() init Vector2D ForcedExtent;
	var() init TextureCoordinates TexCoords;
	var() init UITexture RenderedImage;

	structdefaultproperties
	{
		Scaling=(X=0.0,Y=0.0)
	}
};

struct native transient UIStringNode_NestedMarkupParent extends UIStringNode
{
	structdefaultproperties
	{
		Scaling=(X=0.0,Y=0.0)
	}
};

struct native transient UIStringNode_FormattedNodeParent extends UIStringNode_Text
{
	structdefaultproperties
	{
		NodeStyleParameters=(TextColor=(A=0.0),ImageColor=(A=0.0),AdjustmentType=(ProtectedRegion=(ScaleType[0]=EVALPOS_None,ScaleType[1]=EVALPOS_None),AdjustmentType=ADJUST_None),AdjustmentType[1]=(ProtectedRegion=(ScaleType[0]=EVALPOS_None,ScaleType[1]=EVALPOS_None),AdjustmentType=ADJUST_None),TextAutoScaling=(MinScale=0.0),TextScale=(X=0.0,Y=0.0))
	}
};

struct native transient WrappedStringElement
{
	var init string Value;
	var init Vector2D LineExtent;
};

struct native export UIMouseCursor
{
	var() name CursorStyle;
	var() UITexture Cursor;
};

static final function bool IsConsole(optional WorldInfo.EConsoleType ConsoleType=CONSOLE_Any)
{
	return class'WorldInfo'.static.IsConsoleBuild(ConsoleType);
}

native static final function UIInteraction GetCurrentUIController();
native static final function GameUISceneClient GetSceneClient();
native static final function EUIOrientation GetFaceOrientation(EUIWidgetFace Face);
native static final function bool GetCursorPosition(out int CursorX, out int CursorY, optional const UIScene Scene);
native static final function bool GetCursorSize(out float CursorXL, out float CursorYL);
native static final function SetMouseCaptureOverride(bool bCaptureMouse);
native static final function Matrix GetPrimitiveTransform(UIObject Widget, optional bool bIncludeAnchorPosition, optional bool bIncudeRotation, optional bool bIncludeScale);
native static final function bool SetDataStoreFieldValue(string InDataStoreMarkup, const out UIProviderFieldValue InFieldValue, optional UIScene OwnerScene, optional LocalPlayer OwnerPlayer);

static function bool SetDataStoreStringValue(string InDataStoreMarkup, string InStringValue, optional UIScene OwnerScene, optional LocalPlayer OwnerPlayer)
{
	local UIProviderFieldValue FieldValue;

	FieldValue.StringValue = InStringValue;
	FieldValue.PropertyType = DATATYPE_Property;
	return SetDataStoreFieldValue(InDataStoreMarkup, FieldValue, OwnerScene, OwnerPlayer);
}

native static final function bool GetDataStoreFieldValue(string InDataStoreMarkup, out UIProviderFieldValue OutFieldValue, optional UIScene OwnerScene, optional LocalPlayer OwnerPlayer);

static function bool GetDataStoreStringValue(string InDataStoreMarkup, out string OutStringValue, optional UIScene OwnerScene=None, optional LocalPlayer OwnerPlayer=None)
{
	local UIProviderFieldValue FieldValue;
	local bool Result;

	if (GetDataStoreFieldValue(InDataStoreMarkup, FieldValue, OwnerScene, OwnerPlayer))
	{
		OutStringValue = FieldValue.StringValue;
		Result = true;
	}
	return Result;
}

static final function string ConvertWidgetIDToString(UIObject SourceWidget)
{
	local string Result;

	if (SourceWidget != None)
	{
		Result = ToHex(SourceWidget.WidgetID.A) $ ToHex(SourceWidget.WidgetID.B) $
			ToHex(SourceWidget.WidgetID.C) $ ToHex(SourceWidget.WidgetID.D);
	}
	return Result;
}
