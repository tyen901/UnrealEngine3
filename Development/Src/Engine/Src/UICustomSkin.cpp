#include "EnginePrivate.h"
#include "UICustomSkin.h"
#include "UIStyle.h"

#if UE3_RETAIL_TD
IMPLEMENT_CLASS(UUICustomSkin)

static_assert(sizeof(UUICustomSkin) == 0x210);

UBOOL UUICustomSkin::RemoveStyle(UUIStyle* Style)
{
	if (!Style || Style->GetOuter() != this)
	{
		return FALSE;
	}

	const UUISkin* Parent = Cast<UUISkin>(GetArchetype());
	UUIStyle* ParentStyle = Parent ? Parent->FindStyle(Style->StyleTag) : NULL;
	if (!ParentStyle)
	{
		return FALSE;
	}

	Modify(FALSE);
	for (TMap<FGuid,FGuid>::TIterator It(WidgetStyleMap); It; ++It)
	{
		if (It.Value() == Style->StyleID)
		{
			It.RemoveCurrent();
		}
	}
	RemoveStyleOverride(Style, ParentStyle);
	return TRUE;
}

namespace UE3::RetailEngine
{
UClass* StaticClassUICustomSkin() { return UUICustomSkin::StaticClass(); }
}
#endif
