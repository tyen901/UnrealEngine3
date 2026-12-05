class SpeechRecognition extends Object
	native
	collapsecategories
	hidecategories(Object);

struct native RecognisableWord
{
	var() int Id;
	var() string ReferenceWord;
	var() string PhoneticWord;
};

struct native RecogVocabulary
{
	var() array<RecognisableWord> WhoDictionary;
	var() array<RecognisableWord> WhatDictionary;
	var() array<RecognisableWord> WhereDictionary;
	var string VocabName;
	var array<byte> VocabData;
	var array<byte> WorkingVocabData;

	structcpptext
	{
		UBOOL CreateSpeechRecognitionData(class USpeechRecognition* Owner, FString Folder, INT Index);
		UBOOL LoadSpeechRecognitionData();
		void Clear();
		FString GetVocabName();
		void* GetVocabData();
		INT GetNumItems();
		INT GetResourceSize();
		void OutputDictionary(TArrayNoInit<struct FRecognisableWord>& Dictionary, FString& Line);
		UBOOL SaveDictionary(FString& TextFile);
		FString GetStringFromWordId(DWORD WordId);
		UBOOL InitSpeechRecognition(class USpeechRecognition* Owner);
	}
};

struct native RecogUserData
{
	var int ActiveVocabularies;
	var array<byte> UserData;
};

var() string Language;
var() float ConfidenceThreshhold;
var() array<RecogVocabulary> Vocabularies;
var array<byte> VoiceData;
var array<byte> WorkingVoiceData;
var array<byte> UserData;
var RecogUserData InstanceData[4];
var duplicatetransient transient bool bDirty;
var duplicatetransient transient bool bInitialised;
var duplicatetransient native const pointer FnxVoiceData;

cpptext
{
	UBOOL InitSpeechRecognition(INT MaxLocalTalkers);
	UBOOL ValidateRecognitionItem(BYTE* UniqueIDs, FRecognisableWord& Word);
	UBOOL ValidateRecognitionData();
	UBOOL CreateSpeechRecognitionData();
	DWORD RecogniseSpeech(DWORD UserIndex, SWORD* Samples, INT NumSamples);
	UBOOL SelectVocabularies(DWORD LocalTalker, DWORD VocabBitField);
	UBOOL GetResult(DWORD UserIndex, TArray<struct FSpeechRecognizedWord>& Words);
	FString GetStringFromWordId(DWORD WordId);
	virtual FString GetDesc();
	virtual FString GetDetailedDescription(INT InIndex);
	virtual INT GetResourceSize();
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent);
	virtual void PreSave();
	FString HandleError(INT Error);
	FString GetLanguageFolder();
}

defaultproperties
{
	Language="INT"
	ConfidenceThreshhold=50
}
