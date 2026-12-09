#pragma once

// Explicit native export declarations can be outside the serialized world graph.
// A scoped authoring save roots them without changing object flags or references.
namespace UE3::Package
{
    TArray<UObject*>*& AdditionalSaveRoots();
    UBOOL& SavingUnpublishedPackage();
}
