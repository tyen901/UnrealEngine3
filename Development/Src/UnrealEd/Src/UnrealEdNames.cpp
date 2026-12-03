#include "UnName.h"

#define NAMES_ONLY
#define AUTOGENERATE_NAME(Name) UE3::Core::FName UNREALED_##Name;
#if UE3_RETAIL_TD
#include "../../../Retail/Src/UnrealEd/Inc/UnrealEdNames.inl"
#else
#include "../Inc/UnrealEdNames.h"
#endif
#undef AUTOGENERATE_NAME

void AutoGenerateNamesUnrealEd()
{
	auto& Names = UE3::Core::GetWindowsProcessNamePool();
#define AUTOGENERATE_NAME(Name) UNREALED_##Name = Names.Make(u ## #Name);
#if UE3_RETAIL_TD
#include "../../../Retail/Src/UnrealEd/Inc/UnrealEdNames.inl"
#else
#include "../Inc/UnrealEdNames.h"
#endif
#undef AUTOGENERATE_NAME
}

#undef NAMES_ONLY
