class UIObject extends UIScreenObject
	native(UserInterface)
	abstract
	placeable
	hidecategories(Object, UIRoot);

const FIRST_DEFAULT_DATABINDING_INDEX = 100;
const TOOLTIP_BINDING_INDEX = 100;
const CONTEXTMENU_BINDING_INDEX = 101;

var noimport WIDGET_ID WidgetID;
var(Presentation) editconst name WidgetTag;
var const duplicatetransient UIObject Owner;
var const duplicatetransient UIScene OwnerScene;
var UIStyleReference PrimaryStyle;
var(Focus) UINavigationData NavigationTargets;
var(Focus) int TabIndex;
var(Presentation) editconst UIDockingSet DockTargets;
var(Presentation) const transient editconst float RenderBounds[4];
var(Presentation) const transient editconst Vector2D RenderBoundsVertices[4];
var(Presentation) UIRotation Rotation;
var(Presentation) Vector RenderOffset;
var int PrivateFlags;
var(Data) UIDataStoreBinding ToolTip;
var(Data) editconst UIDataStoreBinding ContextMenuData;
var UIObject AnimationParent;
var transient Vector AnimationPosition;
var transient array<UIAnimation.UIAnimSeqRef> AnimStack;
var transient array<UIStyleResolver> StyleSubscribers;
var bool bEnableActiveCursorUpdates;
var const bool bSupportsPrimaryStyle;
var(Debug) bool bDebugShowBounds;
var(Debug) Color DebugBoundsColor;

delegate OnCreate(UIObject CreatedWidget, UIScreenObject CreatorContainer);

delegate OnValueChanged(UIObject Sender, int PlayerIndex);

delegate bool OnRefreshSubscriberValue(UIObject Sender, int BindingIndex);

delegate OnPressed(UIScreenObject EventObject, int PlayerIndex);

delegate OnPressRepeat(UIScreenObject EventObject, int PlayerIndex);

delegate OnPressRelease(UIScreenObject EventObject, int PlayerIndex);

delegate bool OnClicked(UIScreenObject EventObject, int PlayerIndex);

delegate OnDoubleClick(UIScreenObject EventObject, int PlayerIndex);

delegate bool OnQueryToolTip(UIObject Sender, out UIToolTip CustomToolTip);

delegate bool OnOpenContextMenu(UIObject Sender, int PlayerIndex, out UIContextMenu CustomContextMenu);

delegate bool OnCloseContextMenu(UIContextMenu ContextMenu, int PlayerIndex);

delegate OnContextMenuItemSelected(UIContextMenu ContextMenu, int PlayerIndex, int ItemIndex);

native final function SetDefaultDataBinding(string MarkupText, int BindingIndex);

native final function string GetDefaultDataBinding(int BindingIndex);

native final function bool ResolveDefaultDataBinding(int BindingIndex);

native final function GetDefaultDataStores(out array<UIDataStore> out_BoundDataStores);

native final function ClearDefaultDataBinding(int BindingIndex);

native function string GenerateSceneDataStoreMarkup(optional string Group);

native final function string GetToolTipValue();

native final function bool HasTransform(optional bool bIncludeParentTransforms);

native final function SetAnchorPosition(Vector NewAnchorPosition, optional EPositionEvalType InputType);

native final function RotateWidget(Rotator NewRotationAmount, optional bool bAccumulateRotation);

native final function UpdateRotationMatrix();

native final function Vector GetAnchorPosition(optional bool bRelativeToWidget, optional bool bPixelSpace);

native final function Matrix GenerateTransformMatrix(optional bool bIncludeParentTransforms);

native final function Matrix GetRotationMatrix(optional bool bIncludeParentRotations);

native function NotifyValueChanged(optional int PlayerIndex, optional int NotifyFlags);

native final function bool IsContainedBy(UIObject TestWidget);

native function bool SetDockTarget(EUIWidgetFace SourceFace, UIScreenObject Target, EUIWidgetFace TargetFace);

native function bool SetDockPadding(
	EUIWidgetFace SourceFace,
	float PaddingValue,
	optional EUIDockPaddingEvalType PaddingInputType,
	optional bool bModifyPaddingScaleType
);

native final function bool SetDockParameters(
	EUIWidgetFace SourceFace,
	UIScreenObject Target,
	EUIWidgetFace TargetFace,
	float PaddingValue,
	optional EUIDockPaddingEvalType PaddingInputType,
	optional bool bModifyPaddingScaleType
);

