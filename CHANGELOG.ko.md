[English](CHANGELOG.md) | **한국어**

# 변경 기록

## 아직 릴리즈 안 함

- 활동 창이 호출마다 그 아래에 쉽고 가벼운 한 줄 설명을 붙일 수 있습니다(**옵션 > 작업 풀어쓰기**: Haiku 5.5나 Sonnet 5.5, 사용자 자신의 `ANTHROPIC_API_KEY`). "왜"는 작업하는 AI의 Claude Code 세션 파일에서 가져오고, 그 파일이 없으면 호출이 한 일만 씁니다. 창이 열려 있고 옵션이 켜져 있을 때만 돌고, 비용은 아래 상태 줄에 나옵니다.
- 활동 창에 AI 채팅이 생겼습니다(메뉴 **AI 채팅**). 사용자 자신의 `ANTHROPIC_API_KEY`로 Claude Haiku 5.5나 Sonnet 5.5에게 프로젝트에 대해 물을 수 있습니다. 읽기 전용 `age_*` 도구로 확인해 답하고, 답마다 비용을 보여 줍니다. **Claude에게 전달**은 연결된 AI가 다음에 받는 `age_*` 결과에 메모를 붙여 보냅니다. 창과 페이지는 Claude API 호출(채팅, 편집 플러그인의 `age_run` 판정)도 토큰과 예상 비용과 함께 보여 줍니다.
- Unreal Engine 5.9에서 빌드됩니다(5.8에서는 더 이상 빌드되지 않습니다. 5.8.4에서 마지막으로 돌아가던 상태는 태그 `ue5.8`입니다).
- `age_niagara_overview`가 기본으로 짧은 개요(모듈 이름만)를 돌려줍니다. `emitter`는 이미터 하나를, `full`은 전체를 예전처럼 자세히 보여 줍니다.
- 새 도구 `age_level_actors`: 에디터에 열린 레벨에 무엇이 어디에 있는지 호출 한 번에. 상자나 반경 안(또는 레벨 전체)의 액터를 한 줄에 하나씩, 라벨, 오브젝트 이름, 클래스, 위치, 회전, 크기, 세계 축 경계 상자, 메시 에셋과 함께 보여 줍니다. 경계 상자는 기본으로 카메라 시야 표시처럼 에디터에서만 쓰는 부품을 뺍니다. 월드 파티션에서 로드 안 된 곳의 액터는 로드하지 않고 저장된 경계 상자로 보여 줍니다.
- `age_level_actors`가 `world: "pie"`로 실행 중인 플레이(PIE) 월드를 읽습니다(게임 중 생긴 액터 포함). `properties`는 나열된 액터마다 값을 C++ 또는 블루프린트 이름 그대로 읽고(`bAIvsAI`. `ai_vs_ai` 같은 파이썬 이름도 됩니다. `.`으로 구조체나 컴포넌트 안을 읽습니다. 예: `CharacterMovement.MaxWalkSpeed`), `components`는 컴포넌트마다 붙은 부모, 소켓, 월드 위치·회전·크기를 보여 줍니다.
- 새 도구 `age_log`: 에디터 출력 로그의 마지막 줄들을 카테고리와 정규식으로 걸러 보여 줍니다.
- 새 도구 `age_anim_overview`: 애니메이션의 길이, 프레임 수, 프레임 속도, 트랙 있는 뼈. 고른 뼈의 컴포넌트 공간 위치를 일정 간격으로, 가장 빨리 움직이는 시점과 그 속도를 엔진이 포즈를 계산하는 방식 그대로 보여 줍니다. `compare`로 두 번째 애니(예: 리타기팅한 사본)를 나란히 비교하고, 폴더를 주면 애니마다 한 줄씩 보여 줍니다. 몽타주는 섹션과 슬롯이 재생하는 애니메이션을 보여 줍니다.
- `age_status`가 같은 버전의 빌드끼리 구분해 줍니다: 플러그인을 빌드한 git 커밋(그 커밋과 파일이 달랐으면 `+changes`)과 플러그인별 빌드 시각.
- `AGEActorBounds.h`: 다른 플러그인이 서버에 더한 도구도 같은 경계 상자를 쓰도록.
- 스켈레톤과 스켈레탈 메시에 `bones` 칸이 생깁니다: 뼈마다 이름과 부모. 스켈레탈 메시는 그 스켈레톤에는 있지만 메시에는 없는 뼈도 보여 줍니다(`skeletonBonesNotInMesh`).
- `age_status`가 고치기 플러그인이 설치됐는지 알려 주고, 설치돼 있으면 `age_guide`가 "읽기만 한다" 대신 그 도구를 안내합니다.
- 벡터, 회전, 색처럼 숫자 4개 이하로 된 구조체는 한 칸이라도 기본값과 다르면 통째로 씁니다. 바라보기 축 (0, -1, 0)이 `{"Y":-1}`로 나와 "Y만 설정됨"처럼 읽혔는데, 이제 `{"X":0,"Y":-1,"Z":0}`입니다. 이 때문에 대부분 에셋의 내보내기 결과가 한 번 바뀝니다(컴포넌트 위치·회전·색).
- 애니메이션(과 다른 시퀀서 데이터)을 디스크에서 다시 불러와도 같게 내보내집니다. 엔진이 바뀜 표시 때마다 새로 주는 `Signature` GUID를 더 이상 쓰지 않습니다.
- `age_get_asset`에 `details: true`: 값마다 Details 패널의 이름과 섹션이 붙고(`$details`, 예: `InitialUpdateFunction`은 "Functions" 아래 "On Initial Update"), Blueprint 변수에는 표시 이름이 붙습니다. 기본 출력은 그대로입니다.
- `age_animbp_overview`가 AnimGraph 노드마다 바꾼 설정을 뒤에 붙입니다. 예: `Look At Bone: Head_M(Look at Location=@LookAtTarget) [LookAt_Axis.Axis=(0,-1,0), LookAtClamp=30, InterpolationType=Sinusoidal]`.
- 에디터에서 되돌리기를 해도 Anim Blueprint가 같게 내보내집니다. 상태·전이의 이벤트(`StateEntered`, `TransitionStart` 등)의 `Guid`는 엔진이 다시 읽을 때 새 무작위 값을 채우므로 더 이상 쓰지 않습니다. 애니메이션 노티파이의 `Guid`는 그대로 씁니다. 기본값과 다른 점이 쓰지 않는 값뿐인 구조체는 빈 `{}`로 쓰지 않고 뺍니다.
- `age_animbp_overview`가 꺼진 전이를 표시합니다: `Idle -> Attack if IsAttacking  [disabled, blend 0.1s]`.
- `age_statetree_overview`가 자기 설명 글이 없는 태스크·조건·이밸류에이터(C++ 노드에 흔함)의 바꾼 값을 붙입니다. 예: `task: Circle Strafe [STTask_CircleStrafe] {"Radius":1200,"MinDuration":4}`. 같은 종류 노드 두 개가 설정이 달라도 똑같이 보이던 문제가 없어집니다. 설명 글에 이미 값이 나오는 노드는 그대로입니다.
- `age_statetree_overview`와 StateTree 내보내기가 노드 설명의 `<`, `>`를 그대로 씁니다. Random 조건이 `Random [0..1] &lt; 0.3`으로 나오던 것이 이제 `Random [0..1] < 0.3`입니다.
- 활동 창이 5.9 내장 도구 `describe_toolsets`, `describe_tools`의 이름을 보여 줍니다(5.8에는 `describe_toolset`).
- `age_animbp_overview`와 `age_blueprint_overview`가 Select 노드의 선택지에 이름을 붙입니다. bool이면 `Select(IsBlocking; False: WalkSpeed, True: BlockSpeed)`, enum이면 항목 이름입니다. 전에는 `Select(a, b, index)`로 써서 어느 쪽이 False인지 알 수 없었습니다.
- 에디터에서 `age_status`가 Play-In-Editor가 돌고 있는지와 저장 안 된 맵·에셋 목록(빌드하려고 에디터를 닫으면 잃는 것)을 알려 줍니다.
- 라이브 코딩 패치 뒤 에디터가 알림을 띄웁니다. 재인스턴스화가 꺼진 채 C++ 클래스나 구조체의 레이아웃이 바뀌었으면(에디터가 옛 레이아웃을 그대로 씀: 저장하지 말 것) 알리고, 재인스턴스화된 클래스 이름을 보여 주고, 헤더는 바뀌었지만 리플렉션 레이아웃은 그대로인 경우도 알려 줍니다. `age_status`도 같은 내용을 보여 줍니다. `AGELiveCodingState.h`로 다른 플러그인이 패치 뒤 옛 레이아웃이 메모리에 남았는지 알 수 있습니다.
- `age_blueprint_overview`가 함수의 반환값과 타입을 함수 첫 줄에, 지역 변수를 그 아래 `locals:` 줄에 씁니다. `age_find_usages`는 클래스를 못 찾으면 함수나 속성에는 클래스가 필요하다(`Class::Member`)고 알려 줍니다.
- `age_status`: 다른 플러그인이 자기 줄을 더할 수 있습니다(`AGE::Mcp::OnStatusLines()`).
- 새 도구 `age_capture`: 레벨 뷰포트(Play In Editor 중이면 게임 화면), 에디터 창, 에셋 편집기를 찍어 볼 수 있는 그림으로 돌려줍니다. `target: "preview"`는 스태틱·스켈레탈 메시를 편집기를 열지 않고 따로 만든 장면에 나란히 놓고, 정한 카메라 각도와 애니메이션 자세로 그립니다. 여러 프레임은 그림 한 장으로 돌아오고, 사용자용으로 mp4 영상(H.264, Windows에 들어 있는 인코더), 움직이는 GIF, 프레임별 그림이 `Saved/AGE/Captures`에 남습니다. 최대 600프레임(초당 30장으로 20초)이며, 영상에는 전부, 돌려주는 그림에는 고르게 고른 60장 이하가 들어가서 프레임을 늘려도 답이 커지지 않습니다. `AGECapture.h`로 다른 플러그인이 뷰포트를 찍고 긴 영상을 프레임마다 쓸 수 있습니다(`FCaptureRecording`).
- 새 도구 `age_primary_assets`: Asset Manager의 주 에셋 형식, 형식마다 스캔하는 곳, 찾은 id 목록.
- `age_level_actors`가 false, 0 같은 0 값을 더 이상 빈 값으로 보여 주지 않습니다.
- 내보내기: 엔진의 텍스트 형식으로 쓰는 값(GUID·게임플레이 태그 같은 구조체, 문자열·이름이 아닌 맵 키, 델리게이트)이 false, 0 같은 0 값일 때 더 이상 비어 나오지 않습니다. 예를 들어 enum을 키로 쓰는 맵은 첫 항목의 이름이 빠져 있었습니다.
- Mutable 플러그인의 Customizable Object가 노드 그래프를 `customizableObject` 절에 내보냅니다(다른 그래프처럼 노드·핀·연결). 그래프를 리플렉션으로 찾으므로 Mutable 플러그인에 의존하지 않고, 쓰지 않는 프로젝트에서는 꺼진 채로 둡니다.
- `age_get_asset`: `select` 경로가 모두 기본값이라 쓰이지 않은 값을 가리키면, 오류 대신 `full: true`처럼 그 값을 메모와 함께 돌려줍니다.
- `age_anim_overview`가 블렌드 스페이스(1D, 2D, 에임 오프셋)를 읽습니다: 축마다 이름·범위·칸 수, 샘플마다 애니메이션과 축 위의 자리, 재생 속도 배율.

