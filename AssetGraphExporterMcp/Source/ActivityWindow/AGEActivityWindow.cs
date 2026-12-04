// Asset Graph Exporter
//
// A small window that shows what the MCP client (e.g. Claude) is doing, read from the activity page's JSON
// (<url>?after=N). It is its own process, so it stays open when the server stops and carries on when a server comes back.
// One window per address; a second start only brings the first to the front (or does nothing with --auto).
//
// Built by Scripts\Build.bat with the C# compiler that ships with Windows (.NET Framework 4, so C# 5 only).
// Usage: AGEActivityWindow.exe [url] [--auto]    --auto: started by the plugin, not by the user.

using System;
using System.Collections.Generic;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Globalization;
using System.IO;
using System.Net;
using System.Runtime.InteropServices;
using System.Text;
using System.Threading;
using System.Web.Script.Serialization;
using System.Windows.Forms;
using Microsoft.Win32;

namespace AGE
{
	/** Windows language: Korean for Korean, English for every other (the page follows the browser the same way). */
	static class Text
	{
		public static readonly bool Korean = CultureInfo.CurrentUICulture.TwoLetterISOLanguageName == "ko";

		public static string Title { get { return Korean ? "Claude 활동" : "Claude Activity"; } }
		public static string Working { get { return Korean ? "작업 중" : "Working"; } }
		public static string Idle { get { return Korean ? "대기 중" : "Waiting"; } }
		public static string WaitingForServer { get { return Korean ? "서버를 기다리는 중" : "Waiting for the server"; } }
		public static string ServerAnswering { get { return Korean ? "서버 연결됨" : "Connected to the server"; } }
		public static string ServerOff { get { return Korean ? "서버 꺼짐" : "Server is off"; } }
		public static string ServerBusy { get { return Korean ? "서버 응답 없음 (바쁨)" : "No answer from the server (busy)"; } }
		public static string ServerStarted { get { return Korean ? "서버가 켜졌습니다" : "The server is on"; } }
		public static string ServerStopped { get { return Korean ? "서버가 꺼졌습니다" : "The server stopped"; } }
		public static string Connected { get { return Korean ? "AI가 연결했습니다" : "An AI connected"; } }
		public static string Finished { get { return Korean ? "끝났습니다" : "Finished"; } }
		public static string FinishedDetail { get { return Korean ? "1분 동안 새 요청이 없었습니다" : "No new request for a minute"; } }
		public static string Serve { get { return Korean ? "상주 서버 (저장된 파일)" : "Background server (saved files)"; } }
		public static string Editor { get { return Korean ? "에디터" : "Editor"; } }
		public static string NoActivity { get { return Korean ? "아직 활동 없음" : "No activity yet"; } }
		public static string JustNow { get { return Korean ? "방금" : "just now"; } }
		public static string OptionsMenu { get { return Korean ? "옵션" : "Options"; } }
		public static string WhenClosed { get { return Korean ? "창을 닫았을 때:" : "When this window is closed:"; } }
		public static string ReopenNextWork { get { return Korean ? "다음 AI 작업 때 다시 열기" : "Open again with the next AI work"; } }
		public static string StayClosedToday { get { return Korean ? "오늘은 다시 열지 않기" : "Don't open again today"; } }
		public static string ThemeCaption { get { return Korean ? "테마:" : "Theme:"; } }
		public static string ThemeSystem { get { return Korean ? "Windows 설정 따르기" : "Follow Windows"; } }
		public static string ThemeLight { get { return Korean ? "밝게" : "Light"; } }
		public static string ThemeDark { get { return Korean ? "어둡게" : "Dark"; } }

		// AI calls and the chat.
		public static string ChatMenu { get { return Korean ? "AI 채팅" : "AI chat"; } }
		public static string AiJudge { get { return Korean ? "AI 판정" : "AI judge"; } }
		public static string AiChat { get { return Korean ? "AI 채팅" : "AI chat"; } }
		public static string ByChat(string tool) { return (Korean ? "채팅 AI · " : "Chat AI · ") + tool; }
		public static string Pictures(int count) { return Korean ? "사진 " + count + "장" : count + " pictures"; }
		public static string ToolCalls(int count) { return Korean ? "도구 " + count + "번" : count + " tool calls"; }
		public static string Dollars(double dollars) { return (Korean ? "약 $" : "about $") + dollars.ToString("0.0000", CultureInfo.InvariantCulture); }
		public static string Tokens(double input, double output)
		{
			string text = (input / 1000.0).ToString("0.0", CultureInfo.InvariantCulture) + "K+" + (output / 1000.0).ToString("0.0", CultureInfo.InvariantCulture) + "K";
			return text + (Korean ? " 토큰" : " tokens");
		}
		public static string AiCost(double dollars) { return (Korean ? "AI 비용 " : "AI cost ") + Dollars(dollars); }
		public static string ModelName(string id)
		{
			if (id == "claude-haiku-5-5") return "Haiku 5.5";
			if (id == "claude-sonnet-5-5") return "Sonnet 5.5";
			return id;
		}
		public static string HaikuChoice { get { return Korean ? "Haiku 5.5 (싸고 빠름)" : "Haiku 5.5 (cheap, fast)"; } }
		public static string SonnetChoice { get { return Korean ? "Sonnet 5.5 (더 정확, 약 20배 비쌈)" : "Sonnet 5.5 (more exact, about 20x the cost)"; } }
		public static string StoryCaption { get { return Korean ? "작업 풀어쓰기 (API 키 사용):" : "Explain each call (uses the API key):"; } }
		public static string StoryOff { get { return Korean ? "끄기" : "Off"; } }
		public static string StoryCost(double dollars) { return (Korean ? "풀어쓰기 " : "Explaining ") + Dollars(dollars); }
		public static string StoryError(string error)
		{
			if (error == "noKey")
			{
				return Korean ? "풀어쓰기: API 키가 없습니다 (Windows 사용자 환경 변수 ANTHROPIC_API_KEY)" : "Explaining: no API key (Windows user environment variable ANTHROPIC_API_KEY)";
			}
			return (Korean ? "풀어쓰기 실패: " : "Explaining failed: ") + error;
		}
		public static string Send { get { return Korean ? "보내기" : "Send"; } }
		public static string Stop { get { return Korean ? "중지" : "Stop"; } }
		public static string NewChat { get { return Korean ? "새 대화" : "New chat"; } }
		public static string PassToClaude { get { return Korean ? "Claude에게 전달" : "Pass to Claude"; } }
		public static string Cancel { get { return Korean ? "취소" : "Cancel"; } }
		public static string Me { get { return Korean ? "나" : "Me"; } }
		public static string ChatEmpty
		{
			get
			{
				return Korean
					? "프로젝트에 대해 물어보세요. AI가 AGE의 읽기 도구로 확인하고 답합니다 (아무것도 바꾸지 않습니다).\n질문과 도구가 읽은 내용은 Anthropic API로 보내지고, 사용자의 API 키로 비용이 듭니다. Enter로 보내고, Shift+Enter로 줄을 바꿉니다.\n"
					: "Ask about the project. The AI checks with AGE's read tools and answers (it changes nothing).\nYour questions and what the tools read are sent to the Anthropic API, at a cost on your API key. Enter sends, Shift+Enter starts a new line.\n";
			}
		}
		public static string Thinking(string model, int tools, double seconds)
		{
			return Korean
				? ModelName(model) + " 답하는 중... 도구 " + tools + "번 · " + (int)seconds + "초"
				: ModelName(model) + " is answering... " + tools + " tool calls · " + (int)seconds + " s";
		}
		public static string ChatIdle { get { return Korean ? "대기" : "Ready"; } }
		public static string ConversationCost(double dollars) { return (Korean ? "이 대화 " : "This chat ") + Dollars(dollars); }
		public static string NotesWaiting(int count)
		{
			return Korean ? "Claude에게 보낼 메모 " + count + "개 대기 중" : count + " note(s) waiting for Claude";
		}
		public static string NoKey
		{
			get
			{
				return Korean
					? "API 키가 없습니다: Windows 사용자 환경 변수 ANTHROPIC_API_KEY를 설정하세요 (에디터 재시작 필요 없음)"
					: "No API key: set the Windows user environment variable ANTHROPIC_API_KEY (no editor restart needed)";
			}
		}
		public static string AnswerFooter(double dollars, double input, double output, int tools, double seconds)
		{
			string time = seconds.ToString("0.0", CultureInfo.InvariantCulture) + (Korean ? "초" : " s");
			return Dollars(dollars) + " · " + Tokens(input, output) + " · " + ToolCalls(tools) + " · " + time;
		}
		public static string Stopped { get { return Korean ? "중지했습니다." : "Stopped."; } }
		public static string NoteHeader
		{
			get
			{
				return Korean
					? "Claude에게 보낼 메모 (Claude Code가 다음에 AGE 도구를 부를 때 그 결과와 함께 전달됩니다):"
					: "Note for Claude (goes out with the result of the next AGE tool Claude Code calls):";
			}
		}
		public static string Delivered(int count, string tool, string time)
		{
			return Korean
				? "메모 " + count + "개를 Claude에게 전달했습니다 (" + tool + " 결과와 함께, " + time + ")."
				: count + " note(s) passed to Claude (with the result of " + tool + ", " + time + ").";
		}
		public static string NoteDialogTitle { get { return Korean ? "Claude에게 전달할 메모" : "Note to pass to Claude"; } }
		public static string NoteDialogHint
		{
			get
			{
				return Korean
					? "Claude Code가 다음에 AGE 도구를 부를 때 그 결과 끝에 한 번 붙어 갑니다. 고쳐서 보내도 됩니다."
					: "It goes out once, at the end of the result of the next AGE tool Claude Code calls. Edit it as you like.";
			}
		}
		public static string ChatError(string code, string detail, string text)
		{
			if (!Korean) return text;
			if (code == "noKey") return NoKey + ".";
			if (code == "timeout") return "Claude API가 제때 답하지 않았습니다 (네트워크 또는 시간 초과).";
			if (code == "http") return "Claude API 오류 (" + detail + ")";
			if (code == "maxRounds") return "도구를 " + detail + "번 연달아 쓰고도 답이 없어 멈췄습니다. 다시 물으면 이어서 하고, 질문을 좁히면 빨라집니다.";
			if (code == "refusal") return "모델이 답하지 않았습니다 (분류: " + detail + "). 다르게 물어보세요.";
			if (code == "cut") return "답이 중간에 끊겼습니다 (이유: " + detail + ").";
			return text;
		}
		public static string SendFailed(string text) { return (Korean ? "보내지 못했습니다: " : "Could not send: ") + text; }
		public static string[] Columns
		{
			get
			{
				return Korean
					? new[] { "시각", "작업", "대상", "읽은 곳", "크기", "걸린 시간", "내용" }
					: new[] { "Time", "Action", "Target", "Read from", "Size", "Took", "Details" };
			}
		}