native final function bool IsDockedTo(
	const UIScreenObject TargetWidget,
	optional EUIWidgetFace SourceFace,
	optional EUIWidgetFace TargetFace
);

native final function bool SetNavigationTarget(EUIWidgetFace Face, UIObject NewNavTarget);

native final function bool SetForcedNavigationTarget(
	EUIWidgetFace Face,
	UIObject NavTarget,
	optional bool bIsNullOverride
);

native function bool CanAcceptFocus(optional int PlayerIndex);

native final function bool IsPrivateBehaviorSet(int Behavior);

native final function SetPrivateBehavior(int Behavior, bool Value, optional bool bRecurse);

native function SetActiveCursorUpdate(bool bShouldReceiveCursorUpdates);

native final function bool NeedsActiveCursorUpdates();

native final function GetPositionExtents(
	out float MinX,
	out float MaxX,
	out float MinY,
	out float MaxY,
	optional bool bIncludeRotation
);

native final function float GetPositionExtent(EUIWidgetFace Face, optional bool bIncludeRotation);

native final function AddStyleSubscriber(const out UIStyleResolver Subscriber);

native final function RemoveStyleSubscriber(const out UIStyleResolver Subscriber);

native final function int FindStyleSubscriberIndex(const out UIStyleResolver Subscriber);

native final function int FindStyleSubscriberIndexById(name StyleSubscriberId);

native final function bool SetWidgetStyleByName(name StyleResolverTagToSet, name StyleFriendlyName);

native function TickAnim(float DeltaTime);

final function UIScene GetScene()
{
	return OwnerScene;
}

final function UIObject GetOwner()
{
	return Owner;
}

function UIScreenObject GetParent()
{
	local UIScreenObject Result;

	Result = GetOwner();
	if (Result == None)
	{
		Result = GetScene();
	}
	return Result;
}

function LogRenderBounds(int Indent);

function OnSetDatastoreBinding(UIAction_SetDatastoreBinding Action)
{
	local UIDataStoreSubscriber Subscriber;

	Subscriber = UIDataStoreSubscriber(self);
	if (Subscriber != None)
	{
		Subscriber.SetDataStoreBinding(Action.NewMarkup, Action.BindingIndex);
	}
}

native function AnimSetOpacity(float NewOpacity);

native function AnimSetVisibility(bool bIsVisible);

native function AnimSetColor(LinearColor NewColor);

native function AnimSetPosition(Vector NewPosition);

native function AnimSetRelPosition(Vector NewPosition, Vector InitialPosition);

native function AnimSetRotation(Rotator NewRotation);

native function AnimSetScale(float NewScale);

native function AnimSetLeft(float NewLeft);

native function AnimSetTop(float NewTop);

native function AnimSetRight(float NewRight);

native function AnimSetBottom(float NewBottom);

event PlayUIAnimation(
	name AnimName,
	optional UIAnimationSeq AnimSeqTemplate,
	optional float PlaybackRate = 1.0,
	optional bool bLoop,
	optional float InitialPosition = 0.0
)
{
	local UIAnimationSeq TargetAnimSeq;
	local GameUISceneClient SClient;
	local int Idx;

	SClient = GetSceneClient();
	if (SClient == None)
	{
		return;
	}
	if (AnimName != 'None')
	{
		Idx = 0;
		while (Idx < AnimStack.Length)
		{
			if (AnimStack[Idx].SeqRef.SeqName == AnimName)
			{
				AnimStack[Idx].PlaybackRate = PlaybackRate;
				AnimStack[Idx].bIsPlaying = true;
				AnimStack[Idx].bIsLooping = bLoop;
				AnimStack[Idx].LoopCount = 0;
				AnimStack[Idx].AnimTime = (AnimStack[Idx].SeqRef.SeqDuration * InitialPosition);
				TickAnim(0.0);
				SClient.AnimSubscribe(self);
				return;
			}
			Idx++;
		}
	}
	if (AnimSeqTemplate != None)
	{
		TargetAnimSeq = AnimSeqTemplate;
	}
	else
	{
		TargetAnimSeq = SClient.AnimLookupSequence(AnimName);
	}
	if ((TargetAnimSeq != None) && (TargetAnimSeq.Tracks.Length > 0))
	{
		Idx = AnimStack.Length;
		AnimStack.Length = (AnimStack.Length + 1);
		AnimStack[Idx].SeqRef = TargetAnimSeq;
		AnimStack[Idx].PlaybackRate = PlaybackRate;
		AnimStack[Idx].bIsPlaying = true;
		AnimStack[Idx].bIsLooping = bLoop;
		AnimStack[Idx].LoopCount = 0;
		AnimStack[Idx].InitialRenderOffset = RenderOffset;
		AnimStack[Idx].InitialRotation = Rotation.Rotation;
		AnimStack[Idx].AnimTime = (TargetAnimSeq.SeqDuration * InitialPosition);
		TickAnim(0.0);
		SClient.AnimSubscribe(self);
	}
}