## 0.3.1 (베타) — 2026-11-03

- **라이선스**: MIT에서 [PolyForm Strict License 1.0.0](LICENSE)으로 바꿨습니다. 비상업적 용도로는 쓸 수 있고, 고치거나, 이를 바탕으로 새로 만들거나, 나눠 주거나 파는 것은 안 됩니다. 상업적 용도는 HanFlag의 서면 허락이 있어야 하며, 보통 유료 라이선스로 허락합니다. 자세한 내용은 README에 있습니다.

## 0.3.0 (베타) — 2026-11-03

라이선스가 MIT로 바뀌고, 문서가 영어·한국어 두 가지로 나오고, 활동 창이 따로 도는 작은 프로그램이 됐습니다.

- **라이선스**: 테스트용 라이선스에서 [MIT](LICENSE)로 바꿨습니다.
- **문서**: 기본 언어를 영어로 바꾸고, 문서마다 한국어판(`*.ko.md`)을 두었습니다. 각 문서 맨 위의 `English | 한국어`로 오갑니다.
- **고지**: README의 "만든 과정과 고지"를 "고지"로 바꿨습니다(Epic Games와 무관·상표, EULA에 따른 AI 데이터 안내, 보증 없음).
- 활동 페이지(`/age/activity`)가 브라우저 언어를 따릅니다. 한국어 브라우저에서는 한글, 그 밖에는 영어로 나옵니다.
- **활동 창**: 서버를 켤 때마다 열리던 브라우저 탭 대신 작은 Windows 프로그램을 씁니다. 서버가 꺼져도, 에디터를 닫아도, 빌드해도 꺼지지 않고, 서버가 돌아오면 같은 창이 이어 갑니다. AI 연결, 작업 하나하나, 작업 끝남(1분 동안 새 요청 없음)을 보여 줍니다. 닫으면 다음에 서버를 켤 때 다시 뜨고, **옵션**에서 그날은 안 뜨게 하거나 밝은·어두운 테마를 고를 수 있습니다. 새 도구 `age_open_window`와 `AGE.OpenActivity`로 열 수 있습니다. 자세한 내용은 사용 안내에 있습니다.
- 활동 창에 전용 아이콘이 생겼습니다.
- 다른 플러그인이 같은 MCP 서버에 추가한 도구도 `AGEMcpToolLog.h`의 함수 2개를 부르면 `age_*` 도구처럼 활동 페이지와 창에 나옵니다.
- 활동 페이지에 서버가 응답하는지와 마지막 활동 시각이 글자로 나오고, 에디터에서는 AI가 연결하기 전에도 페이지가 응답합니다.
- 고침: 에디터가 한동안 바빴다가 돌아오면 활동 페이지에 같은 항목이 두 번 나올 수 있던 문제.
- 문서와 도구 설명의 예시를 특정 프로젝트와 무관한 이름으로 바꿨습니다.

