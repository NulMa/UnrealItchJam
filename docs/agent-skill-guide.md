# Claude Code 에이전트·스킬 구성 가이드

## 개념 정리

| 개념 | 위치 | 역할 |
|------|------|------|
| **에이전트** | `.claude/agents/*.md` | 특정 도메인 전담 서브에이전트. `Agent(subagent_type)` 또는 프롬프트에서 이름으로 호출 |
| **스킬** | `.claude/skills/<이름>/SKILL.md` | 반복 워크플로 절차서. `/이름`으로 호출, `description`이 맞으면 모델이 자동으로 불러옴. 같은 폴더에 스크립트·참고 파일 동봉 가능 |
| **훅** | `.claude/settings.json`의 `hooks` (스크립트는 `.claude/hooks/*.js` 등) | 도구 사용 전후·프롬프트 제출 등 이벤트에 자동 실행 (lint, 검증 등). 설정에 등록해야 동작 |
| **규칙** | `CLAUDE.md`, `.claude/rules/*.md` | 모든 대화에 자동 주입되는 제약 |
| **MCP 서버** | `.mcp.json` (프로젝트) | 외부 도구 연결. 예: Roblox Studio MCP(Studio 내장), 문서 커넥터 |

### 에이전트 파일 구조
```markdown
---
name: agent-name
description: 한 줄 설명. 언제 이 에이전트를 써야 하는지 명확히.
model: sonnet   # 별칭 권장: sonnet / opus (무거운 분석) / haiku (빠른 단순 작업) / inherit (부모 세션과 동일)
                # 버전을 고정하려면 전체 id (예: claude-opus-5-5, claude-sonnet-5-5, claude-haiku-5-5)
tools: Read, Grep, Glob   # 선택: 허용 도구 제한 (검토 전용 에이전트는 쓰기 도구 빼기)
---

[에이전트 페르소나 + 체크리스트 + 응답 형식]
```
> 2026-10 갱신: 예전 예시의 `claude-sonnet-4-6`, `claude-opus-4-7`은 구버전 id다. 별칭을 쓰면 모델 세대가 바뀌어도 파일을 고칠 필요가 없다.

### 스킬 파일 구조 (`.claude/skills/<이름>/SKILL.md`)
```markdown
---
name: add-content
description: 카탈로그에 콘텐츠를 추가할 때 사용. "큐브 추가", "변이 추가" 등에서 트리거.
---

# 스킬 이름

## 실행 절차
1. 단계 1
2. 단계 2
...
```
> `description`은 모델이 스킬을 고르는 기준이라 "언제 쓰는지"를 구체적으로 적는다. 예전 단일 파일(`.claude/skills/*.md`) 형식은 폴더 형식으로 옮긴다.

---

## 프로젝트 분석 → 에이전트/스킬 구성 방법

### Step 1: 프로젝트 레이어 파악
```
어떤 레이어/모듈이 있는가?
→ 레이어당 1개 도메인 에이전트 후보
```
예: Board / Combat / UI / Data → 4개 도메인 에이전트

### Step 2: 레이어 간 경계 파악
```
모듈 간 통신 방식이 있는가? (EventBus, RPC, 메시지큐 등)
→ 경계 전담 에이전트 1개
```
예: EventBus 이벤트 흐름 → eventbus-agent

### Step 3: 아키텍처 규칙 파악
```
레이어 위반이 발생하기 쉬운 패턴이 있는가?
→ arch-guardian (범용, 대부분 프로젝트에 사용)
```

### Step 4: 반복 작업 파악
```
무엇을 자주 추가하는가?
→ 추가 작업당 스킬 1개 (add-X 패턴)

어떤 검사를 반복하는가?
→ 감사 스킬 (audit, review, pass 패턴)
```

### Step 5: 규모 기준

| 프로젝트 규모 | 에이전트 수 | 스킬 수 |
|--------------|------------|---------|
| 소규모 (1~2인, 1~3개월) | 1~3개 | 3~5개 |
| 중규모 (팀, 3~6개월) | 3~6개 | 5~10개 |
| 대규모 (멀티 도메인) | 6~12개 | 10~20개 |

**과하면 안 되는 신호:** 에이전트를 만들었는데 한 달 동안 한 번도 안 썼다면 삭제.

---

## 범용 에이전트 (대부분 프로젝트에 이식 가능)

