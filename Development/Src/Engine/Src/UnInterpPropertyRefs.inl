// Check property is either a float, vector, linear color or color.
static UBOOL PropertyIsFloatBoolVectorColorOrLinearColor(UProperty* Prop)
{
	if(Prop->IsA(UFloatProperty::StaticClass()))
	{
		return TRUE;
	}
	else if( Prop->IsA(UBoolProperty::StaticClass()) )
	{
		return TRUE;
	}
	else if(Prop->IsA(UStructProperty::StaticClass()))
	{
		UStructProperty* StructProp = (UStructProperty*)Prop;
		FName StructType = StructProp->Struct->GetFName();
		if(StructType == NAME_Vector || StructType == NAME_Color || StructType == NAME_LinearColor)
		{
			return TRUE;
		}
	}

	return FALSE;
}


/**
 *	This utility for returning the Object and an offset within it for the given property name.
 *	If the name contains no period, we assume the property is in InObject, so basically just look up the offset.
 *	But if it does contain a period, we first see if the first part is a struct property.
 *	If not we see if it is a component name and return component pointer instead of actor pointer.
 */
static UObject* FindObjectAndPropOffset(INT& OutPropOffset, BITFIELD& OutMask, AActor* InActor, FName InPropName)
{
	OutMask = 0;
	FString CompString, PropString;
	if(InPropName.ToString().Split(TEXT("."), &CompString, &PropString))
	{
		// STRUCT
		// First look for a struct with first part of name.
		UStructProperty* StructProp = FindField<UStructProperty>( InActor->GetClass(), *CompString );
		if(StructProp)
		{
			UProperty* Prop = FindField<UProperty>( StructProp->Struct, *PropString );
			if(Prop && PropertyIsFloatBoolVectorColorOrLinearColor(Prop))
			{
				OutPropOffset = StructProp->Offset + Prop->Offset;
				UBoolProperty* BoolProperty = Cast<UBoolProperty>(Prop);
				if (BoolProperty)
				{
					OutMask = BoolProperty->BitMask;
				}
				return InActor;
			}
			else
			{
				// Look for one more level of nested structs.
				FString CompString2, PropString2;
				if (PropString.Split(TEXT("."), &CompString2, &PropString2))
				{
					UStructProperty* StructProp2 = FindField<UStructProperty>( StructProp->Struct, *CompString2 );
					if(StructProp2)
					{
						UProperty* Prop = FindField<UProperty>( StructProp2->Struct, *PropString2 );
						if(Prop && PropertyIsFloatBoolVectorColorOrLinearColor(Prop))
						{
							OutPropOffset = StructProp->Offset + StructProp2->Offset + Prop->Offset;
							UBoolProperty* BoolProperty = Cast<UBoolProperty>(Prop);
							if (BoolProperty)
							{
								OutMask = BoolProperty->BitMask;
							}
							return InActor;
						}
					}
				}

				return NULL;
			}
		}

		// COMPONENT
		// If no struct property with that name, search for a matching component using name->component mapping table.
		FName CompName(*CompString);
		FName PropName(*PropString);
		UObject* OutObject = NULL;

		TArray<UComponent*> Components;
		InActor->CollectComponents(Components,FALSE);

		for ( INT ComponentIndex = 0; ComponentIndex < Components.Num(); ComponentIndex++ )
		{
			UComponent* Component = Components(ComponentIndex);
			if ( Component->GetInstanceMapName() == CompName )
			{
				OutObject = Component;
				break;
			}
		}

		// If we found a component - look for the named property within it.
		if(OutObject)
		{
			UProperty* Prop = FindField<UProperty>( OutObject->GetClass(), *PropName.ToString() );
			if(Prop && PropertyIsFloatBoolVectorColorOrLinearColor(Prop))
			{
				OutPropOffset = Prop->Offset;
				UBoolProperty* BoolProperty = Cast<UBoolProperty>(Prop);
				if (BoolProperty)
				{
					OutMask = BoolProperty->BitMask;
				}
				return OutObject;
			}
			// No property found- just return NULL;
			else
			{
				return NULL;
			}
		}
		// No component with that name found - return NULL
		return NULL;
	}
	// No dot in name - just look for property in this actor.
	else
	{
		UProperty* Prop = FindField<UProperty>( InActor->GetClass(), *InPropName.ToString() );
		if(Prop && PropertyIsFloatBoolVectorColorOrLinearColor(Prop))
		{
			OutPropOffset = Prop->Offset;
			UBoolProperty* BoolProperty = Cast<UBoolProperty>(Prop);
			if (BoolProperty)
			{
				OutMask = BoolProperty->BitMask;
			}
			return InActor;
		}
		else
		{
			// Check the actor's components, too
			for( INT ComponentIndex = 0; ComponentIndex < InActor->Components.Num(); ++ComponentIndex )
			{
				UObject* OutObject = InActor->Components( ComponentIndex );
				if( OutObject != NULL )
				{
					UProperty* Prop = FindField<UProperty>( OutObject->GetClass(), *InPropName.ToString() );
					if(Prop && PropertyIsFloatBoolVectorColorOrLinearColor(Prop))
					{
						OutPropOffset = Prop->Offset;
						UBoolProperty* BoolProperty = Cast<UBoolProperty>(Prop);
						if (BoolProperty)
						{
							OutMask = BoolProperty->BitMask;
						}
						return OutObject;
					}
				}
			}

			return NULL;
		}
	}
}


