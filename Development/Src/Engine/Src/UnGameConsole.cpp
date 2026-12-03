#include "EnginePrivate.h"
#include "EngineUserInterfaceClasses.h"

IMPLEMENT_CLASS(UConsole);

#if UE3_RETAIL_TD
static_assert(sizeof(UConsole) == 0x194);
static_assert(offsetof(UConsole, ConsoleTargetPlayer) == 0x6c);
static_assert(offsetof(UConsole, ConsoleKey) == 0x8c);
static_assert(offsetof(UConsole, Scrollback) == 0xa0);
static_assert(offsetof(UConsole, History) == 0xc0);
static_assert(offsetof(UConsole, TypedStr) == 0x180);
static_assert(offsetof(UConsole, TypedStrPos) == 0x18c);
#endif
