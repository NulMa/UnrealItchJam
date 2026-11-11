# 참고 자료

테마가 나온 뒤 기획 단계에서 다시 추린다. 2026-11-12 기준.

## 공식

- [잼 페이지 (규칙, 상금, 제출)](https://itch.io/jam/2026-epic-ai-megajam)
- [UE 5.9 MegaJam Preview 공지와 **알려진 이슈**](https://forums.unrealengine.com/t/unreal-engine-5-9-megajam-preview/2852840): 웹 빌드는 메모리 2GB를 넘으면 크래시, 폰은 ASTC 텍스처 필요(`web-texture-sets` LLM 스킬 권장), iOS 26에서는 오디오 스레드를 꺼야 함, 저장 데이터 유실 우회법
- [UE 5.9 릴리스 노트](https://dev.epicgames.com/documentation/unreal-engine/unreal-engine-5-9-release-notes)
- [Unreal MCP 문서](https://dev.epicgames.com/documentation/unreal-engine/unreal-mcp-in-unreal-editor), 설정 영상 [YouTube](https://www.youtube.com/watch?v=FON_noub0C0), 라이브 [YouTube](https://www.youtube.com/watch?v=k0tgmrBuIJc)
- [프로젝트 패키징](https://dev.epicgames.com/documentation/en-us/unreal-engine/packaging-your-project)
- [Fab (무료·유료 에셋)](https://www.fab.com/): 5.9 MCP의 Fab 툴셋으로 검색과 설치를 할 수 있다
- 질문 창구: [UE 포럼](https://forums.unrealengine.com/), [UEFN 디스코드](https://discord.com/invite/9UtVyDkPS2)

## Claude Code + Unreal 워크플로

- [커뮤니티 튜토리얼: MCP와 Claude Code로 플레이 가능한 UE5 레벨 만들기](https://forums.unrealengine.com/t/community-tutorial-build-a-playable-unreal-engine-5-level-with-ai-mcp-claude-code/2747422): 내장 Unreal MCP로 Third Person 템플릿을 레벨로 확장하는 예시 (5.8 기준)
- [StraySpark: Claude MCP로 빠르게 프로토타이핑하기](https://www.strayspark.studio/blog/rapid-prototyping-claude-mcp-unreal-engine)와 [MCP 설정 가이드](https://www.strayspark.studio/blog/unreal-mcp-setup-claude-code-2026): 에이전트가 프로젝트를 망가뜨리지 않게 하는 규칙
- [Claude Code로 엔드리스 러너를 만든 사례](https://www.generationamiga.com/2026/06/14/claude-code-builds-playable-endless-runner-in-unreal-engine-5/): 시도가 쉽게 깨졌다는 교훈 → **git으로 자주 커밋하고 되돌린다**

## 운영 교훈 (위 자료 요약)

1. 1일차 초반에 ping → 수정 → 빌드 → 되돌리기 전체 과정을 한 번 돌려 본다.
2. 에이전트에게 수정을 맡기기 전에 커밋한다. 망가지면 바로 되돌린다.
3. **2일차에 테스트 패키징을 한 번** 한다(잼 공식 팁). 마지막 날 일정이 터지는 걸 막는다.
4. 스코프는 작게 잡고 다듬는다. "완성된 재미있는 게임 > 야심 차지만 부서진 게임"(잼 공식 팁).
5. 개발 로그는 진행하면서 메모해 둔다 → Glass Box 부문.

## 저사양(노트북 Iris Xe) 설정

- Lumen과 Nanite를 끄고 Forward 또는 Mobile 렌더러를 쓰고, 화면 품질은 Low로 둔다. 캐주얼이나 로우폴리 아트는 이렇게 해도 손해가 거의 없고 웹 빌드에도 유리하다.
- 셰이더 컴파일과 패키징은 CPU를 많이 쓴다. 가능하면 GPU가 있는 데스크톱에서 작업한다.
