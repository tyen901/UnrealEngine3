#pragma once

class WxPkgGrpNameCtrl;

/*-----------------------------------------------------------------------------
	WxDlgPackageGroupName.
-----------------------------------------------------------------------------*/

class WxDlgPackageGroupName : public wxDialog
{
public:
	WxDlgPackageGroupName();
	virtual ~WxDlgPackageGroupName();

	const FString& GetPackage() const
	{
		return Package;
	}
	const FString& GetGroup() const
	{
		return Group;
	}
	const FString& GetObjectName() const
	{
		return Name;
	}

	enum EControlOptions
	{
		PGN_Package	= 0x01,
		PGN_Group	= 0x02,
		PGN_Name	= 0x04,
		PGN_Default	= PGN_Package | PGN_Group | PGN_Name,
		PGN_NoName	= PGN_Package | PGN_Group
	};

	int ShowModal(const FString& InPackage, const FString& InGroup, const FString& InName, EControlOptions InOptions = PGN_Default );
private:
	using wxDialog::ShowModal;		// Hide parent implementation
public:

	virtual bool Validate();
	UBOOL ProcessNewAssetDlg(UPackage** NewObjPackage, FString* NewObjName, UBOOL bAllowCreateOverExistingOfSameType, UClass* NewObjClass);

protected:
	FString Package, Group, Name;
	wxBoxSizer* PGNSizer;
	wxPanel* PGNPanel;
	WxPkgGrpNameCtrl* PGNCtrl;


private:
	void OnOK( wxCommandEvent& In );

	DECLARE_EVENT_TABLE()
};
