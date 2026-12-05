#pragma once

class ATerrain;
struct	FNoiseParameter;
struct	FFilterLimit;
class	UTerrainLayerSetup;
struct	FTerrainFilteredMaterial;
struct	FTerrainDecorationInstance;
struct	FTerrainDecoration;
struct	FTerrainDecoLayer;
struct	FTerrainLayer;
class	UTerrainHeightMapFactory;
struct	FAlphaMap;

class UTerrainFactory : public UFactory
{
#if UE3_RETAIL_TD
	DECLARE_BASE_CLASS(UTerrainFactory, UFactory, CLASS_None, CASTCLASS_None, Editor)
	DECLARE_SERIALIZER_AND_DTOR(UTerrainFactory)
	enum { IsIntrinsic = 0 };
	DECLARE_INTRINSIC_CONSTRUCTOR(UTerrainFactory)
#else
	DECLARE_CLASS_INTRINSIC(UTerrainFactory, UFactory, 0, UnrealEd);
#endif
	UTerrainFactory();
	/**
	 * Initializes property values for intrinsic classes.  It is called immediately after the class default object
	 * is initialized against its archetype, but before any objects of this class are created.
	 */
	void InitializeIntrinsicPropertyValues();
	UObject* FactoryCreateText(UClass* InClass, UObject* InParent, FName InName, EObjectFlags Flags, UObject* Context, const TCHAR* Type, const TCHAR*& Buffer, const TCHAR* BufferEnd, FFeedbackContext* Warn);

	TMap<AActor*,FString>*	ActorMap;

	UBOOL	ParseNoiseParameter(FNoiseParameter* Noise, const TCHAR*& Buffer, const TCHAR* BufferEnd, FFeedbackContext* Warn);
	UBOOL	ParseFilterLimit(FFilterLimit* Limit, const TCHAR*& Buffer, const TCHAR* BufferEnd, FFeedbackContext* Warn);
	UBOOL	ParseLayerSetupMaterial(ATerrain* Terrain, UTerrainLayerSetup& Setup, FTerrainFilteredMaterial& Material, const TCHAR*& Buffer, const TCHAR* BufferEnd, FFeedbackContext* Warn);
	UBOOL	ParseLayerSetup(ATerrain* Terrain, FTerrainLayer& Layer, UTerrainLayerSetup& Setup, const TCHAR*& Buffer, const TCHAR* BufferEnd, FFeedbackContext* Warn);
	UBOOL	ParseLayer(ATerrain* Terrain, FTerrainLayer& Layer, const TCHAR*& Buffer, const TCHAR* BufferEnd, FFeedbackContext* Warn);
	UBOOL	ParseLayerData(ATerrain* Terrain, const TCHAR*& Buffer, const TCHAR* BufferEnd, FFeedbackContext* Warn);
	UBOOL	ParseDecorationInstace(ATerrain* Terrain, FTerrainDecorationInstance& Instance, const TCHAR*& Buffer, const TCHAR* BufferEnd, FFeedbackContext* Warn);
	UBOOL	ParseDecoration(ATerrain* Terrain, FTerrainDecoration& Decoration, const TCHAR*& Buffer, const TCHAR* BufferEnd, FFeedbackContext* Warn);
	UBOOL	ParseDecoLayer(ATerrain* Terrain, FTerrainDecoLayer& DecoLayer, const TCHAR*& Buffer, const TCHAR* BufferEnd, FFeedbackContext* Warn);
	UBOOL	ParseDecoLayerData(ATerrain* Terrain, const TCHAR*& Buffer, const TCHAR* BufferEnd, FFeedbackContext* Warn);
	UBOOL	ParseAlphaMap(FAlphaMap& AlphaMap, INT Count, const TCHAR*& Buffer, const TCHAR* BufferEnd, FFeedbackContext* Warn);
	UBOOL	ParseAlphaMapData(ATerrain* Terrain, const TCHAR*& Buffer, const TCHAR* BufferEnd, FFeedbackContext* Warn);

	static	UTerrainHeightMapFactory*	GetHeightMapImporter(const TCHAR* FactoryName);
};

class UTerrainHeightMapFactory : public UObject
{
#if UE3_RETAIL_TD
	DECLARE_ABSTRACT_CLASS_INTRINSIC(UTerrainHeightMapFactory, UObject, CLASS_None, Editor);
#else
	DECLARE_CLASS_INTRINSIC(UTerrainHeightMapFactory, UObject,CLASS_Abstract|0,UnrealEd);
#endif
	UTerrainHeightMapFactory();
	void StaticConstructor();
	virtual UBOOL ImportHeightDataFromText(ATerrain* Terrain, const TCHAR*& Buffer, const TCHAR* BufferEnd, FFeedbackContext* Warn, UBOOL bGenerateTerrainFromHeightMap = false);
	virtual UBOOL ImportHeightDataFromBinary(ATerrain* Terrain, const BYTE*& Buffer, const BYTE* BufferEnd, FFeedbackContext* Warn, UBOOL bGenerateTerrainFromHeightMap = false);
};

