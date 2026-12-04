class TdLOIGroupManager extends Object
	native;

var native const transient MultiMap_Mirror GroupMap{TMultiMap<FName,UTdLOIAddOnObject*>};

cpptext
{
	void RegisterMember(FName Group, UTdLOIAddOnObject* Member);
	void ActivateGroup(FName Group);
	void RemoveMember(UTdLOIAddOnObject* Member);
}
