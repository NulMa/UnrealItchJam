# 보스 설계 리서치 (패턴 / 텔레그래프 / 보스의 생동감 / 데미지 튜닝 / 기믹 / 리듬)

작성: 2026-11-13. 코드·에디터·git은 건드리지 않은 순수 조사 문서.
대상: Nekormancer(1스테이지, 낙서 고양이 마술사), Talchum(2스테이지, 탈춤 가면 보스).
현재 코드 사실: Nekormancer `MaxHP=300`, `CatReflectDamage=40`, 50%에서 `OnPhase2`(배너만 표시). Talchum은 80BPM(0.75s/beat, 4박 1사이클=3s) → 균열 후 약 100BPM, 균열 시 스프라이트 교체.

## 0. 근거의 질에 대한 정직한 메모

- 1차 출처(개발자 본인 발언)는 적다. 확인된 것: Stout의 8-beat 구조, Shmup 보스 글, Cuphead 개발자 인터뷰(GameInformer), NecroDancer 개발자 글(Gamasutra), Hollow Knight 팀 체리의 Pellen 발언(2차 인용).
- 수치(텔레그래프 0.4~0.6s 등)는 "Salt & Steel"이라는 **인디/테이블탑 설계 문서**에서 나온 것이라 권위는 낮다. 다른 출처(Stout: 1~1.5s가 sweet spot, 2s 넘으면 "카운팅")와 교차 검증해 타당한 범위로만 사용했다.
- 못 구한 것: GMTK Cuphead 영상 원문(자막 403), Dissecting Design Cuphead 본문, Hollow Knight 위키 HP표(403), Hi-Fi Rush 개발자의 보스 설계 직접 발언. 이 항목은 "미검증"으로 표시했다.
- Reddit/Steam은 검색 결과에 스레드 본문이 거의 안 잡혀서, 검색 요약과 Steam 토론 링크 수준의 근거다.
- 본 문서의 구체 수치 제안(예: 1 hit cap 10%)은 **출처가 말한 원칙을 우리 게임에 맞춰 환산한 제안**이지, 출처가 그 수치를 주장한 것이 아니다. 각 제안에 `[REF: ...]`로 원칙 출처를 달았다.

---

## 1. 패턴 구조

### 1.1 조사 결과

| 사실 | 출처 |
|---|---|
| 보스 전투의 8 beat: Build-up / Intro / Business as Usual(기본 공격으로 강도 기준선, 새 것 가르침) / Escalation(새 공격 추가) / Midpoint(거짓 승리, 거짓 패배, 변신 중 하나) / It's ON(전체 공격 세트) / Kill / Victory. | Gamasutra, Mike Stout: https://www.gamedeveloper.com/design/boss-battle-design-and-structure |
| 취약 구간은 "콤보 하나 이하로는 부족"해야 한다. 플레이어가 보스에게 다가가는 시간도 계산해야 한다. | Gamedeveloper, 전투 디자이너 팁: https://gamedeveloper.com/design/opinion-boss-design---tips-from-a-combat-designer |
| 단순히 HP와 데미지만 올리는 페이즈는 게으른 설계. 새 패턴, 환경 위험, 약점 변화를 추가하라. | Wayline: https://www.wayline.io/blog/crafting-legendary-boss-battles (일반 블로그, 낮은 권위) |
| Shmup 보스: 패턴이 바뀌는 지점을 체력바 구간으로 보여주고, 구간 내에서는 여러 공격을 루프로 돌린다. 공격 종류가 다양할수록 좋다. 무기만 바꾸지 말고 회피/공격 방식 자체가 바뀌어야 한다(안전지대만 옮기면 긴장이 사라진다). 보스 후반은 초반보다 강해야 하고, 죽기 직전에 "가진 걸 다 쏟는" 연출이 있다(Cave, Ikaruga는 사격 빈도 증가). | https://gamedeveloper.com/design/video-game-boss-design-for-shmups |
| Cuphead: 보스마다 3개 내외 공격 유형으로 시작하고, 페이즈를 거치며 하나씩 추가/제거(Cagney는 발판을 하나씩 제거). 난이도 상승은 "동시에 처리할 것 2개 이상"을 겹치는 방식(Isle Two). 랜덤은 드물게만 쓴다(Bon Bon의 졸개 랜덤, Devil의 탄막 랜덤). 모든 공격이 텔레그래프된다. | https://epiloguegaming.com/cupheads-boss-design/ |
| Cuphead 최종 페이즈는 일부러 가장 길거나 어렵지 않게 만든다(환경이 압도하지 않게). 풀 파이트가 2분 이내에 끝날 수 있고, 한 보스가 수년간 다듬어짐. 매 시도가 다르게 전개되는 것은 의도된 랜덤성(공정하되 예측 불가). | Game Informer(Glumstone): https://gameinformer.com/feature/2022/12/27/how-studio-mdhr-builds-a-cuphead-boss ; 랜덤성: https://gamedeveloper.com/design/cuphead-cruelty-and-selling-unfairness-to-you- |
| Hollow Knight는 플레이어 위치에 따라 다음 공격을 고르는 "반응형"(멀면 원거리, 가까우면 근접). Silksong은 이를 버리고 "능동형"으로 바꿈 → 많은 플레이어가 더 어렵다고 느낌. | Team Cherry 인터뷰 2차 요약: https://mst.military.com/off-duty/games/silksong-devs-explain-how-bosses-were-designed-differently-those-hollow-knight.html ; https://www.gamesradar.com/games/platformer/compared-to-hollow-knight-silksong-reworked-how-the-bosses-pick-their-attacks-and-suddenly-i-realize-why-i-got-crushed-so-often (본문 못 읽음, 제목만 확인) |
| Silksong 불공정 논란의 핵심: 겹치는 공격 + 추가 몹으로 안전지대를 예측 못 함, 랜덤 "트롤 무브", 죽고 나서 보스까지 긴 런백. "승리 경로가 보이는가"가 공정함의 기준. | GMTK Substack: https://gmtk.substack.com/p/whats-the-point-of-hard-games-anyway ; https://gamepressure.com/newsroom/hollow-knight-silksong-players-discuss-its-most-frustrating-new-f/z8857d |
| Hades: 패턴은 몇 판이면 외워져 신선도가 떨어진다 → 변주(Extreme Measures)로 다중 보스 조합/아레나 변경. 최종 보스 Hades는 2페이즈 구조로 "첫 클리어에 못 깬다". Hades II Eris는 75%에서 무적+특수 공격 흡수로 페이즈 2 진입(연출+버프). | https://gamedeveloper.com/design/boss-fights-will-never-be-the-same ; https://mobalytics.gg/hades-2/guides/how-to-beat-eris |
| 페이즈 별 새 능력 수 예: 3/3/2 또는 3/3/3, 50% 전후에서 전환. (테이블탑 문서) | https://salt-and-steel.pages.dev/docs/15/boss-design (낮은 권위) |
| Hyper Light Drifter: 보스가 아닌 일반 적은 "1:1로 영리하게 만들 수 없다, 숫자가 늘면 기하급수적으로 어렵다" → 퍼즐처럼 단순화. | https://gamedeveloper.com/design/how-i-hyper-light-drifter-i-balances-difficulty-with-fairness |

