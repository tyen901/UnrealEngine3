/** Returns TRUE if this node is a child of given Node */
UBOOL UAnimNode::IsChildOf(UAnimNode* Node)
{
	check(Node);

	// Only touch nodes once
	UAnimNode::CurrentSearchTag++;
	return IsChildOf_Internal(Node);
}

/** Returns TRUE if this node is a child of Node */
UBOOL UAnimNode::IsChildOf_Internal(UAnimNode* Node)
{
	if( this == Node )
	{
		return TRUE;
	}

	INT const NumParentNodes = ParentNodes.Num();
	for(INT i=0; i<NumParentNodes; i++)
	{
		UAnimNodeBlendBase* ParentNode = ParentNodes(i);

		// Can be connected to multiple parent nodes, so make sure we touch them only once.
		if( ParentNode->SearchTag != UAnimNode::CurrentSearchTag )
		{
			ParentNode->SearchTag = UAnimNode::CurrentSearchTag;
			if( ParentNodes(i)->IsChildOf_Internal(Node) )
			{
				return TRUE;
			}
		}
	}

	return FALSE;
}
