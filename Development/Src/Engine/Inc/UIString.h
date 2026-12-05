#pragma once

#if UE3_RETAIL_TD
#include "UITexture.h"

#define ENABLE_DECLARECLASS_MACRO 1
#include "UnObjBas.h"
#undef ENABLE_DECLARECLASS_MACRO

class UUIDataStore;
class UUIState;
class UUIEditBox;
struct FUIProviderFieldValue;

struct FUIStringNode
{
	explicit FUIStringNode(const FString& InSourceText);
	virtual ~FUIStringNode();
	virtual const TCHAR* GetText(UBOOL bProcessed) const;
	virtual void ApplyStyle(const FUICombinedStyleData& Style);
	virtual void CalculateExtent(FLOAT LineHeight, FLOAT ViewportHeight);
	virtual void AddReferencedObjects(FArchive& Ar);
	virtual void Render(FCanvas* Canvas, const FRenderParameters& Parameters) const;
	virtual UBOOL IsText() const { return FALSE; }
	virtual const FUICombinedStyleData* GetTextStyle() const { return NULL; }
	virtual UBOOL IsNestedMarkupParent() const { return FALSE; }
	virtual UBOOL IsFormattedNodeParent() const { return FALSE; }

	UUIDataStore* NodeDataStore;
	FUIStringNode* ParentNode;
	FString SourceText;
	FVector2D Extent;
	FVector2D Scaling;
	BITFIELD bForceWrap:1;
};

struct FUIStringNode_Text : FUIStringNode
{
	using FUIStringNode::FUIStringNode;
	FString RenderedText;
	FUICombinedStyleData NodeStyleParameters;

	const TCHAR* GetText(UBOOL bProcessed) const override;
	UBOOL IsText() const override { return TRUE; }
	void ApplyStyle(const FUICombinedStyleData& Style) override;
	void CalculateExtent(FLOAT LineHeight, FLOAT ViewportHeight) override;
	void AddReferencedObjects(FArchive& Ar) override;
	const FUICombinedStyleData* GetTextStyle() const override { return &NodeStyleParameters; }
	void Render(FCanvas* Canvas, const FRenderParameters& Parameters) const override;
};

struct FUIStringNode_NestedMarkupParent : FUIStringNode
{
	using FUIStringNode::FUIStringNode;
	UBOOL IsNestedMarkupParent() const override { return TRUE; }
};

struct FUIStringNode_FormattedNodeParent : FUIStringNode_Text
{
	explicit FUIStringNode_FormattedNodeParent(const FUIStringNode_Text& Source)
		: FUIStringNode_Text(Source)
	{
		Extent = FVector2D(0.f, 0.f);
	}
	void Render(FCanvas* Canvas, const FRenderParameters& Parameters) const override;
	UBOOL IsFormattedNodeParent() const override { return TRUE; }
};

struct FUIStringNode_Image : FUIStringNode
{
	using FUIStringNode::FUIStringNode;
	FVector2D ForcedExtent;
	FTextureCoordinates AtlasCoords;
	UUITexture* Image;

	void ApplyStyle(const FUICombinedStyleData& Style) override;
	void CalculateExtent(FLOAT LineHeight, FLOAT ViewportHeight) override;
	void AddReferencedObjects(FArchive& Ar) override;
	void Render(FCanvas* Canvas, const FRenderParameters& Parameters) const override;
};

struct FUIStringNodeModifier
{
	FUIStringNodeModifier(const FUICombinedStyleData& InStyle, UUIState* InState)
		: CurrentStyle(InStyle), CurrentState(InState), BaseStyle(InStyle)
	{
	}

	void PushFont(UFont* Font);
	void PopFont();

	FUICombinedStyleData CurrentStyle;
	UUIState* CurrentState;

private:
	FUICombinedStyleData BaseStyle;
	TArray<UFont*> FontStack;
};

class UUIString : public UUIRoot
{
public:
	TArrayNoInit<FUIStringNode*> Nodes;
	FUICombinedStyleData StringStyleData;
	FVector2D StringExtent;

	void Serialize(FArchive& Ar) override;
	void FinishDestroy() override;
	virtual UBOOL SetValue(const FString& Value, UBOOL bIgnoreMarkup);
	virtual UUIState* GetCurrentMenuState() const;
	virtual UBOOL GetViewportSize(FVector2D& OutSize) const;
	void SetValueFromProvider(const FString& Source, const FUIProviderFieldValue& Value);
	FString GetValue(UBOOL bProcessed) const;
	UBOOL SetStringStyle(const FUICombinedStyleData& Style);
	void Render(FCanvas* Canvas, const FRenderParameters& Parameters) const;
	void GetResolvedDataStores(TArray<UUIDataStore*>& OutBoundDataStores) const;
	FLOAT GetDominantLineHeight(FLOAT ViewportHeight) const;
	void ResetFormatting();
	virtual void FormatString(FRenderParameters& Parameters, UBOOL bIgnoreMarkup);
	static FUIStringNode* CreateStringNode(const FString& Source, const FUIProviderFieldValue& Value);
	void GetAutoScaleValue(const FVector2D& Bounds, const FVector2D& StringSize, FVector2D& OutScale) const;
	UBOOL ContainsMarkup() const;
	DECLARE_FUNCTION(execSetValue);
	DECLARE_FUNCTION(execGetValue);
	DECLARE_FUNCTION(execGetAutoScaleValue);
	DECLARE_FUNCTION(execContainsMarkup);

	DECLARE_CLASS(UUIString, UUIRoot, CLASS_Transient, Engine)
	DECLARE_WITHIN(UUIScreenObject)

private:
	void ClearNodes();
	UUIDataStore* FindDataStore(const FString& Tag) const;
	UBOOL ParseString(const FString& InValue, UBOOL bIgnoreMarkup,
		TArray<FUIStringNode*>& OutNodes, FUIStringNodeModifier& Modifier);
	void ApplyStyleToNodes();
};

class UUIEditboxString : public UUIString
{
public:
	UBOOL SetValue(const FString& Value, UBOOL bIgnoreMarkup) override;
	void FormatString(FRenderParameters& Parameters, UBOOL bIgnoreMarkup) override;

	DECLARE_CLASS(UUIEditboxString, UUIString, CLASS_Transient, Engine)
	DECLARE_WITHIN(UUIEditBox)
};

class UUIListString : public UUIString
{
public:
	DECLARE_CLASS(UUIListString, UUIString, CLASS_Transient, Engine)
};
#endif
