**English** | [한국어](CHANGELOG.ko.md)

# Changelog

## Unreleased

- The activity window can explain each call in a plain, light line under it (**Options > Explain each call**: Haiku 5.5 or Sonnet 5.5, your own `ANTHROPIC_API_KEY`). The why comes from the coding agent's own Claude Code session file; without one, the line says what the call did. It runs only while the window is open with the option on, and the status bar shows its cost.
- The activity window has an AI chat (menu **AI chat**): ask Claude Haiku 5.5 or Sonnet 5.5 about the project with your own `ANTHROPIC_API_KEY`. It answers with the read-only `age_*` tools and shows each answer's cost; **Pass to Claude** hands a note to the connected AI with its next `age_*` result. The window and page also list each Claude API call (the chat, the editing plugin's `age_run` judge) with tokens and estimated cost.
- Builds on Unreal Engine 5.9 (no longer on 5.8; the last 5.8.4 state is the tag `ue5.8`).
- `age_niagara_overview` now answers with a short outline by default (module names only). `emitter` shows one emitter in detail and `full` the whole system, as before.
- New tool `age_level_actors`: what is where in the level open in the editor, in one call. The actors in a box or radius (or the whole level), one line each with label, object name, class, location, rotation, scale, world-axis bounds and mesh asset. Bounds skip editor-only helpers such as a camera's frustum by default. World Partition actors in unloaded regions are listed with their saved bounds, without loading them.
- `age_level_actors` reads the running Play-In-Editor world with `world: "pie"` (spawned actors included). `properties` reads values on each listed actor by their C++ or Blueprint names (`bAIvsAI`; Python names such as `ai_vs_ai` work too; `.` reads into a struct or component, e.g. `CharacterMovement.MaxWalkSpeed`), and `components` lists components with their attach parent, socket and world transform.
- New tool `age_log`: the last lines of the editor's output log, filtered by category and regular expression.
- New tool `age_anim_overview`: an animation's length, frames, frame rate and bone tracks; chosen bones' component-space positions every few frames and their peak speed with its time, as the engine evaluates the pose. `compare` puts a second animation (e.g. a retargeted copy) next to it; a folder gives one line per animation. A montage shows its sections and the animations its slots play.
- `age_status` tells builds of the same version apart: the git commit the plugins were built from (`+changes` when files differed from it) and when each plugin's module was built.
- `AGEActorBounds.h`: the same bounds for tools that other plugins add to the server.
- Skeletons and skeletal meshes get a `bones` section: each bone's name and parent. A skeletal mesh also lists the bones of its skeleton that the mesh does not have (`skeletonBonesNotInMesh`).
- `age_status` says whether an editing plugin is installed, and `age_guide` then describes its tools instead of saying that the tools only read.
- Vectors, rotators, colors and other structs of at most four numbers are written whole when any field differs from the default: a look-at axis of (0, -1, 0) was written as `{"Y":-1}`, which reads as "only Y is set"; it is now `{"X":0,"Y":-1,"Z":0}`. Exports of most assets change once because of this (component locations, rotations, colors).
- Animations (and other Sequencer data) export the same after being reloaded from disk: the `Signature` GUID the engine renews on every change mark is no longer written.
- `age_get_asset` has `details: true`: each value also gets the name and section it has in the Details panel (`$details`, e.g. `InitialUpdateFunction` is "On Initial Update" under "Functions"), and Blueprint variables their display name. The default output is unchanged.
- `age_animbp_overview` shows each AnimGraph node's changed settings after it, e.g. `Look At Bone: Head_M(Look at Location=@LookAtTarget) [LookAt_Axis.Axis=(0,-1,0), LookAtClamp=30, InterpolationType=Sinusoidal]`.
- Anim Blueprints export the same after an undo in the editor: the `Guid` of a state's or transition's events (`StateEntered`, `TransitionStart`, ...), which the engine fills with a new random value when it reads them back, is no longer written. An animation's notifies keep their `Guid`. A struct that differs from its default only in values that are not written is left out instead of being written as an empty `{}`.
- `age_animbp_overview` marks a disabled transition: `Idle -> Attack if IsAttacking  [disabled, blend 0.1s]`.
- `age_statetree_overview` shows the changed values of a task, condition or evaluator that has no description text of its own (common for C++ nodes), e.g. `task: Circle Strafe [STTask_CircleStrafe] {"Radius":1200,"MinDuration":4}`. Two nodes of one type with different settings no longer look the same. Nodes whose description already shows their values are unchanged.
- `age_statetree_overview` and StateTree exports write `<` and `>` in node descriptions as themselves: a Random condition read `Random [0..1] &lt; 0.3`, it now reads `Random [0..1] < 0.3`.
- The activity window names the 5.9 built-in tools `describe_toolsets` and `describe_tools` (5.8 had `describe_toolset`).
- `age_animbp_overview` and `age_blueprint_overview` name a Select node's options: `Select(IsBlocking; False: WalkSpeed, True: BlockSpeed)` for a bool, the entry names for an enum. They were written as `Select(a, b, index)`, which did not say which option is False.
- `age_status` in the editor says whether a Play-In-Editor session is running and lists the unsaved maps and assets (what closing the editor for a build would lose).
- After a Live Coding patch the editor shows a notification when the patch changed the layout of C++ classes or structs while re-instancing is off (the editor keeps the old layouts: do not save), names the classes that were re-instanced, or says that headers changed with no reflected layout change. `age_status` lists the same. `AGELiveCodingState.h` tells other plugins whether a patch left old layouts in memory.
- `age_blueprint_overview` writes a function's return values with their types on its entry line, and its local variables on a `locals:` line below it. `age_find_usages`: when the class is not found, the error says that a function or property needs its class (`Class::Member`).
- `age_status`: other plugins can add their own lines (`AGE::Mcp::OnStatusLines()`).
- New tool `age_capture`: pictures of the level viewport (the game, while Play In Editor runs in it), an editor window or an asset's editor, returned as an image to look at. `target: "preview"` draws static and skeletal meshes side by side in a scene of their own, with a chosen camera angle and animation pose, without opening an editor. Several frames come back as one picture, and the user gets an mp4 video (H.264, with the encoder that comes with Windows), an animated GIF and the single frames under `Saved/AGE/Captures`. Up to 600 frames (30 a second for 20 s): the video has all of them, the returned picture at most 60, evenly spread, so more frames do not make the answer bigger. `AGECapture.h` lets other plugins take viewport pictures and record long videos frame by frame (`FCaptureRecording`).
- New tool `age_primary_assets`: the Asset Manager's primary asset types, what each one scans, and the ids it found.
- `age_level_actors` no longer shows false, 0 and other zero values as empty.
- Exports: values written as the engine's text (structs such as GUIDs and gameplay tags, map keys other than strings and names, delegates) are no longer empty when they are false, 0 or another zero value. For example, a map keyed by an enum lost the name of its first entry.
- Customizable Objects of the Mutable plugin export their node graph in a `customizableObject` section (nodes, pins and links, as any graph). The graph is found through reflection, so the Mutable plugin is not a dependency and stays off in projects that do not use it.
- `age_get_asset`: a `select` path into values that all equal their defaults (which are not written) now returns them as `full: true` would, with a note, instead of an error.
- `age_anim_overview` reads blend spaces (1D, 2D and aim offsets): each axis's name, range and grid, and each sample's animation and place on the axes, with its rate scale.

