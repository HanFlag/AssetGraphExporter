// Asset Graph Exporter

#pragma once

#include "CoreMinimal.h"

class FJsonObject;

/**
 * The story in the activity window: under each call of the MCP client, one plain, light line on what it did and why, written by a
 * Claude model with the user's ANTHROPIC_API_KEY (not the MCP client's tokens). The why comes from the coding agent's own conversation:
 * Claude Code keeps each session as a .jsonl file under ~/.claude/projects, which is read here (only its new part); without one, the
 * line says what the call did. Runs only while a reader keeps asking for it (the window's option), on calls from then on. Game thread.
 */
namespace AGE::Mcp::Story
{
	/** A reader asks for lines: Model "haiku" or "sonnet" (other: off), Language "ko" or "en". Lasts a few seconds; readers ask with every read. */
	void Want(const FString& Model, const FString& Language);

	/** From the activity ticker: starts a batch once calls have come in and gone quiet, and sends it when it is ready. */
	void Tick();

	/** What the reader shows about the story: its cost so far and the last error. */
	void AddStatus(FJsonObject& Root);

	/** Module shutdown: waits for a batch being put together, drops a request still running. */
	void Shutdown();
}
