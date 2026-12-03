#include "UnName.h"

#define AUTOGENERATE_NAME(Name) UE3::Core::FName ENGINE_##Name;
#include "EngineRetailNames.inl"
#undef AUTOGENERATE_NAME

void AutoGenerateNamesEngine()
{
    auto& Names = UE3::Core::GetWindowsProcessNamePool();
#define AUTOGENERATE_NAME(Name) ENGINE_##Name = Names.Make(u ## #Name);
#include "EngineRetailNames.inl"
#undef AUTOGENERATE_NAME
}
