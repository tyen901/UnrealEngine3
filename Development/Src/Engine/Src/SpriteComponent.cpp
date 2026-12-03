/*=============================================================================
	SpriteComponent.cpp: USpriteComponent implementation.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "LevelUtils.h"

#if UE3_RETAIL_NATIVE_LOOKUP
static_assert(sizeof(USpriteComponent) == 0x1d0);
static_assert(offsetof(USpriteComponent, Sprite) == 0x1bc);
static_assert(offsetof(USpriteComponent, ScreenSize) == 0x1c4);
#endif

IMPLEMENT_CLASS(USpriteComponent);

/** Represents a sprite to the scene manager. */
class FSpriteSceneProxy : public FPrimitiveSceneProxy
{
public:

	/** Initialization constructor. */
	FSpriteSceneProxy(const USpriteComponent* InComponent):
		FPrimitiveSceneProxy(InComponent),
		ScreenSize(InComponent->ScreenSize),
#if !UE3_RETAIL_NATIVE_LOOKUP
		U(InComponent->U),	
		V(InComponent->V),
#endif
		Color(255,255,255),
		LevelColor(255,255,255),
		PropertyColor(255,255,255),
		bIsScreenSizeScaled(InComponent->bIsScreenSizeScaled)
	{
#if WITH_EDITORONLY_DATA && !UE3_RETAIL_NATIVE_LOOKUP
		// Extract the sprite category from the component if in the editor
		if ( GIsEditor )
		{
			SpriteCategoryIndex = GEngine->GetSpriteCategoryIndex( InComponent->SpriteCategoryName );
		}
#endif // if WITH_EDITORONLY_DATA

		// Calculate the scale factor for the sprite.
		FLOAT Scale = InComponent->Scale;
		if(InComponent->GetOwner())
		{
			Scale *= InComponent->GetOwner()->DrawScale;
		}

		if(InComponent->Sprite)
		{
#if UE3_RETAIL_NATIVE_LOOKUP
			Texture = InComponent->Sprite->Resource;
			SizeX = Scale * InComponent->Sprite->GetSurfaceWidth();
			SizeY = Scale * InComponent->Sprite->GetSurfaceHeight();
#else
			Texture = InComponent->Sprite;
			// Set UL and VL to the size of the texture if they are set to 0.0, otherwise use the given value
			UL = InComponent->UL == 0.0f ? InComponent->Sprite->GetSurfaceWidth() : InComponent->UL;
			VL = InComponent->VL == 0.0f ? InComponent->Sprite->GetSurfaceHeight() : InComponent->VL;
			SizeX = Scale * UL;
			SizeY = Scale * VL;
#endif
		}
		else
		{
			Texture = NULL;
#if UE3_RETAIL_NATIVE_LOOKUP
			SizeX = SizeY = 0;
#else
			SizeX = SizeY = UL = VL = 0;
#endif
		}

        AActor* Owner = InComponent->GetOwner();
		if (Owner)
		{
			// If the owner of this sprite component is an ALight, tint the sprite
			// to match the lights color.  
			// Note: If the actor is a light it ignores the EditorIconColor var and uses the color of the light instead.
			ALight* Light = Cast<ALight>( Owner );
			if( Light )
			{
				if( Light->LightComponent )
				{
					Color = Light->LightComponent->LightColor.ReinterpretAsLinear();
					Color.A = 255;
				}
			}
#if WITH_EDITORONLY_DATA && !UE3_RETAIL_NATIVE_LOOKUP
			else if (GIsEditor)
			{
				// The sprite should be tinted whatever the owners icon color is set to.
				Color = Owner->EditorIconColor;
				// Ensure sprite is not transparent.
				Color.A = 255;
			}
#endif // WITH_EDITORONLY_DATA

#if UE3_RETAIL_NATIVE_LOOKUP
			const UBOOL bOwnerSelected = Owner->IsSelected();
			if (bOwnerSelected)
				Color = FColor(128, 230, 128);
			if (Owner->bLockLocation)
				Color = FColor(255, 0, 0);
#else
			//save off override states
			bIsActorLocked = Owner->bLockLocation;
#endif

			// Level colorization
			ULevel* Level = Owner->GetLevel();
			ULevelStreaming* LevelStreaming = FLevelUtils::FindStreamingLevel( Level );
			if ( LevelStreaming )
			{
				// Selection takes priority over level coloration.
#if UE3_RETAIL_NATIVE_LOOKUP
				LevelColor = bOwnerSelected ? Color : LevelStreaming->DrawColor;
#else
				LevelColor = LevelStreaming->DrawColor;
#endif
			}
		}

		GEngine->GetPropertyColorationColor( (UObject*)InComponent, PropertyColor );
	}

	// FPrimitiveSceneProxy interface.
	
