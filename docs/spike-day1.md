# 1일차 스파이크 명세 (구현 에이전트용)

목표: 사용자가 PIE로 바로 플레이해 손맛을 판단할 수 있는 최소 틀. 디버그 UI 허용. 아트는 엔진 기본 도형.

## 환경
- 엔진: `C:\UE_5.9` (UnrealEditor.exe: `C:\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe`)
- 프로젝트: `C:\Dev\UnrealItchJam\Game\FinalCut\FinalCut.uproject` (현재 Blueprint 전용, TopDown 템플릿 복사본. 맵 `/Game/TopDown/Lvl_TopDown`)
- 빌드: 에디터를 먼저 종료(`taskkill /IM UnrealEditor.exe /F` — 저장할 변경 없음) →
  `"C:\UE_5.9\Engine\Build\BatchFiles\Build.bat" FinalCutEditor Win64 Development -Project="C:\Dev\UnrealItchJam\Game\FinalCut\FinalCut.uproject" -WaitMutex`
- VS 2022 17.14 / MSVC 14.44 설치됨.

## 1. C++ 모듈 추가
- `Source/FinalCut.Target.cs`, `Source/FinalCutEditor.Target.cs` (BuildSettingsVersion.Latest, IncludeOrderVersion.Latest), `Source/FinalCut/FinalCut.Build.cs`(Core, CoreUObject, Engine, InputCore, EnhancedInput, ProceduralMeshComponent), 모듈 cpp/h(IMPLEMENT_PRIMARY_GAME_MODULE).
- `.uproject`에 `"Modules": [{"Name":"FinalCut","Type":"Runtime","LoadingPhase":"Default"}]` 추가, 플러그인 `ProceduralMeshComponent` 활성.
- 클래스 접두사 `FC`.

## 2. 좌표계 (2.5D 사이드뷰)
- 플레이 평면 = 월드 XZ. Y는 고정(캐릭터 무브먼트 평면 제약, 법선 (0,1,0)).
- 카메라: 캐릭터에 붙은 CameraComponent, 절대 회전, 위치 = 캐릭터 + (0, -1400, 150), 회전 Yaw +90(＋Y를 바라봄), 약간 내려봄(-5°). FOV 50.
- 무기 각도 θ(도): 0 = 바라보는 방향 수평, +90 = 위. 바라보는 방향 오른쪽이면 월드 회전 FRotator(θ, 0, 0), 왼쪽이면 FRotator(θ, 180, 0).

## 3. 도트 무기 (AFCDotWeapon 액터 또는 컴포넌트)
- 그리드 최대 24×24(이번 스파이크), 값 0 빈칸 / 1 흰(질량 0.5) / 2 회(1.0) / 3 검(2.0). 손잡이 칸 1개 지정.
- 셀 크기 4cm. 그리드 → 손잡이 기준 로컬 좌표. **팁 = 손잡이에서 가장 먼 칸**, 무기 로컬 +X가 손잡이→팁 방향이 되도록 회전 보정. 그리드 평면 = 로컬 XZ, 두께(압출) = 로컬 Y 3cm.
- 메시: UProceduralMeshComponent, 칸마다 박스, 이웃이 있는 면은 생략. 색은 정점 색(흰 0.95 / 회 0.5 / 검 0.08), 머티리얼 `/Engine/EngineDebugMaterials/VertexColorMaterial`. 충돌 없음(판정은 스윕).
- 계산값: 총질량 M, 무게중심(손잡이 기준) c, 관성모멘트 I = Σ m·(r² + s²/6)(s = 셀 크기 m 단위), 리치 R(팁 거리, m), 길이 방향 열(column, 로컬 X를 셀 단위로 묶음)별 질량 배열.
- 프리셋 4개를 C++ 문자열 아트로 내장(`.`빈칸 `w` `g` `b`, `H` = 손잡이(회색 질량)): 단검(가볍고 짧음), 장검(고른 분포), 망치(긴 자루 + 끝에 검은 덩어리), 낫(긴 자루 + 끝이 꺾인 검은 날). 키 1~4로 교체.

