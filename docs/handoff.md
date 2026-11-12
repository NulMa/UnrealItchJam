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
- 사용량 한도에 걸리면 리셋 시각에 재개하도록 예약부터 걸고 멈춘다. 주간 사용량은 5~10%를 남겨 둔다.
- **피드백 인박스:** 작업을 시작하거나 재개할 때마다 레포 루트의 `FEEDBACK.md`를 먼저 확인하고, 해결한 항목은 지운다.
- **Chrome:** 브라우저 작업은 **그 PC의 Chrome**을 골라서 한다. 다른 PC의 Chrome이 같이 연결돼 있을 수 있다. 구분하려면 로컬 서버(`python -m http.server 8765 --bind 127.0.0.1`)를 띄우고 `http://127.0.0.1:8765/`를 열어 본다. 열리는 쪽이 그 PC다.
- **교훈 기록:** 작업하며 얻은 노하우는 `docs/LESSONS.md`에 쌓는다. 잼이 끝나면 `00_ProjectSettings`로 옮긴다. 같은 메모가 Glass Box 부문(개발 로그) 자료가 된다.
- **홍보(선택):** TikTok `nullmayhem_game` 계정으로 여러 게임을 홍보한다. 캡션은 영어로만 쓰고 `#robloxtycoon` 태그는 쓰지 않는다. 숏폼은 첫 1초 훅이 중요하다(잼 영상도 첫 5초 안에 게임플레이).
- **사운드:** 생성형 SFX는 단조로운 경우가 많다. 검증된 라이브러리(Fab, WeLoveIndies)를 우선 쓴다.
- **버튼 아이콘과 UI 이미지**는 AI 이미지 생성으로 만든다(사용자 요청). 게임마다 UI 테마(폰트, 팔레트)를 다르게 한다.

## 이번 대화에서 정한 것

- **빌드:** Windows 빌드는 필수, 웹 빌드는 여유가 있으면 추가. 웹 빌드는 5.9 Preview에서만 되고 알려진 버그가 많다.
- **아트 방향(잠정):** 캐주얼이나 로우폴리. 테마를 보고 기획 단계에서 확정한다.
- **3D 툴 쓰는 법:** 캐주얼과 로우폴리 소품은 Tripo(웹), 리깅이나 애니메이션이 필요한 캐릭터는 Meshy(API), 형태가 정확해야 하는 것은 Rodin. 서브컬처풍은 2D 컨셉 → 이미지/멀티뷰→3D.
- **Meshy Pro는 12/12 02:00 KST에 자동결제된다.** 사용자 구글 캘린더에 12/5와 12/7 알림이 있다. 노트북 키는 채팅에 노출된 적이 있으니 잼이 끝나면 폐기한다.
- **Unreal MCP 구조:** 도구는 4개뿐이다(`list_toolsets`, `describe_toolsets`, `describe_tools`, `call_tool`). 툴셋을 먼저 찾은 다음 호출한다. 에디터가 켜져 있어야 연결된다.
- **운영:** 에이전트에게 수정을 맡기기 전에 커밋한다. 2일차에 테스트 패키징을 한 번 한다. 스코프는 작게 잡고 다듬는다(docs/resources.md).