### 1.2 결론

1. 페이즈당 공격은 **3~5개**. 전체 6~8개면 충분하다(Cuphead 보스 3개로 시작, 페이즈마다 1~3개 추가).
2. 시퀀싱은 순수 랜덤도 순수 스크립트도 아닌 **"셔플 백 + 필수 오프닝"**: 공격 풀에서 중복 없이 뽑되, 각 사이클 끝에는 항상 확정된 취약 구간이 온다. 랜덤은 "고르는 것"에만 쓰고 "타이밍"에는 쓰지 않는다(Cuphead의 가변 대기는 예외로 명시된 의도적 장치, 우리는 박자 게임이라 쓰지 말 것).
3. 에스컬레이션은 수치(HP/데미지)가 아니라 **겹침(layering)과 템포 변화**로. 우리 Talchum은 이미 BPM이 바뀌므로 이를 활용한다.
4. 마지막 5~15%에 "절박 공격(desperation)" 1개. 길지 않고, 안전 레인이 분명해야 한다.

---

## 2. 텔레그래프

### 2.1 조사 결과

| 사실 | 출처 |
|---|---|
| 인간 반응시간 약 200~300ms. 이것은 하한이다. | (낮은 권위, 일반 상식) https://openskillindex.com/skills/vibeforge1111-vibeship-spawner-skills-combat-design |
| 가벼운 공격 0.4~0.6s, 중간 0.8~1.2s, 치명적 1.5~2.5s. 강력한 변형은 30~40% 단축. | https://salt-and-steel.pages.dev/docs/15/boss-design (테이블탑, 낮은 권위) |
| 예고가 길수록 좋은 것도 약 2초까지. 1~1.5s가 sweet spot, 넘으면 플레이어가 "느낌"이 아니라 "초 세기"를 한다. 읽기(read)가 서로 겹치면 안 된다(두 공격의 와인드업이 비슷하면 읽기가 망가짐). | https://gamedeveloper.com/design/opinion-boss-design---tips-from-a-combat-designer |
| 중요한 능력마다 사전 신호 필요: 애니메이션 / 소리 / 바닥 색 투영 / 행동 변화. 무거운 공격일수록 길고, 포즈 유지 + 사운드 + 글로우/바닥선 중 **2개를 동시에**. | https://gamedeveloper.com/design/enemy-attacks-and-telegraphing ; https://saschb2b.github.io/game-mechanics/concepts/enemy-intent-telegraph |
| 공격의 판정 활성 구간은 회피 무적보다 짧게. 길고 움직임 없는 홀드 뒤 빠른 타격은 재미를 죽인다는 의견. | 검색 요약(포럼/Reddit 코멘트): https://www.wayline.io/blog/the-art-of-the-fakeout-combat-design ; 위 검색 결과 |
| Cuphead는 "모든 공격이 텔레그래프", 일부 공격은 대기 시간이 의도적으로 가변(황소가 뒷발로 선 후 즉발/지연). | https://epiloguegaming.com/cupheads-boss-design/ ; https://gamedeveloper.com/design/cuphead-cruelty-and-selling-unfairness-to-you- |
| Hyper Light Drifter는 실루엣과 와인드업 애니메이션을 "즉시 읽히는 시각 단서"로 사용. | https://gamedeveloper.com/design/how-i-hyper-light-drifter-i-balances-difficulty-with-fairness |
| Nine Sols: 거의 같은 시작 동작인데 다른 대응이 필요한 붉은 공격, 한 콤보 안에서 속도가 바뀌는 공격이 불공정이라는 Steam 불만. | https://steamcommunity.com/app/1809540/discussions/0/6853996545735197139 ; https://steamcommunity.com/app/1809540/discussions/0/4333105405783992734 |
| 오프스크린에서 공격을 준비하는 보스(Hades II Poliphemus, Eris)가 불만 대상. | https://steamcommunity.com/app/1145350/discussions/0/5796774377117142102 |
| "텔레그래프 없는 약간 빠른 공격"이 "조금 더 어려운 공격"보다 훨씬 불공정하게 느껴진다. 즉사기는 완벽히 텔레그래프+회피 가능해야. | https://mygamedesign-frontend.pages.dev/what-makes-boss-fights-feel-epic-rather-than-cheap (낮은 권위) |