## 0.2.2 (베타) — 2026-10-27

사용법을 설치·연결·시작 3단계로 줄였습니다.

- **서버 자동 켜기**: 에디터가 열리면 플러그인이 Unreal MCP 서버를 스스로 켭니다. 엔진의 "Auto Start Server"는 사용자마다 따로 켜야 하는 설정이라, 그 단계를 없앴습니다. 끄려면 `-AGENoServerAutoStart`. 상주 서버가 막 꺼지는 중이면 잠시 다시 시도합니다.
- **에디터 없이 쓰기는 AI가 켭니다**: `AI_GUIDE.md`에 엔진 위치를 찾아(레지스트리의 `InstalledDirectory`) 상주 서버를 직접 켜는 방법을 적었습니다. 사용자는 명령을 칠 필요가 없습니다.
- README: 사용법 3단계, 어려운 명령 줄은 사용 안내로 옮김.
- `Serve.bat`: 에디터가 켜져 있는지 보는 확인이 Git Bash에서 실행하면 건너뛰어지던 문제를 고쳤습니다(윈도우 `find`·`tasklist`를 전체 경로로 부름). Git Bash에서 에디터가 켜져 있을 때 1초 만에 거절하고, 꺼져 있을 때는 정상으로 켜지는 것을 확인했습니다.
- 에디터 모드에서 `age_references`와 `age_guide` 동작을 확인했습니다(상주 모드와 결과 같음).

