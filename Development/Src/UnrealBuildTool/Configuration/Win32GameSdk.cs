using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Runtime.Serialization;
using System.Runtime.Serialization.Json;
using System.Security.Cryptography;
using System.Text;
using System.Xml;

namespace UnrealBuildTool
{
	[DataContract]
	class EngineRuntimeSdk
	{
		[DataMember(IsRequired = true)] public string configuration;
		[DataMember(IsRequired = true)] public string compiler;
		[DataMember(IsRequired = true)] public string linker;
		[DataMember(IsRequired = true)] public string[] compileOptions;
		[DataMember(IsRequired = true)] public string[] linkOptions;
		[DataMember(IsRequired = true)] public string[] includes;
		[DataMember(IsRequired = true)] public string[] definitions;
		[DataMember(IsRequired = true)] public string[] linkInputs;
		[DataMember] public string[] systemIncludes;
		[DataMember] public string[] wholeArchiveInputs;
		[DataMember] public string[] generatedInputs;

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

		static XmlDocument Load(string project)
		{
			XmlDocument document = new XmlDocument();
			document.XmlResolver = null;
			document.Load(project);
			return document;
		}

		static XmlNamespaceManager MSBuild(XmlDocument document)
		{
			var ns = new XmlNamespaceManager(document.NameTable);
			ns.AddNamespace("p", "http://schemas.microsoft.com/developer/msbuild/2003");
			return ns;
		}

		public static void AddProject(string project, List<UE3ProjectDesc> projects)
		{
			project = Path.GetFullPath(project);
			if (projects.Any(existing => String.Equals(existing.ProjectPath, project, StringComparison.OrdinalIgnoreCase)))
				return;
			projects.Add(new UE3ProjectDesc(project));
			var document = Load(project);
			foreach (XmlElement item in document.SelectNodes("/p:Project/p:ItemGroup/p:ProjectReference", MSBuild(document)))
				AddProject(Path.Combine(Path.GetDirectoryName(project), item.GetAttribute("Include")), projects);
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

		static string ObjectDirectory(string outputDirectory, string projectDirectory, string sourceDirectory)
		{
			if (String.Equals(sourceDirectory, projectDirectory, StringComparison.OrdinalIgnoreCase))
				return outputDirectory;
			string prefix = projectDirectory + Path.DirectorySeparatorChar;
			if (sourceDirectory.StartsWith(prefix, StringComparison.OrdinalIgnoreCase))
				return Path.Combine(outputDirectory, sourceDirectory.Substring(prefix.Length));

			// Distinct external source directories can have files with the same name.
			// Keep their object files in the project's intermediates without replaying "..".
			using (var sha = SHA256.Create())
			{
				byte[] digest = sha.ComputeHash(Encoding.UTF8.GetBytes(sourceDirectory.ToUpperInvariant()));
				return Path.Combine(outputDirectory, "External", BitConverter.ToString(digest, 0, 8).Replace("-", ""));
			}
		}

		public void Compile(List<UE3ProjectDesc> projects, CPPEnvironment environment, LinkEnvironment link, UnrealTargetConfiguration configuration)
		{
			var sdk = EngineRuntimeSdk.Read(Manifest, configuration);
			environment.CompilerPath = RequiredFile(SdkPath(sdk.compiler)).AbsolutePath;
			environment.AdditionalArguments = " " + String.Join(" ", sdk.compileOptions.Select(Quote));
			environment.IncludePaths.AddRange(sdk.includes.Select(SdkPath));
			environment.SystemIncludePaths.AddRange(sdk.systemIncludes.Select(SdkPath));
			environment.Definitions.AddRange(sdk.definitions);
			environment.PrerequisiteFiles.AddRange(sdk.generatedInputs.Select(p => RequiredFile(SdkPath(p))));

			foreach (var descriptor in projects)
			{
				string project = descriptor.ProjectPath;
				var module = new CPPEnvironment(environment);
				string package = Path.GetDirectoryName(project);
				module.OutputDirectory = Path.Combine(environment.OutputDirectory, Path.GetFileNameWithoutExtension(project));
				var doc = Load(project);
				var ns = MSBuild(doc);
				var items = doc.SelectNodes("/p:Project/p:ItemGroup/p:ClCompile | /p:Project/p:ItemGroup/p:ResourceCompile", ns);
				if (items.Count == 0)
					throw new BuildException("Native project has no build items: {0}", project);
				var environments = new Dictionary<string, CPPEnvironment>(StringComparer.OrdinalIgnoreCase);
				foreach (XmlElement item in items)
				{
					var source = RequiredFile(Path.Combine(package, item.GetAttribute("Include")));
					string sourceDirectory = Path.GetDirectoryName(source.AbsolutePath);
					XmlNode fp = item.SelectSingleNode("p:FloatingPointModel", ns);
					string mode = fp == null ? "" : fp.InnerText.ToLowerInvariant();
					string key = sourceDirectory + "|" + mode;
					CPPEnvironment tu;
					if (!environments.TryGetValue(key, out tu))
					{
						tu = new CPPEnvironment(module);
						tu.OutputDirectory = ObjectDirectory(module.OutputDirectory, package, sourceDirectory);
						tu.IncludePaths.Insert(0, sourceDirectory);
						if (mode.Length != 0)
						{
							if (mode != "strict" && mode != "precise" && mode != "fast")
								throw new BuildException("Unknown floating point model in {0}: {1}", project, mode);
							tu.AdditionalArguments += " /fp:" + mode;
						}
						environments.Add(key, tu);
					}
					var files = new List<FileItem> { source };
					var compiled = item.LocalName == "ResourceCompile" ? tu.CompileRCFiles(files) : tu.CompileFiles(files);
					link.InputFiles.AddRange(compiled.ObjectFiles);
				}
				link.PrerequisiteFiles.Add(RequiredFile(project));
			}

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
			link.PrerequisiteFiles.Add(RequiredFile(Manifest));
		}
	}
}
