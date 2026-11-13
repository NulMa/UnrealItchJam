# LESSONS

잼 진행 중 얻은 노하우. 날짜와 함께 한 줄씩 쌓는다. 잼 후 00_ProjectSettings로 이관하고, Glass Box 개발 로그 재료로도 쓴다.

- 11/12 UE 5.9 Preview 첫 실행: MCP 서버는 에디터 실행 후 약 80초 뒤 8000번 포트에서 응답. 노트북(Iris Xe)은 셰이더 컴파일이 길다.
- 11/12 Tripo 잼 크레딧은 Studio(웹) 전용이고 API는 별도 종량제. Meshy Pro는 웹과 API가 크레딧을 공유한다.
- 11/12 데스크톱 VS 2022가 17.1(MSVC 14.31)로 오래돼 있었다. UE 5.9 전에 `setup.exe update --passive`로 17.14 업데이트. 새 PC는 VS 버전부터 확인.
- 11/12 UE 5.9 MCP: TopDown 템플릿 복사로 프로젝트 생성(공유 팩 LevelPrototyping·Characters는 Content/<마운트명>/에 넣어야 함). 에디터 실행 후 약 60초 뒤 8000 포트 응답(HTTP 405 = 정상). 세션 시작 때 에디터가 꺼져 있으면 /mcp로 재연결 필요.
- 11/12 UE 5.9 사이드뷰: 카메라를 -Y에서 +Y로 보면 화면 오른쪽이 -X. +Y에서 -Y로 보게 둬야 X=오른쪽. 엔진 Plane(XY, 법선 +Z)을 화면용으로 세우려면 Roll +90.
- 11/12 런타임에 Texture->GetSizeX()는 스트리밍된 밉 크기, 에디터 비동기 텍스처 컴파일 중엔 32×32 플레이스홀더. 스프라이트 크기 계산 전 FTextureCompilingManager::FinishCompilation + GetSurfaceWidth, 스프라이트는 NeverStream.
- 11/12 TopDown 템플릿 맵은 월드 세팅 GameMode 오버라이드가 있어 프로젝트 GameMode가 무시됨 → 새 맵(Lvl_Spike) 생성.
- 11/12 MCP Python 테스트: asyncio.sleep(작은 값)은 게임 프레임과 맞지 않음(루프가 한 프레임에 수천 번 돔). 게임 타이밍은 GameplayStatics.get_real_time_seconds로 폴링. 패링 3/3 성공 검증.
- 11/12 Polyfork GLB는 파츠별로 여러 StaticMesh로 들어옴 → Blender 백그라운드로 join 후 재export(merge_glb.py)하면 소품 1개 = 메시 1개. Interchange는 /<이름>/StaticMeshes/ 하위 폴더에 생성.
- 11/12 PP 외곽선: Custom 노드에서 SceneTextureLookup(uv, 1=SceneDepth / 14=PostProcessInput0) 쓰려면 그래프에 SceneTexture 노드가 있어야 함. 오프스크린 Capture에는 PP 블렌더블이 안 보일 수 있으니 게임 뷰포트로 확인.
- 11/12 LiveCoding.Compile 콘솔 명령은 결과 로그가 안 남아 대기 판정 불가 → 전체 빌드가 확실.
- 11/12 PP 머티리얼 Custom 노드에서 SceneTextureLookup(…, 25=CustomStencil / 13=CustomDepth)를 쓰면 5.9에서 "SceneColor lookups only available in Surface" 컴파일 에러 → 기본 머티리얼(검은 화면). 스프라이트를 Translucent로 바꿔 깊이 버퍼에서 빼는 방식으로 우회. 머티리얼 에러 메시지는 로그에 안 남고 MCP EditorToolset.MaterialToolset.Recompile 결과로만 보임.
- 11/12 세션의 unreal MCP가 끊기면(에디터 재시작) Tools/umcp.py로 HTTP 직접 호출 가능(initialize → tools/call call_tool). 오프스크린 Capture는 PP 블렌더블을 반영하지 않음.
- 11/12 PP Custom 노드: SceneTextureLookup을 for 루프(+[unroll]) 안에서 호출해도 'SceneColor lookups' 에러. 루프를 손으로 풀어 써야 함(ID 1·14만 사용). 레퍼런스: roystan.net outline, ameye.dev, godotshaders Animated sketchy line(MIT)·Line Jitter(CC0) 아이디어로 2패스 이중선·압력 폭·끊김·저주파 워블 구현.
- 11/12 같은 에디터 세션에서 임포트를 여러 번 하다 보면 Interchange가 'Illegal reference to private MaterialInstanceDynamic' / 'Bad MeshDescription'으로 빈 메시를 만듦 → 에디터 재시작 후 재임포트하면 정상. FBX(Blender export) 경로가 안정적.
- 11/12 라인 보일링 정의(사용자): 일렁임은 '선만', 면·종이는 고정. 보일은 '사람이 다시 그린 오차' — 균일 오프셋 금지. 구현: 보일 그림 3장 순환(8fps), 지역별 흔들림 강도·필압 굵기·끊김·일부 구간만 덧선, 값노이즈 fbm. 스프라이트 제외는 CustomDepth를 SceneTexture '노드'(UV 입력)로 5점 샘플해 마스크(커스텀 노드 내부 조회는 컴파일 실패).
- 11/12 22:40 Windows Shipping 패키징 성공(RunUAT BuildCookRun -iostore -compressed -prereqs=false, 약 10~15분). 결과 Build/Win64 686MB(1GB 제한 이내), 실행 25초 크래시 없음(메모리 약 1.2GB). 용량 절감 여지: 템플릿 Mannequin·LevelPrototyping·TopDown 콘텐츠 제거.
- 11/13 보일링 리서치(Noris 2011 Temporal Noise Control, Kalnins WYSIWYG NPR, Bénard 2010, Spider-Verse 2s 홀드, Edge Sketch 파라미터) 반영: 월드 고정 노이즈(WorldPosition 노드), 보일 그림 5장 비반복 셔플·그림별 성의도 0.5~1.5, 3옥타브+지역 마스크, 깊이 기울기로 구한 접선 방향 오차(획 시작·끝 이동), 느슨한 2번째 획. 출시작의 구체 수치는 미확인.
- 11/13 'Restore Packages' 복원 창: taskkill /F로 에디터를 죽이면 Saved/Autosaves/PackageRestoreData.json이 남아 다음 실행이 막힘(자동화 불가). 해결: 자동 저장 끔(DefaultEditorPerProjectUserSettings.ini), 재시작은 Tools/ue_restart.sh [build]만 사용(정상 종료→빌드→복원 데이터 삭제→실행→MCP 대기, 대화상자 감지 시 Esc).
- 11/13 전체 화면 검증은 PIE에서 콘솔 'HighResShot 1280x720' → Saved/Screenshots (에디터 레이아웃에 가린 뷰포트 캡처보다 정확, PP 포함). 가림 판정은 CustomDepth > SceneDepth(플레이어가 더 멂)일 때.
- 11/13 구현 에이전트가 '빌드 성공'을 보고했지만 소스에 변경이 없던 사례 발생 → 에이전트 보고 후 반드시 grep으로 핵심 변경 존재를 확인하고 화면으로 검증.

