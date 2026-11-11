# 2026 Epic AI MegaJam 준비

- 잼: https://itch.io/jam/2026-epic-ai-megajam (참가 완료)
- 기간: 11/12 14:00 KST 시작 ~ **11/16(월) 10:59 KST 제출 마감** (11/15 5:59 PM PST)
- 테마: 킥오프 라이브 공개 예정 (YouTube @unrealengine/streams)
- 툴 크레딧 현황: [ai-3d-asset-tools.md](ai-3d-asset-tools.md)

## 환경 체크리스트

| 항목 | 상태 | 위치/비고 |
|---|---|---|
| UE 5.9 MegaJam Preview | 설치 중 | 런처 > 라이브러리 > 엔진 버전 + > 5.9.0 Preview. 웹 빌드는 이 버전만 가능 |
| Visual Studio 2022 + C++ 게임 워크로드 | ✅ | Community 2022 |
| Git + LFS / gh CLI | ✅ | gh 로그인 계정 NulMa |
| Blender | ✅ 5.3.0 | `C:\Program Files\Blender Foundation\Blender 5.3` (관리자 MSI 설치). 구 5.0.1은 MSI 등록이 깨져 제거 불가 → 폴더 남아 있음, 필요시 수동 삭제 |
| butler | ✅ v15.32 | `%USERPROFILE%\tools\butler\butler.exe` (PATH 미등록). 로그인 완료(11/12), 키는 `~/.config/itch/butler_creds` |
| 녹화 | — | Win+Alt+R 또는 OBS. 30~60초, 첫 5초 안에 게임플레이 |
| 레포 | ✅ | 이 레포 루트 `.gitignore`, `.gitattributes` (LFS) |

## Unreal MCP 연결 — ✅ 완료 (11/12)

- Claude Code user scope에 `unreal` → `http://127.0.0.1:8000/mcp` 등록, `claude mcp list`에서 Connected 확인.
- 에디터가 켜져 있어야 연결됨(꺼져 있으면 실패 표시는 정상). 새 세션부터 도구 사용 가능.
- 도구 구조: `list_toolsets` / `describe_toolsets` / `describe_tools` / `call_tool` 4개 메타 도구 → 툴셋(PCG, UMG, Blueprint, 레벨 등)을 찾아 호출.
- 테스트 프로젝트: `Dev/MegaJamMCPTest/MegaJamMCPTest.uproject` (플러그인 `ModelContextProtocol`, `AllToolsets`). 잼 본 프로젝트도 .uproject에 두 플러그인 켜기.

### 수동 설정 절차 (참고)

1. 에디터 > Edit > Plugins: `Unreal MCP`(기본 켜짐) 확인, `All Toolsets` 켜고 재시작.
2. Editor Preferences > Agentic Workflows > Model Context Protocol: Auto Start 확인 → `http://127.0.0.1:8000/mcp`.
3. 프로젝트 폴더에서 등록: `claude mcp add --transport http --scope project unreal http://127.0.0.1:8000/mcp`
4. 대안: 에디터 내 Unreal Assistant 패널에서 Claude Code 선택(설정 파일 불필요, 에디터 1개 한정).
- 문서: https://dev.epicgames.com/documentation/unreal-engine/unreal-mcp-in-unreal-editor

## 레포 세팅 (프로젝트 생성 후)

이 레포(UnrealItchJam)가 곧 작업 레포. 루트의 `.gitignore`/`.gitattributes`(LFS)가 UE 프로젝트용으로 이미 들어 있음.

```bash
git clone https://github.com/NulMa/UnrealItchJam.git && cd UnrealItchJam
git lfs install
# UE 프로젝트는 Game/ 하위에 생성 (예: Game/<GameName>/<GameName>.uproject)
# .env 는 직접 생성 (MESHY_API_KEY=...), 커밋 금지
```
- GitHub 무료 LFS 용량이 작음 → 큰 원본 에셋은 `RawAssets/`(무시됨)에 로컬 보관.

## 제출 체크

- Windows 패키징 zip `TeamName_GameName.zip` (<1GB, 넘으면 butler). 웹은 5.9 Preview Shipping, index.html 최상위, 총 500MB·파일당 200MB 이하.
- 팀명, 멤버 이름 + Epic 계정 이메일, 게임명, 영상 링크, (선택) 개발 로그, 사용 툴 목록(Meshy·Tripo 기재).
- 잼 전(11/12 이전) 제작물은 신고. 2일차에 테스트 빌드 한 번.
- 웹 빌드 알려진 이슈: 메모리 2GB 넘으면 크래시, 폰은 ASTC 텍스처 필요 → 포럼 Known Issues 참고.
