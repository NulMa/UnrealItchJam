# 인수인계 (노트북 → 데스크톱, 2026-11-12)

새 세션은 이 파일 → README → docs/setup.md 순서로 읽고 시작한다.

## 지금 상태

- 잼 참가 완료. 테마 **DIRECTOR'S CUT** (README 참고). 마감 11/16 10:59 KST.
- 노트북(Iris Xe)에는 UE 5.9 Preview 설치와 MCP 연결 검증까지 했다. 실제 개발은 GPU가 있는 데스크톱에서 한다.
- 3D 툴: Meshy Pro는 API 연결됨, Tripo는 웹 전용. Rodin과 fal 코드는 받았지만 아직 적용 전이다(docs/ai-3d-asset-tools.md).
- **다음 단계: 기획.** 테마 해석 → 컨셉 2~3개 → 하나로 확정 → `Game/`에 UE 프로젝트 생성.

## 데스크톱에서 할 일 (PC별 설정이라 레포로 넘어오지 않음)

| # | 항목 | 방법 |
|---|---|---|
| 1 | 레포 | `gh auth login` → `gh repo clone NulMa/UnrealItchJam` → `git lfs install` |
| 2 | UE 5.9 MegaJam Preview | 에픽 런처 → 라이브러리 → 엔진 버전 + → 5.9.0 Preview (웹 빌드를 할 거면 Wasm 포함) |
| 3 | Visual Studio 2022 | "C++를 사용한 게임 개발" 워크로드 |
| 4 | Unreal MCP | 프로젝트 .uproject에서 `ModelContextProtocol`과 `AllToolsets` 켜기 → 에디터 실행 → `claude mcp add --transport http --scope user unreal http://127.0.0.1:8000/mcp` → 새 세션 |
| 5 | `.env` | Meshy에서 **데스크톱용 키를 새로 발급** → 레포 루트 `.env`에 `MESHY_API_KEY=...` |
| 6 | 선택 | Blender 5.3, butler(+`butler login`), Chrome 확장 연결, context-mode 플러그인(`/plugin marketplace add mksglu/context-mode`) |

## 레포에 없는 맥락 (노트북 Claude 메모리 요약)

- 사용자에게 하는 안내와 보고는 **한국어로** 한다. 영어는 요청받은 산출물(코드, 캡션 등)에만 쓴다.
- 기획된 설정과 작업은 묻지 말고 진행한다. 외부 게시, 공개, 결제만 사용자에게 확인받는다.
- 에이전트는 한 번에 하나씩 순차로 쓴다. 구현은 Sonnet, 단순 작업은 Haiku, Opus는 조율만 맡는다. 컨텍스트 크기는 스스로 관리한다.
- 연출은 화려하게 하되 품질 자동 하향을 함께 넣는다. 화려함이 네온 덩어리여서는 안 된다(docs/quality-bar.md).
- 사용량 한도에 걸리면 리셋 시각에 재개하도록 예약부터 걸고 멈춘다.