		public static string Ago(double seconds)
		{
			int minutes = (int)(seconds / 60);
			if (minutes < 1) return JustNow;
			if (minutes < 60) return minutes + (Korean ? "분 전" : " min ago");
			return (minutes / 60) + (Korean ? "시간 전" : " h ago");
		}

		public static string Last(string what, string ago) { return (Korean ? "마지막: " : "Last: ") + what + " · " + ago; }
		public static string Counts(int age, int engine)
		{
			return Korean ? "이 플러그인 도구 " + age + "번 · 엔진 내장 도구 " + engine + "번" : "This plugin's tools: " + age + " · Built-in engine tools: " + engine;
		}
		public static string Size(int chars)
		{
			if (chars >= 1000) return (chars / 1000.0).ToString("0.0", CultureInfo.InvariantCulture) + (Korean ? "K자" : "K chars");
			return chars + (Korean ? "자" : " chars");
		}
		public static string Source(string source)
		{
			if (source == "file") return Korean ? "저장된 파일" : "Saved file";
			if (source == "editor") return Korean ? "에디터" : "Editor";
			if (source == "editorUnsaved") return Korean ? "에디터 (저장 안 한 변경 포함)" : "Editor (with unsaved changes)";
			return source;
		}

		static readonly Dictionary<string, string[]> Names = new Dictionary<string, string[]>
		{
			{ "age_find_assets", new[] { "에셋 찾기", "Find assets" } },
			{ "age_references", new[] { "참조 관계", "References" } },
			{ "age_find_usages", new[] { "사용처 찾기", "Find usages" } },
			{ "age_diff", new[] { "버전 비교", "Revision diff" } },
			{ "age_guide", new[] { "사용 안내 읽기", "Read the guide" } },
			{ "age_feedback", new[] { "피드백 남기기", "Leave feedback" } },
			{ "age_get_asset", new[] { "에셋 구조 읽기", "Read asset structure" } },
			{ "age_blueprint_overview", new[] { "블루프린트 요약", "Blueprint summary" } },
			{ "age_statetree_overview", new[] { "StateTree 요약", "StateTree summary" } },
			{ "age_statetree_bindings", new[] { "StateTree 바인딩", "StateTree bindings" } },
			{ "age_animbp_overview", new[] { "애님 블루프린트 요약", "Anim Blueprint summary" } },
			{ "age_niagara_overview", new[] { "나이아가라 요약", "Niagara summary" } },
			{ "age_level_actors", new[] { "레벨 액터 읽기", "Read level actors" } },
			{ "age_log", new[] { "로그 읽기", "Read the log" } },
			{ "age_anim_overview", new[] { "애니메이션 뼈 읽기", "Read animation bones" } },
			{ "age_primary_assets", new[] { "주요 에셋 목록", "Primary assets" } },
			{ "age_status", new[] { "상태 확인", "Check status" } },
			{ "age_shutdown", new[] { "서버 종료 요청", "Request server shutdown" } },
			{ "age_open_window", new[] { "활동 창 열기", "Open the activity window" } },
			{ "list_toolsets", new[] { "엔진 도구 목록 보기", "List engine tools" } },
			{ "describe_toolsets", new[] { "엔진 툴셋 설명 보기", "Describe engine toolsets" } },
			{ "describe_tools", new[] { "엔진 도구 설명 보기", "Describe engine tools" } },
			{ "call_tool", new[] { "엔진 도구 실행", "Run engine tool" } },
		};

		public static string ToolName(string tool)
		{
			string[] names;
			return Names.TryGetValue(tool, out names) ? names[Korean ? 0 : 1] : tool;
		}
	}

	/** One small file per choice, in the user's folder. */
	static class Settings
	{
		const string HiddenDateFile = "ActivityWindowHiddenDate.txt";
		const string ThemeFile = "ActivityWindowTheme.txt";
		const string StoryFile = "ActivityWindowStory.txt";
		public const string ThemeSystem = "system";
		public const string ThemeLight = "light";
		public const string ThemeDark = "dark";

		static string Today { get { return DateTime.Now.ToString("yyyy-MM-dd", CultureInfo.InvariantCulture); } }

		/** A date, so the choice ends by itself the next day. */
		public static bool StayClosedToday
		{
			get { return Read(HiddenDateFile) == Today; }
			set { Write(HiddenDateFile, value ? Today : ""); }
		}

		public static string Theme
		{
			get
			{
				string theme = Read(ThemeFile);
				return theme == ThemeLight || theme == ThemeDark ? theme : ThemeSystem;
			}
			set { Write(ThemeFile, value); }
		}

		/** "haiku" or "sonnet": the model that explains each call; anything else, off. */
		public static string Story
		{
			get
			{
				string model = Read(StoryFile);
				return model == "haiku" || model == "sonnet" ? model : "";
			}
			set { Write(StoryFile, value); }
		}

