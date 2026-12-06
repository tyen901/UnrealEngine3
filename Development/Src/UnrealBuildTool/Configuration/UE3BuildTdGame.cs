using System;
using System.Collections.Generic;
using System.IO;

namespace UnrealBuildTool
{
	// The PC launch project owns the native package references for the retail target.
	sealed class UE3BuildTdGame : UE3BuildGame, IInstalledEngineGame
	{
		public string Root { get; private set; }
		public string ExecutablePath { get { return Path.Combine(Root, "Binaries", "MirrorsEdgeRetail.exe"); } }

		public void SetProjectRoot(string root) { Root = root; }

		public string GetGameName() { return "TdGame"; }
		public string GetSubPlatform() { return ""; }
		public string GetDesiredOnlineSubsystem(CPPEnvironment env, UnrealTargetPlatform platform) { return "PC"; }
		public bool ShouldCompileES2() { return false; }
		public bool ShouldCompilePhysXMobile() { return false; }
		public void GetGameSpecificGlobalEnvironment(CPPEnvironment env, UnrealTargetPlatform platform) { }
		public void GetGameSpecificPlatformConfigurationEnvironment(CPPEnvironment env, LinkEnvironment link) { }
		public FileItem GetXEXConfigFile() { throw new BuildException("TdGame is a Win32 target."); }

		public void SetUpGameEnvironment(CPPEnvironment env, LinkEnvironment link, List<UE3ProjectDesc> projects)
		{
			projects.Add(new UE3ProjectDesc(Path.Combine(Root, "Development", "Src", "Launch", "PCLaunch-TdGame.vcxproj")));
		}
	}
}
