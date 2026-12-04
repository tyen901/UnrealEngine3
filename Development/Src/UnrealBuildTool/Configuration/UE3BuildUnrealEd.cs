using System;
using System.Collections.Generic;
using System.IO;

namespace UnrealBuildTool
{
	class UE3BuildUnrealEd : UE3BuildGame
	{
		public string GetGameName() { return "UnrealEd"; }
		public string GetSubPlatform() { return ""; }
		public string GetDesiredOnlineSubsystem(CPPEnvironment Environment, UnrealTargetPlatform Platform) { return "PC"; }
		public bool ShouldCompileES2() { return false; }
		public bool ShouldCompilePhysXMobile() { return false; }
		public FileItem GetXEXConfigFile() { throw new NotSupportedException("UnrealEd targets Windows."); }

		public void GetGameSpecificGlobalEnvironment(CPPEnvironment Environment, UnrealTargetPlatform Platform)
		{
			if (Platform != UnrealTargetPlatform.Win32)
				throw new BuildException("UnrealEd requires Win32.");
			Environment.AdditionalArguments += " /std:c++20 /permissive /Zc:twoPhase- /WX-";
			Environment.Definitions.Add("UE3_GENERIC_EDITOR=1");
			Environment.Definitions.Add("WITH_NOVODEX=0");
			Environment.Definitions.Add("WITH_APEX=0");
			Environment.IncludePaths.Add("Launch/Resources");
			UE3BuildConfiguration.bCompilePerforce = false;
			UE3BuildConfiguration.bCompileFaceFX = false;
			UE3BuildConfiguration.bCompileScaleform = false;
			UE3BuildConfiguration.bCompileBink = false;
		}

		public void GetGameSpecificPlatformConfigurationEnvironment(CPPEnvironment Environment, LinkEnvironment Link)
		{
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

		public void SetUpGameEnvironment(CPPEnvironment Environment, LinkEnvironment Link, List<UE3ProjectDesc> Projects)
		{
			Environment.Definitions.Add("GAMENAME=UNREALEDITOR");
		}
	}
}
