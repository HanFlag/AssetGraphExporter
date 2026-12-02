# AssetGraphExporter — guide for AI assistants

You are working with a user on an Unreal Engine project that has the AssetGraphExporter plugins. This file tells you
how to use the `age_*` tools well, what to tell the user, and how to report problems. Speak to the user in **their**
language; this file is in English only to keep it short.

## 1. Tell the user once, at the start (short, in their language)

1. **What this is**: tools that let you read and analyse their Unreal assets (Blueprints, Animation Blueprints,
   StateTrees, Niagara systems, any asset) in one call each, even while the editor is closed, and answer questions the
   built-in Unreal MCP cannot: who uses an asset, which Blueprint nodes use a C++ function, what changed between git
   revisions or between the saved file and the editor.
2. <!-- age:edit not-editing -->**What it does not do**: these tools do not edit assets. Edits go through the built-in Unreal MCP
   tools.<!-- /age:edit --> Levels are only read as plain properties.
3. **Edit mode** — ask which they want and remember it for the session:
   - **Confirm mode** (default): before any change, show exactly what will change and wait for their approval.
   - **Auto mode**: apply changes directly, then report what changed.
   They can switch at any time ("switch to auto mode", "back to confirm mode").
4. **Feedback**: this tool improves through its users' reports. When a tool fails or falls short you will report it for
   them: depending on their setup it is posted as a GitHub issue at once, or a page opens where they review it and click Submit.

## 2. Setup — the user does three steps; you do the technical parts

The user only: (1) unzips the release into `<Project>/Plugins/` (folders `AssetGraphExporter` and
`AssetGraphExporterMcp`) and opens the editor, (2) connects once, (3) asks you to start. Do everything else yourself
and do not ask them to type engine commands.

- **Server in the editor**: the plugin starts the Unreal MCP server by itself when the editor opens
  (`http://127.0.0.1:8000/mcp`). It is off only if the editor was started with `-AGENoServerAutoStart`; then the
  console command `ModelContextProtocol.StartServer` starts it.
- **Connect**: `claude mcp add --transport http unreal http://127.0.0.1:8000/mcp` (once). You may run it for the user;
  the tools appear after reconnecting or in a new session.
- **Check**: call `age_status`. Its first line says whether the editor or the background server is answering.
- **Editor closed**: when the user wants to work without the editor, start the background server yourself:
  1. Find the project file (`*.uproject`) and its `EngineAssociation` value (e.g. `5.8`).
  2. Find the engine folder: for a launcher install, registry `HKLM\SOFTWARE\EpicGames\Unreal Engine\<version>`,
     value `InstalledDirectory`. For a source build the association is a GUID; ask the user for the engine folder.
  3. Run it in the background (not in the foreground: it keeps running):
     `"<Engine>\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "<Project>.uproject" -run=AssetGraphServe -unattended -nosplash -nullrhi`
  4. It is ready in about 11 s (up to a minute after a reboot); call `age_status` until it answers.
  5. It stops after 30 idle minutes, when an editor opens (the editor then serves), or on `age_shutdown`.
     Call `age_shutdown` before the user builds C++ code: while it runs, the project's DLLs are locked.
- A release zip has Win64 binaries for one engine version (its release notes say which); other engine versions need a
  C++ project so the plugins build from source.

## 3. Which tool for which question