## 4. 스윙 (UFCSwingComponent, 캐릭터에 부착)
- 상태: 휴식(A=-55° 또는 B=+55°), 스윙 중, 회복.
- 좌클릭: 현재 휴식 위치에서 정면 쪽(110°)으로 반대 휴식 위치까지. 우클릭: 반대 방향으로 250° 돌아 반대 휴식 위치까지. 스윙 중 입력은 1개 버퍼.
- 적분(Tick, 서브스텝 최대 4): τ = 방향 × PlayerTorque(기본 60 N·m, 튜닝 노출) + 중력 토크(−M·g·|c|·cos(θ + c의 각도), g = 9.8). α = τ / I. ω += α·dt, θ += ω·dt. 공기저항 감쇠 소량.
- 목표 각 도달 → 브레이크: 반대 토크 PlayerTorque × 1.5로 ω=0까지(→ 무거울수록 오버슈트 큼) → PD 스프링으로 목표 휴식 각에 복귀(회복). 휴식 중에도 PD로 유지(중력에 처짐 허용).
- 스윙 시작 시 짧은 예비동작: 진행 반대 방향으로 5~10° 당김(무거울수록 길게).
- 노출 값(UPROPERTY EditAnywhere): PlayerTorque, BrakeMul, DampingCoef, DamageExponent k(0.6), DamageScale, HitStop 시간들.

## 5. 판정과 임팩트
- 매 서브스텝: 각 열의 대표점(그 열 칸들의 질량 가중 중심)의 이전→현재 월드 위치로 SweepMultiByChannel(구, 반경 = 셀 크기×1.5, ECC_Visibility, 소유자·무기 무시).
- 맞은 액터가 UFCDamageable 인터페이스(또는 AFCDummyTarget)일 때만 처리. 스윙당 액터 1회.
- 데미지 = 열 질량 × (|ω|·r)^k × DamageScale. r = 그 열의 손잡이 거리(m). 임팩트 값 I_hit = 열 질량 × |ω|·r.
- 쥬스(소/중/대 임계값은 I_hit 기준, 튜닝 노출):
  - 히트스톱: SetGlobalTimeDilation(0.05) 후 실제 시간 0.03/0.06/0.12초 뒤 복구(FTSTicker 또는 dilation 보정 타이머).
  - 카메라 흔들림: 카메라 컴포넌트에 감쇠 랜덤 오프셋(에셋 없이 코드로). 소/중/대 진폭.
  - 대상: 스케일 펀치(찌그러졌다 복구), 임팩트 방향으로 살짝 밀림.
  - 숫자: DrawDebugString(대상 위, 크기는 단계별), 1초.
- 대: 추가로 0.3초 동안 0.3 배속 슬로모 램프.

## 6. 캐릭터 (AFCPencilCharacter)
- 연필 자리표시: 엔진 `/Engine/BasicShapes/Cylinder`(몸통, 길쭉) + `/Engine/BasicShapes/Cone`(심). 캡슐 반경 30, 높이 90.
- 입력(스파이크라 레거시 BindKey 허용, EnhancedInputComponent도 UInputComponent 상속): A/D 이동, Space 점프, LeftShift 대시(LaunchCharacter 900, 쿨 0.6초), 마우스 좌/우 클릭 스윙, 1~4 프리셋.
- 바라보는 방향: 마우스를 월드로 투영해 캐릭터보다 오른쪽/왼쪽. 커서 표시.
- 무기 손잡이 위치 = 캐릭터 기준 (앞 25, 0, 높이 10).
- 화면 디버그 텍스트(AddOnScreenDebugMessage): 프리셋 이름, M, I, R, 현재 ω, 칼끝 속도, 마지막 데미지/임팩트 단계.

## 7. 게임모드와 맵
- AFCGameMode: DefaultPawn = AFCPencilCharacter, PlayerController = 커서 보이는 컨트롤러. BeginPlay에서 플레이어 앞 X+400, X+700 위치에 AFCDummyTarget 2개 스폰(바닥 높이 맞춤, 라인트레이스로).
- AFCDummyTarget: 기본 도형 실린더(사람 크기), 누적 데미지 표시, 데미지 받으면 위 반응.
- `Config/DefaultEngine.ini`의 GlobalDefaultGameMode를 `/Script/FinalCut.FCGameMode`로. 맵은 기존 Lvl_TopDown 유지(바닥·조명 있음). 맵에 TopDown 캐릭터가 배치돼 있다면 무시해도 됨(DefaultPawn이 스폰).

## 8. 완료 조건
- 빌드 성공(경고 무시 가능), 에디터가 FinalCut 모듈을 로드한 채로 열림.
- 가능하면 Unreal MCP(에디터 실행 후 약 60초 뒤 `http://127.0.0.1:8000/mcp`)로 PIE 실행·스크린샷까지 확인. 안 되면 빌드 성공까지만.
- 커밋은 하지 말고(조율자가 함), 만든 파일 목록과 튜닝 값, 알려진 문제를 보고.
