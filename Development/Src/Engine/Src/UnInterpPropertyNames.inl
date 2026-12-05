// Reflected property names offered by the Matinee track editor.

/**
 *	Get the names of any float properties of this Actor which are marked as 'interp'.
 *	Will also look in components of this Actor, and makes the name in the form 'componentname.propertyname'.
 */
void AActor::GetInterpFloatPropertyNames(TArray<FName> &OutNames)
{
	// first search for any float properties in this actor
	for (TFieldIterator<UFloatProperty> It(GetClass()); It; ++It)
	{
		if (It->PropertyFlags & CPF_Interp)
		{
			// add the property name
			OutNames.AddItem(*It->GetName());
		}
	}
#if !UE3_RETAIL_NATIVE_LOOKUP
	// next search for any FMatineeRawDistributionFloat properties in this actor
	for (TFieldIterator<UStructProperty> It(GetClass()); It; ++It)
	{
		if (It->PropertyFlags & CPF_Interp && It->GetCPPType() == TEXT("struct FMatineeRawDistributionFloat"))
		{
			// add the property name
			OutNames.AddItem(*It->GetName());
		}
	}
#endif

	// Then iterate over each component of this actor looking for interp properties.
	for(TMap<FName,UComponent*>::TIterator It(GetClass()->ComponentNameToDefaultObjectMap);It;++It)
	{
		FName ComponentName = It.Key();
		UClass* ComponentClass = It.Value()->GetClass();

		for (TFieldIterator<UFloatProperty> FieldIt(ComponentClass); FieldIt; ++FieldIt)
		{
			if (FieldIt->PropertyFlags & CPF_Interp)
			{
				// add the property name, mangled to note the component
				OutNames.AddItem(FName(*FString::Printf(TEXT("%s.%s"),*ComponentName.ToString(), *FieldIt->GetName())));
			}
		}
#if !UE3_RETAIL_NATIVE_LOOKUP
		// next search for any FMatineeRawDistributionFloat properties in this actor
		for (TFieldIterator<UStructProperty> FieldIt(ComponentClass); FieldIt; ++FieldIt)
		{
			if (FieldIt->PropertyFlags & CPF_Interp && FieldIt->GetCPPType() == TEXT("struct FMatineeRawDistributionFloat"))
			{
				// add the property name, mangled to note the component
				OutNames.AddItem(FName(*FString::Printf(TEXT("%s.%s"),*ComponentName.ToString(), *FieldIt->GetName())));
			}
		}
#endif
	}

	// Iterate over structs marked as 'interp' looking for float properties within them.
	for (TFieldIterator<UStructProperty> It(GetClass()); It; ++It)
	{
		if(It->PropertyFlags & CPF_Interp)
		{
			for(TFieldIterator<UFloatProperty> FIt(It->Struct); FIt; ++FIt)
			{
				if (FIt->PropertyFlags & CPF_Interp)
				{
					// add the property name, plus the struct name
					OutNames.AddItem(FName(*FString::Printf(TEXT("%s.%s"), *It->GetName(), *FIt->GetName())));
				}
			}
#if !UE3_RETAIL_NATIVE_LOOKUP
			for (TFieldIterator<UStructProperty> FIt(It->Struct); FIt; ++FIt)
			{
				if (FIt->PropertyFlags & CPF_Interp && FIt->GetCPPType() == TEXT("struct FMatineeRawDistributionFloat"))
				{
					// add the property name, plus the struct name
					OutNames.AddItem(FName(*FString::Printf(TEXT("%s.%s"), *It->GetName(), *FIt->GetName())));
				}
			}

			// Find 'interp' floats in nested 'interp' structs.
			for (TFieldIterator<UStructProperty> SIt(It->Struct); SIt; ++SIt)
			{
				if ( SIt->PropertyFlags & CPF_Interp )
				{
					for (TFieldIterator<UFloatProperty> FIt(SIt->Struct); FIt; ++FIt)
					{
						if (FIt->PropertyFlags & CPF_Interp)
						{
							// add the property name, plus the struct name, and the parent struct name
							OutNames.AddItem(FName(*FString::Printf(TEXT("%s.%s.%s"), *It->GetName(), *SIt->GetName(), *FIt->GetName())));
						}
					}
					for (TFieldIterator<UStructProperty> FIt(It->Struct); FIt; ++FIt)
					{
						if (FIt->PropertyFlags & CPF_Interp && FIt->GetCPPType() == TEXT("struct FMatineeRawDistributionFloat"))
						{
							// add the property name, plus the struct name
							OutNames.AddItem(FName(*FString::Printf(TEXT("%s.%s.%s"), *It->GetName(), *SIt->GetName(), *FIt->GetName())));
						}
					}
				}
			}
#endif

		}
	}
}