## 0.3.1 (beta) — 2026-11-03

- **License**: changed from MIT to the [PolyForm Strict License 1.0.0](LICENSE). Use for noncommercial purposes is allowed; changing it, making new works based on it, and sharing or selling it are not. Commercial use needs written permission from HanFlag, usually as a paid license. Details are in the README.

## 0.3.0 (beta) — 2026-11-03

The license is now MIT, the documents come in English and Korean, and the activity window is a small program of its own.

- **License**: changed from the tester license to [MIT](LICENSE).
- **Documentation**: English is now the default language, and every document has a Korean version (`*.ko.md`). Switch with `English | 한국어` at the top of each document.
- **Notices**: the README's "how it was made and notices" section is now "Notices" (not affiliated with Epic Games and trademarks, the AI data note under the EULA, no warranty).
- The activity page (`/age/activity`) follows the browser's language: Korean for Korean browsers, English for every other.
- **Activity window**: a small Windows program replaces the browser tab that opened with every server start. It stays open when the server stops, when the editor closes and during builds, and the same window carries on when a server comes back. It shows the AI connecting, each piece of work, and when it finished (a minute without a new request). If you close it, it comes back with the next server start; **Options** can keep it closed for the day, and choose a light or dark theme. New tool `age_open_window` opens it; `AGE.OpenActivity` does too. Details are in the Guide.
- The activity window has its own icon.
- Tools that another plugin adds to the same MCP server can show in the activity page and window like the `age_*` tools, by calling the two functions in `AGEMcpToolLog.h`.
- The activity page says in words whether the server is answering and when the last activity was, and in the editor it answers before an AI client connects.
- Fixed: on the activity page, entries could appear twice after the editor was busy for a while.
- Examples in the documentation and tool descriptions now use names not tied to any project.

