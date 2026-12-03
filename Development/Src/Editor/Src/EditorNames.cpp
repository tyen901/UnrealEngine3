#include "UnName.h"

#define NAMES_ONLY
#define AUTOGENERATE_NAME(Name) UE3::Core::FName EDITOR_##Name;
#define AUTOGENERATE_FUNCTION(Class, Index, Name)
#include "../Inc/EditorClasses.h"
#undef AUTOGENERATE_NAME

void AutoGenerateNamesEditor()
{
	auto& Names = UE3::Core::GetWindowsProcessNamePool();
#define AUTOGENERATE_NAME(Name) EDITOR_##Name = Names.Make(u ## #Name);
#include "../Inc/EditorClasses.h"
#undef AUTOGENERATE_NAME
}

#undef AUTOGENERATE_FUNCTION
#undef NAMES_ONLY
