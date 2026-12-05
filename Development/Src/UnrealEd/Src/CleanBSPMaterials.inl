static INT CleanBSPMaterials(UBOOL bPreviewOnly, UBOOL bLogBrushes)
{
	// Clear the mark flag the polys of all non-volume, non-builder brushes.
	// Make a list of all brushes that were encountered.
	TArray<ABrush*> Brushes;
	for ( FActorIterator It ; It ; ++It )
	{
		if ( It->IsBrush() && !It->IsVolumeBrush() && !It->IsABuilderBrush() && !It->IsABrushShape() )
		{
			ABrush* Actor = static_cast<ABrush*>( *It );
			if( Actor->Brush && Actor->Brush->Polys )
			{
				for ( INT PolyIndex = 0 ; PolyIndex < Actor->Brush->Polys->Element.Num() ; ++PolyIndex )
				{
					Actor->Brush->Polys->Element(PolyIndex).PolyFlags &= ~PF_EdProcessed;
				}
				Brushes.AddItem( Actor );
			}
		}
	}

	// Iterate over all surfaces and mark the corresponding brush polys.
	for ( TSurfaceIterator<> It ; It ; ++It )
	{
		if ( It->Actor && It->iBrushPoly != INDEX_NONE )
		{
			It->Actor->Brush->Polys->Element( It->iBrushPoly ).PolyFlags |= PF_EdProcessed;
		}
	}

	// Go back over all brushes and clear material references on all unmarked polys.
	INT NumRefrencesCleared = 0;
	for ( INT BrushIndex = 0 ; BrushIndex < Brushes.Num() ; ++BrushIndex )
	{
		ABrush* Actor = Brushes(BrushIndex);
		for ( INT PolyIndex = 0 ; PolyIndex < Actor->Brush->Polys->Element.Num() ; ++PolyIndex )
		{
			// If the poly was marked . . .
			if ( (Actor->Brush->Polys->Element(PolyIndex).PolyFlags & PF_EdProcessed) != 0 )
			{
				// . . . simply clear the mark flag.
				Actor->Brush->Polys->Element(PolyIndex).PolyFlags &= ~PF_EdProcessed;
			}
			else
			{
				// This poly wasn't marked, so clear its material reference if one exists.
				UMaterialInterface*& ReferencedMaterial = Actor->Brush->Polys->Element(PolyIndex).Material;
				if ( ReferencedMaterial && ReferencedMaterial != GEngine->DefaultMaterial )
				{
					NumRefrencesCleared++;
					if ( bLogBrushes )
					{
						debugf(TEXT("Cleared %s:%s"), *Actor->GetPathName(), *ReferencedMaterial->GetPathName() );
					}
					if ( !bPreviewOnly )
					{
						Actor->Brush->Polys->Element.ModifyItem(PolyIndex);
						ReferencedMaterial = GEngine->DefaultMaterial;
					}
				}
			}
		}
	}

	return NumRefrencesCleared;
}