	/** 
	 * Draw the scene proxy as a dynamic element
	 *
	 * @param	PDI - draw interface to render to
	 * @param	View - current view
	 * @param	DPGIndex - current depth priority 
	 * @param	Flags - optional set of flags from EDrawDynamicElementFlags
	 */
	virtual void DrawDynamicElements(FPrimitiveDrawInterface* PDI,const FSceneView* View,UINT DPGIndex,DWORD Flags)
	{
#if UE3_RETAIL_NATIVE_LOOKUP
		const FTexture* TextureResource = Texture;
#else
		FTexture* TextureResource = Texture != NULL ? Texture->Resource : NULL;
#endif
		// Determine the DPG the primitive should be drawn in for this view.
		if ((GetViewRelevance(View).GetDPG(DPGIndex) == TRUE) && TextureResource)
		{
			// Calculate the view-dependent scaling factor.
			FLOAT ViewedSizeX = SizeX;
			FLOAT ViewedSizeY = SizeY;
			if (bIsScreenSizeScaled && (View->ProjectionMatrix.M[3][3] != 1.0f))
			{
				const FLOAT ZoomFactor	= Min<FLOAT>(View->ProjectionMatrix.M[0][0], View->ProjectionMatrix.M[1][1]);
				const FLOAT Radius		= View->WorldToScreen(Origin).W * (ScreenSize / ZoomFactor);
				if (Radius < 1.0f)
				{
					ViewedSizeX *= Radius;
					ViewedSizeY *= Radius;
				}
			}

#if UE3_RETAIL_NATIVE_LOOKUP
			const FColor& SpriteColor = (View->Family->ShowFlags & SHOW_LevelColoration) ? LevelColor :
				((View->Family->ShowFlags & SHOW_PropertyColoration) ? PropertyColor : Color);
#else
			FColor ColorToUse = Color;

			// Override the colors for special situations
			if ( bSelected )
			{
				ColorToUse = FColor(128,230,128);
			}
			else if( bHovered )
			{
				ColorToUse = FColor( 220, 255, 220 );
			}

			// Sprites of locked actors draw in red.
			if (bIsActorLocked)
			{
				ColorToUse = FColor(255,0,0);
			}
			FColor LevelColorToUse = bSelected ? ColorToUse : LevelColor;

			const FColor& SpriteColor = (View->Family->ShowFlags & SHOW_LevelColoration) ? LevelColorToUse :
											( (View->Family->ShowFlags & SHOW_PropertyColoration) ? PropertyColor : ColorToUse );
#endif

			PDI->DrawSprite(
				Origin,
				ViewedSizeX,
				ViewedSizeY,
				TextureResource,
				SpriteColor,
				DPGIndex,
#if UE3_RETAIL_NATIVE_LOOKUP
				0.0f, TextureResource->GetSizeX(), 0.0f, TextureResource->GetSizeY()
#else
				U,UL,V,VL
#endif
				);
		}
	}
	virtual FPrimitiveViewRelevance GetViewRelevance(const FSceneView* View)
	{
		UBOOL bVisible = (View->Family->ShowFlags & SHOW_Sprites) ? TRUE : FALSE;
#if !CONSOLE && !UE3_RETAIL_NATIVE_LOOKUP
		if ( GIsEditor && bVisible && SpriteCategoryIndex != INDEX_NONE && SpriteCategoryIndex < View->SpriteCategoryVisibility.Num() )
		{
			bVisible = View->SpriteCategoryVisibility( SpriteCategoryIndex );
		}
#endif
		FPrimitiveViewRelevance Result;
		Result.bDynamicRelevance = IsShown(View);
		Result.SetDPG(GetDepthPriorityGroup(View),bVisible);
		if (IsShadowCast(View))
		{
			Result.bShadowRelevance = TRUE;
		}
		return Result;
	}
	virtual void OnTransformChanged()
	{
		Origin = LocalToWorld.GetOrigin();
	}
	virtual DWORD GetMemoryFootprint( void ) const { return( sizeof( *this ) + GetAllocatedSize() ); }
	DWORD GetAllocatedSize( void ) const { return( FPrimitiveSceneProxy::GetAllocatedSize() ); }

private:
	FVector Origin;
	FLOAT SizeX;
	FLOAT SizeY;
	const FLOAT ScreenSize;
#if UE3_RETAIL_NATIVE_LOOKUP
	const FTexture* Texture;
#else
	const UTexture2D* Texture;
	const FLOAT U;
	FLOAT UL;
	const FLOAT V;
	FLOAT VL;
#endif
	FColor Color;
	FColor LevelColor;
	FColor PropertyColor;
	const BITFIELD bIsScreenSizeScaled : 1;
#if !UE3_RETAIL_NATIVE_LOOKUP
	BITFIELD bIsActorLocked : 1;
#endif
#if !CONSOLE && !UE3_RETAIL_NATIVE_LOOKUP
	INT SpriteCategoryIndex;
#endif // #if !CONSOLE && !UE3_RETAIL_NATIVE_LOOKUP
};

FPrimitiveSceneProxy* USpriteComponent::CreateSceneProxy()
{
	return new FSpriteSceneProxy(this);
}

void USpriteComponent::UpdateBounds()
{
	const FLOAT NewScale = (Owner ? Owner->DrawScale : 1.0f) * (Sprite ? (FLOAT)Max(Sprite->SizeX,Sprite->SizeY) : 1.0f);
	Bounds = FBoxSphereBounds(GetOrigin(),FVector(NewScale,NewScale,NewScale),appSqrt(3.0f * Square(NewScale)));
}

/** Change the sprite texture used by this component */
void USpriteComponent::SetSprite(UTexture2D* NewSprite)
{
	FComponentReattachContext ReattachContext(this);
	Sprite = NewSprite;
}

#if !UE3_RETAIL_NATIVE_LOOKUP
/** Change the sprite's UVs */
void USpriteComponent::SetUV(INT NewU, INT NewUL, INT NewV, INT NewVL)
{
	FComponentReattachContext ReattachContext(this);
	U = NewU;
	UL = NewUL;
	V = NewV;
	VL = NewVL;
}

/** Change the sprite texture and the UV's used by this component */
void USpriteComponent::SetSpriteAndUV(UTexture2D* NewSprite, INT NewU, INT NewUL, INT NewV, INT NewVL)
{
	U = NewU;
	UL = NewUL;
	V = NewV;
	VL = NewVL;
	SetSprite(NewSprite);
}
#endif