## 0.2.1 (베타) — 2026-10-27

AI가 이 도구를 스스로 익히고, 문제를 사용자를 통해 알려 오게 했습니다.

- **AI용 안내 `AI_GUIDE.md`**(영어, `AssetGraphExporterMcp/Resources/`): 처음에 사용자에게 알릴 것(무엇인지, 할 수 있는 것과 아직 못 하는 것, 확인 모드·자동 모드), 단계별 연결, 질문별 도구, 효율 규칙, 문제 해결, 피드백 부탁.
- **`age_guide`**: 도구 설명에 "처음 쓸 때 먼저 부를 것"이 있어, 연결한 AI가 안내를 받습니다.
- **`age_feedback`**: 문제나 필요한 기능을 사용자 PC(`Saved/AssetGraphExporter/Feedback/feedback.md`, `-AGEFeedbackDir=`로 변경)에 남기고, 내용이 채워진 GitHub 이슈 화면을 브라우저로 엽니다. 사용자가 확인하고 Submit을 누릅니다. 프로젝트 에셋 경로와 사용자 폴더 경로는 자동으로 지웁니다. 받는 곳은 플러그인의 `SupportURL`입니다.
- `age_*` 도구가 실패하면 결과 끝에 "막혔다면 사용자에게 알리고 age_feedback으로 남겨 달라"는 한 줄이 붙습니다.
- **라이선스**: MIT에서 테스트용 라이선스(초대받은 사람이 시험·피드백 용도로만)로 바꿨습니다.
- 에디터 모드에서 `age_find_usages`, `age_diff`, `age_blueprint_overview`, `age_statetree_overview`, `age_niagara_overview` 동작을 확인했습니다.

