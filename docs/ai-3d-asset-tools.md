# AI 3D 에셋 툴 연결 현황

2026 Epic AI MegaJam(2026-11-12~15) 파트너 혜택으로 확보한 툴과 API 연결 상태. 엔진 무관(Roblox·UE·Unity 공통).

## 현황 (2026-11-12 기준)

| 툴 | 상태 | API | 만료·결제 |
|---|---|---|---|
| **Meshy Pro** | ✅ 연결됨 | `MESHY_API_KEY` (.env) | **2026-12-12 02:00 KST 자동결제**. 캘린더 알림 12/5(D-7), 12/7(D-5). 해지: meshy.ai/settings/subscription → 구독 취소 |
| Tripo Pro (3,000크레딧) | 웹 전용 | ❌ API는 별도 종량제(platform.tripo3d.ai, 잔액 0) | 11/18 00:00 PST 만료 |
| Hyper3D Rodin Business (208크레딧) | 코드 수령, 미적용 | API 포함 플랜 | hyper3d.ai → 지갑 아이콘 → Code Redemption → `MEGAJAM2026`. **11/16까지 입력**, 혜택 11/20 만료. 사용 시 "Tools you used"에 Rodin 기재($10k 풀) |
| fal ($30) | 코드 수령, 미적용 | API 서비스 | fal.ai/coupon-claim/EPIC-JAM-ENTER-FAL (개인 계정 선택). 11/30까지 |
| Diversion 1개월 | 코드 수령 | — | 코드 `MEGAJAM26`, 11/22까지 (git 쓰면 불필요) |
| Cursor/Grok $50 | 선택 | — | cursor.com/redeem/event/epic-games-megajam-8vq4uy, 11/15까지, 7일 유효 |
| Rokoko Basic 1개월 | 선택 | — | rokoko.com/mocap/epic-megajam 등록 → 바우처 메일 |
| Claude API ($25) | 불필요 | Claude Code 구독과 별개 | 11/27까지 |

코드 출처: 11/12 itch.io 재발송 메일("Your Epic AI MegaJam perks + the theme reveal"). 잼 참가자 전용 — 레포를 공개로 바꾸지 말 것.

## Meshy API

- 키: 레포 루트 `.env`의 `MESHY_API_KEY` (gitignore됨, PC마다 직접 생성 — 데스크톱은 Meshy에서 키 새로 발급 권장). Base URL `https://api.meshy.ai`, 헤더 `Authorization: Bearer <key>`.
- 크레딧: 월 1,100(API는 일반 크레딧 사용, Agent 200은 웹 전용) — 매월 리셋, 이월 없음.
- 무료 확인 호출: `GET /openapi/v1/balance` → 잔액.
- 주요 엔드포인트(문서: https://docs.meshy.ai/en/api):
  - `POST /openapi/v2/text-to-3d` (preview → refine 2단계)
  - `POST /openapi/v1/image-to-3d`, `POST /openapi/v1/multi-image-to-3d`
  - `GET /openapi/v2/text-to-3d/{id}` 로 상태 폴링 → `model_urls`(glb/fbx/obj/usdz)
  - 리깅·애니메이션, 리메시(폴리 수 지정) 엔드포인트 있음
- CORS 미지원 → 브라우저 직접 호출 금지, 스크립트/서버에서만.

```bash
KEY=$(grep '^MESHY_API_KEY=' .env | cut -d= -f2 | tr -d '\r')
curl -s -H "Authorization: Bearer $KEY" https://api.meshy.ai/openapi/v1/balance
```

## 툴 선택 가이드

- 캐주얼·로우폴리 소품: Tripo(웹) 주력, Meshy 보조.
- 리깅·애니메이션 필요한 캐릭터: Meshy.
- 서브컬처(애니풍): 텍스트→3D보다 **2D 컨셉 이미지 → 이미지/멀티뷰→3D** 흐름이 안정적. 얼굴·머리는 텍스처 수정이나 툰 셰이더로 보완.
- Roblox 반입 시 메시당 2만 삼각형 제한 → 리메시로 폴리 수 지정.

## Polyfork (로우폴리 우선 소스, 11/12 추가)

- https://polyfork.dev — 무료 로우폴리 3,251개 + 테마 키트 32개(키트 단위로 팔레트·스케일 통일). GLB/FBX/OBJ/USD. 계정·키 불필요.
- 라이선스: 무료 모델은 상업 이용·수정 가능, 표기 의무 없음. 메시 파일은 CC BY 4.0(재배포 시 모델별 크레딧 유지). `.mjs` 소스와 HD판은 CC BY 아님. 그래도 제출 툴 목록·크레딧에 기재.
- Claude Code 플러그인 설치됨: `polyfork@polyfork` (MCP `https://polyfork.dev/mcp`, 검색·조회·리믹스). 새 세션부터 사용.
- CLI: `npx polyfork add <model>`.
- 이번 잼 후보 키트: **Symphony Stagecraft**(프로시니엄 아치, 무대 단·계단, 객석 줄, 오페라 박스, 관객) — 무대/아레나. 그 외 Halloween Night, Dungeon & Crypt, Medieval Japan.
- 적용: 텍스처 버리고 툰 머티리얼(흰·회·검 + 포인트) + 포스트 프로세스 외곽선 + 라인 보일링.
