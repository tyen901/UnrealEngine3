/**
 * Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
 */

using System;
using System.Collections.Generic;
using System.IO;

namespace UnrealBuildTool
{
	class UE3BuildExampleGame : UE3BuildGame
	{
        /** Returns the singular name of the game being built ("ExampleGame", "UDKGame", etc) */
		public string GetGameName()
		{
			return "ExampleGame";
		}
		
		/** Returns a subplatform (e.g. dll) to disambiguate object files */
		public string GetSubPlatform()
		{
			return ( "" );
		}

		/** Get the desired OnlineSubsystem. */
		public string GetDesiredOnlineSubsystem( CPPEnvironment CPPEnv, UnrealTargetPlatform Platform )
		{
			string ForcedOSS = UE3BuildTarget.ForceOnlineSubsystem( Platform );
			if( ForcedOSS != null )
			{
				return ( ForcedOSS );
			}

			return ( "PC" );
		}

		/** Returns true if the game wants to have PC ES2 simulator (ie ES2 Dynamic RHI) enabled */
		public bool ShouldCompileES2()
		{
			return true;
		}

        /** Returns whether PhysX should be compiled on mobile platforms */
        public bool ShouldCompilePhysXMobile()
        {
            return UE3BuildConfiguration.bCompilePhysXWithMobile;
        }

		public void GetGameSpecificGlobalEnvironment(CPPEnvironment Environment, UnrealTargetPlatform Platform)
		{
			if (Platform != UnrealTargetPlatform.Win32)
				return;

			Environment.AdditionalArguments += " /std:c++20 /permissive /Zc:twoPhase- /WX-";
			Environment.Definitions.Add("WITH_NOVODEX=0");
			Environment.Definitions.Add("WITH_APEX=0");
			Environment.Definitions.Add("WITH_RECAST=0");
			Environment.Definitions.Add("WITH_TTS=0");
			Environment.Definitions.Add("WITH_SPEECH_RECOGNITION=0");
			Environment.IncludePaths.Add("Launch/Resources");
			UE3BuildConfiguration.bCompileFBX = false;
			UE3BuildConfiguration.bCompileRecast = false;
			UE3BuildConfiguration.bCompileFaceFXStudio = false;
			UE3BuildConfiguration.bCompilePerforce = false;
			UE3BuildConfiguration.bCompileFaceFX = false;
			UE3BuildConfiguration.bCompileScaleform = false;
			UE3BuildConfiguration.bCompileBink = false;
		}

		public void GetGameSpecificPlatformConfigurationEnvironment(CPPEnvironment Environment, LinkEnvironment Link)
		{
			if (Environment.TargetPlatform != CPPTargetPlatform.Win32)
				return;

			string Deps = System.Environment.GetEnvironmentVariable("UE3_EDITOR_DEPS");
			if (string.IsNullOrEmpty(Deps))
				throw new BuildException("Set UE3_EDITOR_DEPS to the source-built Win32 dependency directory.");
			string IncludeManifest = Path.Combine(Deps, "includes.txt");
			string LibraryManifest = Path.Combine(Deps, "libraries.txt");
			if (!File.Exists(IncludeManifest) || !File.Exists(LibraryManifest))
				throw new BuildException("Win32 editor dependencies are not configured in {0}.", Deps);

			foreach (string Include in File.ReadAllLines(IncludeManifest))
			{
				if (Include.Length == 0)
					continue;
				if (!Path.IsPathRooted(Include) || !Directory.Exists(Include))
					throw new BuildException("Missing Win32 editor include directory listed in {0}: {1}", IncludeManifest, Include);
				Environment.IncludePaths.Add(Include);
			}
			foreach (string Library in File.ReadAllLines(LibraryManifest))
			{
				if (Library.Length == 0)
					continue;
				FileItem LibraryFile = Path.IsPathRooted(Library) ? FileItem.GetExistingItemByPath(Library) : null;
				if (LibraryFile == null)
					throw new BuildException("Missing Win32 editor dependency listed in {0}: {1}", LibraryManifest, Library);
				Link.AdditionalLibraries.Add(LibraryFile.AbsolutePath);
				Link.PrerequisiteFiles.Add(LibraryFile);
			}
			Link.PrerequisiteFiles.Add(FileItem.GetItemByPath(LibraryManifest));

			string RuntimeManifest = Path.Combine(Deps, "dlls.txt");
			if (!File.Exists(RuntimeManifest))
				throw new BuildException("Win32 editor runtime dependencies are not configured in {0}.", Deps);
			foreach (string Runtime in File.ReadAllLines(RuntimeManifest))
			{
				if (Runtime.Length == 0)
					continue;
				FileItem RuntimeFile = Path.IsPathRooted(Runtime) ? FileItem.GetExistingItemByPath(Runtime) : null;
				if (RuntimeFile == null)
					throw new BuildException("Missing Win32 editor runtime dependency listed in {0}: {1}", RuntimeManifest, Runtime);
				Link.RuntimeDependencies.Add(RuntimeFile);
			}
		}

        /** Returns the xex.xml file for the given game */
		public FileItem GetXEXConfigFile()
		{
			return FileItem.GetExistingItemByPath("ExampleGame/Live/xex.xml");
		}

        /** Allows the game to add any additional environment settings before building */
		public void SetUpGameEnvironment(CPPEnvironment GameCPPEnvironment, LinkEnvironment FinalLinkEnvironment, List<UE3ProjectDesc> GameProjects)
		{
			GameCPPEnvironment.IncludePaths.Add("ExampleGame/Inc");
			GameProjects.Add(new UE3ProjectDesc("ExampleGame/ExampleGame.vcxproj"));

			if (UE3BuildConfiguration.bBuildEditor &&
				(GameCPPEnvironment.TargetPlatform == CPPTargetPlatform.Win32 || GameCPPEnvironment.TargetPlatform == CPPTargetPlatform.Win64))
			{
 				GameProjects.Add(new UE3ProjectDesc("ExampleEditor/ExampleEditor.vcxproj"));
 				GameCPPEnvironment.IncludePaths.Add("ExampleEditor/Inc");
			}

			GameCPPEnvironment.Definitions.Add("GAMENAME=EXAMPLEGAME");
			GameCPPEnvironment.Definitions.Add("IS_EXAMPLEGAME=1");

		}
	}
}