### 2.2 플레이어가 실제로 말하는 "불공정" 목록 (우리 체크리스트)

1. 시작 동작이 같은데 대응이 다른 공격 (Nine Sols).
2. 한 공격 안에서 속도가 바뀜.
3. 화면 밖 준비/공격.
4. 여러 위협이 겹쳐 안전지대가 안 보임 (Silksong Savage Beastfly).
5. 연속 접촉 피해 / 피해 후 무적 부족 (Silksong 코멘트).
6. 위험 영역 표시가 실제 판정과 불일치 — 우리 사용자 불만과 직결. 근거는 위 "읽기 규칙"과 HLD 글이고, 직접 숫자는 없다.

### 2.3 우리 게임에 대한 규칙 제안

- 텔레그래프 길이를 **박자로 정의**한다: 중간 공격 = 1박(P1 0.75s, P2 0.6s), 무거운 공격 = 2박(1.5s / 1.2s), 가벼운 것 = 반 박(0.375s, 투사체 발사 등). `[REF: Salt&Steel 티어 + Stout 1~1.5s + NecroDancer 박 동기]`
- 모든 위험 구역은 **바닥 데칼로 표시하고, 텔레그래프 동안 서서히 채워진다. 채움이 100%가 되는 순간 = 판정 시작**. 데칼 모양 = 판정 모양(원/부채꼴/직사각형)으로 코드에서 같은 값을 사용. `[REF: Stout "show what matters", HLD 시각 단서]`
- 판정 활성 시간은 짧게(0.1~0.25s), 이후 회복 구간 표시. `[REF: 활성 구간 < 회피 무적]`
- 2개 채널 동시: 포즈(손/가면 위치) + 데칼, 무거운 공격은 + 드럼/효과음. `[REF: saschb2b telegraph]`
- 같은 모양이 다른 대응이 필요하면 **색**으로 구분: 분홍/금색 = 패리 가능(반사), 빨강 = 회피 전용. 한 공격 안에서 속도는 변하지 않는다. `[REF: Nine Sols 불만 + Cuphead 분홍 패리]`
- 화면 밖에서 생성되는 판정은 금지; 투사체는 화면 가장자리에서 최소 1박 전에 예고 마커를 표시.

---

## 3. 보스의 "생동감"

### 3.1 조사 결과