### 1. `arch-guardian`
**역할:** 코드 변경 전 레이어 위반·금지 패턴 검출  
**이식 시 수정할 것:**
- 레이어 구조 다이어그램
- 프로젝트 고유 금지 패턴 (예: Find() 대신 DI 컨테이너 사용 등)
- 체크리스트 항목

```markdown
---
name: arch-guardian
description: 레이어 위반·금지 패턴·안티패턴을 검출한다. 코드 변경 전 반드시 호출.
model: opus
tools: Read, Grep, Glob
---
[레이어 구조] [체크리스트] [응답 형식]
```

### 2. `code-reviewer`
**역할:** PR/커밋 단위 코드 품질 검토  
**범용 체크리스트:** 가독성, 중복, 테스트 누락, 보안 취약점, 성능 핫패스  
**이 프로젝트에는 없음** — 추가 권장

### 3. `test-agent`
**역할:** 테스트 작성·검증 전담  
**이식 시 수정할 것:** 테스트 프레임워크, 커버리지 기준

---

## 범용 스킬 (대부분 프로젝트에 이식 가능)

| 스킬 | 역할 | 이식 난이도 |
|------|------|------------|
| `new-feature` | 새 기능 추가 워크플로 | 쉬움 (에이전트 이름만 교체) |
| `fix-bug` | 버그 수정 절차 | 쉬움 |
| `review-arch` | 아키텍처 검토 요청 | 쉬움 |
| `session-start` | 세션 시작 시 현황 파악 | 보통 (프로젝트 구조 파악 방법 수정) |
| `phase-check` | 마일스톤/체크리스트 확인 | 보통 (단계 정의 수정) |

---

## 프로젝트 종속 에이전트 (게임 전용)

이 프로젝트의 아래 에이전트는 Match3 도메인 지식이 깊이 박혀 있어 직접 이식 불가.  
다른 프로젝트에선 **새로 작성**해야 한다.

- `board-agent` — 매치3 보드 로직 전담
- `combat-agent` — 턴제 전투 시스템 전담
- `data-agent` — ScriptableObject 스키마 전담
- `roguelike-agent` — 로그라이크 런 흐름 전담
- `ui-agent` — Unity UI 이벤트 구독 패턴 전담

---

## 다른 프로젝트 적용 체크리스트

```
□ 프로젝트 레이어 다이어그램 작성
□ 레이어 간 통신 방식 결정 (EventBus / DI / 직접 참조 등)
□ 절대 금지 패턴 목록 정리 → rules/*.md
□ arch-guardian 레이어 구조·체크리스트 수정
□ 도메인 에이전트: 모듈당 1개 (복잡도 낮으면 생략)
□ 범용 스킬 복사 후 에이전트 이름만 교체
□ 반복 추가 작업 파악 → add-X 스킬 작성
□ 훅: 코드 변경 전 자동 검증이 필요한가? (settings.json hooks에 등록)
□ 외부 도구가 필요한가? → .mcp.json (예: 게임 엔진 MCP, 문서 커넥터)
□ 모델 지정은 별칭(sonnet/opus/haiku/inherit) — 버전 id 하드코딩 금지
```

---

## 적용 사례: Roblox 프로젝트 (2026-10)

`Desktop/Dev/RobloxGameFactory/docs/07_AUTOMATION_PIPELINE.md` §5 참고. 소규모 기준(에이전트 2, 스킬 4, 훅 1):
- 에이전트 `economy-guardian`(서버 권한 경제·결제 멱등 검사), `policy-reviewer`(플랫폼 정책 위반 검사)
- 스킬 `/add-content`, `/playtest`(Roblox Studio MCP), `/research-refresh`, `/release`
- 훅: `.luau` 편집 후 stylua + selene
- MCP: Roblox Studio 내장 MCP 서버(플레이테스트·스크린샷·에셋 검색/삽입·Luau 실행)

---

## 이 프로젝트에서 추가 권장 에이전트/스킬

현재 없지만 있으면 유용한 것:

| 항목 | 종류 | 이유 |
|------|------|------|
| `save-load-agent` | 에이전트 | 세이브 포맷 변경 위험 높음, 전담 필요 |
| `add-skill` | 스킬 | 스킬 15종 확장 작업 반복될 예정 |
| `perf-check` | 스킬 | Update 핫패스 할당 감지 자동화 |
