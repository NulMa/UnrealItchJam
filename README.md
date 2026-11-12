# UnrealItchJam

2026 Epic AI MegaJam 출품 작업 레포 (Unreal Engine 5.9 MegaJam Preview, 1인).

## 잼 요약

- 페이지: https://itch.io/jam/2026-epic-ai-megajam
- 기간: 11/12 14:00 KST ~ **11/16(월) 10:59 KST 제출 마감** (11/15 5:59 PM PST). 지각 = 실격
- **테마: DIRECTOR'S CUT** — "너의 비전, 너의 편집, 너의 최종 컷." 스코프에서 잘렸던 메카닉, 새벽 2시에 떠올리고 묻어 둔 아이디어를 이번에 만들 것. AI 에이전트를 쓴다면 그들도 '연출'하는 것 — 비전을 정하고, 일을 나누고, 무엇이 최종 컷에 남을지 결정한다.
- 규칙: 11/12 이전 제작 금지(사전 제작물은 신고), UE·UEFN 중 하나만, 외부 에셋은 라이선스 확인 후 목록 기재, 미패키징 프로젝트 제출 금지
- 해당 부문: Best Overall(UE) $7.5k/5k/2.5k, **Solo Driver** $2.5k, Render Royalty, Pocket Powerhouse(모바일), Glass Box(개발 로그), 개발 지속 지원금 최대 $50k

### 심사 기준 (각 1~5점)

| 기준 | 보는 것 |
|---|---|
| Ambition & innovation | 4일 잼에서 보기 힘든 새 메카닉·과감한 아트·큰 스코프 |
| Theme | 테마의 신선하고 영리한 해석 |
| Fun factor | 재미, 만족감 |
| Gameplay | 단단하고 독창적인, 손맛 있는 메카닉 |
| Visuals | 일관된 룩 (실사든 스타일라이즈드든) |
| Level design & progression | 플레이를 받쳐 주고 플레이어를 안내하는 공간 |
| Audio | 경험을 살리는 사운드·음악 |

### 제출물

- Windows 패키징 zip `TeamName_GameName.zip` (<1GB, 초과 시 butler) — 웹 빌드는 선택
- 30~60초 게임플레이 영상 (첫 5초 안에 게임플레이)
- 팀명, 이름 + Epic 계정 이메일, 게임명, (선택) 개발 로그 → Glass Box 부문, 사용 툴 목록 → 파트너 상

## 구조

```
docs/
  handoff.md            데스크톱 인수인계 (새 세션은 여기부터)
  LESSONS.md            작업 노하우 기록 (Glass Box 개발 로그 재료)
  setup.md              환경·MCP·레포·제출 체크리스트
  ai-3d-asset-tools.md  Meshy/Tripo 등 3D 생성 툴 현황과 API
  quality-bar.md        플레이테스트에서 얻은 품질 기준 (검수 체크리스트)
  resources.md          참고 링크 (공식 문서, 튜토리얼, 알려진 이슈)
  agent-skill-guide.md  Claude Code 에이전트·스킬 구성 가이드
  token-context.md      토큰 절약·컨텍스트 관리 (2026-11 공식 문서 기준)
Game/                   UE 프로젝트 (기획 확정 후 생성)
FEEDBACK.md             피드백 인박스 (세션 시작 때 확인)
```

`.env`(API 키)는 커밋하지 않는다. PC마다 직접 만든다.
