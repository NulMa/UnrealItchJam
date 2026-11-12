# 트레일러 계획 (약 75초, 허용 범위 60~90초)

> 초안. 게임에 실제로 있는 요소만 사용. 코드로 확인한 문구: "SCENE 0 · REHEARSAL", "CUT!", "THAT'S A WRAP!", "PARRY!", "THAT'S A WRAP ON / DIRECTOR'S CUT / a Pencilius picture", "SCENE SELECT". 슬레이트는 "SCENE n / TAKE m / 보스 이름".
> 오디오는 게임 내 BGM(Mischief Maker, Olde Timey, madang 굿거리)과 효과음 재사용. CC BY 곡 사용 시 영상 설명란에 크레딧 표기.

## 샷 리스트

| 시간 | 샷 | 화면 문구 | 오디오 |
|---|---|---|---|
| 0:00-0:05 | 검은 화면에서 콘 스포트라이트가 켜지고 패링 한 번, 고양이가 반사되어 보스에 적중 (첫 5초에 핵심 동사) | 없음, 이어서 "PARRY!" 팝업 | 드럼롤 스팅어에서 패링 타격음 |
| 0:05-0:12 | 타이틀 카드: DIRECTOR'S CUT / a scrapped picture, re-shot | "DIRECTOR'S CUT" | 심벌, BGM(bgm_backstage) 시작 |
| 0:12-0:20 | 무대 뒤 리허설 맵: 호출표 칠판, 탈 걸이, 장비 상자. 이동, 스윙 | "Scene 0 · Rehearsal" (게임 HUD 문구) | 발소리, 스윙 휘익 |
| 0:20-0:28 | 편집실(Tab): 격자에 도트를 찍고 질량, 관성, 히트맵 표시, Apply | "Weight is feel" (자막 추가) | UI 효과음(Kenney) |
| 0:28-0:33 | 차지: 좌클릭 유지, 머리 뒤로 들어 올렸다 내려찍기. 히트스톱, 임팩트 프레임 | "Hold. Release." | 낮은 충격음, 음악 덕킹 |
| 0:33-0:38 | 아이리스 + 슬레이트 "Scene 1 / Take 1 / NEKORMANCER" | 슬레이트 문구 | 슬레이트 딱 소리 |
| 0:38-0:50 | Scene 1 전투: 보스 입장 후 고양이 돌진(미끼 줄 예고), 패링, 반사 타격, 라인 보일링과 스포트라이트 콘이 보이는 와이드 샷 | 없음 또는 "Parry the cat" | bgm_fight(Mischief Maker), 타격음 |
| 0:50-0:54 | 사망 "CUT!" 프리즈, 슬레이트 Take 2로 올라감 | "CUT!" | 짧은 침묵 후 슬레이트 |
| 0:54-0:58 | "THAT'S A WRAP!" 처치, 보스 인사, 커튼 하강, 박수 | "THAT'S A WRAP!" | 박수, 심벌 |
| 0:58-1:08 | Scene 2 마당: 말뚝이 부채 쓸기 예고(손이 올라가며 맥동) -> 박자에 맞춰 패링, 손 기절. 이어서 50% 탈 균열 | "Scene 2 · Malttugi", "Parry on the beat" | 굿거리 BGM, 장구 덩/쿵, 꽹과리(예고), 북(쓸기) |
| 1:08-1:13 | 엔딩 카드: THAT'S A WRAP ON DIRECTOR'S CUT | 카드 문구 그대로 | 박수 + 심벌 |
| 1:13-1:15 | 로고/제목, 플랫폼, 잼 이름 | "DIRECTOR'S CUT / itch.io / Epic AI MegaJam 2026" | 무음 끝 |

총 약 75초. 편집 시 약 10초 줄이려면 0:12-0:20(리허설)을 삭제하거나 0:50-0:58을 압축.

## 촬영 체크리스트

### 설정
- [ ] 해상도 1920x1080, 60fps 이상(OBS 등). 4K로 캡처하려면 사양 확인 (확인 필요: 출시본 지원 해상도)
- [ ] 패키지(Shipping) 빌드로 촬영 (에디터 PIE 아님). 에디터로 찍으면 포커스가 빠질 때 3fps로 떨어진다(LESSONS 11/13)
- [ ] H(히트박스), F2(디버그 텍스트) 꺼짐 확인. 줌은 기본 프레이밍
- [ ] 연출 축소 옵션 꺼짐(히트스톱, 임팩트 프레임이 보여야 함)
- [ ] 각 샷마다 최소 3테이크, 화면 녹화 후 프레임 레이트 일정한지 확인

### 샷별 만드는 법
| 샷 | 방법 |
|---|---|
| 타이틀 | 빌드 실행 직후 타이틀 화면(콘 스포트라이트) |
| 리허설, 편집실, 차지 | 시작 -> Start. Tab으로 편집실. 튜토리얼 6단계를 순서대로 |
| 슬레이트, Scene 1 | 리허설 오른쪽 끝으로 이동(또는 Backspace로 스킵하면 곧바로 전환) |
| 패링 클로즈업 | 실플레이로 촬영. 에디터 테스트용으로는 TestParryPress 훅이 있어 타이밍을 재현할 수 있음 |
| CUT! | 일부러 죽는다. 사망 카드 선택: 재시도 / 편집실 후 재시도 |
| THAT'S A WRAP! | 실플레이로 처치. 에디터 쪽 ForceBossDefeat 훅으로도 빠르게 재현 가능(PIE에서 MCP 호출, Tools/umcp.py) |
| Scene 2 | 장면 선택에서 2번(Scene 1 클리어 후 해금). 에디터 테스트에서는 ChooseScene2 훅으로 직행 |
| 엔딩 카드 | Scene 2 처치 후. Enter로 타이틀 복귀 |

### 에디터 테스트 훅 (캡처용 보조, 패키지에서는 사용 불가일 가능성 높음 (확인 필요))
- `SkipRehearsal`, `ForceBossDefeat`, `ChooseSceneSelect(0/1/2)`, `ChooseScene2`, `ChooseCut(0/1)`, `OpenWeaponEditor`/`CloseWeaponEditor`, `TestParryPress`/`TestSwingPress`/`TestSwingRelease`, `GetFlowState`, `GetBeatIndex`
- 스틸 캡처는 PIE 콘솔 `HighResShot 1920x1080`이 PP를 포함해 가장 정확(LESSONS 11/13). 오프스크린 Capture는 포스트프로세스가 반영되지 않는다.

### 주의
- 영상에 쓴 CC BY 곡(Kevin MacLeod)의 크레딧을 영상 설명에 포함
- 말뚝이는 임시 스프라이트: 클로즈업은 피하고 중거리 샷 위주 (확인 필요: 최종 아트 상태)
- 만들지 않은 최종전, 게임패드, 새 보스 등은 영상에 넣지 않는다