/**
 *	Get the names of any vector properties of this Actor which are marked as 'interp'.
 *	Will also look in components of this Actor, and makes the name in the form 'componentname.propertyname'.
 */
void AActor::GetInterpVectorPropertyNames(TArray<FName> &OutNames)
{
	// first search for any vector properties in this actor
	for (TFieldIterator<UStructProperty> It(GetClass()); It; ++It)
	{
		if ((It->PropertyFlags & CPF_Interp) && It->Struct->GetFName() == NAME_Vector)
		{
			// add the property name
			OutNames.AddItem(*It->GetName());
		}
	}

	// Then iterate over each component of this actor looking for interp properties.
	for(TMap<FName,UComponent*>::TIterator It(GetClass()->ComponentNameToDefaultObjectMap);It;++It)
	{
		FName ComponentName = It.Key();
		UClass* ComponentClass = It.Value()->GetClass();

		for (TFieldIterator<UStructProperty> FieldIt(ComponentClass); FieldIt; ++FieldIt)
		{
			if ((FieldIt->PropertyFlags & CPF_Interp) && FieldIt->Struct->GetFName() == NAME_Vector)
			{
				// add the property name, mangled to note the component
				OutNames.AddItem(FName(*FString::Printf(TEXT("%s.%s"),*ComponentName.ToString(), *FieldIt->GetName())));
			}
		}
	}

	// Iterate over structs marked as 'interp' looking for vector properties within them.
	for (TFieldIterator<UStructProperty> It(GetClass()); It; ++It)
	{
		if(It->PropertyFlags & CPF_Interp)
		{
			for (TFieldIterator<UStructProperty> VIt(It->Struct); VIt; ++VIt)
			{
				if ((VIt->PropertyFlags & CPF_Interp) && VIt->Struct->GetFName() == NAME_Vector)
				{
					// add the property name, plus the struct name
					OutNames.AddItem(FName(*FString::Printf(TEXT("%s.%s"), *It->GetName(), *VIt->GetName())));
				}
			}
		}
	}
}

/**
 *	Get the names of any color properties of this Actor which are marked as 'interp'.
 *	Will also look in components of this Actor, and makes the name in the form 'componentname.propertyname'.
 */
void AActor::GetInterpColorPropertyNames(TArray<FName> &OutNames)
{
	// first search for any vector properties in this actor
	for (TFieldIterator<UStructProperty> It(GetClass()); It; ++It)
	{
		if ((It->PropertyFlags & CPF_Interp) && It->Struct->GetFName() == NAME_Color)
		{
			// add the property name
			OutNames.AddItem(*It->GetName());
		}
	}

	// Then iterate over each component of this actor looking for interp properties.
	for(TMap<FName,UComponent*>::TIterator It(GetClass()->ComponentNameToDefaultObjectMap);It;++It)
	{
		FName ComponentName = It.Key();
		UClass* ComponentClass = It.Value()->GetClass();

		for (TFieldIterator<UStructProperty> FieldIt(ComponentClass); FieldIt; ++FieldIt)
		{
			if ((FieldIt->PropertyFlags & CPF_Interp) && FieldIt->Struct->GetFName() == NAME_Color)
			{
				// add the property name, mangled to note the component
				OutNames.AddItem(FName(*FString::Printf(TEXT("%s.%s"),*ComponentName.ToString(), *FieldIt->GetName())));
			}
		}
	}

	// Iterate over structs marked as 'interp' looking for color properties within them.
	for (TFieldIterator<UStructProperty> It(GetClass()); It; ++It)
	{
		if(It->PropertyFlags & CPF_Interp)
		{
			for (TFieldIterator<UStructProperty> VIt(It->Struct); VIt; ++VIt)
			{
				if ((VIt->PropertyFlags & CPF_Interp) && VIt->Struct->GetFName() == NAME_Color)
				{
					// add the property name, plus the struct name
					OutNames.AddItem(FName(*FString::Printf(TEXT("%s.%s"), *It->GetName(), *VIt->GetName())));
				}
			}
		}
	}
}