class UTerrainHeightMapFactoryTextT3D : public UTerrainHeightMapFactory
{
#if UE3_RETAIL_TD
	DECLARE_BASE_CLASS(UTerrainHeightMapFactoryTextT3D, UTerrainHeightMapFactory, CLASS_None, CASTCLASS_None, Editor)
	DECLARE_SERIALIZER_AND_DTOR(UTerrainHeightMapFactoryTextT3D)
	enum { IsIntrinsic = 0 };
	DECLARE_INTRINSIC_CONSTRUCTOR(UTerrainHeightMapFactoryTextT3D)
#else
	DECLARE_CLASS_INTRINSIC(UTerrainHeightMapFactoryTextT3D, UTerrainHeightMapFactory, 0,UnrealEd);
#endif
	UTerrainHeightMapFactoryTextT3D();
	void StaticConstructor();
	virtual UBOOL ImportHeightDataFromText(ATerrain* Terrain, const TCHAR*& Buffer, const TCHAR* BufferEnd, FFeedbackContext* Warn, UBOOL bGenerateTerrainFromHeightMap = false);
};

class UTerrainHeightMapFactoryG16BMP : public UTerrainHeightMapFactory
{
#if UE3_RETAIL_TD
	DECLARE_BASE_CLASS(UTerrainHeightMapFactoryG16BMP, UTerrainHeightMapFactory, CLASS_None, CASTCLASS_None, Editor)
	DECLARE_SERIALIZER_AND_DTOR(UTerrainHeightMapFactoryG16BMP)
	enum { IsIntrinsic = 0 };
	DECLARE_INTRINSIC_CONSTRUCTOR(UTerrainHeightMapFactoryG16BMP)
#else
	DECLARE_CLASS_INTRINSIC(UTerrainHeightMapFactoryG16BMP, UTerrainHeightMapFactory, 0,UnrealEd);
#endif
	UTerrainHeightMapFactoryG16BMP();
	void StaticConstructor();
	virtual UBOOL ImportHeightDataFromFile(ATerrain* Terrain, const TCHAR* FileName, FFeedbackContext* Warn, UBOOL bGenerateTerrainFromHeightMap = false);
	virtual UBOOL ImportHeightDataFromBinary(ATerrain* Terrain, const BYTE*& Buffer, const BYTE* BufferEnd, FFeedbackContext* Warn, UBOOL bGenerateTerrainFromHeightMap = false);
	virtual UBOOL ImportLayerDataFromFile(ATerrain* Terrain, FTerrainLayer* Layer, const TCHAR* FileName, FFeedbackContext* Warn);
	virtual UBOOL ImportLayerDataFromBinary(ATerrain* Terrain, FTerrainLayer* Layer, const BYTE*& Buffer, const BYTE* BufferEnd, FFeedbackContext* Warn);
};

class UTerrainHeightMapFactoryG16BMPT3D : public UTerrainHeightMapFactoryG16BMP
{
#if UE3_RETAIL_TD
	DECLARE_BASE_CLASS(UTerrainHeightMapFactoryG16BMPT3D, UTerrainHeightMapFactoryG16BMP, CLASS_None, CASTCLASS_None, Editor)
	DECLARE_SERIALIZER_AND_DTOR(UTerrainHeightMapFactoryG16BMPT3D)
	enum { IsIntrinsic = 0 };
	DECLARE_INTRINSIC_CONSTRUCTOR(UTerrainHeightMapFactoryG16BMPT3D)
#else
	DECLARE_CLASS_INTRINSIC(UTerrainHeightMapFactoryG16BMPT3D, UTerrainHeightMapFactoryG16BMP, 0,UnrealEd);
#endif
	UTerrainHeightMapFactoryG16BMPT3D();
	void StaticConstructor();
	virtual UBOOL ImportHeightDataFromText(ATerrain* Terrain, const TCHAR*& Buffer, const TCHAR* BufferEnd, FFeedbackContext* Warn, UBOOL bGenerateTerrainFromHeightMap = false);
	virtual UBOOL ImportHeightDataFromBinary(ATerrain* Terrain, const BYTE*& Buffer, const BYTE* BufferEnd, FFeedbackContext* Warn, UBOOL bGenerateTerrainFromHeightMap = false);
};

class UTerrainLayerSetupFactory : public UFactory
{
	DECLARE_CLASS_INTRINSIC(UTerrainLayerSetupFactory,UFactory,CLASS_CollapseCategories,UnrealEd);
	UTerrainLayerSetupFactory();
	void StaticConstructor();
	UObject* FactoryCreateText(UClass* InClass, UObject* InParent, FName InName, EObjectFlags Flags, UObject* Context, const TCHAR* Type, const TCHAR*& Buffer, const TCHAR* BufferEnd, FFeedbackContext* Warn);
};
