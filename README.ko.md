[English](README.md) | **한국어**

# AssetGraphExporter

Claude와 함께 Unreal을 쓸 때, Claude가 엔진 내장 Unreal MCP보다 나은 방식으로 에셋을 읽고 분석하게 하는 UE 5.9 에디터 플러그인입니다. 어느 프로젝트에나 넣어 씁니다.

지금 버전(0.3.1)에는 에셋을 **에디터를 끈 상태에서도** 읽고 분석하는 기능이 들어 있습니다.

[릴리즈 받기](https://github.com/HanFlag/AssetGraphExporter/releases) · [AI용 안내](AssetGraphExporterMcp/Resources/AI_GUIDE.md) · [사용 안내](Documentation/Guide.ko.md) · [JSON 스키마](Documentation/JsonSchema.ko.md) · [변경 기록](CHANGELOG.ko.md) · [로드맵](ROADMAP.ko.md)

## 사용법

이 도구는 Claude가 씁니다. 사람은 설치하고 연결한 뒤, Claude에게 말로 물으면 됩니다.

1. **설치**: 릴리즈 zip을 풀어 `AssetGraphExporter`, `AssetGraphExporterMcp` 두 폴더를 `<프로젝트>/Plugins/`에 넣고 에디터를 엽니다. 서버는 플러그인이 알아서 켭니다.
2. **연결**: 터미널에서 한 번 실행합니다.
   ```
   claude mcp add --transport http unreal http://127.0.0.1:8000/mcp
   ```
3. **시작**: Claude에게 "age_guide를 읽고 시작해 줘"라고 말합니다. 그다음부터는 그냥 물어보면 됩니다.
   - "BP_Enemy가 하는 일 요약해 줘"
   - "이 C++ 함수 이름 바꾸면 어디가 깨져?"
   - "지난 커밋 이후 StateTree에서 뭐가 바뀌었어?"

에디터를 끈 채로 쓰고 싶으면 Claude에게 "에디터 없이 쓸래"라고 하면 Claude가 켜 줍니다. 막히면 Claude에게 "`Plugins/AssetGraphExporterMcp/Resources/AI_GUIDE.md`를 읽고 도와줘"라고 하세요. 설치의 다른 방법과 모든 옵션은 [사용 안내](Documentation/Guide.ko.md)에 있습니다.

## 왜 쓰나

엔진 내장 Unreal MCP와 같은 에셋으로 비교한 결과입니다(자세한 측정은 [로드맵](ROADMAP.ko.md)).

| | 내장 Unreal MCP | 이 플러그인 |
|---|---|---|
| 에디터를 끈 상태 | 불가 | 상주 서버로 가능 |
| StateTree 하나 읽기 | 120번 호출, 49K자 | 1번, 3.1K자 |
| Blueprint 하나 읽기 | 13번 호출, 20K자 | 2.3K자 |
| 나이아가라 Simulation Stage | 읽지 못함 | 읽음 (유체 시스템에서 25개) |
| AnimBP 전환 규칙 | 전용 도구 없음 | 식으로 (`if (bIsStrafing AND (Speed2D < 10))`) |

- **프로젝트 전체 질문**: 누가 이 에셋을 쓰나, 이 C++ 함수를 어느 BP가 부르나, 지난 커밋 뒤 이 BP에서 무엇이 바뀌었나.
- **같은 에셋은 매번 같은 JSON**: 그래서 비교와 캐시가 됩니다(증분 내보내기 13.0초 → 0.57초).
- **범용**: 코드에 프로젝트 이름이 없어서 어느 프로젝트에나 그대로 넣습니다.

## 도구

| 도구 | 하는 일 |
|---|---|
| `age_blueprint_overview` · `age_animbp_overview` | BP 요약: 변수와 기본값, 실행 흐름을 한 줄씩. AnimBP는 포즈 흐름과 스테이트 머신까지 |
| `age_statetree_overview` · `age_statetree_bindings` | StateTree 상태, 조건, 태스크, 전환, 바인딩 |
| `age_niagara_overview` | 모든 스택(Simulation Stage 포함)의 짧은 개요. `emitter`나 `full`을 주면 모듈과 입력값까지 |
| `age_references` | 이 에셋이 쓰는 것, 이 에셋을 쓰는 것 |
| `age_find_usages` | C++ 클래스·함수·변수를 쓰는 BP 노드 |
| `age_diff` | git 예전 버전과 지금의 차이 |
| `age_find_assets` · `age_get_asset` | 에셋 찾기, 구조 JSON 일부 꺼내기 |
| `age_level_actors` | 열린 레벨에 무엇이 어디에 있나: 상자나 반경 안 액터의 위치·회전·크기·경계 상자·메시, 속성 값과 컴포넌트 붙은 곳. 플레이 중 월드도 (에디터에서만) |
| `age_anim_overview` | 애니메이션 길이·프레임·트랙 있는 뼈, 고른 뼈의 시간별 위치와 최고 속도, 두 애니 비교, 블렌드 스페이스의 축과 샘플 |
| `age_log` | 출력 로그의 마지막 줄을 카테고리와 정규식으로 |
| `age_status` · `age_shutdown` | 상태 확인(고치기 플러그인이 설치됐는지도), 상주 서버 끄기 |
| `age_open_window` | AI가 하는 일을 보여 주는 창 열기. 더 싼 Claude 모델과 이야기하는 AI 채팅, 호출마다 쉬운 한 줄 설명도 있음(사용자 자신의 API 키) |
| `age_guide` · `age_feedback` | AI가 처음 읽는 사용 안내, 문제 보고(내용이 채워진 GitHub 이슈 화면을 열어 사용자가 Submit) |

## 요구 사항

- Unreal Engine 5.9, Win64 (5.9.0에서 확인). 최신 릴리즈 zip(0.3.1)에는 5.8.4 Win64용 빌드가 들어 있고, 5.8용 소스는 `ue5.8` 태그입니다. 다른 엔진 버전에서는 C++ 프로젝트에 넣어 소스로 빌드해야 합니다.
- MCP 도구: 엔진에 들어 있는 Unreal MCP 플러그인(`ModelContextProtocol`, Experimental).
- 선택: StateTree, Niagara 플러그인(없으면 그 처리기만 빠짐). `age_diff`는 git이 필요합니다.
- 아직 하지 않는 것: 레벨 내용 분석. 그 밖의 한계는 [알려진 한계](Documentation/Guide.ko.md#알려진-한계).

## 고지

- 개인이 따로 만든 프로젝트입니다. Epic Games, Inc.와 관계가 없고, Epic Games가 후원하거나 보증하지 않습니다. Unreal, Unreal Engine, Unreal MCP는 미국과 그 밖의 나라에서 Epic Games, Inc.의 상표 또는 등록 상표입니다.
- 이 도구는 Unreal MCP를 통해 프로젝트 데이터를 연결된 AI에 보냅니다. Unreal Engine EULA에 따라, 쓰는 AI 서비스가 그 데이터를 학습에 쓰지 않도록 하는 것은 사용자 책임입니다.
- 활동 창의 AI 채팅은 질문과 도구가 읽은 내용을 사용자 자신의 API 키(`ANTHROPIC_API_KEY`)로 Anthropic API에 보냅니다. 작업 풀어쓰기를 켜면 호출 내용과 작업하는 AI의 최근 Claude Code 세션 글도 같은 방식으로 보냅니다.
- 이 소프트웨어는 어떤 보증도 없이 "있는 그대로" 제공됩니다. [LICENSE](LICENSE)를 보세요.

## 라이선스

[PolyForm Strict 1.0.0](LICENSE) © 2026 HanFlag. 비상업적 용도(개인 공부, 시험, 취미 프로젝트, 라이선스에 적힌 비영리 단체)로만 쓸 수 있습니다. 고치거나, 이를 바탕으로 새로 만들거나, 나눠 주거나 파는 것은 안 됩니다. **상업적 용도**(예: 팔 게임을 만들 때, 회사에서 쓸 때)는 [HanFlag](https://github.com/HanFlag)의 서면 허락이 있어야 하며, 보통 유료 라이선스로 허락합니다. 법적으로는 영어 원문 [LICENSE](LICENSE)가 기준입니다.
