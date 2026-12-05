#if UE3_RETAIL_TD
void UEditorEngine::ResetTransaction(const TCHAR* Action)
{
	Trans->Reset(Action);
}
#endif

INT UEditorEngine::BeginTransaction(const TCHAR* SessionName)
{
	return Trans->Begin( SessionName );
}

INT UEditorEngine::EndTransaction()
{
	return Trans->End();
}

void UEditorEngine::CancelTransaction(INT Index)
{
	Trans->Cancel( Index );
}