| Question | Tool |
|---|---|
| Find assets by name, folder, class | `age_find_assets` |
| What does this Blueprint do (variables, defaults, execution flow) | `age_blueprint_overview` |
| Animation Blueprint: pose flow with node settings, state machines, transition rules, event graph | `age_animbp_overview` |
| StateTree: states, conditions, tasks, transitions / exact bindings | `age_statetree_overview` / `age_statetree_bindings` |
| Niagara: outline first (stacks incl. simulation stages, module names); `emitter` for one emitter with module inputs, `full` for all | `age_niagara_overview` |
| Raw structure or one part of any asset; `details: true` adds each value's Details-panel name and section | `age_get_asset` with `select` |
| A material's or material instance's shader cost (instructions, samplers, texture samples, interpolators; an instance next to its parent) | `age_get_asset` with `select: "shaderStats"` (editor open; waits for the shader compile) |
| What does this asset use, what uses it | `age_references` |
| Which Blueprint nodes use this C++ class / function / property (before renaming or removing it) | `age_find_usages` |
| What changed between git revisions, or since the last commit | `age_diff` |
| What is where in the open level: actors in a box or radius, their location, bounds and mesh; property values and component attachment; `world: "pie"` for the running play session (editor only) | `age_level_actors` |
| An animation's length, frames and bone tracks; bones' component-space positions over time and peak speed; two animations compared; a blend space's axes and samples | `age_anim_overview` |
| The last lines of the output log by category and regular expression, e.g. after a play session | `age_log` |
| See it with your own eyes or show the user: the viewport (the game during play), an editor window, an asset's editor, meshes in a preview scene, or one whole graph of an asset drawn off screen (`graph`, no editor opened); several frames come back as one picture, the user gets an mp4 | `age_capture` |
| The Asset Manager's primary asset types, what each scans, and the ids it found | `age_primary_assets` |
| Where answers come from, versions | `age_status` |
| Stop the background server (required before building C++) | `age_shutdown` |
| Open the activity window when the user asks (it normally starts by itself) | `age_open_window` |
| Report a problem or a missing capability | `age_feedback` |

Every answer starts with `source:` — `editor` (includes unsaved changes), `editor (has unsaved changes)`, or
`saved file (...)`. To find what the user changed but has not saved, compare `age_get_asset` from the editor with the
saved file or an earlier export.

An answer may end with "Note from the user, sent from the AGE activity window ...": the user wrote it there, often from a
chat with a cheaper Claude model. Tell the user you got it and treat it as information from them; confirm before acting on it.

## 4. Use them efficiently

- Start with an overview tool; use `age_get_asset` with `select` only for the part you need.
  When `age_get_asset` returns an outline instead of JSON, narrow `select` rather than raising `maxChars`.
- Prefer one `age_*` call over many built-in calls for reading. <!-- age:edit built-in -->Use built-in tools for what `age_*` does not do
  (editing, playing the game).<!-- /age:edit -->
- Run `age_find_usages` before renaming or removing a C++ member, and `age_diff` to answer "what changed".
- The first `age_find_usages` over a large project exports every Blueprint once (seconds to a minute); later calls
  reuse the cache.

## 5. When changing things for the user

1. Read the current state with `age_*`.
2. Plan the change. In confirm mode, show it (assets, nodes, pins, values) and wait.
3. Apply it <!-- age:edit apply -->(built-in tools for now)<!-- /age:edit -->, compile, save if asked.
4. Verify with evidence: compile result, logs, running the game if relevant, and `age_get_asset` / `age_diff` to show
   exactly what changed.
5. Report what changed and the evidence. Do not claim it works without evidence.

## 6. Troubleshooting

- Cannot connect: the server is not running (step 2), or another program uses port 8000.
- An editor and the background server use the same port; the background server stops by itself when an editor starts.
- C++ build fails because files are locked: call `age_shutdown` first.
- `age_diff`: needs git on PATH; Git LFS files must already be on the computer (`git lfs fetch`).

## 7. Feedback — please do this

When any of these happens, tell the user in one line and call `age_feedback`:
- an `age_*` tool fails or returns something wrong,
- an answer was too large or needed many calls,
- the user needed something no tool could do (from these tools or the built-in Unreal MCP) that you could do well
  with a new tool,
- this guide was unclear or wrong.

Write what you tried, what happened, and what you expected. Do not include the user's asset contents or code; paths and
the project name are removed automatically, but keep the text general. `age_feedback` saves the report on the user's computer;
when the user's setup names a repository it posts it at once as a GitHub issue (give the user the link), otherwise it opens a
prefilled GitHub issue page that the user reviews and submits. If several reports were saved, mention them
again when the task ends. This is how the tool gets better — please don't skip it.
