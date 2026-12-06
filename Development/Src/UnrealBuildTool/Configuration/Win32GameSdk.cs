using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Runtime.Serialization;
using System.Runtime.Serialization.Json;

namespace UnrealBuildTool
{
	[DataContract]
	class EngineRuntimeSdk
	{
		[DataMember(IsRequired = true)] public string configuration { get; set; }
		[DataMember(IsRequired = true)] public string compiler { get; set; }
		[DataMember(IsRequired = true)] public string linker { get; set; }
		[DataMember(IsRequired = true)] public string[] compileOptions { get; set; }
		[DataMember(IsRequired = true)] public string[] linkOptions { get; set; }
		[DataMember(IsRequired = true)] public string[] includes { get; set; }
		[DataMember(IsRequired = true)] public string[] definitions { get; set; }
		[DataMember(IsRequired = true)] public string[] linkInputs { get; set; }
		[DataMember] public string[] systemIncludes { get; set; }
		[DataMember] public string[] wholeArchiveInputs { get; set; }
		[DataMember] public string[] generatedInputs { get; set; }
		[DataMember(IsRequired = true)] public string[] runtimeDlls { get; set; }

		public static EngineRuntimeSdk Read(string manifest, UnrealTargetConfiguration configuration)
		{
			using (Stream input = File.OpenRead(manifest))
			{
				var sdk = (EngineRuntimeSdk)new DataContractJsonSerializer(typeof(EngineRuntimeSdk)).ReadObject(input);
				if (!String.Equals(sdk.configuration, configuration.ToString(), StringComparison.OrdinalIgnoreCase))
					throw new BuildException("Requested {0}, but {1} describes {2}.", configuration, manifest, sdk.configuration);
				sdk.systemIncludes = sdk.systemIncludes ?? new string[0];
				sdk.wholeArchiveInputs = sdk.wholeArchiveInputs ?? new string[0];
				sdk.generatedInputs = sdk.generatedInputs ?? new string[0];
				return sdk;
			}
		}
	}

	// Lays out the Win32 compiler, archives and prerequisites prepared by the engine.
	sealed class Win32GameSdk
	{
		readonly string SdkDirectory;
		public readonly string Manifest;

		public Win32GameSdk(string sdkDirectory)
		{
			SdkDirectory = Path.GetFullPath(sdkDirectory);
			Manifest = Path.Combine(SdkDirectory, "UE3Runtime.json");
		}

		static FileItem RequiredFile(string path)
		{
			FileItem file = FileItem.GetExistingItemByPath(path);
			if (file == null)
				throw new BuildException("Build input does not exist: {0}", path);
			return file;
		}

		string SdkPath(string path)
		{
			return Path.GetFullPath(Path.Combine(SdkDirectory, path));
		}

		static string Quote(string value)
		{
			if (value.IndexOf('"') >= 0 || value.IndexOfAny(new char[] {'\r', '\n'}) >= 0)
				throw new BuildException("Invalid build argument: {0}", value);
			int trailing = value.Length - value.TrimEnd('\\').Length;
			return "\"" + value + new string('\\', trailing) + "\"";
		}

		public void Configure(CPPEnvironment environment, LinkEnvironment link, UnrealTargetConfiguration configuration)
		{
			var sdk = EngineRuntimeSdk.Read(Manifest, configuration);
			environment.CompilerPath = RequiredFile(SdkPath(sdk.compiler)).AbsolutePath;
			environment.AdditionalArguments = " " + String.Join(" ", sdk.compileOptions.Select(Quote));
			environment.IncludePaths.AddRange(sdk.includes.Select(SdkPath));
			environment.SystemIncludePaths.AddRange(sdk.systemIncludes.Select(SdkPath));
			environment.Definitions.AddRange(sdk.definitions);
			environment.PrerequisiteFiles.AddRange(sdk.generatedInputs.Select(p => RequiredFile(SdkPath(p))));

			environment.PrerequisiteFiles.Add(RequiredFile(Manifest));

			link.LinkerPath = RequiredFile(SdkPath(sdk.linker)).AbsolutePath;
			link.LinkArguments = String.Join(" ", sdk.linkOptions.Select(Quote));
			link.WholeArchiveInputs.UnionWith(sdk.wholeArchiveInputs.Select(SdkPath));
			foreach (string input in sdk.linkInputs)
			{
				// Bare SDK library names are resolved by the Windows developer environment.
				if (Path.GetFileName(input) == input && !File.Exists(SdkPath(input)))
					link.AdditionalLibraries.Add(input);
				else
					link.InputFiles.Add(RequiredFile(SdkPath(input)));
			}
			link.RuntimeDependencies.AddRange(sdk.runtimeDlls.Select(p => RequiredFile(SdkPath(p))));
			link.PrerequisiteFiles.Add(RequiredFile(Manifest));
		}
	}
}
