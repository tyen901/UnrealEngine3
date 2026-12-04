class UIComp_ListElementSorter extends UIComp_ListComponentBase
	native(UIPrivate)
	editinlinenew;

struct native export UIListSortingParameters
{
	var int PrimaryIndex;
	var int SecondaryIndex;
	var bool bReversePrimarySorting;
	var bool bReverseSecondarySorting;
	var bool bCaseSensitive;
	var bool bIntSortPrimary;
	var bool bIntSortSecondary;
	var bool bFloatSortPrimary;
	var bool bFloatSortSecondary;
};

var(UIComp_ListElementSorter) bool bAllowCompoundSorting, bReversePrimarySorting, bReverseSecondarySorting;
var(UIComp_ListElementSorter) int InitialSortColumn, InitialSecondarySortColumn;
var(UIComp_ListElementSorter) const transient editconst int PrimarySortColumn, SecondarySortColumn;

native final function bool ResortItems(optional bool bCaseSensitive);
native final function bool SortItems(int ColumnIndex, optional bool bSecondarySort, optional bool bCaseSensitive);
native final function ResetSortColumns(optional bool bResort=true);

defaultproperties
{
	bAllowCompoundSorting=true
	InitialSortColumn=INDEX_NONE
	InitialSecondarySortColumn=INDEX_NONE
	PrimarySortColumn=INDEX_NONE
	SecondarySortColumn=INDEX_NONE
}
