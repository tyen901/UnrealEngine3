#include "../../UnrealEd/Inc/Editor.h"

namespace UE3::RetailEditor { UBOOL DefersInterchangeEditChange(); }

class UTextureMovieFactory : public UFactory
{
	DECLARE_CLASS_INTRINSIC(UTextureMovieFactory,UFactory,CLASS_CollapseCategories,Editor)

	BYTE MovieStreamSource;

	UTextureMovieFactory();
	void StaticConstructor();
	void InitializeIntrinsicPropertyValues();
	UObject* FactoryCreateBinary(UClass* Class, UObject* InParent, FName Name, EObjectFlags Flags,
		UObject* Context, const TCHAR* Type, const BYTE*& Buffer, const BYTE* BufferEnd,
		FFeedbackContext* Warn) override;
};

IMPLEMENT_CLASS(UTextureMovieFactory);

static_assert(sizeof(UTextureMovieFactory) == 0x74);
static_assert(offsetof(UTextureMovieFactory, MovieStreamSource) == 0x70);

UTextureMovieFactory::UTextureMovieFactory()
{
	bEditorImport = TRUE;
}

void UTextureMovieFactory::StaticConstructor()
{
	new(GetClass()->HideCategories) FName(NAME_Object);

	UEnum* StreamSource = new(GetClass(), TEXT("MovieStreamSource"), RF_Public) UEnum();
	TArray<FName> Names;
	Names.AddItem(FName(TEXT("MovieStream_File")));
	Names.AddItem(FName(TEXT("MovieStream_Memory")));
	StreamSource->SetEnums(Names);
	new(GetClass(), TEXT("MovieStreamSource"), RF_Public)
		UByteProperty(CPP_PROPERTY(MovieStreamSource), TEXT("Movie"), CPF_Edit, StreamSource);
}

void UTextureMovieFactory::InitializeIntrinsicPropertyValues()
{
	SupportedClass = UTextureMovie::StaticClass();
	Formats.AddItem(TEXT("bik;Bink Movie"));
	bCreateNew = FALSE;
}

UObject* UTextureMovieFactory::FactoryCreateBinary(UClass* Class, UObject* InParent, FName Name, EObjectFlags Flags,
	UObject* Context, const TCHAR* Type, const BYTE*& Buffer, const BYTE* BufferEnd,
	FFeedbackContext* Warn)
{
	if (appStricmp(Type, TEXT("BIK")) != 0)
	{
		Warn->Logf(NAME_Error, TEXT("Bad movie format for movie import"));
		return NULL;
	}

	UClass* DecoderClass = StaticLoadClass(UCodecMovie::StaticClass(), NULL, TEXT("Engine.CodecMovieBink"),
		NULL, LOAD_None, NULL);
	if (!DecoderClass || !DecoderClass->GetDefaultObject<UCodecMovie>()->IsSupported())
	{
		return NULL;
	}

	UTextureMovie* Movie = CastChecked<UTextureMovie>(StaticConstructObject(Class, InParent, Name, Flags));
	Movie->DecoderClass = DecoderClass;
	Movie->MovieStreamSource = MovieStreamSource;
	Movie->Data.Lock(LOCK_READ_WRITE);
	const INT Length = BufferEnd - Buffer;
	appMemcpy(Movie->Data.Realloc(Length), Buffer, Length);
	Movie->Data.Unlock();
	// The two-pass importer notifies after the authored properties are applied.
	if (!UE3::RetailEditor::DefersInterchangeEditChange())
		Movie->PostEditChange();
	return Movie;
}

namespace UE3::RetailEditor
{
	UClass* StaticClassTextureMovieFactory() { return UTextureMovieFactory::StaticClass(); }
}
