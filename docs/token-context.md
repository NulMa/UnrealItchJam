# Claude Code 토큰 절약 · 컨텍스트 관리

2026-11-12 기준으로 다시 정리했다. Claude Code 2.1.301, 공식 문서 [Manage costs](https://code.claude.com/docs/en/costs)와 [Model config](https://code.claude.com/docs/en/model-config)가 출처다. 예전에 있던 `context-management-harness.md`의 내용도 여기에 합쳤다.

## 핵심 원리

- 요청마다 **대화 전체를 다시 보낸다.** 그래서 비용은 컨텍스트 크기에 비례한다. 캐시 덕분에 다시 읽는 건 싸지만 공짜는 아니다.
- 캐시 수명은 이제 **기본 1시간**이다. 1시간 넘게 쉬었다 돌아오면 첫 요청에서 전체를 다시 처리하니, 길게 비울 때는 `/clear`하거나 메모를 남기고 새 세션을 연다.
- 대화 초반 내용을 바꾸면 캐시가 깨진다. 모델을 바꾸거나, MCP 서버를 추가하거나, CLAUDE.md를 수정하는 경우가 해당한다. 이런 변경은 세션을 시작할 때 몰아서 한다.

## 매일 쓰는 습관

| 상황 | 할 일 |
|---|---|
| 무엇이 컨텍스트를 차지하는지 보기 | `/context` |
| 사용량과 개선 추천 보기 | `/usage`. 최근 사용량의 10% 이상을 차지하는 원인을 짚어 추천해 준다. `fix` 단축키로 일부를 바로 적용할 수 있다 |
| 관련 없는 새 작업 시작 | `/clear` (비용 0) |
| 작업을 이어 가되 대화가 길어졌을 때 | 작업 단위가 끝난 시점에 `/compact <남길 것>`. 압축 자체도 큰 요청이라 아무 때나 하지 않는다 |
| 오래 비울 때 | 진행 상황을 파일에 적고(Document & Clear) 새 세션에서 그 파일부터 읽는다 |
| 방향이 틀렸을 때 | Esc로 즉시 멈추고 `/rewind`로 되돌린다 |
| 복잡한 작업 | Shift+Tab으로 plan mode에 들어가 계획부터 합의한다 |
| 쉬운 작업 | `/effort low` 또는 `/effort medium`. 사고 토큰은 출력 토큰으로 과금된다 |

## 설정

- **자동 압축 시점:** `/autocompact 200k` 또는 settings의 `"autoCompactWindow": 200000`. 1M 컨텍스트 모델은 기본값이 약 967K라, 너무 늦게 압축돼서 비싸다. 200K~300K를 권장한다. 서브에이전트별로 따로 정할 수도 있다.
- **압축할 때 남길 것:** CLAUDE.md에 `# Compact instructions` 섹션을 두고 남길 내용을 적는다(예: 결정 사항, 파일 경로, 남은 할 일).
- **CLAUDE.md는 200줄 이하로:** 특정 작업에만 필요한 지침은 **스킬**로 옮긴다. 스킬은 호출될 때만 컨텍스트에 들어간다.
- **MCP 도구:** 도구 정의는 기본적으로 필요할 때만 불러온다. 그래도 서버가 많으면 이름과 설명이 쌓이니, 안 쓰는 서버는 끈다(`/mcp`).
- **유휴 시간 소비:** 세션 요약, 유휴 중 압축, 예약 작업, 다른 세션에서 온 메시지는 쉬는 동안에도 토큰을 쓴다. 필요 없으면 `idleCompaction`을 끄고 `crossSessionInbound: "hold"`로 둔다.

## 서브에이전트와 모델

- 로그 분석, 문서 수집, 테스트 실행처럼 출력이 큰 작업은 **서브에이전트에 맡긴다.** 요약만 돌아와서 메인 컨텍스트를 아낀다.
- 단순 작업은 서브에이전트 설정에 `model: haiku`를 쓰거나 effort를 낮춘다. 구현은 Sonnet, 조율과 어려운 판단은 Opus.
- 에이전트 팀은 토큰을 약 7배 쓴다. 작고 독립적인 작업에만 쓴다.
- 서브에이전트에게 주는 지시는 짧고 구체적으로 한다. 지시 내용이 처음부터 서브에이전트의 컨텍스트를 차지한다.

## 훅으로 출력 줄이기 (공식 패턴)

PreToolUse 훅으로 Bash 명령을 고쳐서 출력을 미리 걸러 낸다. 예를 들어 테스트 출력을 마지막 100줄만 남기거나, 로그에서 `ERROR`만 grep한다.
- 훅은 **stdin으로 JSON을 받고 stdout으로 JSON을 내보내는 명령**이다. `export default function` 형태의 JS 모듈은 동작하지 않는다(예전 문서의 오류).
- Stop 훅이 `exit 2`로 끝나면 Claude에게 계속 진행하라고 피드백하는 것이지 압축 신호가 아니다. 컨텍스트 비율을 담은 환경변수(`CLAUDE_CONTEXT_RATIO`)도 없다. 예전 문서의 방법 2와 4는 폐기했다.
- 컨텍스트 사용량을 계속 보고 싶으면 **status line**의 컨텍스트 사용량과 `prompt_cache` 필드를 쓴다([문서](https://code.claude.com/docs/en/statusline)).

## 서드파티 도구 현황

| 도구 | 상태 | 판단 |
|---|---|---|
| context-mode (mksglu) | ✅ **v2.1.8로 업그레이드**(11/12). 이전 v1.0.134는 fetch 크래시가 있었다 | 유지. 공식 권장(PreToolUse로 출력을 미리 거르기)과 방향이 같고 활발히 관리된다. 업데이트: `claude plugin update context-mode@context-mode`. 단, 훅이 curl과 큰 Read를 막으니 필요하면 PowerShell이나 ctx 도구로 우회한다 |
| claude-code-cache-fix (cnighswonger) | ❌ **제거**(11/12) | Node preload 방식(NODE_OPTIONS)인데 설정돼 있지 않았고, Claude Code가 네이티브 exe로 바뀌어 실제로는 동작하지 않고 있었다. 캐시 수명 1시간은 이제 기본 기능이다 |
| badclaude | 설치돼 있음 | 원본 Claude Code가 아니라 별도의 서드파티 패키지다(예전 문서의 "원본 = badclaude"는 틀린 내용). 쓰지 않으면 `npm uninstall -g badclaude` |
| cc-cache-fix (Rangizingo) | `Desktop/Dev/cc-cache-fix` 폴더만 남아 있음 | 사용하지 않음. 폴더는 지워도 된다 |

## 모델

- 현재 세대는 Claude 5(Opus 5.5, Sonnet 5.5, Haiku 5.5). 예전 메모에 있던 "Opus 4.7보다 Sonnet 4.6"은 이전 세대 기준이다.
- 대부분의 코딩은 Sonnet, 어려운 설계는 Opus, 단순하고 반복적인 작업은 Haiku. 서브에이전트 모델은 따로 정한다.
- 새 세대 모델은 사고(thinking)를 끌 수 없다. effort로 조절한다.