## 0.2.0 (베타) — 2026-10-27

첫 릴리즈입니다. 에셋 구조 내보내기(0.1.0)에 MCP 도구, 나이아가라 처리기, 프로젝트 전체 검색과 버전 비교를 더했습니다.

### 요구 사항
- Unreal Engine 5.8, Win64 (5.8.4에서 빌드와 동작 확인).
- MCP 도구(`AssetGraphExporterMcp`): 엔진에 들어 있는 Unreal MCP 플러그인(`ModelContextProtocol`, Experimental).
- 선택 사항: StateTree, Niagara 플러그인. 없으면 그 처리기만 빠지고 나머지는 동작합니다.
- `age_diff`: git이 PATH에 있어야 합니다.

### 들어 있는 것
- **내보내기 (`AssetGraphExporter`)**
  - 커맨드렛 `AssetGraphExport`: 모든 UObject 에셋을 JSON으로. Blueprint·AnimBP(그래프, 노드, 핀, 바인딩, 스테이트 머신), StateTree(상태, 전환, 바인딩), Niagara System(이미터 스택, Simulation Stage, 모듈 입력값).
  - `-Incremental`: 바뀐 에셋(자신이나 의존 에셋, C++ 코드)만 다시 내보내기.
  - 같은 에셋은 매번 바이트 단위로 같은 JSON. JSON 스키마 버전 2.
- **MCP 도구 (`AssetGraphExporterMcp`)**: 에디터 안이나, 에디터 없이 띄우는 상주 서버(`Serve.bat`)에서 같은 주소로 동작.
  - `age_find_assets`, `age_get_asset`: 에셋 찾기, 구조 JSON 일부 꺼내기.
  - `age_blueprint_overview`, `age_animbp_overview`, `age_statetree_overview`, `age_statetree_bindings`, `age_niagara_overview`: 짧은 요약. BP는 실행 흐름을 한 줄씩.
  - `age_references`: 에셋이 쓰는 것과 그 에셋을 쓰는 것.
  - `age_find_usages`: C++ 클래스·함수·변수를 쓰는 BP 노드.
  - `age_diff`: git 예전 버전과 지금의 차이.
  - `age_status`, `age_shutdown`, 활동 창(`/age/activity`).

### 확인한 것과 아직 확인하지 않은 것
- 확인: 한 프로젝트(UE 5.8.4, Win64)에서 빌드 경고 0, 모든 도구를 상주 서버 모드로 호출. 처음 7개 도구는 에디터 모드에서도 호출.
- 아직: 다른 프로젝트, 다른 플랫폼. `age_references`·`age_find_usages`·`age_diff`·`age_blueprint_overview`의 에디터 모드. 에셋을 다시 저장한 뒤 상주 서버와 증분 내보내기가 새 내용을 읽는지(시험하려면 에셋을 바꿔야 해서).
- 그 밖의 한계는 [알려진 한계](Documentation/Guide.ko.md#알려진-한계)를 보세요.

### 라이선스
MIT.

## 0.1.0 — 2026-10-23 (릴리즈 안 함)
- 커맨드렛 내보내기: 범용 리플렉션, Blueprint/AnimBP, StateTree.
