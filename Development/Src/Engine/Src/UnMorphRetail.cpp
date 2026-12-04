/*=============================================================================
	UnMorphRetail.cpp: Retail morph graph, target selection and class registration.
=============================================================================*/

#include "EnginePrivate.h"
#include "EngineAnimClasses.h"
#if WITH_EDITOR
#include "UnLinkedObjDrawUtils.h"
#endif

IMPLEMENT_CLASS(UMorphNodeBase);
IMPLEMENT_CLASS(UMorphNodePose);
IMPLEMENT_CLASS(UMorphNodeWeightBase);
IMPLEMENT_CLASS(UMorphNodeWeight);
IMPLEMENT_CLASS(UMorphTarget);
IMPLEMENT_CLASS(UMorphTargetSet);
IMPLEMENT_CLASS(UMorphWeightSequence);

static_assert(sizeof(UMorphNodeBase) == 0x60);
static_assert(STRUCT_OFFSET(UMorphNodeBase, NodeName) == 0x3c);
static_assert(STRUCT_OFFSET(UMorphNodeBase, SkelComponent) == 0x48);
static_assert(sizeof(UMorphNodePose) == 0x70);
static_assert(STRUCT_OFFSET(UMorphNodePose, Target) == 0x60);
static_assert(STRUCT_OFFSET(UMorphNodePose, MorphName) == 0x64);
static_assert(sizeof(FMorphNodeConn) == 0x18);
static_assert(sizeof(UMorphNodeWeightBase) == 0x6c);
static_assert(STRUCT_OFFSET(UMorphNodeWeightBase, NodeConns) == 0x60);
static_assert(sizeof(UMorphNodeWeight) == 0x70);
static_assert(STRUCT_OFFSET(UMorphNodeWeight, NodeWeight) == 0x6c);
static_assert(sizeof(UMorphTarget) == 0x48);
static_assert(sizeof(FMorphTargetVertex) == 0x14);
static_assert(STRUCT_OFFSET(FMorphTargetVertex, SourceIdx) == 0x10);
static_assert(sizeof(FMorphTargetLODModel) == 0x10);
static_assert(sizeof(UMorphTargetSet) == 0x4c);
static_assert(STRUCT_OFFSET(UMorphTargetSet, Targets) == 0x3c);
static_assert(sizeof(UMorphWeightSequence) == 0x3c);

void UMorphNodeBase::InitMorphNode(USkeletalMeshComponent* InSkelComp)
{
	SkelComponent = InSkelComp;
}

void UMorphNodeBase::GetNodes(TArray<UMorphNodeBase*>& OutNodes)
{
	OutNodes.AddUniqueItem(this);
}

void UMorphNodePose::SetMorphTarget(FName MorphTargetName)
{
	MorphName = MorphTargetName;
	Target = NULL;
	if (MorphName != NAME_None && SkelComponent != NULL)
	{
		Target = SkelComponent->FindMorphTarget(MorphName);
	}
}

void UMorphNodePose::InitMorphNode(USkeletalMeshComponent* InSkelComp)
{
	Super::InitMorphNode(InSkelComp);
	SetMorphTarget(MorphName);
}

void UMorphNodePose::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	SetMorphTarget(MorphName);
	Super::PostEditChangeProperty(PropertyChangedEvent);
}

void UMorphNodePose::GetActiveMorphs(TArray<FActiveMorph>& OutMorphs)
{
	if (Target != NULL)
	{
		OutMorphs.AddItem(FActiveMorph(Target, Weight));
	}
}

void UMorphNodeWeightBase::GetNodes(TArray<UMorphNodeBase*>& OutNodes)
{
	Super::GetNodes(OutNodes);
	for (INT LinkIndex = 0; LinkIndex < NodeConns.Num(); ++LinkIndex)
	{
		FMorphNodeConn& Link = NodeConns(LinkIndex);
		for (INT ChildIndex = 0; ChildIndex < Link.ChildNodes.Num(); ++ChildIndex)
		{
			if (UMorphNodeBase* Child = Link.ChildNodes(ChildIndex))
			{
				Child->GetNodes(OutNodes);
			}
		}
	}
}

void UMorphNodeWeight::SetNodeWeight(FLOAT NewWeight)
{
	NodeWeight = NewWeight;
}

void UMorphNodeWeight::GetActiveMorphs(TArray<FActiveMorph>& OutMorphs)
{
	if (NodeWeight < 0.01f)
	{
		return;
	}

	FMorphNodeConn& Link = NodeConns(0);
	TArray<FActiveMorph> ChildMorphs;
	for (INT ChildIndex = 0; ChildIndex < Link.ChildNodes.Num(); ++ChildIndex)
	{
		if (UMorphNodeBase* Child = Link.ChildNodes(ChildIndex))
		{
			ChildMorphs.Empty();
			Child->GetActiveMorphs(ChildMorphs);
			for (INT MorphIndex = 0; MorphIndex < ChildMorphs.Num(); ++MorphIndex)
			{
				const FActiveMorph& Morph = ChildMorphs(MorphIndex);
				OutMorphs.AddItem(FActiveMorph(Morph.Target, Morph.Weight * NodeWeight));
			}
		}
	}
}

