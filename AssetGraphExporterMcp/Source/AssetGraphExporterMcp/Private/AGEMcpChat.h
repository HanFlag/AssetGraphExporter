// Asset Graph Exporter

#pragma once

#include "CoreMinimal.h"
#include "HttpResultCallback.h"

struct FHttpServerRequest;
struct FModelContextProtocolToolResult;

/**
 * The chat in the activity window: the user asks a Claude model (Haiku or Sonnet, with the user's ANTHROPIC_API_KEY) about the project,
 * the model reads it with the read-only age_* tools, run here on the game thread. The window sends questions and notes and reads the
 * conversation at /age/activity/chat. Notes the user passes on wait here and go out with the MCP client's next age_* answer.
 * Kept in memory only, like the activity list. Game thread.
 */
namespace AGE::Mcp::Chat
{
	/** Module shutdown: drops a request still running. */
	void Shutdown();

	/** True while the chat runs one of its tools: the call is listed as the chat's, and carries no note. */
	bool IsRunningTool();

	/** Adds the notes the user passed to the MCP client to an age_* answer, each once (not to the chat's own tool calls). */
	void AddPendingNotes(const FString& Tool, FModelContextProtocolToolResult& Result);

	/** GET /age/activity/chat?after=N: the conversation after item N. POST: {action: ask|stop|new|note, text, model}, from the window only. */
	bool HandleRequest(const FHttpServerRequest& Request, const FHttpResultCallback& OnComplete);
}