## 0.2.2 (beta) — 2026-10-27

Usage is down to three steps: install, connect, start.

- **Server starts on its own**: when the editor opens, the plugin starts the Unreal MCP server itself. The engine's "Auto Start Server" is a per-user setting each person has to turn on, so that step is gone. To prevent it, use `-AGENoServerAutoStart`. If the background server is just shutting down, it retries for a short while.
- **The AI starts the editor-less mode**: `AI_GUIDE.md` explains how to find the engine (the registry's `InstalledDirectory`) and start the background server directly. The user doesn't need to type commands.
- README: three-step usage; the harder command lines moved to the Guide.
- `Serve.bat`: fixed the check for a running editor being skipped when run from Git Bash (Windows `find` and `tasklist` are now called by full path). Checked in Git Bash: refuses within 1 second when the editor is open, starts normally when it is closed.
- Checked `age_references` and `age_guide` in editor mode (same results as background mode).

## 0.2.1 (beta) — 2026-10-27

The AI now learns the tool by itself and reports problems through the user.

- **AI guide `AI_GUIDE.md`** (English, `AssetGraphExporterMcp/Resources/`): what to tell the user first (what it is, what it can and can't do yet, confirm mode and auto mode), step-by-step connection, which tool for which question, efficiency rules, troubleshooting, a request for feedback.
- **`age_guide`**: its tool description says "call this first", so a connected AI gets the guide.
- **`age_feedback`**: saves a problem or a needed feature on the user's PC (`Saved/AssetGraphExporter/Feedback/feedback.md`, change with `-AGEFeedbackDir=`) and opens a pre-filled GitHub issue page in the browser. The user checks it and presses Submit. Project asset paths and user folder paths are removed automatically. It goes to the plugin's `SupportURL`.
- When an `age_*` tool fails, one line is added at the end of the result: "if you're stuck, tell the user and leave it with age_feedback".
- **License**: changed from MIT to a tester license (invited people, for testing and feedback only).
- Checked `age_find_usages`, `age_diff`, `age_blueprint_overview`, `age_statetree_overview` and `age_niagara_overview` in editor mode.

## 0.2.0 (beta) — 2026-10-27

The first release. Adds MCP tools, a Niagara handler, project-wide search and revision diffs to the asset structure export (0.1.0).

### Requirements
- Unreal Engine 5.8, Win64 (built and checked on 5.8.4).
- MCP tools (`AssetGraphExporterMcp`): the Unreal MCP plugin that ships with the engine (`ModelContextProtocol`, Experimental).
- Optional: the StateTree and Niagara plugins. Without them, only that handler is missing and the rest works.
- `age_diff`: git must be on the PATH.

### What's in it
- **Export (`AssetGraphExporter`)**
  - Commandlet `AssetGraphExport`: every UObject asset to JSON. Blueprint and AnimBP (graphs, nodes, pins, bindings, state machines), StateTree (states, transitions, bindings), Niagara System (emitter stacks, Simulation Stages, module input values).
  - `-Incremental`: export again only assets that changed (the asset itself, its dependencies, or C++ code).
  - The same asset always gives byte-for-byte the same JSON. JSON schema version 2.
- **MCP tools (`AssetGraphExporterMcp`)**: work at the same address inside the editor or in a background server started without the editor (`Serve.bat`).
  - `age_find_assets`, `age_get_asset`: find assets, pull out part of the structure JSON.
  - `age_blueprint_overview`, `age_animbp_overview`, `age_statetree_overview`, `age_statetree_bindings`, `age_niagara_overview`: short summaries. BP execution flow one line at a time.
  - `age_references`: what an asset uses and what uses it.
  - `age_find_usages`: BP nodes that use a C++ class, function or variable.
  - `age_diff`: differences between an older git revision and now.
  - `age_status`, `age_shutdown`, the activity page (`/age/activity`).

### Checked and not checked yet
- Checked: in one project (UE 5.8.4, Win64), zero build warnings, every tool called in background-server mode. The first 7 tools also called in editor mode.
- Not yet: other projects, other platforms. Editor mode of `age_references`, `age_find_usages`, `age_diff` and `age_blueprint_overview`. Whether the background server and incremental export read new content after an asset is saved again (testing it would mean changing assets).
- For other limits, see [Known limitations](Documentation/Guide.md#known-limitations).

### License
MIT.

## 0.1.0 — 2026-10-23 (not released)
- Commandlet export: generic reflection, Blueprint/AnimBP, StateTree.
