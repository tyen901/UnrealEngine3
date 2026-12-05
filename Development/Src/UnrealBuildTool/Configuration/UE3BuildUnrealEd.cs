using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.Linq;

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
			Environment.IncludePaths.Add("Launch/Resources");
			UE3BuildConfiguration.bCompilePerforce = false;
			UE3BuildConfiguration.bCompileFaceFX = false;
			UE3BuildConfiguration.bCompileScaleform = false;
			UE3BuildConfiguration.bCompileBink = false;
		}

		public void GetGameSpecificPlatformConfigurationEnvironment(CPPEnvironment Environment, LinkEnvironment Link)
		{
			SetUpWin32Physics(Environment, Link);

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

		private static string GetOptionalSdkPath(string Variable)
		{
			string PathValue = System.Environment.GetEnvironmentVariable(Variable);
			if (string.IsNullOrEmpty(PathValue))
				return null;
			if (!Path.IsPathRooted(PathValue) || !Directory.Exists(PathValue))
				throw new BuildException("{0} must name an existing absolute SDK directory: {1}", Variable, PathValue);
			return Path.GetFullPath(PathValue);
		}

		private static FileItem RequireSdkFile(string Root, string RelativePath)
		{
			string FilePath = Path.Combine(Root, RelativePath);
			FileItem Result = FileItem.GetExistingItemByPath(FilePath);
			if (Result == null || Result.Length == 0)
				throw new BuildException("Missing Win32 physics SDK file: {0}", FilePath);
			return Result;
		}

		private static void AddPhysicsLibrary(LinkEnvironment Link, string Root, string RelativePath)
		{
			FileItem Library = RequireSdkFile(Root, RelativePath);
			string LibraryPath = Path.GetDirectoryName(Library.AbsolutePath);
			if (!Link.LibraryPaths.Contains(LibraryPath))
				Link.LibraryPaths.Add(LibraryPath);
			Link.PrerequisiteFiles.Add(Library);
		}

		private static void AddPhysicsRuntime(LinkEnvironment Link, string Root, string Name, Version ExpectedVersion = null)
		{
			FileItem Runtime = RequireSdkFile(Root, Name);
			using (BinaryReader Reader = new BinaryReader(File.OpenRead(Runtime.AbsolutePath)))
			{
				const int DosMagic = 0x5a4d;
				const int PeHeaderOffset = 0x3c;
				const int PeSignature = 0x00004550;
				const int I386Machine = 0x014c;
				bool IsWin32 = Reader.BaseStream.Length >= PeHeaderOffset + sizeof(int) && Reader.ReadUInt16() == DosMagic;
				if (IsWin32)
				{
					Reader.BaseStream.Position = PeHeaderOffset;
					int Header = Reader.ReadInt32();
					IsWin32 = Header >= PeHeaderOffset + sizeof(int) && Header <= Reader.BaseStream.Length - sizeof(int) - sizeof(ushort);
					if (IsWin32)
					{
						Reader.BaseStream.Position = Header;
						IsWin32 = Reader.ReadInt32() == PeSignature && Reader.ReadUInt16() == I386Machine;
					}
				}
				if (!IsWin32)
					throw new BuildException("Physics runtime must be a Win32 (x86) PE file: {0}", Runtime.AbsolutePath);
			}
			if (ExpectedVersion != null)
			{
				FileVersionInfo Info = FileVersionInfo.GetVersionInfo(Runtime.AbsolutePath);
				Version ActualVersion = new Version(Info.FileMajorPart, Info.FileMinorPart, Info.FileBuildPart, Info.FilePrivatePart);
				if (!ExpectedVersion.Equals(ActualVersion))
					throw new BuildException("Expected {0} version {1}, found {2} in {3}.", Name, ExpectedVersion, ActualVersion, Runtime.AbsolutePath);
			}
			Link.RuntimeDependencies.Add(Runtime);
		}

		private static void SetUpWin32Physics(CPPEnvironment Environment, LinkEnvironment Link)
		{
			string PhysX = GetOptionalSdkPath("UE3_PHYSX2_SDK");
			string PhysX3Include = GetOptionalSdkPath("UE3_APEX_PHYSX3_INCLUDE");
			string Cuda = GetOptionalSdkPath("UE3_PHYSX_CUDA_BIN");
			if (PhysX == null && (PhysX3Include != null || Cuda != null))
				throw new BuildException("Set UE3_PHYSX2_SDK before specifying APEX headers or a CUDA runtime directory.");

			Environment.Definitions.Add(PhysX == null ? "WITH_NOVODEX=0" : "WITH_NOVODEX=1");
			Environment.Definitions.Add(PhysX3Include == null ? "WITH_APEX=0" : "WITH_APEX=1");

			if (PhysX != null)
			{
				string Dlls = Path.Combine(PhysX, "Bin/Win32");
				RequireSdkFile(PhysX, "SDKs/Physics/Include/NxPhysics.h");
				RequireSdkFile(PhysX, "SDKs/PhysXExtensions/include/NxExtensionQuickLoad.h");
				RequireSdkFile(PhysX, "SDKs/TetraMaker/NxTetra/NxTetra.h");
				RequireSdkFile(PhysX, "Nxd/include/NxdScene.h");
				UE3BuildTarget.AddPhysXIncludePaths(Environment.IncludePaths, PhysX);
				AddPhysicsLibrary(Link, PhysX, "SDKs/lib/win32/PhysXCooking.lib");
				AddPhysicsLibrary(Link, PhysX, "SDKs/lib/win32/PhysXExtensions.lib");
				AddPhysicsLibrary(Link, PhysX, "SDKs/lib/win32/PhysXLoader.lib");
				AddPhysicsLibrary(Link, PhysX, "Nxd/lib/win32/libnxdoublebuffered_release.lib");
				Link.DelayLoadDLLs.Add("PhysXLoader.dll");

				Version SdkVersion = new Version(2, 8, 4, 6);
				AddPhysicsRuntime(Link, Dlls, "PhysXCooking.dll", SdkVersion);
				AddPhysicsRuntime(Link, Dlls, "PhysXCore.dll", SdkVersion);
				AddPhysicsRuntime(Link, Dlls, "PhysXLoader.dll", SdkVersion);
				AddPhysicsRuntime(Link, Dlls, "PhysXDevice.dll");
				AddPhysicsRuntime(Link, Dlls, "PhysXExtensions.dll");
				AddPhysicsRuntime(Link, Dlls, "NxCharacter.dll");
				AddPhysicsRuntime(Link, Cuda ?? Dlls, "cudart32_41_22.dll");

				if (PhysX3Include != null)
				{
					string Apex = Path.Combine(PhysX, "APEX");
					RequireSdkFile(PhysX3Include, "foundation/Px.h");
					RequireSdkFile(PhysX3Include, "pxtask/PxCudaContextManager.h");
					RequireSdkFile(PhysX3Include, "pxtask/PxTaskManager.h");
					RequireSdkFile(Apex, "framework/public/NxApexSDK.h");
					UE3BuildTarget.AddApexIncludePaths(Environment.IncludePaths, Apex, PhysX3Include);
					AddPhysicsLibrary(Link, Apex, "lib/vc10win32-PhysX_2.8.4/ApexFrameworkCHECKED_x86.lib");

					Version ApexVersion = new Version(1, 2, 1, 22);
					foreach (string Module in new[] {
						"ApexFrameworkCHECKED_x86.dll",
						"APEX_ClothingCHECKED_x86.dll", "APEX_ClothingGPUCHECKED_x86.dll",
						"APEX_DestructibleCHECKED_x86.dll",
						"APEX_Clothing_LegacyCHECKED_x86.dll", "APEX_Common_LegacyCHECKED_x86.dll",
						"APEX_Destructible_LegacyCHECKED_x86.dll", "APEX_Framework_LegacyCHECKED_x86.dll",
					})
						AddPhysicsRuntime(Link, Dlls, Module, ApexVersion);
					AddPhysicsRuntime(Link, Dlls, "PhysX3GpuCHECKED_x86.dll");
				}
			}

			// UBT's action graph uses timestamps, so changing SDK roots or disabling the SDK must invalidate objects.
			FileItem PhysicsConfiguration = FileItem.CreateIntermediateTextFile(
				Path.GetFullPath(Path.Combine(Environment.OutputDirectory, "PhysicsSdk.txt")),
				string.Join("\n", new[] { PhysX ?? "", PhysX3Include ?? "", Cuda ?? "" }) + "\n");
			Environment.PrerequisiteFiles.Add(PhysicsConfiguration);
			Link.PrerequisiteFiles.Add(PhysicsConfiguration);
		}

		private static void CompileTetraMaker(CPPEnvironment Environment, LinkEnvironment Link, string PhysX)
		{
			string SourceRoot = Path.Combine(PhysX, "SDKs/TetraMaker");
			FileItem Project = RequireSdkFile(SourceRoot, "NxTetra/NxTetra.vcxproj");
			string ProjectDirectory = Path.GetDirectoryName(Project.AbsolutePath);
			List<FileItem> Sources = VCProject.GetProjectFiles(Project.AbsolutePath)
				.Where(Source => Path.GetExtension(Source).Equals(".cpp", StringComparison.OrdinalIgnoreCase))
				.Select(Source => RequireSdkFile(ProjectDirectory, Source)).ToList();
			if (Sources.Count == 0)
				throw new BuildException("No NxTetra source files found in {0}.", Project.AbsolutePath);

			CPPEnvironment Tetra = new CPPEnvironment(Environment);
			Tetra.OutputDirectory = Path.Combine(Tetra.OutputDirectory, "NxTetra");
			Tetra.AdditionalArguments = " /std:c++14 /WX-";
			Tetra.Definitions.Add("NXTETRA_EXPORTS");
			Tetra.IncludePaths.InsertRange(0, new[] {
				ProjectDirectory, SourceRoot, Path.Combine(SourceRoot, "Math3d"), Path.Combine(SourceRoot, "Meshes"),
			});
			Tetra.PrerequisiteFiles.Add(Project);
			Link.InputFiles.AddRange(Tetra.CompileFiles(Sources).ObjectFiles);
		}

		public void SetUpGameEnvironment(CPPEnvironment Environment, LinkEnvironment Link, List<UE3ProjectDesc> Projects)
		{
			Environment.Definitions.Add("GAMENAME=UNREALEDITOR");
			string PhysX = GetOptionalSdkPath("UE3_PHYSX2_SDK");
			if (PhysX != null)
				CompileTetraMaker(Environment, Link, PhysX);
		}
	}
}