- Cuphead는 대형 보스가 거의 제자리에 있어도, 모든 보스에 800~1400 프레임의 손으로 그린 애니메이션을 투입한다(2차 출처, 신뢰 낮음). 고정형 식물 보스 Cagney Carnation도 춤추는 idle로 시작한다. Fleischer 스타일의 squash & stretch가 핵심. (https://www.cartoonbrew.com/cartoon-study/the-rubber-hose-classics-that-inspired-the-cuphead-show-213700.html)
- Glumstone은 "거인이 진짜 거인으로 느껴지게" 하기 위해 배경, 작은 오브젝트와의 스케일 대비, 살아있는 배경(300시간 이상 수작업)을 사용 → 보스 본체 외 요소도 생동감에 기여. (Game Informer, 위 링크)
- Furi 애니메이터: 보스마다 개성 있는 모션이 핵심이고, 컨셉 아트에서 어떻게 움직여야 할지가 나온다. (https://en.wikipedia.org/wiki/Furi, 2차 인용)
- 구현 팁(낮은 권위): idle은 sine 파형으로 위치/회전/스케일을 "작게" 흔들어야 허우적대지 않는다. 위치로 lerp한 뒤 sine을 시작하면 처음 몇 초 튀므로 **sine을 이동하는 앵커의 오프셋으로** 얹거나 진폭을 0에서 이징해 올릴 것. sine이 한 주기를 완전히 돌아와야 시간이 지나도 보스가 떠내려가지 않는다. (https://darktimmy.newgrounds.com/news/post/925670 ; https://construct.net/en/forum/construct-3/how-do-i-8/boss-attack-help-172001 ; https://forums.unrealengine.com/t/simple-hovering/481014)
- Hollow Knight류 보스는 공격 사이 위치를 바꾸면서(재배치) "다음 공격으로 가는 이동"이 곧 읽을 정보가 된다. (https://saschb2b.github.io/game-mechanics/games/hollow-knight/patterns, 와인드업+회복 사이클)

### 3.2 제안 (구현 난이도 낮음)

공통 `IdleMotion(Dt)` 하나로 두 보스에 적용. `[REF: sine 팁 + Cuphead squash/idle + Glumstone 스케일감]`

- 앵커 위치: 보스 기준점 + sine 오프셋. 수직 ±12~16uu @0.3~0.4Hz, 수평 ±40~80uu @0.1Hz(Lissajous로 위상 다르게). 크기는 사이즈에 비례.
- 손/부속은 본체 대비 **0.15~0.25s 지연 + 다른 위상**(follow-through).
- 호흡 스케일 Y ±2%, 박자에 맞춰 Talchum은 비트마다 +3% "펄스".
- 공격 전 **anticipation**: 텔레그래프 동안 본체를 공격 반대 방향으로 15~25uu 당겼다가 공격 때 튕김(squash). 이것이 곧 텔레그래프의 "포즈" 채널.
- 재배치: 사이클 사이 0.5~0.8s 동안 X축으로 이징 이동. 플레이어가 서있는 쪽 반대로 가지 않도록 플레이어 위치 가중(HK의 위치 기반 선택 `[REF: Pellen 인용]`).
- 피격 시 0.06~0.1s 히트스톱 + 스프라이트 가로 squash.

---

## 4. 데미지 / TTK 튜닝

### 4.1 조사 결과

| 사실 | 출처 |
|---|---|
| Shmup 가이드: 보스 시간은 스테이지 길이에 비례, 숙련자는 평균의 약 절반에 끝낼 수 있어도 OK, 서투른 플레이어가 평균의 약 4배 이상 걸리게 하지 말라. 중간 보스가 최종 보스보다 길면 안 된다. | https://gamedeveloper.com/design/video-game-boss-design-for-shmups |
| Rule of 3 Deaths: 첫 번째와 두 번째 죽음은 학습으로 허용(패턴 학습, 대응 개발). 세 번째부터 문제. | https://gamedeveloper.com/design/rule-of-3-deaths-in-a-boss-fight |
| Cuphead DLC 보스는 풀 파이트가 2분 이내에 끝날 수 있다(숙련자). 제작자는 3~5분을 목표로 했다는 인디 개발자 사례도 있음(비교용). | Game Informer 링크 위 ; https://itch.io/post/11973481 |
| 취약 구간 보상은 후하게: "취약 순간마다 체력을 많이 돌려줘서 체력바를 계속 확인할 필요가 없게". | opinion-boss-design 글 위 |
| Sekiro: 체력과 별개로 자세(posture) 바. 가득 차면 체력과 무관하게 데스블로우. 강한 적일수록 자세 회복을 늦춤. 비인간형 보스에는 맞지 않는다는 비판도. | https://news.xbox.com/en-us/2019/03/19/sekiro-shadows-die-twice-interview/ ; https://www.gamedeveloper.com/design/how-i-broke-sekiro-shadows-die-twice |
| 한 방 데미지 상한: PoE2 커뮤니티가 "보스 생명의 5% 상한, 초과분은 다른 곳으로" 제안(커뮤니티 반론: 보스에게 이득이 없고 대기만 늘어남). OSRS는 보스의 최대 피해 상한을 초과하면 다시 낮은 값으로 굴림. Funcom 포럼: 상한은 폭딜(인원 증가)이 보스를 너무 빨리 녹이는 것을 막음. | https://de.pathofexile.com/forum/view-thread/3867470 ; https://oldschool.runescape.wiki/w/Maximum_damage_cap ; https://forums.funcom.com/t/solutions-for-some-boss-health/3784 |
| 사이클당 받을 수 있는 최대 데미지가 정해진 보스(젤다 계열 속도런 자료). | https://web.zeldaspeedruns.com/tfh/info/damage-numbers-and-boss-hp |
| Hollow Knight: 보스 HP는 네일 업그레이드 시 일부 상승하지만 상승률이 네일 데미지 상승보다 느려서 업그레이드가 여전히 전투를 단축(2차 가이드, 위키 표는 403으로 못 읽음). | https://hollowknight.wiki/w/Damage_Values_and_Enemy_Health_%28Hollow_Knight%29 (미검증) |
| Hades II Eris: 페이즈 전환 시 무적 + 특수 공격 흡수. 즉 전환은 "깎이지 않는 구간"이다. | https://mobalytics.gg/hades-2/guides/how-to-beat-eris |
| 보스 러시는 회복량이 핵심: 너무 적으면 소모전, 너무 많으면 의미 없음. 난이도는 마지막 보스를 향해 상승하게 배열. | https://bugnet.io/blog/how-to-design-a-boss-rush-mode (일반 블로그) |

**플레이어 제작 가변 무기(mass/inertia)에 대한 직접 사례는 못 찾았다.** 가장 가까운 원리는 (a) 상한(Cap)으로 극단 빌드를 눌러주고 (b) 사이클/페이즈 단위로 소비 가능한 총량을 제한하는 것(젤다, Eris)이다.

### 4.2 제안: 데미지 모델 (두 보스 공통)

목표 시간 (사용자 불만: 차지 슬램 한 방으로 10초 미만 종료) `[REF: Shmup 비율 규칙 + Rule of 3 Deaths + Cuphead 2분 이내 숙련]`:

| | 숙련자 최단 | 일반 첫 클리어 | 상한(서투른) |
|---|---|---|---|
| Nekormancer | 70~90초 | 2.5~3.5분 | 약 6분 (최단의 약 4배 이하) |
| Talchum | 90~120초 | 3~4분 | 약 8분 |

(보스 러시 전체: 중간 보스가 최종 보스보다 짧아야 하므로 Talchum이 Nekormancer보다 약 20~30% 길게.)

**데미지 공식**
1. `Raw = f(mass, speed, charge)` 기존 그대로 유지(무기 빌드 맛 보존).
2. **Cap**: `Dealt = min(Raw, MaxHP * CapPct)`; 탭 스윙 `CapPct = 3%`, 차지 슬램 `CapPct = 8%` (Nekormancer 기준 9 / 24 데미지). 이것보다 큰 Raw는 초과분을 버리지 말고 **스태거 미터에 변환**(상한 사용 시 "보스에게 이득이 없다"는 PoE2 반론을 피함). `[REF: PoE2 5% 제안, OSRS cap, Funcom]`
3. **연속 히트 감쇠**: 같은 취약 구간(오프닝) 안에서 3번째 히트부터 ×0.6, 5번째부터 ×0.35. 오프닝은 최대 약 3~4 히트의 가치만 갖는다 → "차지 슬램 3연타"도 한 번의 오프닝 가치 상한 `[REF: Zelda 사이클당 상한, Stout "콤보 하나"]`.
4. **오프닝 중 100%, 그 밖에서는 25%**: 보스가 공격 중(활성/텔레그래프)일 때 맞은 데미지는 25% (손만 맞으면 본체 데미지 아님, 손을 맞추면 스태거). 플레이어가 틈 없이 때려눕히는 것을 막고 패턴을 읽게 만든다. `[REF: Stout 취약 구간, Hades II Eris 무적]`
5. **페이즈 게이트**: 50% 아래로 내려가지 않게 `HP = max(HP, 50%)` 클램프, 전환 연출(2~3초) 동안 무적. 전환이 끝나면 클램프 해제. 한 방에 페이즈 2 건너뛰기를 막는다. `[REF: Eris 전환, Hades 2페이즈]`
6. **스태거 미터** (Sekiro posture의 가벼운 버전): 히트마다 `Raw`에 비례해 +(상한 없음, 단 최대 100). 100이 되면 보스가 2.5s "어지러움"(추가 오프닝, 데미지 ×1.5이지만 3번의 Cap 내), 이후 6s 동안 스태거 저항(미터 증가 ×0.3). 무겁고 느린 빌드는 스태거를 잘 쌓고, 가벼운 빌드는 잦은 히트로 쌓는다 → **빌드 간 대안 경로** 제공. `[REF: Sekiro posture, 가변 무기]`
7. **반사/패리 데미지는 고정(Nekormancer 40 = 13%)** 이므로 "기믹 정답"이 항상 일정한 보상이 된다. 한 페이즈에 반사 2회 가능하게 설계. (HP 150/150 중 반사 2회 = 80)
8. 숫자 예 (Nekormancer 300HP): P1 150HP = 반사 2회(80) + 슬램 3회(72) 이면 약 3 오프닝. 오프닝 1회/약 8~10초 사이클 → 페이즈당 약 40~50초 + 이동/회피 시간 → 일반 클리어 2.5~3.5분 목표와 부합. 첫 playtest 후 `CapPct`만 조정하면 된다.

---

## 5. 기믹(메커닉 기반 해법)

### 5.1 조사 결과

- 보스의 공격을 되받는 설계는 "보스의 기술이 곧 약점"이라서 만족도가 높다. 대표 예: Zelda Phantom Ganon은 반사해 스턴시킨 뒤 활로 쏜다(Stout 글에서 빌드업 단계로 가르침 `https://www.gamedeveloper.com/design/boss-battle-design-and-structure`). 원거리 반사는 "탄을 되받아치는 것이 멋있다"는 개발자 코멘트와 연출/사운드 "juice"가 핵심(`https://gamesense15.substack.com/p/defensive-mechanics`, 검색 요약).
- 패리 시스템 단점: 대응 수단을 잠식하거나 소극적 플레이를 부를 수 있다 (같은 검색 요약).
- Cuphead: 분홍 패리를 필수 해법으로 쓰는 페이즈(개구리 슬롯머신, King Dice 마지막 단계). (https://epiloguegaming.com/cupheads-boss-design/)
- Glumstone 마지막 페이즈의 줄어드는 발판: "플레이 공간을 줄이면서 회피/조준"이라는 기믹이 먼저 생기고 외형이 나중. (Game Informer)
- Hades Extreme Measures: 아레나/조합 변경이 숙련자용 변주.
- **"저렴하게 느껴지는 것"**: 텔레그래프 없는 속도 변화, 화면 밖 공격, 안전지대 안 보이는 겹침, 랜덤 졸개로 갇힘, 긴 런백, 같은 시작 동작에 다른 대응. (위 §2.2)
- 본체 무적 + 기믹으로만 취약해지는 구조는 "해법 하나뿐"인 고정 패턴이라는 점에서 단조로울 수 있음(random vs fixed 논의: `https://gamedeveloper.com/design/the-impact-of-dark-souls-on-boss-design` 검색 요약).

### 5.2 제안

- 보스마다 **"정답이 둘 이상"**: 반사(깔끔, 큰 데미지) vs 손/가면을 직접 공격(위험, 작은 데미지) vs 스태거(무거운 무기). 빌드에 따라 경로가 갈림.
- 기믹은 **전용 색/모양**으로 일관: 금색 = 반사 가능. 한 번 가르친 규칙을 이후 페이즈에서 바꾸지 않는다. `[REF: Stout build-up, Nine Sols 불만]`

---

## 6. 리듬 / 박자 동기 공격

### 6.1 조사 결과

- Hi-Fi Rush: 적이 **항상 비트에 맞춰** 공격하기 때문에 패리/회피 실패 이유를 알기 쉽다. 환경이 음악에 맞춰 맥동한다(청각+시각 이중 단서). 플레이어 타이밍 자체는 관대(비트에 맞으면 추가 데미지, 안 맞아도 공격은 나감) → "당근, 채찍이 아님". 비판: 화염 로봇, 전기 바닥 등 추가 요소가 리듬 모델을 압박. (https://primagames.com/gaming/hi-fi-rush-review ; https://www.backloggd.com/u/ProudLittleSeal/review/682924, 2차 리뷰들)
- NecroDancer: 초기에는 박자 판정을 20% 여유(120BPM에서 약 ±100ms)로 시작했으나, 최종적으로 100% 여유로 완화. "스트레스를 받을 때 가장 부정확해진다"; "정확도 요구는 그냥 짜증". 자동 보정으로 박자 위치를 최대 반 박까지 이동. 플레이어와 적이 같은 박에 움직이게 통일하자 "훨씬 일체감". 보스 DJ는 애니메이션 프레임 수를 세어서 박에 맞춰 스핀하도록 시작 시점을 앞당긴다. (https://gamedeveloper.com/audio/game-design-deep-dive-finding-the-beat-in-i-crypt-of-the-necrodancer-i- ; Wireframe 인용은 2차: https://whynowgaming.com/beyond-rhythm-the-new-face-of-musical-action-games, 403으로 못 읽음, 검색 요약 사용)
- Hi-Fi Rush의 보스는 곡의 리프를 공격으로 역설계했다(Sakai 인용, 2차). 

### 6.2 우리 규칙 제안

- 텔레그래프 박(1,2,3)을 시각 펄스+드럼 소리로 표시, **판정은 항상 박 정수 위치**에 둔다 (§3.2 NecroDancer처럼 애니메이션 리드 프레임을 코드로 보정). `[REF: NecroDancer DJ 보스 프레임 보정]`
- 패리 윈도우는 넉넉히: 박 기준 ±120~150ms (RMB 입력 버퍼 100ms). 정확도 요구를 올리지 않고 다음 판단에 난이도를 쓴다. `[REF: NecroDancer "정확도 요구는 짜증"]`
- 환경(관객석 조명, 무대 램프)도 박에 맞춰 맥동시켜 청각/시각 이중 채널. `[REF: Hi-Fi Rush 환경 맥동]`
- BPM 변화는 반드시 **다운비트에서만**, 전환 연출과 함께. 변화 중에 판정 공격은 없다.

---

## 7. Nekormancer 제안 (낙서 고양이 마술사, 약 1일 분량)

핵심 구조: 8개 공격(P1 5개 + P2 추가 3개). 시퀀서는 "셔플 백(중복 없음) + 사이클 끝 오프닝 1회". 그림자 데칼은 판정과 같은 수치로 생성.

| # | 공격 | 페이즈 | 텔레그래프 | 위험 구역 표시 | 대응 |
|---|---|---|---|---|---|
| 1 | Bait Dangle (기존) | P1 | 손이 올라가 줄에 미끼가 흔들림 1.0s | 미끼 아래 바닥 원 | 미끼 사이를 통과, 줄 끊기 = 약간의 데미지 |
| 2 | Cat Dash 단발 (기존) | P1, P2는 2연발 | 고양이가 뒷걸음 0.9s + 바닥 가로선이 채워짐 | 가로 직사각형(고양이 크기 그대로) | **금색 고양이 = 패리해서 반사(40 데미지)**, 회색 = 점프/대시 회피 |
| 3 | Paw Slam | P1 | 손이 올라가 떨리며 그림자 원이 0.8s 동안 커짐 | 그림자 원=판정 반경 | 대시로 이탈. 슬램 후 손이 1.2s 박혀있음 = **손 직격 오프닝**, 스태거 쌓기 좋음 |
| 4 | Card Volley | P1 | 모자에서 카드 3장이 부채꼴 정렬 0.6s, 각각 카드 높이에 하이라이트 | 직선 레인 3줄(높이 3종) | 높이가 다른 줄 사이로 이동. 카드는 일부 **금색 = 반사해서 보스에 데미지** |
| 5 | Hat Pop | P1 | 모자가 부풀며 소리 "퐁" 0.75s | 모자 아래 반경 바닥 | 새끼 고양이가 바닥을 따라 한 방향으로 달림, 점프로 회피(회피 후 몹 처리 가능 → 졸개 제한 1마리) |
| 6 | Crossfire Dash | P2 | 양쪽 벽에서 고양이 둘이 동시 와인드업 0.7s | 좌우 가로선 2개(높이 다름) | 한쪽은 금색 → 반사, 다른 한쪽은 회피. 읽기 규칙 학습의 응용 |
| 7 | Rabbit Rain | P2 | 바닥 마법진 4개가 **순서대로** 박자로 점등 (0.4s 간격) | 마법진 원 4개 | 점등 순서=터지는 순서. 비어있는 칸으로 이동 |
| 8 | Grand Finale (절박) | P2, HP 20% 이하 1회 | 2.0s 무대 조명 소등+스포트라이트, 손 둘 동시 올림 | 안전 레인 1개만 스포트라이트로 밝게 | 안전 레인으로 이동 + 마지막 반사로 큰 한 방 가능(15%) |

- 시퀀싱: P1 풀 {1,2,3,4,5} 셔플 백, 같은 공격 연속 금지. P2 풀 {2,3,4,5,6,7} + 8은 조건 발동. P2는 텔레그래프 ×0.75(이미 구현)에 더해 **2개 공격 겹침**(예: 4 중에 3 시작). `[REF: Cuphead layering, Shmup 후반 강화]`
- 오프닝: 각 2~3 공격마다 보스가 2.0~2.5s 고정(손 내려옴, 지친 모션). 이 구간 안에서만 풀 데미지. `[REF: Stout 홀드는 콤보 하나 이상]`
- 가르침 순서(Build-up): P1 초반 2사이클은 #2(단발 반사)와 #3만 → 플레이어가 반사를 학습. 이후 #4부터 확장. `[REF: Stout Business as Usual, Ganon 반사 학습]`

**페이즈 전환 시퀀스 (HP 50% 도달, ~3.5s, 구현 쉬운 요소만)** `[REF: Stout Midpoint "변신", Eris 무적, Hades II, Wayline "아레나 동시 변경"]`
1. HP 50% 클램프 + 무적. 모든 판정 정리(투사체 소멸). 0.15s 히트스톱 + 카메라 펀치.
2. 모자가 날아가고(스프라이트 이펙트), 고양이가 부풀었다 쪼그라드는 squash (0.8s).
3. 무대 조명이 청→적색으로 바뀌고 커튼(배경 레이어) 한 겹이 내려옴 (환경 변화).
4. 배너 "ENCORE!" + 효과음. BGM은 다운비트에 템포 업 또는 레이어 추가.
5. 무적 해제, 첫 공격은 #6 시연(느린 속도로 한 번)으로 새 규칙 가르침.

**Idle**: §3.2 공통. 추가로 손은 본체 대비 0.2s 지연+서로 반대 위상으로 둥둥. 사이클 사이에 본체가 좌우 ±100uu 이동. 분위기: 마술사가 "숨쉬는" 느낌으로 모자가 매 2s마다 약간 기울어짐.

---

## 8. Talchum 제안 (탈춤 가면 보스, 약 1일 분량)

핵심: 이미 있는 드럼 비트(80BPM → 100BPM)를 **읽는 단서의 중심**으로. 모든 판정은 박 위. 앞서 §6 규칙 전부 적용.

| # | 공격 | 페이즈 | 텔레그래프 | 위험 구역 표시 | 대응 |
|---|---|---|---|---|---|
| 1 | Fan Sweep (기존) | P1/P2 | 손이 올라가는 FanTelegraph 2박(1.5s) 부채가 펼쳐짐 | **부채꼴 쐐기** 데칼(판정 각도와 동일) | 점프/대시, 안전 쐐기 공간으로 |
| 2 | Drum Stomp | P1 | 북 가죽이 박 1,2,3에 발광(3펄스) + 드럼 소리 | 3박째에 바닥 전체 라인이 보스 좌/우에서 중앙으로 수렴 | 4박에 충격파: 점프. 충격파 후 보스 숨고르기 오프닝 |
| 3 | Ribbon Lunge (재배치) | P1 | 보스가 뒤로 기울며 0.75s 정지, 소매 리본이 늘어남 | 보스 → 도착점 직사각형 레인 | 대시/점프로 회피. 도착 후 반대쪽 끝에서 정지 = **위치를 바꿔서 단조로움 방지** |
| 4 | Fan Toss | P1 | 금색 부채를 가슴 앞에 들어올림 1박 | 부채 궤적 선 (반원 부메랑) | **패리하면 부채가 보스에게 돌아가 스태거**. 못 하면 회피 |
| 5 | Call & Response | P1 | 드럼 3타(콜) 뒤 1박 침묵 | 침묵 박에 가면 전체가 맥동 | "3타 후 침묵 박 = 오프닝". 이 박에 슬램으로 큰 데미지 |
| 6 | Shard Throw (기존 P2) | P2 | 가면 균열에서 파편 3개 이탈, 1박 | 파편 낙하 지점 원 3개 | 일부 금색 = 패리해서 보스에게. 회색은 회피 |
| 7 | Double-Time Combo | P2 | #1 → #2를 연속(10% 단축) | 두 데칼이 겹치지 않게 시간차 | 박 단위로 두 판정을 분리해서 읽는다(겹침 규칙 위반 금지) |
| 8 | Final Dance (절박) | P2, HP 15% 이하 | 가면이 완전히 깨져 맨얼굴 노출, 8박 시퀀스 | 레인 번호 1~4가 박마다 순서대로 점등 | 안전 레인으로. 끝나면 **맨얼굴 오프닝 3s: 데미지 ×1.5** |

- 시퀀싱: P1 풀 {1,2,3,4,5}, 사이클마다 4~5박 길이 모듈, 마지막 박은 항상 오프닝. P2 {1,2,3,6,7} + 8. 같은 공격 연속 금지. `[REF: Cuphead layering, NecroDancer 박 동기]`
- #5(Call & Response)는 "보스가 이 박에 취약하다"를 **오디오로 가르치는** 장치. 박자 학습이 곧 오프닝 학습. `[REF: Hi-Fi Rush "실패 원인이 박자로 설명됨"]`

**페이즈 전환 (HP 50%, ~4s)** `[REF: NecroDancer 박 동기, Eris 무적, Stout Midpoint, Hi-Fi Rush 환경 맥동]`
1. HP 50% 클램프, 무적, 판정 정리. 0.2s 히트스톱.
2. 드럼이 갑자기 멈춘다(1박 침묵) → 정적이 곧 "무슨 일이 일어났다"는 신호.
3. 가면 균열 스프라이트로 교체(현재 구현) + 파편 이펙트가 사방으로 흩어짐. 일부 파편은 이후 #6의 소재가 된다(연결감).
4. 다운비트에 BPM 80 → 100 전환. 객석 조명이 맥동 시작(환경 단서).
5. 배너 "MASK CRACK!" 유지. 첫 공격은 #6을 느리게 한 번 시연.

**Idle**: §3.2 공통. 추가: 매 박마다 가면이 +3% 펄스, 어깨가 박에 맞춰 상하(드럼 연동). 무대 좌우로 천천히 스웨이.

---

## 9. 구현 우선순위 (각 보스 약 1일)

1. **Telegraph 데칼 공용 컴포넌트**(채움 0→1, 판정 도형과 같은 값) — 가장 큰 불만 해결. 반나절.
2. **데미지 모델**(Cap, 오프닝 감쇠, 25% 규칙, 페이즈 게이트, 스태거 미터) — 반나절. 상수는 UPROPERTY로 노출해 playtest로 조정.
3. **Idle 모션**(sine + 지연 + anticipation) — 2~3시간.
4. **시퀀서(셔플 백 + 오프닝)** + 새 공격 2~3개씩. 나머지는 P2용으로 확장.
5. **전환 시퀀스**. 이미 배너와 스프라이트 교체가 있으므로 무적/히트스톱/조명/침묵 추가만.

Playtest 체크: (a) 숙련 플레이어 최단 시간이 위 표에 들어오는가, (b) 서투른 플레이어가 최단의 약 4배 이내로 끝나는가, (c) 3회 사망 이내에 깨는가, (d) 불공정 목록 §2.2 항목이 있는가.

---

## 10. 출처 모음

- Stout 8-beat: https://www.gamedeveloper.com/design/boss-battle-design-and-structure
- 전투 디자이너 팁(1~1.5s, 읽기 겹침 금지): https://gamedeveloper.com/design/opinion-boss-design---tips-from-a-combat-designer
- 텔레그래프 일반: https://gamedeveloper.com/design/enemy-attacks-and-telegraphing ; https://saschb2b.github.io/game-mechanics/concepts/enemy-intent-telegraph
- 텔레그래프 티어(낮은 권위): https://salt-and-steel.pages.dev/docs/15/boss-design
- Shmup 보스 설계: https://gamedeveloper.com/design/video-game-boss-design-for-shmups
- Cuphead: https://epiloguegaming.com/cupheads-boss-design/ ; https://gameinformer.com/feature/2022/12/27/how-studio-mdhr-builds-a-cuphead-boss ; https://gamedeveloper.com/design/cuphead-cruelty-and-selling-unfairness-to-you-
- Rule of 3 Deaths: https://gamedeveloper.com/design/rule-of-3-deaths-in-a-boss-fight
- Hades 신선도/변주: https://gamedeveloper.com/design/boss-fights-will-never-be-the-same ; Eris 전환: https://mobalytics.gg/hades-2/guides/how-to-beat-eris ; Hades II 오프스크린 불만: https://steamcommunity.com/app/1145350/discussions/0/5796774377117142102
- Silksong/HK: https://mst.military.com/off-duty/games/silksong-devs-explain-how-bosses-were-designed-differently-those-hollow-knight.html ; https://gmtk.substack.com/p/whats-the-point-of-hard-games-anyway ; https://gamepressure.com/newsroom/hollow-knight-silksong-players-discuss-its-most-frustrating-new-f/z8857d
- Nine Sols Steam 불만: https://steamcommunity.com/app/1809540/discussions/0/6853996545735197139 ; https://steamcommunity.com/app/1809540/discussions/0/4333105405783992734
- Sekiro: https://news.xbox.com/en-us/2019/03/19/sekiro-shadows-die-twice-interview/ ; https://www.gamedeveloper.com/design/how-i-broke-sekiro-shadows-die-twice
- 데미지 상한: https://de.pathofexile.com/forum/view-thread/3867470 ; https://oldschool.runescape.wiki/w/Maximum_damage_cap ; https://forums.funcom.com/t/solutions-for-some-boss-health/3784 ; https://web.zeldaspeedruns.com/tfh/info/damage-numbers-and-boss-hp
- NecroDancer 비트: https://gamedeveloper.com/audio/game-design-deep-dive-finding-the-beat-in-i-crypt-of-the-necrodancer-i-
- Hi-Fi Rush: https://primagames.com/gaming/hi-fi-rush-review ; https://www.backloggd.com/u/ProudLittleSeal/review/682924
- Hyper Light Drifter: https://gamedeveloper.com/design/how-i-hyper-light-drifter-i-balances-difficulty-with-fairness
- Idle sine 팁: https://darktimmy.newgrounds.com/news/post/925670 ; https://construct.net/en/forum/construct-3/how-do-i-8/boss-attack-help-172001
- Cuphead 애니메이션: https://www.cartoonbrew.com/cartoon-study/the-rubber-hose-classics-that-inspired-the-cuphead-show-213700.html
- 보스 러시 설계(일반): https://bugnet.io/blog/how-to-design-a-boss-rush-mode
- "저렴함" 일반 논의(낮은 권위): https://mygamedesign-frontend.pages.dev/what-makes-boss-fights-feel-epic-rather-than-cheap ; https://www.wayline.io/blog/crafting-legendary-boss-battles
