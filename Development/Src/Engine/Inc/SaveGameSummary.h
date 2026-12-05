#pragma once

class USaveGameSummary : public UObject
{
public:
	FName BaseLevel;
	FStringNoInit Description;

	DECLARE_BASE_CLASS(USaveGameSummary, UObject, 0, CASTCLASS_None, Engine)
	DECLARE_SERIALIZER_AND_DTOR(USaveGameSummary)
	enum { IsIntrinsic = 0 };
	DECLARE_INTRINSIC_CONSTRUCTOR(USaveGameSummary)
};
