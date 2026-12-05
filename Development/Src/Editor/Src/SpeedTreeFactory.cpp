#include "Core.h"

class USpeedTreeFactory : public UFactory
{
	DECLARE_BASE_CLASS(USpeedTreeFactory, UFactory, CLASS_None, CASTCLASS_None, Editor)
	DECLARE_SERIALIZER_AND_DTOR(USpeedTreeFactory)
	enum { IsIntrinsic = 0 };
	DECLARE_INTRINSIC_CONSTRUCTOR(USpeedTreeFactory)

private:
	DWORD NativeImportStorage;
};

IMPLEMENT_CLASS(USpeedTreeFactory);

#if _WINDOWS && !PLATFORM_64BITS
static_assert(sizeof(USpeedTreeFactory) == 0x74);
#endif

namespace UE3::RetailEditor
{
	UClass* StaticClassSpeedTreeFactory()
	{
		return USpeedTreeFactory::StaticClass();
	}
}
