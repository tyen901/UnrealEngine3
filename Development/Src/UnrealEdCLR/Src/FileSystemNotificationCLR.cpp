/*================================================================================
	FileSystemNotificationCLR.cpp: Code for watching directories for file notifications (file created, file changed)
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
================================================================================*/

#include "UnrealEdCLR.h"
#include "FileSystemNotificationShared.h"

#ifdef __cplusplus_cli

#include "ManagedCodeSupportCLR.h"
#include <msclr/lock.h>
#using <System.Core.dll>

using namespace System::IO;

/**
 * Struct to handle ref counting of "strings" and how many people care to listen for that extension
 */
ref class FFileFilter
{
public:
	String^ FilterString;
	int		RefCount;
};

/**
 * A wrapper class for listening to file system notification changes
 */
ref class MFileSystemNotificationWrapper
{
private:
	List <FileSystemWatcher^>^ Watchers;

	List <FFileFilter^>^ FileFilters;

	Object^ QueueLock;
	System::Collections::Generic::HashSet<String^>^ IncomingPaths;
	bool ProcessingEvents;
	FileSystemEventHandler^ ChangedHandler;
	RenamedEventHandler^ RenamedHandler;

public:
	/**
	 * default constructor
	 */
	MFileSystemNotificationWrapper()
	{
		Watchers    = gcnew List <FileSystemWatcher^>();
		FileFilters = gcnew List <FFileFilter^>();
		QueueLock = gcnew Object();
		IncomingPaths = gcnew System::Collections::Generic::HashSet<String^>(StringComparer::OrdinalIgnoreCase);
		ChangedHandler = gcnew FileSystemEventHandler(this, &MFileSystemNotificationWrapper::OnFileChanged);
		RenamedHandler = gcnew RenamedEventHandler(this, &MFileSystemNotificationWrapper::OnFileRenamed);

		//optional other directories for art depots, etc. Note: Should now be stored as an array to support spaces within folder names, but check old method first
		TArray<FString> FileListenerDirectories;
		GConfig->GetSingleLineArray(TEXT("FileListener"), TEXT("AdditionalFileListenerDirectories"), FileListenerDirectories, GEditorUserSettingsIni);
		if ( FileListenerDirectories.Num() < 2 )
		{
			GConfig->GetArray(TEXT("FileListener"), TEXT("AdditionalFileListenerDirectories"), FileListenerDirectories, GEditorUserSettingsIni);
		}

		//File watcher for the game directory
		FileListenerDirectories.AddItem(appRootDir());

		try
		{
			for (INT i = 0; i < FileListenerDirectories.Num(); ++i)
			{
				String^ DirectoryName = CLRTools::ToString(FileListenerDirectories(i));
				if (!Directory::Exists(DirectoryName))
				{
					warnf(NAME_Warning, TEXT("Invalid File Notification Directory %s."), *FileListenerDirectories(i));
					continue;
				}

				FileSystemWatcher^ Watcher = gcnew FileSystemWatcher(DirectoryName);
				Watchers->Add(Watcher);
				Watcher->NotifyFilter = NotifyFilters::LastWrite | NotifyFilters::CreationTime | NotifyFilters::FileName;
				Watcher->IncludeSubdirectories = true;
				Watcher->Changed += ChangedHandler;
				Watcher->Created += ChangedHandler;
				Watcher->Renamed += RenamedHandler;
			}
		}
		catch (System::Exception^)
		{
			StopWatching();
			throw;
		}
	}

	~MFileSystemNotificationWrapper()
	{
		StopWatching();
	}

	void ProcessEvents()
	{
		if (ProcessingEvents)
			return;

		System::Collections::Generic::HashSet<String^>^ Batch;
		{
			msclr::lock Guard(QueueLock);
			if (IncomingPaths == nullptr || IncomingPaths->Count == 0)
				return;
			Batch = IncomingPaths;
			IncomingPaths = gcnew System::Collections::Generic::HashSet<String^>(StringComparer::OrdinalIgnoreCase);
		}

		ProcessingEvents = true;
		try
		{
			for each (String^ FullPath in Batch)
			{
				if (IncomingPaths == nullptr)
					break;
				if (File::Exists(FullPath))
				{
					const FString Filename = CLRTools::ToFString(FullPath);
					GCallbackEvent->Send(CALLBACK_FileChanged, GFileManager->ConvertToRelativePath(*Filename), NULL);
				}
			}
		}
		finally
		{
			ProcessingEvents = false;
		}
	}

	void AddExtension(String^ InExtension)
	{
		msclr::lock Guard(QueueLock);
		for each (FFileFilter^ Filter in FileFilters)
		{
			if (String::Equals(Filter->FilterString, InExtension, StringComparison::OrdinalIgnoreCase))
			{
				++Filter->RefCount;
				return;
			}
		}
		const bool bStart = FileFilters->Count == 0;
		FFileFilter^ Filter = gcnew FFileFilter;
		Filter->FilterString = InExtension;
		Filter->RefCount = 1;
		FileFilters->Add(Filter);
		if (bStart)
		{
			for each (FileSystemWatcher^ Watcher in Watchers)
				Watcher->EnableRaisingEvents = true;
		}
	}

	bool RemoveExtension(String^ InExtension)
	{
		msclr::lock Guard(QueueLock);
		for (int Index = 0; Index < FileFilters->Count; ++Index)
		{
			FFileFilter^ Filter = FileFilters[Index];
			if (String::Equals(Filter->FilterString, InExtension, StringComparison::OrdinalIgnoreCase))
			{
				if (--Filter->RefCount == 0)
					FileFilters->RemoveAt(Index);
				break;
			}
		}
		return FileFilters->Count != 0;
	}

private:
	void StopWatching()
	{
		{
			msclr::lock Guard(QueueLock);
			IncomingPaths = nullptr;
		}

		for each (FileSystemWatcher^ Watcher in Watchers)
		{
			Watcher->EnableRaisingEvents = false;
			Watcher->Changed -= ChangedHandler;
			Watcher->Created -= ChangedHandler;
			Watcher->Renamed -= RenamedHandler;
			delete Watcher;
		}
		Watchers->Clear();
	}

	void QueueChange(String^ FullPath)
	{
		String^ Extension = System::IO::Path::GetExtension(FullPath);
		if (String::IsNullOrEmpty(Extension) || Extension->Length < 2)
			return;
		Extension = Extension->Substring(1);

		msclr::lock Guard(QueueLock);
		if (IncomingPaths != nullptr)
		{
			for each (FFileFilter^ Filter in FileFilters)
			{
				if (String::Equals(Filter->FilterString, Extension, StringComparison::OrdinalIgnoreCase))
				{
					IncomingPaths->Add(FullPath);
					break;
				}
			}
		}
	}

	void OnFileChanged(Object^ Owner, FileSystemEventArgs^ Args)
	{
		QueueChange(Args->FullPath);
	}

	void OnFileRenamed(Object^ Owner, RenamedEventArgs^ Args)
	{
		QueueChange(Args->FullPath);
	}
};