		static string FilePath(string name)
		{
			return Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData), "AssetGraphExporter", name);
		}

		static string Read(string name)
		{
			try { return File.ReadAllText(FilePath(name)).Trim(); }
			catch (IOException) { return ""; }
			catch (UnauthorizedAccessException) { return ""; }
		}

		static void Write(string name, string value)
		{
			try
			{
				Directory.CreateDirectory(Path.GetDirectoryName(FilePath(name)));
				File.WriteAllText(FilePath(name), value);
			}
			catch (IOException) { }
			catch (UnauthorizedAccessException) { }
		}
	}

	enum ServerState { Unknown, Answering, Busy, Off }
	enum RowKind { Tool, Engine, Notice, Finished, Error, Ai, Story }

	/** The same colors as the activity page, in its light and dark forms. */
	class Palette
	{
		public bool bDark;
		public Color Back, Panel, Line, Foreground, Muted, Tool, Notice, Ok, Error, Ai;

		public static readonly Palette Light = new Palette
		{
			Back = Color.White, Panel = Color.FromArgb(246, 245, 242), Line = Color.FromArgb(228, 224, 216),
			Foreground = Color.FromArgb(34, 32, 28), Muted = Color.FromArgb(111, 106, 98),
			Tool = Color.FromArgb(47, 111, 176), Notice = Color.FromArgb(194, 89, 47), Ok = Color.FromArgb(46, 125, 79), Error = Color.FromArgb(179, 38, 30),
			Ai = Color.FromArgb(122, 79, 160),
		};
		public static readonly Palette Dark = new Palette
		{
			bDark = true,
			Back = Color.FromArgb(27, 26, 24), Panel = Color.FromArgb(36, 34, 31), Line = Color.FromArgb(54, 51, 46),
			Foreground = Color.FromArgb(236, 232, 225), Muted = Color.FromArgb(163, 157, 147),
			Tool = Color.FromArgb(127, 178, 229), Notice = Color.FromArgb(224, 131, 90), Ok = Color.FromArgb(108, 194, 143), Error = Color.FromArgb(240, 138, 128),
			Ai = Color.FromArgb(190, 160, 230),
		};

		public Color ForRow(RowKind kind)
		{
			switch (kind)
			{
				case RowKind.Tool: return Tool;
				case RowKind.Engine: return Muted;
				case RowKind.Notice: return Notice;
				case RowKind.Finished: return Ok;
				case RowKind.Ai: return Ai;
				case RowKind.Story: return Foreground;
				default: return Error;
			}
		}

		public static Palette Current()
		{
			string theme = Settings.Theme;
			if (theme == Settings.ThemeLight) return Light;
			if (theme == Settings.ThemeDark) return Dark;
			object appsUseLight = Registry.GetValue(@"HKEY_CURRENT_USER\Software\Microsoft\Windows\CurrentVersion\Themes\Personalize", "AppsUseLightTheme", 1);
			return appsUseLight is int && (int)appsUseLight == 0 ? Dark : Light;
		}
	}

	/** Menu and status bar colors. */
	class PaletteColors : ProfessionalColorTable
	{
		readonly Palette P;
		public PaletteColors(Palette palette) { P = palette; UseSystemColors = false; }

		public override Color MenuStripGradientBegin { get { return P.Panel; } }
		public override Color MenuStripGradientEnd { get { return P.Panel; } }
		public override Color StatusStripGradientBegin { get { return P.Panel; } }
		public override Color StatusStripGradientEnd { get { return P.Panel; } }
		public override Color ToolStripDropDownBackground { get { return P.Panel; } }
		public override Color ImageMarginGradientBegin { get { return P.Panel; } }
		public override Color ImageMarginGradientMiddle { get { return P.Panel; } }
		public override Color ImageMarginGradientEnd { get { return P.Panel; } }
		public override Color MenuBorder { get { return P.Line; } }
		public override Color MenuItemBorder { get { return P.Line; } }
		public override Color MenuItemSelected { get { return P.Line; } }
		public override Color MenuItemSelectedGradientBegin { get { return P.Line; } }
		public override Color MenuItemSelectedGradientEnd { get { return P.Line; } }
		public override Color MenuItemPressedGradientBegin { get { return P.Line; } }
		public override Color MenuItemPressedGradientEnd { get { return P.Line; } }
		public override Color CheckBackground { get { return P.Line; } }
		public override Color CheckSelectedBackground { get { return P.Line; } }
		public override Color CheckPressedBackground { get { return P.Line; } }
		public override Color SeparatorDark { get { return P.Line; } }
		public override Color SeparatorLight { get { return P.Panel; } }
	}

	/** The status bar's top line is a fixed light color, which would stand out on the dark theme. */
	class PaletteRenderer : ToolStripProfessionalRenderer
	{
		public PaletteRenderer(Palette palette) : base(new PaletteColors(palette)) { }

		protected override void OnRenderToolStripBorder(ToolStripRenderEventArgs e)
		{
			if (!(e.ToolStrip is StatusStrip)) base.OnRenderToolStripBorder(e);
		}
	}

	/** A list that does not flicker when rows are added once a second. */
	class ActivityList : ListView
	{
		public ActivityList() { DoubleBuffered = true; }
	}

	/** Reading the server's JSON, whose numbers come back as int, decimal or double. */
	static class Json
	{
		public static string Str(Dictionary<string, object> data, string key)
		{
			object value;
			return data.TryGetValue(key, out value) && value != null ? Convert.ToString(value, CultureInfo.InvariantCulture) : "";
		}

		public static double Num(Dictionary<string, object> data, string key)
		{
			object value;
			return data.TryGetValue(key, out value) && value != null ? Convert.ToDouble(value, CultureInfo.InvariantCulture) : 0.0;
		}

		public static bool Flag(Dictionary<string, object> data, string key)
		{
			object value;
			return data.TryGetValue(key, out value) && value is bool && (bool)value;
		}

		public static Dictionary<string, object> Parse(string body)
		{
			try { return new JavaScriptSerializer().Deserialize<Dictionary<string, object>>(body); }
			catch (ArgumentException) { return null; }
			catch (InvalidOperationException) { return null; }
		}
	}

	/** Asks for the note to pass to Claude, filled with the chat's last answer. */
	class NoteDialog : Form
	{
		public readonly TextBox Note;

		public NoteDialog(string text, Palette colors, Font font)
		{
			Text = AGE.Text.NoteDialogTitle;
			Font = font;
			Size = new Size(660, 440);
			MinimumSize = new Size(420, 260);
			StartPosition = FormStartPosition.CenterParent;
			ShowInTaskbar = false;
			MinimizeBox = false;
			MaximizeBox = false;
			BackColor = colors.Panel;
			ForeColor = colors.Foreground;
			Padding = new Padding(10);

			Label hint = new Label { Text = AGE.Text.NoteDialogHint, Dock = DockStyle.Top, Height = 40, ForeColor = colors.Muted };
			Note = new TextBox
			{
				Text = text.Replace("\r\n", "\n").Replace("\n", "\r\n"),
				Multiline = true,
				AcceptsReturn = true,
				ScrollBars = ScrollBars.Vertical,
				Dock = DockStyle.Fill,
				BackColor = colors.Back,
				ForeColor = colors.Foreground,
				BorderStyle = BorderStyle.FixedSingle,
			};
			Button pass = ChatPane.MakeButton(AGE.Text.PassToClaude, colors);
			pass.DialogResult = DialogResult.OK;
			Button cancel = ChatPane.MakeButton(AGE.Text.Cancel, colors);
			cancel.DialogResult = DialogResult.Cancel;
			CancelButton = cancel;
			FlowLayoutPanel buttons = new FlowLayoutPanel { Dock = DockStyle.Bottom, Height = 40, FlowDirection = FlowDirection.RightToLeft, Padding = new Padding(0, 6, 0, 0) };
			buttons.Controls.Add(cancel);
			buttons.Controls.Add(pass);

			Controls.Add(Note);
			Controls.Add(hint);
			Controls.Add(buttons);
		}
	}

	/**
	 * The chat under the activity list. The server (editor or background server) asks the model and runs the read tools; this pane sends
	 * questions and notes (POST, with the header that tells the server it is this window) and shows the conversation it reads back.
	 * The API key never comes here: the server says only whether it has one.
	 */
	class ChatPane : Panel
	{
		const int RequestTimeoutMilliseconds = 10000;

		readonly string ChatUrl;
		readonly RichTextBox Conversation;
		readonly TextBox Input;
		readonly ComboBox ModelChoice;
		readonly Button SendButton;
		readonly Button StopButton;
		readonly Button NewButton;
		readonly Button PassButton;
		readonly Label StatusLine;
		readonly Panel InputArea;
		readonly Panel Side;

		Palette Colors;
		Font Bold;
		readonly List<Dictionary<string, object>> Items = new List<Dictionary<string, object>>();
		long LastItemId = 0;
		int ConversationId = -1;
		string LastAnswer = "";
		bool bBusy = false;

		public ChatPane(string chatUrl, Palette colors)
		{
			ChatUrl = chatUrl;
			Colors = colors;

			Conversation = new RichTextBox { Dock = DockStyle.Fill, ReadOnly = true, BorderStyle = BorderStyle.None, DetectUrls = false, HideSelection = false };
			Input = new TextBox { Dock = DockStyle.Fill, Multiline = true, AcceptsReturn = true, ScrollBars = ScrollBars.Vertical, BorderStyle = BorderStyle.FixedSingle };
			Input.KeyDown += (sender, args) =>
			{
				if (args.KeyCode == Keys.Enter && !args.Shift)
				{
					args.SuppressKeyPress = true;
					Ask();
				}
			};
			ModelChoice = new ComboBox { Dock = DockStyle.Top, DropDownStyle = ComboBoxStyle.DropDownList, FlatStyle = FlatStyle.Flat };
			ModelChoice.Items.AddRange(new object[] { AGE.Text.HaikuChoice, AGE.Text.SonnetChoice });
			ModelChoice.SelectedIndex = 0;

			SendButton = MakeButton(AGE.Text.Send, colors);
			StopButton = MakeButton(AGE.Text.Stop, colors);
			NewButton = MakeButton(AGE.Text.NewChat, colors);
			PassButton = MakeButton(AGE.Text.PassToClaude, colors);
			SendButton.Click += (sender, args) => Ask();
			StopButton.Click += (sender, args) => Post("stop", null);
			NewButton.Click += (sender, args) => Post("new", null);
			PassButton.Click += (sender, args) => PassToClaude();
			StopButton.Enabled = false;

			FlowLayoutPanel buttons = new FlowLayoutPanel { Dock = DockStyle.Fill, WrapContents = true, Padding = new Padding(0, 4, 0, 0) };
			buttons.Controls.AddRange(new Control[] { SendButton, StopButton, NewButton, PassButton });
			Side = new Panel { Dock = DockStyle.Right, Width = 270, Padding = new Padding(8, 0, 0, 0) };
			Side.Controls.Add(buttons);
			Side.Controls.Add(ModelChoice);

			InputArea = new Panel { Dock = DockStyle.Bottom, Height = 96, Padding = new Padding(10, 6, 10, 4) };
			InputArea.Controls.Add(Input);
			InputArea.Controls.Add(Side);
			StatusLine = new Label { Dock = DockStyle.Bottom, Height = 22, Padding = new Padding(10, 2, 10, 0), AutoEllipsis = true };

			Controls.Add(Conversation);
			Controls.Add(InputArea);
			Controls.Add(StatusLine);
			ApplyTheme(colors);
		}

		public static Button MakeButton(string text, Palette colors)
		{
			Button button = new Button { Text = text, AutoSize = true, FlatStyle = FlatStyle.Flat, Margin = new Padding(0, 0, 6, 6), UseVisualStyleBackColor = false };
			button.BackColor = colors.Panel;
			button.ForeColor = colors.Foreground;
			button.FlatAppearance.BorderColor = colors.Line;
			return button;
		}

		/** The item after which the next read starts; read by the window's poll thread. */
		public long After { get { return Interlocked.Read(ref LastItemId); } }

		public void FocusInput() { Input.Focus(); }

		public void ApplyTheme(Palette colors)
		{
			Colors = colors;
			BackColor = colors.Panel;
			Conversation.BackColor = colors.Back;
			Conversation.ForeColor = colors.Foreground;
			Input.BackColor = colors.Back;
			Input.ForeColor = colors.Foreground;
			ModelChoice.BackColor = colors.Back;
			ModelChoice.ForeColor = colors.Foreground;
			InputArea.BackColor = colors.Panel;
			Side.BackColor = colors.Panel;
			StatusLine.BackColor = colors.Panel;
			foreach (Button button in new[] { SendButton, StopButton, NewButton, PassButton })
			{
				button.BackColor = colors.Panel;
				button.ForeColor = colors.Foreground;
				button.FlatAppearance.BorderColor = colors.Line;
			}
			// The text keeps the colors it was written with: write it again.
			Render();
		}

		/** One read of /age/activity/chat. UI thread. */
		public void Apply(Dictionary<string, object> data)
		{
			int conversation = (int)Json.Num(data, "conversation");
			long last = (long)Json.Num(data, "last");
			if (conversation != ConversationId || last < After)
			{
				// A new chat, or the server started again: read it again from the start (this answer holds only the newer items).
				bool bComplete = After == 0;
				ConversationId = conversation;
				Items.Clear();
				LastAnswer = "";
				Interlocked.Exchange(ref LastItemId, 0);
				Render();
				if (!bComplete) return;
			}
			object list;
			if (data.TryGetValue("items", out list))
			{
				foreach (object value in (System.Collections.IEnumerable)list)
				{
					Dictionary<string, object> item = (Dictionary<string, object>)value;
					Items.Add(item);
					Interlocked.Exchange(ref LastItemId, Math.Max(After, (long)Json.Num(item, "id")));
					Write(item);
				}
			}

			bBusy = Json.Flag(data, "busy");
			bool bKey = Json.Flag(data, "keyPresent");
			List<string> parts = new List<string>();
			parts.Add(bBusy ? AGE.Text.Thinking(Json.Str(data, "model"), (int)Json.Num(data, "toolCalls"), Json.Num(data, "seconds")) : AGE.Text.ChatIdle);
			double dollars = Json.Num(data, "dollars");
			if (dollars > 0) parts.Add(AGE.Text.ConversationCost(dollars));
			int notes = (int)Json.Num(data, "notesWaiting");
			if (notes > 0) parts.Add(AGE.Text.NotesWaiting(notes));
			if (!bKey) parts.Add(AGE.Text.NoKey);
			StatusLine.Text = string.Join(" · ", parts);
			StatusLine.ForeColor = !bKey ? Colors.Error : bBusy ? Colors.Tool : Colors.Muted;
			SendButton.Enabled = !bBusy;
			StopButton.Enabled = bBusy;
		}

		void Render()
		{
			Conversation.Clear();
			LastAnswer = "";
			Append(AGE.Text.ChatEmpty, Colors.Muted, false);
			foreach (Dictionary<string, object> item in Items)
			{
				Write(item);
			}
		}

		void Write(Dictionary<string, object> item)
		{
			string kind = Json.Str(item, "kind");
			string text = Json.Str(item, "text");
			if (kind == "user")
			{
				Append("\n" + AGE.Text.Me + " → " + AGE.Text.ModelName(Json.Str(item, "model")) + "\n", Colors.Tool, true);
				Append(text + "\n", Colors.Foreground, false);
			}
			else if (kind == "progress")
			{
				Append(text + "\n", Colors.Muted, false);
			}
			else if (kind == "tool")
			{
				string target = ActivityForm.Target(item);
				string line = "  · " + AGE.Text.ToolName(Json.Str(item, "tool")) + (target.Length > 0 ? " " + target : "") + " · " + AGE.Text.Size((int)Json.Num(item, "chars"));
				Append(line + "\n", Colors.Muted, false);
				if (Json.Flag(item, "error")) Append("    " + text + "\n", Colors.Error, false);
			}
			else if (kind == "answer")
			{
				Append(AGE.Text.ModelName(Json.Str(item, "model")) + "\n", Colors.Ai, true);
				Append(text + "\n", Colors.Foreground, false);
				if (item.ContainsKey("dollars"))
				{
					Append(AGE.Text.AnswerFooter(Json.Num(item, "dollars"), Json.Num(item, "inTokens"), Json.Num(item, "outTokens"), (int)Json.Num(item, "toolCalls"), Json.Num(item, "seconds")) + "\n", Colors.Muted, false);
				}
				LastAnswer = text;
			}
			else if (kind == "error")
			{
				Append(AGE.Text.ChatError(Json.Str(item, "code"), Json.Str(item, "detail"), text) + "\n", Colors.Error, false);
			}
			else if (kind == "stopped")
			{
				Append(AGE.Text.Stopped + "\n", Colors.Muted, false);
			}
			else if (kind == "note")
			{
				Append("\n" + AGE.Text.NoteHeader + "\n", Colors.Notice, true);
				Append(text + "\n", Colors.Foreground, false);
			}
			else if (kind == "delivered")
			{
				Append(AGE.Text.Delivered((int)Json.Num(item, "notes"), Json.Str(item, "tool"), Json.Str(item, "time")) + "\n", Colors.Ok, false);
			}
		}

		void Append(string text, Color color, bool bBold)
		{
			if (Bold == null || Bold.FontFamily.Name != Conversation.Font.FontFamily.Name) Bold = new Font(Conversation.Font, FontStyle.Bold);
			Conversation.Select(Conversation.TextLength, 0);
			Conversation.SelectionColor = color;
			Conversation.SelectionFont = bBold ? Bold : Conversation.Font;
			Conversation.AppendText(text.Replace("\r\n", "\n"));
			Conversation.Select(Conversation.TextLength, 0);
			Conversation.ScrollToCaret();
		}

		void Ask()
		{
			string text = Input.Text.Trim();
			if (text.Length == 0 || bBusy) return;
			bBusy = true;
			SendButton.Enabled = false;
			Input.Clear();
			Post("ask", text);
		}

		void PassToClaude()
		{
			using (NoteDialog dialog = new NoteDialog(LastAnswer, Colors, FindForm().Font))
			{
				if (dialog.ShowDialog(FindForm()) == DialogResult.OK && dialog.Note.Text.Trim().Length > 0)
				{
					Post("note", dialog.Note.Text.Trim());
				}
			}
		}

		/** Sends one action on a pool thread; the next read shows what it did. A refusal or failure is written into the conversation. */
		void Post(string action, string text)
		{
			Dictionary<string, object> body = new Dictionary<string, object>();
			body["action"] = action;
			if (text != null) body["text"] = text;
			if (action == "ask") body["model"] = ModelChoice.SelectedIndex == 1 ? "sonnet" : "haiku";
			string json = new JavaScriptSerializer().Serialize(body);
			ThreadPool.QueueUserWorkItem(delegate
			{
				string error = null;
				try
				{
					HttpWebRequest request = (HttpWebRequest)WebRequest.Create(ChatUrl);
					request.Method = "POST";
					request.Proxy = null;
					request.Timeout = RequestTimeoutMilliseconds;
					request.ReadWriteTimeout = RequestTimeoutMilliseconds;
					request.ContentType = "application/json; charset=utf-8";
					request.ServicePoint.Expect100Continue = false;
					// Tells the server the request comes from this window, not from a web page.
					request.Headers.Add("X-AGE-Window", "1");
					byte[] bytes = Encoding.UTF8.GetBytes(json);
					request.ContentLength = bytes.Length;
					using (Stream stream = request.GetRequestStream()) stream.Write(bytes, 0, bytes.Length);
					using (request.GetResponse()) { }
				}
				catch (WebException e)
				{
					error = e.Message;
					HttpWebResponse response = e.Response as HttpWebResponse;
					if (response != null)
					{
						try
						{
							using (StreamReader reader = new StreamReader(response.GetResponseStream(), Encoding.UTF8))
							{
								Dictionary<string, object> data = Json.Parse(reader.ReadToEnd());
								if (data != null && data.ContainsKey("error")) error = Json.Str(data, "error");
							}
						}
						catch (IOException) { }
					}
				}
				catch (IOException e)
				{
					error = e.Message;
				}
				if (error == null) return;
				try
				{
					BeginInvoke((MethodInvoker)delegate
					{
						bBusy = false;
						SendButton.Enabled = true;
						Append(AGE.Text.SendFailed(error) + "\n", Colors.Error, false);
					});
				}
				catch (InvalidOperationException) { }
			});
		}
	}

	class ActivityForm : Form
	{
		const int MaxRows = 5000;
		const int FinishedAfterSeconds = 60;
		const int RequestTimeoutMilliseconds = 10000;
		const int DetailsColumn = 6;
		const int DWMWA_USE_IMMERSIVE_DARK_MODE = 20;

		[DllImport("dwmapi.dll")]
		static extern int DwmSetWindowAttribute(IntPtr window, int attribute, ref int value, int size);
		[DllImport("uxtheme.dll", CharSet = CharSet.Unicode)]
		static extern int SetWindowTheme(IntPtr window, string appName, string idList);

		readonly string Url;
		readonly bool bAuto;
		readonly EventWaitHandle ShowSignal;
		readonly ActivityList List;
		readonly Label StateLabel;
		readonly Label LastLabel;
		readonly ToolStripStatusLabel ServerLabel;
		readonly ToolStripStatusLabel ProjectLabel;
		readonly ToolStripStatusLabel CountsLabel;
		readonly Panel Header;
		readonly MenuStrip TopMenu;
		readonly StatusStrip Status;
		/** The activity list above, the chat below (hidden until the menu opens it). */
		readonly SplitContainer Split;
		readonly ChatPane Chat;
		readonly string ChatUrl;
		volatile bool bChatVisible = false;

		Palette Colors = Palette.Current();
		ServerState State = ServerState.Unknown;
		long LastId = 0;
		int AgeCalls = 0;
		int EngineCalls = 0;
		/** What the AI calls this window has listed cost. */
		double AiDollars = 0.0;
		/** The model that explains each call ("" when off), and the server's last story line this window has. */
		volatile string StoryModel = Settings.Story;
		long StoryCursor = 0;
		/** The rows of calls, by the server's id: their story line goes under them. */
		readonly Dictionary<long, ListViewItem> CallRows = new Dictionary<long, ListViewItem>();
		double StoryDollars = 0.0;
		string StoryError = "";
		bool bWorkOpen = false;
		string LastText = null;
		/** From the server's idleSeconds, so it is right even for entries from before this window opened. */
		DateTime? LastActivity = null;

		public ActivityForm(string url, bool auto, EventWaitHandle showSignal)
		{
			Url = url;
			ChatUrl = url.TrimEnd('/') + "/chat";
			bAuto = auto;
			ShowSignal = showSignal;

			Text = AGE.Text.Title;
			// The window does not take the program's icon by itself.
			Icon = Icon.ExtractAssociatedIcon(Application.ExecutablePath);
			Size = new Size(1040, 620);
			MinimumSize = new Size(600, 320);
			Font = SystemFonts.MessageBoxFont;

			List = new ActivityList
			{
				Dock = DockStyle.Fill,
				View = View.Details,
				FullRowSelect = true,
				HeaderStyle = ColumnHeaderStyle.Nonclickable,
				ShowItemToolTips = true,
				BorderStyle = BorderStyle.None,
				// The column headers have no dark form of their own, so they are drawn here; rows stay the list's own.
				OwnerDraw = true,
			};
			List.DrawColumnHeader += DrawColumnHeader;
			List.DrawItem += (sender, args) => args.DrawDefault = !IsStory(args.Item);
			List.DrawSubItem += DrawSubItem;
			int[] widths = { 72, 180, 170, 110, 70, 76, 300 };
			for (int i = 0; i < widths.Length; i++)
			{
				List.Columns.Add(AGE.Text.Columns[i], widths[i]);
			}
			List.Resize += (sender, args) => FitDetailsColumn();

			Header = new Panel { Dock = DockStyle.Top, Height = 58, Padding = new Padding(12, 8, 12, 6) };
			StateLabel = new Label { Dock = DockStyle.Top, Height = 25, Font = new Font(Font.FontFamily, 12f, FontStyle.Bold) };
			LastLabel = new Label { Dock = DockStyle.Top, Height = 20, AutoEllipsis = true };
			Header.Controls.Add(LastLabel);
			Header.Controls.Add(StateLabel);

			Status = new StatusStrip { SizingGrip = true };
			ServerLabel = new ToolStripStatusLabel();
			ProjectLabel = new ToolStripStatusLabel { Margin = new Padding(14, 3, 0, 2) };
			CountsLabel = new ToolStripStatusLabel { Spring = true, TextAlign = ContentAlignment.MiddleRight };
			Status.Items.AddRange(new ToolStripItem[] { ServerLabel, ProjectLabel, CountsLabel });

			Split = new SplitContainer { Dock = DockStyle.Fill, Orientation = Orientation.Horizontal, Panel2Collapsed = true, SplitterWidth = 5 };
			Split.Panel1.Controls.Add(List);
			Chat = new ChatPane(ChatUrl, Colors) { Dock = DockStyle.Fill };
			Split.Panel2.Controls.Add(Chat);

			TopMenu = BuildMenu();
			Controls.Add(Split);
			Controls.Add(Header);
			Controls.Add(TopMenu);
			Controls.Add(Status);
			ApplyTheme();

			// Follows Windows while the window is open.
			SystemEvents.UserPreferenceChanged += (sender, args) => { if (IsHandleCreated) BeginInvoke((MethodInvoker)ApplyTheme); };
		}

		protected override void OnHandleCreated(EventArgs e)
		{
			base.OnHandleCreated(e);
			ApplyTitleBar();
		}

		void ApplyTitleBar()
		{
			int dark = Colors.bDark ? 1 : 0;
			DwmSetWindowAttribute(Handle, DWMWA_USE_IMMERSIVE_DARK_MODE, ref dark, sizeof(int));
		}

		void ApplyTheme()
		{
			Colors = Palette.Current();
			BackColor = Colors.Back;
			Split.BackColor = Colors.Line;
			Split.Panel1.BackColor = Colors.Back;
			Split.Panel2.BackColor = Colors.Panel;
			Chat.ApplyTheme(Colors);
			List.BackColor = Colors.Back;
			List.ForeColor = Colors.Foreground;
			Header.BackColor = Colors.Panel;
			StateLabel.BackColor = Colors.Panel;
			LastLabel.BackColor = Colors.Panel;
			LastLabel.ForeColor = Colors.Muted;

			PaletteRenderer renderer = new PaletteRenderer(Colors);
			TopMenu.Renderer = renderer;
			Status.Renderer = renderer;
			TopMenu.ForeColor = Colors.Foreground;
			Status.ForeColor = Colors.Foreground;
			foreach (ToolStripItem top in TopMenu.Items)
			{
				top.ForeColor = Colors.Foreground;
				foreach (ToolStripItem item in ((ToolStripMenuItem)top).DropDownItems)
				{
					item.ForeColor = Colors.Foreground;
				}
			}
			foreach (ToolStripItem item in Status.Items)
			{
				item.ForeColor = Colors.Foreground;
			}
			foreach (ListViewItem row in List.Items)
			{
				row.ForeColor = Colors.ForRow((RowKind)row.Tag);
			}

			if (IsHandleCreated)
			{
				ApplyTitleBar();
				SetWindowTheme(List.Handle, Colors.bDark ? "DarkMode_Explorer" : "Explorer", null);
				List.Invalidate();
			}
			ShowState();
		}

		static bool IsStory(ListViewItem row) { return row.Tag is RowKind && (RowKind)row.Tag == RowKind.Story; }

		/** A story line runs across the row from the second column; each column draws its own part of it, so a partial repaint keeps it whole. */
		void DrawSubItem(object sender, DrawListViewSubItemEventArgs e)
		{
			if (!IsStory(e.Item))
			{
				e.DrawDefault = true;
				return;
			}
			using (SolidBrush back = new SolidBrush(List.BackColor))
			{
				e.Graphics.FillRectangle(back, e.Bounds);
			}
			int left = e.Item.Bounds.Left + List.Columns[0].Width + 6;
			Rectangle text = new Rectangle(left, e.Item.Bounds.Top, Math.Max(0, e.Item.Bounds.Right - left - 4), e.Item.Bounds.Height);
			Region clip = e.Graphics.Clip;
			e.Graphics.SetClip(e.Bounds, CombineMode.Intersect);
			TextRenderer.DrawText(e.Graphics, e.Item.SubItems[1].Text, List.Font, text, e.Item.ForeColor,
				TextFormatFlags.Left | TextFormatFlags.VerticalCenter | TextFormatFlags.EndEllipsis | TextFormatFlags.SingleLine | TextFormatFlags.NoPrefix | TextFormatFlags.PreserveGraphicsClipping);
			e.Graphics.Clip = clip;
		}

		void DrawColumnHeader(object sender, DrawListViewColumnHeaderEventArgs e)
		{
			using (SolidBrush back = new SolidBrush(Colors.Panel))
			using (Pen line = new Pen(Colors.Line))
			{
				e.Graphics.FillRectangle(back, e.Bounds);
				e.Graphics.DrawLine(line, e.Bounds.Right - 1, e.Bounds.Top, e.Bounds.Right - 1, e.Bounds.Bottom);
				e.Graphics.DrawLine(line, e.Bounds.Left, e.Bounds.Bottom - 1, e.Bounds.Right, e.Bounds.Bottom - 1);
			}
			Rectangle text = new Rectangle(e.Bounds.Left + 6, e.Bounds.Top, e.Bounds.Width - 8, e.Bounds.Height);
			TextRenderer.DrawText(e.Graphics, e.Header.Text, List.Font, text, Colors.Muted, TextFormatFlags.Left | TextFormatFlags.VerticalCenter | TextFormatFlags.EndEllipsis);
		}

		/** Started by the plugin while the user works in Unreal: appear, but leave the keyboard where it is. */
		protected override bool ShowWithoutActivation { get { return bAuto; } }

		/** Not in the constructor: these threads call back into the window, which needs to exist by then. */
		protected override void OnShown(EventArgs e)
		{
			base.OnShown(e);
			SetWindowTheme(List.Handle, Colors.bDark ? "DarkMode_Explorer" : "Explorer", null);
			FitDetailsColumn();
			new Thread(PollLoop) { IsBackground = true }.Start();
			new Thread(ShowLoop) { IsBackground = true }.Start();
		}

		MenuStrip BuildMenu()
		{
			ToolStripMenuItem whenClosed = new ToolStripMenuItem(AGE.Text.WhenClosed) { Enabled = false };
			ToolStripMenuItem reopen = new ToolStripMenuItem(AGE.Text.ReopenNextWork);
			ToolStripMenuItem stayClosed = new ToolStripMenuItem(AGE.Text.StayClosedToday);
			ToolStripMenuItem themeCaption = new ToolStripMenuItem(AGE.Text.ThemeCaption) { Enabled = false };
			ToolStripMenuItem themeSystem = new ToolStripMenuItem(AGE.Text.ThemeSystem);
			ToolStripMenuItem themeLight = new ToolStripMenuItem(AGE.Text.ThemeLight);
			ToolStripMenuItem themeDark = new ToolStripMenuItem(AGE.Text.ThemeDark);
			ToolStripMenuItem storyCaption = new ToolStripMenuItem(AGE.Text.StoryCaption) { Enabled = false };
			ToolStripMenuItem storyOff = new ToolStripMenuItem(AGE.Text.StoryOff);
			ToolStripMenuItem storyHaiku = new ToolStripMenuItem(AGE.Text.HaikuChoice);
			ToolStripMenuItem storySonnet = new ToolStripMenuItem(AGE.Text.SonnetChoice);
			ToolStripMenuItem options = new ToolStripMenuItem(AGE.Text.OptionsMenu);
			options.DropDownItems.AddRange(new ToolStripItem[] { whenClosed, reopen, stayClosed, new ToolStripSeparator(), themeCaption, themeSystem, themeLight, themeDark,
				new ToolStripSeparator(), storyCaption, storyOff, storyHaiku, storySonnet });
			options.DropDownOpening += (sender, args) =>
			{
				stayClosed.Checked = Settings.StayClosedToday;
				reopen.Checked = !stayClosed.Checked;
				string theme = Settings.Theme;
				themeSystem.Checked = theme == Settings.ThemeSystem;
				themeLight.Checked = theme == Settings.ThemeLight;
				themeDark.Checked = theme == Settings.ThemeDark;
				storyOff.Checked = StoryModel == "";
				storyHaiku.Checked = StoryModel == "haiku";
				storySonnet.Checked = StoryModel == "sonnet";
			};
			storyOff.Click += (sender, args) => { Settings.Story = StoryModel = ""; };
			storyHaiku.Click += (sender, args) => { Settings.Story = StoryModel = "haiku"; };
			storySonnet.Click += (sender, args) => { Settings.Story = StoryModel = "sonnet"; };
			reopen.Click += (sender, args) => Settings.StayClosedToday = false;
			stayClosed.Click += (sender, args) => Settings.StayClosedToday = true;
			themeSystem.Click += (sender, args) => { Settings.Theme = Settings.ThemeSystem; ApplyTheme(); };
			themeLight.Click += (sender, args) => { Settings.Theme = Settings.ThemeLight; ApplyTheme(); };
			themeDark.Click += (sender, args) => { Settings.Theme = Settings.ThemeDark; ApplyTheme(); };

			ToolStripMenuItem chat = new ToolStripMenuItem(AGE.Text.ChatMenu) { CheckOnClick = true };
			chat.CheckedChanged += (sender, args) =>
			{
				Split.Panel2Collapsed = !chat.Checked;
				bChatVisible = chat.Checked;
				if (chat.Checked)
				{
					Split.SplitterDistance = Math.Max(80, Split.Height * 2 / 5);
					Chat.FocusInput();
				}
			};

			MenuStrip menu = new MenuStrip();
			menu.Items.Add(options);
			menu.Items.Add(chat);
			MainMenuStrip = menu;
			return menu;
		}

		/** The last column takes what the others leave. */
		void FitDetailsColumn()
		{
			int others = 0;
			for (int i = 0; i < DetailsColumn; i++)
			{
				others += List.Columns[i].Width;
			}
			List.Columns[DetailsColumn].Width = Math.Max(120, List.ClientSize.Width - others);
		}

		void ShowLoop()
		{
			while (true)
			{
				ShowSignal.WaitOne();
				BeginInvoke((MethodInvoker)delegate
				{
					if (WindowState == FormWindowState.Minimized) WindowState = FormWindowState.Normal;
					Activate();
				});
			}
		}

		void PollLoop()
		{
			while (true)
			{
				string body = null;
				string chatBody = null;
				ServerState state = ServerState.Answering;
				try
				{
					string story = StoryModel;
					body = Get(Url + "?after=" + Interlocked.Read(ref LastId) + "&story=" + Interlocked.Read(ref StoryCursor)
						+ (story != "" ? "&narrate=" + story + "&lang=" + (AGE.Text.Korean ? "ko" : "en") : ""));
				}
				catch (WebException e)
				{
					// Refused: nothing listens on the port. A timeout: the server is there but its game thread is busy.
					state = e.Status == WebExceptionStatus.Timeout ? ServerState.Busy : ServerState.Off;
				}
				catch (IOException)
				{
					state = ServerState.Off;
				}
				if (body != null && bChatVisible)
				{
					// Its own try: a failed chat read must not mark the server as off.
					try { chatBody = Get(ChatUrl + "?after=" + Chat.After); }
					catch (WebException) { }
					catch (IOException) { }
				}

				try
				{
					Invoke((MethodInvoker)delegate
					{
						Apply(state, body);
						Dictionary<string, object> chat = chatBody != null && State == ServerState.Answering ? Json.Parse(chatBody) : null;
						if (chat != null && chat.ContainsKey("conversation")) Chat.Apply(chat);
					});
				}
				catch (ObjectDisposedException) { return; }
				catch (InvalidOperationException) { return; }
				Thread.Sleep(1000);
			}
		}

		static string Get(string url)
		{
			HttpWebRequest request = (HttpWebRequest)WebRequest.Create(url);
			request.Proxy = null;
			request.Timeout = RequestTimeoutMilliseconds;
			request.ReadWriteTimeout = RequestTimeoutMilliseconds;
			using (WebResponse response = request.GetResponse())
			using (StreamReader reader = new StreamReader(response.GetResponseStream(), Encoding.UTF8))
			{
				return reader.ReadToEnd();
			}
		}

		void Apply(ServerState state, string body)
		{
			Dictionary<string, object> data = null;
			if (body != null)
			{
				try { data = new JavaScriptSerializer().Deserialize<Dictionary<string, object>>(body); }
				catch (ArgumentException) { state = ServerState.Off; }
				catch (InvalidOperationException) { state = ServerState.Off; }
				// The route is not there yet (the server is starting), or another program answers on this port.
				if (data != null && !data.ContainsKey("last")) { data = null; state = ServerState.Off; }
			}

			if (state != State)
			{
				if (state == ServerState.Off && State != ServerState.Unknown)
				{
					AddRow(Now(), AGE.Text.ServerStopped, RowKind.Notice);
					bWorkOpen = false;
				}
				else if (state == ServerState.Answering && State != ServerState.Busy)
				{
					AddRow(Now(), AGE.Text.ServerStarted, RowKind.Notice);
				}
				State = state;
			}

			if (data != null)
			{
				long last = Convert.ToInt64(data["last"]);
				if (last < Interlocked.Read(ref LastId))
				{
					// The server was restarted: its numbering starts again. Earlier rows stay, this window keeps the day's history.
					Interlocked.Exchange(ref LastId, 0);
					Interlocked.Exchange(ref StoryCursor, 0);
					CallRows.Clear();
					StoryDollars = 0.0;
				}
				foreach (object item in (System.Collections.IEnumerable)data["entries"])
				{
					AddEntry((Dictionary<string, object>)item);
				}
				if (data.ContainsKey("stories"))
				{
					foreach (object item in (System.Collections.IEnumerable)data["stories"])
					{
						AddStory((Dictionary<string, object>)item);
					}
					Interlocked.Exchange(ref StoryCursor, Convert.ToInt64(data["lastStory"]));
				}
				StoryDollars = Json.Num(data, "storyDollars");
				StoryError = Json.Str(data, "storyError");
				if (data.ContainsKey("idleSeconds"))
				{
					double idle = Convert.ToDouble(data["idleSeconds"]);
					LastActivity = DateTime.Now.AddSeconds(-idle);
					if (bWorkOpen && idle >= FinishedAfterSeconds)
					{
						AddRow(Now(), AGE.Text.Finished, RowKind.Finished).SubItems[DetailsColumn].Text = AGE.Text.FinishedDetail;
						bWorkOpen = false;
					}
				}
				ProjectLabel.Text = data["project"] + " · " + ((string)data["mode"] == "serve" ? AGE.Text.Serve : AGE.Text.Editor);
				CountsLabel.Text = AGE.Text.Counts(AgeCalls, EngineCalls) + (AiDollars > 0 ? " · " + AGE.Text.AiCost(AiDollars) : "")
					+ (StoryDollars > 0 ? " · " + AGE.Text.StoryCost(StoryDollars) : "")
					+ (StoryModel != "" && StoryError != "" ? " · " + AGE.Text.StoryError(StoryError) : "");
			}
			ShowState();
		}

		void AddEntry(Dictionary<string, object> entry)
		{
			Interlocked.Exchange(ref LastId, Math.Max(Interlocked.Read(ref LastId), Convert.ToInt64(entry["id"])));
			string kind = (string)entry["kind"];
			string what;
			RowKind rowKind;
			if (kind == "ai")
			{
				AddAiEntry(entry);
				return;
			}
			if (kind == "tool")
			{
				AgeCalls++;
				what = AGE.Text.ToolName((string)entry["tool"]);
				rowKind = RowKind.Tool;
				if (Json.Flag(entry, "chat"))
				{
					what = AGE.Text.ByChat(what);
					rowKind = RowKind.Ai;
				}
			}
			else if (kind == "engineTool")
			{
				EngineCalls++;
				what = AGE.Text.ToolName((string)entry["tool"]);
				rowKind = RowKind.Engine;
			}
			else
			{
				what = AGE.Text.Connected;
				rowKind = RowKind.Notice;
			}

			ListViewItem row = AddRow((string)entry["time"], what, rowKind);
			if (kind != "connect") CallRows[Convert.ToInt64(entry["id"])] = row;
			string target = Target(entry);
			row.SubItems[2].Text = target;
			object value;
			if (entry.TryGetValue("source", out value)) row.SubItems[3].Text = AGE.Text.Source((string)value);
			if (entry.TryGetValue("chars", out value)) row.SubItems[4].Text = AGE.Text.Size(Convert.ToInt32(value));
			if (entry.TryGetValue("ms", out value)) row.SubItems[5].Text = Convert.ToInt64(value) + "ms";
			if (entry.TryGetValue("line", out value)) row.SubItems[DetailsColumn].Text = (string)value;
			if (entry.TryGetValue("error", out value))
			{
				row.SubItems[DetailsColumn].Text = (string)value;
				row.Tag = RowKind.Error;
				row.ForeColor = Colors.Error;
			}
			// The whole text of a long detail, on hover.
			row.ToolTipText = row.SubItems[DetailsColumn].Text;

			// A client that only connected has not started any work.
			bWorkOpen = bWorkOpen || rowKind != RowKind.Notice;
			LastText = target.Length > 0 ? what + " " + target : what;
		}

		/** The story's line for a call, on its own row right under the call's row. */
		void AddStory(Dictionary<string, object> story)
		{
			ListViewItem call;
			// The call's row is gone (the oldest rows go past MaxRows) or came from before this window opened.
			if (!CallRows.TryGetValue(Convert.ToInt64(story["id"]), out call) || call.ListView == null) return;
			int count = List.Items.Count;
			bool bAtBottom = count == 0 || List.Items[count - 1].Bounds.Top < List.ClientSize.Height;
			string text = (AGE.Text.Korean ? "ㄴ " : "↳ ") + Json.Str(story, "text");
			ListViewItem row = new ListViewItem(new[] { "", text, "", "", "", "", "" }) { ForeColor = Colors.ForRow(RowKind.Story), Tag = RowKind.Story, ToolTipText = text };
			List.Items.Insert(call.Index + 1, row);
			if (List.Items.Count > MaxRows) List.Items.RemoveAt(0);
			if (bAtBottom) List.Items[List.Items.Count - 1].EnsureVisible();
		}

		/** A call to the Claude API: the judge of age_run, or one answer of the chat. */
		void AddAiEntry(Dictionary<string, object> entry)
		{
			string what = Json.Str(entry, "tool") == "judge" ? AGE.Text.AiJudge : AGE.Text.AiChat;
			string question = Json.Str(entry, "question");
			ListViewItem row = AddRow(Json.Str(entry, "time"), what, RowKind.Ai);
			row.SubItems[2].Text = question;
			row.SubItems[3].Text = AGE.Text.ModelName(Json.Str(entry, "model"));
			if (entry.ContainsKey("pictures")) row.SubItems[4].Text = AGE.Text.Pictures((int)Json.Num(entry, "pictures"));
			else if (entry.ContainsKey("toolCalls")) row.SubItems[4].Text = AGE.Text.ToolCalls((int)Json.Num(entry, "toolCalls"));
			if (entry.ContainsKey("ms")) row.SubItems[5].Text = (long)Json.Num(entry, "ms") + "ms";
			double dollars = Json.Num(entry, "dollars");
			string cost = AGE.Text.Tokens(Json.Num(entry, "inTokens"), Json.Num(entry, "outTokens")) + " · " + AGE.Text.Dollars(dollars);
			bool bError = entry.ContainsKey("error");
			row.SubItems[DetailsColumn].Text = (bError ? Json.Str(entry, "error") : Json.Str(entry, "line")) + " · " + cost;
			if (bError)
			{
				row.Tag = RowKind.Error;
				row.ForeColor = Colors.Error;
			}
			row.ToolTipText = question + "\n" + row.SubItems[DetailsColumn].Text;
			AiDollars += dollars;
			bWorkOpen = true;
			LastText = what + " " + question;
		}

		internal static string Target(Dictionary<string, object> entry)
		{
			object args;
			if (!entry.TryGetValue("args", out args)) return "";
			Dictionary<string, object> values = (Dictionary<string, object>)args;
			List<string> parts = new List<string>();
			foreach (string key in new[] { "asset", "symbol", "select", "name", "class", "filter" })
			{
				object value;
				if (!values.TryGetValue(key, out value)) continue;
				string text = (string)value;
				if (key == "asset")
				{
					// /Game/Folder/BP_Thing.BP_Thing -> BP_Thing
					text = text.Substring(text.LastIndexOf('/') + 1);
					int dot = text.IndexOf('.');
					if (dot > 0) text = text.Substring(0, dot);
				}
				parts.Add(text);
			}
			return string.Join(" · ", parts);
		}

		static string Now() { return DateTime.Now.ToString("HH:mm:ss", CultureInfo.InvariantCulture); }

		void ShowState()
		{
			if (State == ServerState.Off)
			{
				StateLabel.Text = AGE.Text.ServerOff;
				StateLabel.ForeColor = Colors.Error;
				ServerLabel.Text = AGE.Text.ServerOff;
			}
			else if (State == ServerState.Busy)
			{
				StateLabel.Text = AGE.Text.ServerBusy;
				StateLabel.ForeColor = Colors.Notice;
				ServerLabel.Text = AGE.Text.ServerBusy;
			}
			else if (State == ServerState.Answering)
			{
				StateLabel.Text = bWorkOpen ? AGE.Text.Working : AGE.Text.Idle;
				StateLabel.ForeColor = bWorkOpen ? Colors.Tool : Colors.Ok;
				ServerLabel.Text = AGE.Text.ServerAnswering;
			}
			else
			{
				StateLabel.Text = AGE.Text.WaitingForServer;
				StateLabel.ForeColor = Colors.Muted;
			}
			LastLabel.Text = LastText != null && LastActivity.HasValue
				? AGE.Text.Last(LastText, AGE.Text.Ago((DateTime.Now - LastActivity.Value).TotalSeconds))
				: AGE.Text.NoActivity;
		}

		/** Follows new rows, unless the user has scrolled up to read. */
		ListViewItem AddRow(string time, string what, RowKind kind)
		{
			int count = List.Items.Count;
			bool bAtBottom = count == 0 || List.Items[count - 1].Bounds.Top < List.ClientSize.Height;

			ListViewItem row = new ListViewItem(new[] { time, what, "", "", "", "", "" }) { ForeColor = Colors.ForRow(kind), Tag = kind };
			List.Items.Add(row);
			if (List.Items.Count > MaxRows)
			{
				List.Items.RemoveAt(0);
			}
			if (bAtBottom)
			{
				row.EnsureVisible();
			}
			return row;
		}
	}

	static class Program
	{
		const string DefaultUrl = "http://127.0.0.1:8000/age/activity";

		[DllImport("user32.dll")]
		static extern bool SetProcessDPIAware();

		[STAThread]
		static void Main(string[] args)
		{
			string url = DefaultUrl;
			bool bAuto = false;
			foreach (string arg in args)
			{
				if (arg == "--auto") bAuto = true;
				else url = arg;
			}

			string id = "AGEActivityWindow_" + new Uri(url).Port;
			bool bFirst;
			using (Mutex single = new Mutex(true, id, out bFirst))
			using (EventWaitHandle showSignal = new EventWaitHandle(false, EventResetMode.AutoReset, id + "_Show"))
			{
				if (!bFirst)
				{
					if (!bAuto) showSignal.Set();
					return;
				}
				if (bAuto && Settings.StayClosedToday)
				{
					return;
				}
				SetProcessDPIAware();
				Application.EnableVisualStyles();
				Application.SetCompatibleTextRenderingDefault(false);
				Application.Run(new ActivityForm(url, bAuto, showSignal));
				GC.KeepAlive(single);
			}
		}
	}
}
