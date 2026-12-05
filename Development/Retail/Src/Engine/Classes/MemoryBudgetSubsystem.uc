class MemoryBudgetSubsystem extends Subsystem
	native
	transient
	config(Juice);

var float MemoryBudgetRefreshRate;
var float MemoryBudgetTimeSinceLastRefresh;

static native final function MemoryBudgetSubsystem GetSubsystem();
native function RenderAllocations(Canvas Canvas);
native function DumpAllocations();
native function DumpAudioAllocationsByType();

defaultproperties
{
	MemoryBudgetTimeSinceLastRefresh=1000.0
}
