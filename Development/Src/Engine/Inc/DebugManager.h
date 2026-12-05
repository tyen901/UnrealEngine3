#pragma once

class UDebugManager : public UObject
{
public:
	INT FirstColoredMip;
	BITFIELD bNoDecalCulling:1;

	DECLARE_BASE_CLASS(UDebugManager, UObject, CLASS_Transient, CASTCLASS_None, Engine)
	DECLARE_SERIALIZER_AND_DTOR(UDebugManager)
	enum { IsIntrinsic = 0 };
	DECLARE_INTRINSIC_CONSTRUCTOR(UDebugManager)
};