/**
 *	This utility for returning the Object and an offset within it for the given property name when it is inside
 *  a container such as a rawdistribution struct.
 *	If the name contains no period, we assume the property is in InObject, so basically just look up the offset.
 *	But if it does contain a period, we first see if the first part is a struct property.
 *	If not we see if it is a component name and return component pointer instead of actor pointer.
 */
static FPointer FindObjectAndPropOffsetInContainer(INT& OutPropOffset, AActor* InActor, FName InPropName)
{
	UStructProperty* StructProp = FindField<UStructProperty>( InActor->GetClass(), *InPropName.ToString() );
	if(StructProp)
	{
		UProperty* Prop = FindField<UProperty>( StructProp->Struct, TEXT("MatineeValue"));


		if(Prop && PropertyIsFloatBoolVectorColorOrLinearColor(Prop))
		{
			OutPropOffset = Prop->Offset;
			return (FPointer)(((BYTE*)InActor) + StructProp->Offset);
		}
	}

	return NULL;
}

/* epic ===============================================
* ::GetInterpFloatPropertyRef
*
* Looks up the matching float property and returns a
* reference to the actual value.
*
* =====================================================
*/
FLOAT* AActor::GetInterpFloatPropertyRef(FName InPropName, FPointer &outContainer)
{
	// get the property name and the Object its in. handles property being in a component.
	INT PropOffset;
	BITFIELD PropertyMask;
	UObject* PropObject = FindObjectAndPropOffset(PropOffset, PropertyMask, this, InPropName);
#if UE3_RETAIL_NATIVE_LOOKUP
	return PropObject ? (FLOAT*)((BYTE*)PropObject + PropOffset) : NULL;
#else
	if (PropObject == NULL)
	{
		FPointer Container = FindObjectAndPropOffsetInContainer(PropOffset, this, InPropName);

		if(Container != NULL)
		{
			outContainer = Container;
			return ((FLOAT*)(((BYTE*)Container) + PropOffset));
		}
	}
	else
	{
		return ((FLOAT*)(((BYTE*)PropObject) + PropOffset));
	}
	return NULL;
#endif
}

/**
 * Looks up the matching boolean property and returns a reference to the actual value.
 *
 * @param   InName  The name of boolean property to retrieve a reference.
 * @return  A pointer to the actual value; NULL if the property was not found.
 */
BITFIELD* AActor::GetInterpBoolPropertyRef( FName InPropName, BITFIELD& Mask )
{
	// get the property name and the Object its in. handles property being in a component.
	INT PropOffset;
	UObject* PropObject = FindObjectAndPropOffset( PropOffset, Mask, this, InPropName );

	if( PropObject )
	{
		// Since booleans are handled as bitfields in the engine,
		// we have to return a bitfield pointer instead.
		return ((BITFIELD*)(((BYTE*)PropObject) + PropOffset));
	}

	return NULL;
}

/* epic ===============================================
* ::GetInterpVectorPropertyRef
*
* Looks up the matching vector property and returns a
* reference to the actual value.
*
* =====================================================
*/
FVector* AActor::GetInterpVectorPropertyRef(FName InPropName)
{
	// get the property name and the Object its in. handles property being in a component.
	INT PropOffset;
	BITFIELD PropertyMask;
	UObject* PropObject = FindObjectAndPropOffset(PropOffset, PropertyMask, this, InPropName);
	if (PropObject != NULL)
	{
		return ((FVector*)(((BYTE*)PropObject) + PropOffset));
	}
	return NULL;
}

/* epic ===============================================
 * ::GetInterpColorPropertyRef
 *
 * Looks up the matching color property and returns a
 * reference to the actual value.
 *
 * =====================================================
 */
FColor* AActor::GetInterpColorPropertyRef(FName InPropName)
{
	// get the property name and the Object its in. handles property being in a component.
	INT PropOffset;
	BITFIELD PropertyMask;
	UObject* PropObject = FindObjectAndPropOffset(PropOffset, PropertyMask, this, InPropName);
	if (PropObject != NULL)
	{
		return ((FColor*)(((BYTE*)PropObject) + PropOffset));
	}
	return NULL;
}


/* ===============================================
 * ::GetInterpColorPropertyRef
 *
 * Looks up the matching color property and returns a
 * reference to the actual value.
 *
 * =====================================================
 */
FLinearColor* AActor::GetInterpLinearColorPropertyRef(FName InPropName)
{
	// get the property name and the Object its in. handles property being in a component.
	INT PropOffset;
	BITFIELD PropertyMask;
	UObject* PropObject = FindObjectAndPropOffset(PropOffset, PropertyMask, this, InPropName);
	if (PropObject != NULL)
	{
		return ((FLinearColor*)(((BYTE*)PropObject) + PropOffset));
	}
	return NULL;
}