## 패키징: 문자열 경로로 불러오는 에셋은 쿡에서 빠진다 (11/13)
- bCookMapsOnly + MapsToCook만 쓰면, 코드가 LoadObject("/Game/...")로 문자열 경로로 불러오는 폰트·사운드·스프라이트는 맵이 참조하지 않아 쿡되지 않는다. 에디터 PIE에서는 멀쩡하고 Shipping에서만 기본 폰트(Roboto)·무음으로 나온다.
- 해결: DefaultGame.ini `+DirectoriesToAlwaysCook=(Path="/Game/...")`. 새 폴더를 문자열로 불러오면 여기 추가할 것. 패키지 스모크는 화면 캡처로 폰트까지 확인.

## 자동 테스트: 에디터가 백그라운드면 PIE가 약 3fps (11/13)
- 에디터가 포커스를 잃으면 PIE가 약 3fps로 돈다. 보스는 Dt를 1/30으로 클램프하므로 게임 시간이 실제의 약 1/10로 흐른다(박자·패턴이 "멈춘" 것처럼 보임). 실제 버그로 오인하지 말 것.
- DefaultEditorPerProjectUserSettings.ini의 bThrottleCPUWhenNotForeground=False는 효과가 확인되지 않았고, 파이썬에서도 이 속성이 노출되지 않는다. 타이밍 검증은 로그 이벤트(예: "fan sweep hit player")로 하거나 시간 여유를 10배로 둔다.
- 에디터 창 캡처는 PrintWindow(해당 hwnd)만 쓴다. 전체 화면 캡처나 SendKeys는 사용자의 다른 앱(메신저 등)을 찍거나 거기에 입력할 수 있다.

## 자동 테스트: 파이썬에서 open_weapon_editor 호출 후 StopPIE → 에디터 크래시 (11/13)
- MCP 파이썬 호출 안에서 PIE 위젯(편집실)을 만들면 트랜잭션 버퍼(TransBuffer)가 PIE GameInstance를 붙잡아 StopPIE 때 PlayLevel.cpp:558 assert로 죽는다. 편집실 단계를 빼면 재현 안 됨. 실제 게임(Tab 키)·패키지에는 무관.
- 편집실 화면 확인이 필요하면 그 PIE 세션 끝에 크래시를 감수하거나 ue_restart.sh로 재기동한다. 또는 키 입력 경로로 연다.
