class SeqCond_SwitchName extends SeqCond_SwitchBase
    abstract
    native(inherit);

cpptext
{
    virtual UBOOL GetOutputLinksToActivate(TArray<INT>& OutLinks) override;
    virtual INT FindCaseValueIndex(INT OutputLinkIndex) const override;
    virtual INT GetSupportedValueCount() const override;
    virtual FString GetCaseValueString(INT ValueIndex) const override;
}

struct native SwitchNameCase
{
    var() name NameValue;
    var() bool bFallThru;
};

var() array<SwitchNameCase> SupportedValues;

event VerifyDefaultCaseValue()
{
    Super.VerifyDefaultCaseValue();

    SupportedValues.Length = OutputLinks.Length;
    SupportedValues[SupportedValues.Length - 1].NameValue = 'Default';
    SupportedValues[SupportedValues.Length - 1].bFallThru = false;
}

event bool IsFallThruEnabled(int ValueIndex)
{
    return ValueIndex >= 0 && ValueIndex < SupportedValues.Length && SupportedValues[ValueIndex].bFallThru;
}

event InsertValueEntry(int InsertIndex)
{
    InsertIndex = Clamp(InsertIndex, 0, SupportedValues.Length);
    SupportedValues.Insert(InsertIndex, 1);
}

event RemoveValueEntry(int RemoveIndex)
{
    if (RemoveIndex >= 0 && RemoveIndex < SupportedValues.Length)
    {
        SupportedValues.Remove(RemoveIndex, 1);
    }
}

defaultproperties
{
    ObjName="Switch Name"
    SupportedValues(0)=(NameValue=Default)
    VariableLinks(0)=(ExpectedType=class'SeqVar_Name',LinkDesc="Name Value")
}
