#pragma once

/**
 * Factory that creates TextureRenderTarget objects
 */
class UTextureRenderTargetFactoryNew : public UFactory
{

#if UE3_RETAIL_TD
	DECLARE_CLASS_INTRINSIC(UTextureRenderTargetFactoryNew,UFactory,0,Editor)
#else
	DECLARE_CLASS_INTRINSIC(UTextureRenderTargetFactoryNew,UFactory,0,UnrealEd)
#endif

	/** width of new texture */
	INT		Width;
	/** height of new texture */
	INT		Height;
	/** surface format of new texture */
	BYTE	Format;

	UTextureRenderTargetFactoryNew();
	void StaticConstructor();
	/**
	 * Initializes property values for intrinsic classes.  It is called immediately after the class default object
	 * is initialized against its archetype, but before any objects of this class are created.
	 */
	void InitializeIntrinsicPropertyValues();
	UObject* FactoryCreateNew(UClass* Class,UObject* InParent,FName Name,EObjectFlags Flags,UObject* Context,FFeedbackContext* Warn);
};

/**
 * Factory that creates TextureRenderTargetCube objects
 */
class UTextureRenderTargetCubeFactoryNew : public UFactory
{

#if UE3_RETAIL_TD
	DECLARE_CLASS_INTRINSIC(UTextureRenderTargetCubeFactoryNew,UFactory,0,Editor)
#else
	DECLARE_CLASS_INTRINSIC(UTextureRenderTargetCubeFactoryNew,UFactory,0,UnrealEd)
#endif

	/** width of new texture */
	INT		Width;
	/** surface format of new texture */
	BYTE	Format;

	UTextureRenderTargetCubeFactoryNew();
	void StaticConstructor();
	/**
	 * Initializes property values for intrinsic classes.  It is called immediately after the class default object
	 * is initialized against its archetype, but before any objects of this class are created.
	 */
	void InitializeIntrinsicPropertyValues();
	UObject* FactoryCreateNew(UClass* Class,UObject* InParent,FName Name,EObjectFlags Flags,UObject* Context,FFeedbackContext* Warn);
};