#if WITH_EDITOR
namespace
{
const FColor MorphConnColor(50, 50, 100);
const FColor MorphWeightColor(60, 60, 90);
const FColor Morph_DeprecatedBGColor(200, 0, 0);
const FColor Morph_SelectedColor(255, 255, 0);
}
FIntPoint UMorphNodeBase::GetConnectionLocation(INT ConnType, INT ConnIndex)
{
	if(ConnType == LOC_INPUT)
	{
		check(ConnIndex == 0);
		return FIntPoint( NodePosX - LO_CONNECTOR_LENGTH, OutDrawY );
	}

	return FIntPoint( 0, 0 );
}

FIntPoint UMorphNodeWeightBase::GetConnectionLocation(INT ConnType, INT ConnIndex)
{
	if(ConnType == LOC_INPUT)
	{
		check(ConnIndex == 0);
		return FIntPoint( NodePosX - LO_CONNECTOR_LENGTH, OutDrawY );
	}
	else if(ConnType == LOC_OUTPUT)
	{
		check( ConnIndex >= 0 && ConnIndex < NodeConns.Num() );
		return FIntPoint( NodePosX + DrawWidth + LO_CONNECTOR_LENGTH, NodeConns(ConnIndex).DrawY );
	}

	return FIntPoint( 0, 0 );
}

void UMorphNodeWeightBase::DrawMorphNode(FCanvas* Canvas, const TArray<UObject*>& SelectedNodes)
{
	// Construct the FLinkedObjDrawInfo for use the linked-obj drawing utils.
	FLinkedObjDrawInfo ObjInfo;

	// AnimTree's don't have an output connector on left
	ObjInfo.Inputs.AddItem( FLinkedObjConnInfo(TEXT("Out"), MorphConnColor ) );

	// Add output for each child.
	for(INT i=0; i<NodeConns.Num(); i++)
	{
		ObjInfo.Outputs.AddItem( FLinkedObjConnInfo(*NodeConns(i).ConnName.ToString(), MorphConnColor) );
	}

	ObjInfo.ObjObject = this;

	// Generate border color
	UBOOL bSelected = SelectedNodes.ContainsItem( this );
	const FColor& BorderColor = bSelected ? Morph_SelectedColor : FColor(0,0,0);

	// Generate name for node. User-give name if entered - otherwise just class name.
	FString NodeTitle;
	FString NodeDesc = GetClass()->GetDescription(); // Need to assign it here, so pointer isn't invalid by the time we draw it.
	if( NodeName != NAME_None )
	{
		NodeTitle = NodeName.ToString();
	}
	else
	{
		NodeTitle = NodeDesc;
	}

	// Use util to draw box with connectors etc.
	const FColor& BackGroundColor = (GetClass()->ClassFlags & CLASS_Deprecated) ? Morph_DeprecatedBGColor : MorphWeightColor;
	const FColor FontColor = FColor( 255, 255, 128 );
	FLinkedObjDrawUtils::DrawLinkedObj( Canvas, ObjInfo, *NodeTitle, NULL, FontColor, BorderColor, BackGroundColor, FIntPoint(NodePosX, NodePosY) );

	// Read back draw locations of connectors, so we can draw lines in the correct places.
	OutDrawY = ObjInfo.InputY(0);

	for(INT i=0; i<NodeConns.Num(); i++)
	{
		NodeConns(i).DrawY = ObjInfo.OutputY(i);
	}

	DrawWidth = ObjInfo.DrawWidth;
	DrawHeight = ObjInfo.DrawHeight;

	// If desired, draw a slider for this node.
	if( bDrawSlider )
	{
		const INT SliderDrawY = NodePosY + ObjInfo.DrawHeight;
		const FColor SliderBackGroundColor = (GetClass()->ClassFlags & CLASS_Deprecated) ? Morph_DeprecatedBGColor : FColor(140,140,140);
		FLinkedObjDrawUtils::DrawSlider(Canvas, FIntPoint(NodePosX, SliderDrawY), DrawWidth, BorderColor, SliderBackGroundColor, GetSliderPosition(), FString(TEXT("")), this, 0, FALSE);
	}

	// Iterate over each connector
	for(INT i=0; i<NodeConns.Num(); i++)
	{
		FMorphNodeConn& Conn = NodeConns(i);

		// Iterate over each link from this connector.
		for(INT j=0; j<Conn.ChildNodes.Num(); j++)
		{
			// If there is a child node, call GetNodes on it.
			UMorphNodeBase* ChildNode = Conn.ChildNodes(j);
			if( ChildNode )
			{
				const FIntPoint Start	= GetConnectionLocation(LOC_OUTPUT, i);
				const FIntPoint End		= ChildNode->GetConnectionLocation(LOC_INPUT, 0);
				const FColor& LineColor = ( bSelected || SelectedNodes.ContainsItem( ChildNode ) ) ? Morph_SelectedColor : MorphConnColor;

				// Curves
				{
					const FLOAT Tension		= Abs<INT>(Start.X - End.X);
					FLinkedObjDrawUtils::DrawSpline(Canvas, End, -Tension * FVector2D(1,0), Start, -Tension * FVector2D(1,0), LineColor, TRUE);
				}
			}
		}
	}
}

