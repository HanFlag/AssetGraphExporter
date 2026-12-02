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

	/** Call once the tool has answered, before returning the result: the call is listed with its result, and the notes the user passed
	 *  from the activity window to the MCP client are added to that result (its JSON object is shared with the answer returned). */
	ASSETGRAPHEXPORTERMCP_API void RecordExternalToolCall(const FString& Tool, const FJsonObject& Arguments, const FModelContextProtocolToolResult& Result, double Milliseconds);

	/** age_status in the editor: another plugin adds its own lines after the built-in ones. */
	DECLARE_MULTICAST_DELEGATE_OneParam(FOnStatusLines, TArray<FString>& /*Lines*/);
	ASSETGRAPHEXPORTERMCP_API FOnStatusLines& OnStatusLines();

	/** One call to the Claude API that a tool made for the user (e.g. age_run's judge), for the activity page and window. */
	struct FAiCall
	{
		/** What it was for: "judge" or "chat". */
		FString Purpose;
		/** Model id, e.g. claude-haiku-5-5. */
		FString Model;
		/** What was asked, in the user's words. */
		FString Question;
		/** The answer's first line, or the verdict. */
		FString Answer;
		/** Why it failed; empty when it answered. */
		FString Error;
		int32 Pictures = 0;
		int32 ToolCalls = 0;
		/** All input tokens (cached ones included) and output tokens. */
		double InputTokens = 0.0;
		double OutputTokens = 0.0;
		/** What the tokens cost, in US dollars (an estimate from the list prices). */
		double Dollars = 0.0;
		double Seconds = 0.0;
	};

	/** Lists the call in the activity page and window. Game thread. */
	ASSETGRAPHEXPORTERMCP_API void RecordAiCall(const FAiCall& Call);

	/**
	 * Where age_feedback posts: a GitHub issues URL (https://github.com/<owner>/<repo>/issues/new). Once set, age_feedback creates the issue
	 * there at once with the user's gh command line login, instead of opening a page for the user to submit. Empty: the page, as before.
	 */
	ASSETGRAPHEXPORTERMCP_API void SetFeedbackRepository(const FString& IssuesUrl);
}
