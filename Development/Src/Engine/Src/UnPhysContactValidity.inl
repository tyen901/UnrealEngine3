UBOOL FCollisionNotifyInfo::IsValidForNotify() const
{
	if(Info0.Actor && Info0.Actor->bDeleteMe)
	{
		return FALSE;
	}

	if(Info1.Actor && Info1.Actor->bDeleteMe)
	{
		return FALSE;
	}

	return TRUE;
}