event StopUIAnimation(name AnimName, optional UIAnimationSeq AnimSeq, optional bool bFinalize)
{
	local int I;
	local int Idx;
	local int FIdx;
	local UIAnimationSeq Seq;
	local UIObject TargetWidget;

	Idx = 0;
	while (Idx < AnimStack.Length)
	{
		if (((AnimName != 'None') && (AnimStack[Idx].SeqRef.SeqName == AnimName)) || ((AnimSeq != None) && (AnimStack[Idx].SeqRef == AnimSeq)))
		{
			if (bFinalize)
			{
				Seq = AnimStack[Idx].SeqRef;
				I = 0;
				while (I < Seq.Tracks.Length)
				{
					FIdx = (Seq.Tracks[I].KeyFrames.Length - 1);
					if (Seq.Tracks[I].KeyFrames[FIdx].TimeMark < 1.0)
					{
						FIdx = 0;
					}
					if (Seq.Tracks[I].TargetWidget != None)
					{
						TargetWidget = Seq.Tracks[I].TargetWidget;
					}
					else
					{
						TargetWidget = self;
					}
					Seq.ApplyAnimation(TargetWidget, I, 1.0, FIdx, FIdx, AnimStack[Idx]);
					I++;
				}
			}
			UIAnimEnd(Idx);
		}
		Idx++;
	}
}

event ClearUIAnimation(name AnimName, optional UIAnimationSeq AnimSeq)
{
	local int Idx;

	Idx = 0;
	while (Idx < AnimStack.Length)
	{
		if (((AnimName != 'None') && (AnimStack[Idx].SeqRef.SeqName == AnimName)) || ((AnimSeq != None) && (AnimStack[Idx].SeqRef == AnimSeq)))
		{
			if (AnimStack[Idx].bIsPlaying)
			{
				StopUIAnimation('None', AnimStack[Idx].SeqRef, false);
			}
			AnimStack.Remove((Idx--), 1);
		}
		Idx++;
	}
}

event UIAnimEnd(int SeqIndex)
{
	local int I;
	local bool bRemove;

	if ((SeqIndex >= 0) && (SeqIndex < AnimStack.Length))
	{
		OnUIAnimEnd(self, SeqIndex, AnimStack[SeqIndex].SeqRef);
		GetScene().AnimEnd(self, SeqIndex, AnimStack[SeqIndex].SeqRef);
		AnimStack[SeqIndex].bIsPlaying = false;
		AnimStack[SeqIndex].bIsLooping = false;
		bRemove = true;
		I = 0;
		while (I < AnimStack.Length)
		{
			if (AnimStack[I].bIsPlaying)
			{
				bRemove = false;
				break;
			}
			I++;
		}
		if (bRemove)
		{
			GetSceneClient().AnimUnSubscribe(self);
		}
	}
}

delegate OnUIAnimEnd(UIObject AnimTarget, int AnimIndex, UIAnimationSeq AnimSeq);

defaultproperties
{
	PrimaryStyle=(DefaultStyleTag=DefaultComboStyle)
	TabIndex=-1
	ToolTip=(RequiredFieldType=DATATYPE_Property,BindingIndex=TOOLTIP_BINDING_INDEX)
	ContextMenuData=(RequiredFieldType=DATATYPE_Collection,BindingIndex=CONTEXTMENU_BINDING_INDEX)
	bSupportsPrimaryStyle=true
	DebugBoundsColor=(R=255,G=128,B=255,A=255)

	Begin Object Class=UIEvent_Initialized Name=WidgetInitializedEvent
		OutputLinks(0)=(LinkDesc="Output")
		ObjClassVersion=4
	End Object
	Begin Object Class=UIComp_Event Name=WidgetEventComponent
		DefaultEvents(0)=(EventTemplate=WidgetInitializedEvent)
	End Object
	EventProvider=WidgetEventComponent
}
