/**
 * Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
 */

using System;
using System.Collections.Generic;
using System.IO;
using System.Xml;
using System.Xml.XPath;
using System.Linq;
using System.Diagnostics;
using System.Runtime.Serialization;
using System.Runtime.Serialization.Json;
using System.Text;

namespace UnrealBuildTool
{
	/** A Visual C++ project. */
	class VCProject
	{
		[DataContract]
		internal sealed class SourceItem
		{
			[DataMember(IsRequired = true)] public string FullPath { get; set; }
			[DataMember] public string ExcludedFromBuild { get; set; }
			[DataMember] public string FloatingPointModel { get; set; }
			public bool Included { get { return !String.Equals(ExcludedFromBuild, "true", StringComparison.OrdinalIgnoreCase); } }
		}

		[DataContract]
		internal sealed class Inventory
		{
			[DataMember] public SourceItem[] ClCompile { get; set; }
			[DataMember] public SourceItem[] ResourceCompile { get; set; }
			[DataMember] public SourceItem[] ProjectReference { get; set; }
			public IEnumerable<SourceItem> Sources { get { return (ClCompile ?? new SourceItem[0]).Concat(ResourceCompile ?? new SourceItem[0]).Where(i => i.Included); } }
		}

		[DataContract]
		sealed class Evaluation
		{
			[DataMember(IsRequired = true)] public Inventory Items { get; set; }
		}

		static Inventory Evaluate(string project, string configuration)
		{
			var start = new ProcessStartInfo(VCToolChain.GetDotNetFrameworkToolPath(CPPTargetPlatform.Win32, "MSBuild"),
				"\"" + project + "\" -nologo -verbosity:quiet -getItem:ClCompile,ResourceCompile,ProjectReference -p:Platform=Win32 -p:Configuration=\"" + configuration + "\"");
			start.WorkingDirectory = Path.GetDirectoryName(project);
			start.UseShellExecute = false;
			start.CreateNoWindow = true;
			start.RedirectStandardOutput = start.RedirectStandardError = true;
			var errors = new StringBuilder();
			using (var process = new Process { StartInfo = start })
			{
				process.ErrorDataReceived += (sender, e) => { if (e.Data != null) errors.AppendLine(e.Data); };
				process.Start();
				process.BeginErrorReadLine();
				string json = process.StandardOutput.ReadToEnd();
				process.WaitForExit();
				if (process.ExitCode != 0)
					throw new BuildException("Cannot evaluate {0} ({1}|Win32): {2} {3}", project, configuration, errors, json);
				using (var stream = new MemoryStream(Encoding.UTF8.GetBytes(json)))
					return ((Evaluation)new DataContractJsonSerializer(typeof(Evaluation)).ReadObject(stream)).Items;
			}
		}

		public static void ResolveReferences(List<UE3ProjectDesc> projects, string configuration)
		{
			var known = new HashSet<string>(StringComparer.OrdinalIgnoreCase);
			for (int i = 0; i < projects.Count; ++i)
			{
				var project = projects[i];
				project.ProjectPath = Path.GetFullPath(project.ProjectPath);
				known.Add(project.ProjectPath);
				project.BuildItems = Evaluate(project.ProjectPath, configuration);
				foreach (var reference in project.BuildItems.ProjectReference ?? new SourceItem[0])
				{
					if (reference.Included && known.Add(reference.FullPath))
						projects.Add(new UE3ProjectDesc(reference.FullPath));
				}
			}
		}

		/** Reads the list of files in a project from the specified project file. */
		public static List<string> GetProjectFiles(string ProjectPath)
		{
			using (FileStream ProjectStream = new FileStream(ProjectPath, FileMode.Open, FileAccess.Read))
			{
				// Parse the project's root node.
				XPathDocument Doc = new XPathDocument(ProjectStream);
				XPathNavigator Nav = Doc.CreateNavigator();

// 				XPathNavigator Version = Nav.SelectSingleNode("/VisualStudioProject/@Version");
// 				if (Version != null && (Version.Value =="10.00" || Version.Value == "10,00"))
// 				{
// 					XPathNodeIterator Iter = Nav.Select("/VisualStudioProject/Files//File/@RelativePath");
// 					List<string> RelativeFilePaths = new List<string>(Iter.Count);
// 					foreach (XPathNavigator It in Iter)
// 					{
// 						RelativeFilePaths.Add(It.Value);
// 					}
// 					return RelativeFilePaths;
// 				}

				var MyNameTable = new NameTable();
				var NSManager = new XmlNamespaceManager( MyNameTable );
				NSManager.AddNamespace( "ns", "http://schemas.microsoft.com/developer/msbuild/2003" );

				XPathNavigator MSBuildProjVersion = Nav.SelectSingleNode( "/ns:Project/@ToolsVersion", NSManager );
				if( MSBuildProjVersion != null && ( MSBuildProjVersion.Value == "4.0" || MSBuildProjVersion.Value == "4,0" ) )
				{
					XPathNodeIterator Iter = Nav.Select( "/ns:Project/ns:ItemGroup/ns:ClCompile/@Include", NSManager );
					List<string> RelativeFilePaths = new List<string>( Iter.Count );
					foreach (XPathNavigator It in Iter)
					{
						RelativeFilePaths.Add( It.Value );
					}

					XPathNodeIterator MMIter = Nav.Select( "/ns:Project/ns:ItemGroup/ns:None/@Include", NSManager );
					foreach (XPathNavigator It in MMIter)
					{
						if ((It.Value.EndsWith(".m") == true) ||
							(It.Value.EndsWith(".mm") == true))
						{
							RelativeFilePaths.Add(It.Value);
						}
					}
                    
                    XPathNodeIterator RCIter = Nav.Select("/ns:Project/ns:ItemGroup/ns:ResourceCompile/@Include", NSManager);
                    foreach (XPathNavigator It in RCIter)
                    {
                        RelativeFilePaths.Add(It.Value);
                    }

                    return RelativeFilePaths;
				}
			}
			return new List<string>();
		}
	}

	/** A Visual C# project. */
	class VCSharpProject
	{
		/** Reads the list of dependencies from the specified project file. */
		public static List<string> GetProjectFiles(string ProjectPath)
		{
			List<string> RelativeFilePaths = new List<string>();
			XmlDocument Doc = new XmlDocument();
			Doc.Load(ProjectPath);
				
			var Tags = new string[]{ "Compile", "Page", "Resource" };
			foreach( var Tag in Tags )
			{
				var Elements = Doc.GetElementsByTagName( Tag );	
				foreach( XmlElement Element in Elements )
				{		
					RelativeFilePaths.Add( Element.GetAttribute("Include") );
				}
			}

			return RelativeFilePaths;
		}
	}
}
