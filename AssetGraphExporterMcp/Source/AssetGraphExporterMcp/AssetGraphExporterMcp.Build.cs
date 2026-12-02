// Asset Graph Exporter

using System.Diagnostics;
using System.IO;
using UnrealBuildTool;

public class AssetGraphExporterMcp : ModuleRules
{
	public AssetGraphExporterMcp(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"Json",
			"JsonUtilities",
			"AssetRegistry",
			"UnrealEd",
			"AssetGraphExporter",
			// Unreal MCP (engine plugin, Experimental): the server our tools are added to.
			"ModelContextProtocol",
			"ModelContextProtocolEngine",
			// Activity page served next to the MCP endpoint, and the plugin folder it is read from.
			"HTTPServer",
			"Projects",
			// The activity window's chat: requests to the Claude API.
			"HTTP",
			// age_anim_overview: the engine's pose evaluation (UAnimPoseExtensions).
			"AnimationBlueprintLibrary",
			// Live Coding warning: editor notification.
			"Slate",
			"SlateCore",
			// age_capture: the level viewport widget, and resizing the pictures.
			"LevelEditor",
			"ImageCore",
			// age_capture "preview": the scene an asset editor shows its asset in.
			"AdvancedPreviewScene",
			// Recordings of the level viewport from the frames the editor presents (FFrameGrabber).
			"MovieSceneCapture",
			// age_capture "graph": a graph drawn off screen (SGraphPanel) into a render target (FWidgetRenderer).
			"GraphEditor",
			"UMG",
		});

		// age_capture writes mp4 videos with the encoder that comes with Windows (Media Foundation).
		if (Target.Platform == UnrealTargetPlatform.Win64)
		{
			PublicDelayLoadDLLs.AddRange(new string[] { "mfplat.dll", "mfreadwrite.dll" });
			PublicSystemLibraries.AddRange(new string[] { "mfplat.lib", "mfreadwrite.lib", "mfuuid.lib" });
		}

		// age_status names the source a build came from, so two builds of the same version can be told apart.
		PrivateDefinitions.Add("AGE_BUILD_COMMIT=\"" + GitCommit() + "\"");
	}

	/**
	 * The short commit hash, with "+changes" when tracked files differ from it. Only this plugin's own repository counts:
	 * a copy rebuilt inside a game project's repository reads BuildCommit.txt, which Scripts\Build.bat writes into the package.
	 */
	private string GitCommit()
	{
		string Head = RunGit("ls-files --error-unmatch \":/AssetGraphExporterMcp/AssetGraphExporterMcp.uplugin\"") != "" ? RunGit("rev-parse --short HEAD") : "";
		if (string.IsNullOrEmpty(Head))
		{
			string StampFile = Path.Combine(ModuleDirectory, "BuildCommit.txt");
			string Stamp = File.Exists(StampFile) ? File.ReadAllText(StampFile).Trim() : "";
			return Stamp != "" ? Stamp : "unknown";
		}
		return string.IsNullOrEmpty(RunGit("status --porcelain --untracked-files=no")) ? Head : Head + "+changes";
	}

	private string RunGit(string Arguments)
	{
		try
		{
			ProcessStartInfo Info = new ProcessStartInfo("git", "-C \"" + ModuleDirectory + "\" " + Arguments)
			{
				RedirectStandardOutput = true,
				RedirectStandardError = true,
				UseShellExecute = false,
				CreateNoWindow = true,
			};
			using (Process Git = Process.Start(Info))
			{
				string Output = Git.StandardOutput.ReadToEnd().Trim();
				Git.WaitForExit();
				return Git.ExitCode == 0 ? Output : "";
			}
		}
		catch (System.Exception)
		{
			return "";
		}
	}
}
