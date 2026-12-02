// Asset Graph Exporter

#pragma once

#include "CoreMinimal.h"
#include "Dom/JsonObject.h"
#include "ModelContextProtocolToolResults.h"

/** For tools that other plugins add to the same MCP server, so they show in the activity page and window like the age_* tools here. */
namespace AGE::Mcp
{
	/** Call when the tool starts: the window shows work in progress. */
	ASSETGRAPHEXPORTERMCP_API void NoteExternalToolStart();

	/** Call once the tool has answered: the call is listed with its result. */
	ASSETGRAPHEXPORTERMCP_API void RecordExternalToolCall(const FString& Tool, const FJsonObject& Arguments, const FModelContextProtocolToolResult& Result, double Milliseconds);

	/** age_status in the editor: another plugin adds its own lines after the built-in ones. */
	DECLARE_MULTICAST_DELEGATE_OneParam(FOnStatusLines, TArray<FString>& /*Lines*/);
	ASSETGRAPHEXPORTERMCP_API FOnStatusLines& OnStatusLines();

	/**
	 * Where age_feedback posts: a GitHub issues URL (https://github.com/<owner>/<repo>/issues/new). Once set, age_feedback creates the issue
	 * there at once with the user's gh command line login, instead of opening a page for the user to submit. Empty: the page, as before.
	 */
	ASSETGRAPHEXPORTERMCP_API void SetFeedbackRepository(const FString& IssuesUrl);
}