void UMorphNodePose::DrawMorphNode(FCanvas* Canvas, const TArray<UObject*>& SelectedNodes)
{
	FLinkedObjDrawInfo ObjInfo;

	ObjInfo.Inputs.AddItem( FLinkedObjConnInfo(TEXT("Out"), MorphConnColor ) );
	ObjInfo.ObjObject = this;

	UBOOL bSelected = SelectedNodes.ContainsItem( this );
	const FColor& BorderColor =  bSelected ? Morph_SelectedColor : FColor(0,0,0);
	const FColor FontColor = FColor( 255, 255, 128 );
	const FIntPoint Point(NodePosX, NodePosY);
	FLinkedObjDrawUtils::DrawLinkedObj( Canvas, ObjInfo, *MorphName.ToString(), NULL, FontColor, BorderColor, MorphConnColor, Point );

	DrawWidth = ObjInfo.DrawWidth;
	OutDrawY = ObjInfo.InputY(0);
}

FLOAT UMorphNodeWeight::GetSliderPosition()
{
	return NodeWeight;
}

void UMorphNodeWeight::HandleSliderMove(FLOAT NewSliderValue)
{
	NodeWeight = NewSliderValue;
}
#endif

FString UMorphWeightSequence::GetDesc()
{
	return FString();
}

UMorphTarget* UMorphTargetSet::FindMorphTarget(FName MorphTargetName)
{
	if (MorphTargetName != NAME_None)
	{
		for (INT Index = 0; Index < Targets.Num(); ++Index)
		{
			UMorphTarget* Target = Targets(Index);
			if (Target->GetFName() == MorphTargetName)
			{
				return Target;
			}
		}
	}
	return NULL;
}

FString UMorphTargetSet::GetDesc()
{
	return FString::Printf(TEXT("%d MorphTargets"), Targets.Num());
}

INT UMorphTargetSet::GetResourceSize()
{
	FArchiveCountMem CountBytes(this);
	INT Bytes = CountBytes.GetNum();
	for (INT Index = 0; Index < Targets.Num(); ++Index)
	{
		Bytes += Targets(Index)->GetResourceSize();
	}
	return Bytes;
}

namespace
{
const Native* FindMorphNodePoseNative(const TCHAR* Name)
{
	static const Native NativeFunction = static_cast<Native>(&UMorphNodePose::execSetMorphTarget);
	return appStrcmp(Name, TEXT("intUMorphNodePoseexecSetMorphTarget")) == 0 ? &NativeFunction : NULL;
}

const Native* FindMorphNodeWeightNative(const TCHAR* Name)
{
	static const Native NativeFunction = static_cast<Native>(&UMorphNodeWeight::execSetNodeWeight);
	return appStrcmp(Name, TEXT("intUMorphNodeWeightexecSetNodeWeight")) == 0 ? &NativeFunction : NULL;
}

const Native* FindMorphTargetSetNative(const TCHAR* Name)
{
	static const Native NativeFunction = static_cast<Native>(&UMorphTargetSet::execFindMorphTarget);
	return appStrcmp(Name, TEXT("intUMorphTargetSetexecFindMorphTarget")) == 0 ? &NativeFunction : NULL;
}
}

void InitializeRetailMorphNodePoseRegistrant(INT& Lookup)
{
	UMorphNodePose::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindMorphNodePoseNative);
}

void InitializeRetailMorphNodeWeightRegistrant(INT& Lookup)
{
	UMorphNodeWeight::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindMorphNodeWeightNative);
}

void InitializeRetailMorphTargetSetRegistrant(INT& Lookup)
{
	UMorphTargetSet::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindMorphTargetSetNative);
}

namespace UE3::RetailEngine
{
UClass* StaticClassMorphNodeBase()
{
	return UMorphNodeBase::StaticClass();
}

UClass* StaticClassMorphNodeWeightBase()
{
	return UMorphNodeWeightBase::StaticClass();
}

UClass* StaticClassMorphTarget()
{
	return UMorphTarget::StaticClass();
}

UClass* StaticClassMorphWeightSequence()
{
	return UMorphWeightSequence::StaticClass();
}
}