/**Global pointer to C# file notification class*/
GCRoot(MFileSystemNotificationWrapper^) GFileNotificationWrapper;

#endif  //__cplusplus_cli

/** Called from UUnrealEngine::Tick to send file notifications to avoid multiple events per file change */
void TickFileSystemNotifications()
{
#ifdef __cplusplus_cli
	if (GFileNotificationWrapper)
	{
		GFileNotificationWrapper->ProcessEvents();
	}
#endif
}


/**
 * Ensures that the file system notifications are active
 * @param InExtension - The extension of file to watch for
 * @param InStart - TRUE if this is a "turn on" event, FALSE if this is a "turn off" event
 */
void SetFileSystemNotification(const FString& InExtension, UBOOL InStart)
{
#ifdef __cplusplus_cli
	//if we're turning on file listening
	if (InStart)
	{
		//ensure a file notification object exists
		if (!GFileNotificationWrapper)
		{
			GFileNotificationWrapper = gcnew MFileSystemNotificationWrapper;
		}
		//add that extension to the ref counting
		GFileNotificationWrapper->AddExtension(CLRTools::ToString(InExtension));
	}
	else
	{
		//if we've ever started listening before, decrement ref count
		if (GFileNotificationWrapper && !GFileNotificationWrapper->RemoveExtension(CLRTools::ToString(InExtension)))
		{
			CloseFileSystemNotification();
		}
	}
#endif
}

/**
 * Helper function to enable and disable file listening used by the editor frame
 */
void SetFileSystemNotificationsForEditor(const UBOOL bTextureListenOnOff, const UBOOL bApexListenOnOff)
{
#ifdef __cplusplus_cli
	SetFileSystemNotification("tga", bTextureListenOnOff);
	SetFileSystemNotification("dds", bTextureListenOnOff);
	SetFileSystemNotification("png", bTextureListenOnOff);
	SetFileSystemNotification("psd", bTextureListenOnOff);
	SetFileSystemNotification("bmp", bTextureListenOnOff);
	SetFileSystemNotification("apb", bApexListenOnOff);
	SetFileSystemNotification("apx", bApexListenOnOff);
#endif
}

/**
 * Helper function to enable and disable file listening used by the anim set
 */
void SetFileSystemNotificationsForAnimSet(const UBOOL bAnimSetListenOnOff)
{
#ifdef __cplusplus_cli
	SetFileSystemNotification("psa", bAnimSetListenOnOff);
	SetFileSystemNotification("psk", bAnimSetListenOnOff);
	SetFileSystemNotification("fbx", bAnimSetListenOnOff);
#endif
}

/**
 * Shuts down global pointers before shut down
 */
void CloseFileSystemNotification()
{
#ifdef __cplusplus_cli
	MFileSystemNotificationWrapper^ Wrapper = GFileNotificationWrapper;
	GFileNotificationWrapper = nullptr;
	if (Wrapper != nullptr)
	{
		delete Wrapper;
	}
#endif
}

