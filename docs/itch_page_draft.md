# itch.io 페이지 초안 (KO + EN)

> 초안. (확인 필요) 표시는 제출 전 검증할 것. 게시 전 사용자 승인 필요.

## 메타

- Title: DIRECTOR'S CUT (가제, 타이틀 화면 표기. 최종 제목 확정 필요)
- Genre: Action / Boss rush
- Platform: Windows (64-bit)
- Made for: 2026 Epic AI MegaJam (theme: DIRECTOR'S CUT)
- Tags 후보: boss-rush, 2.5d, hand-drawn, unreal-engine, parry, singleplayer, ink, theatre
- Cover/Screenshots: [IMG: 타이틀], [IMG: Scene 1], [IMG: 편집실 히트맵], [IMG: Scene 2 마당], [GIF: 패링], [VIDEO: trailer]

---

## 한국어

### 한 줄 소개
사장된 영화에서 잘려 나간 보스들을, 내가 그린 도트 무기로 다시 촬영한다.

### 소개
연필 "Pencilius"가 버려진 그림 속으로 돌아가 보스들과 다시 싸웁니다. 보스전 한 판은 한 번의 테이크입니다. 죽으면 "CUT!", 이기면 "THAT'S A WRAP!". 편집실에서 격자에 도트를 찍어 직접 만든 무기는 질량과 관성이 그대로 휘두르는 느낌이 됩니다. 무거우면 느리고 강하고, 가벼우면 빠르고 약합니다. 잉크로 그린 듯한 선이 일렁이는 어두운 극장에서, 마술쇼와 탈춤 두 무대를 돌파하세요.

### 조작
| 키 | 동작 |
|---|---|
| A / D | 이동 |
| Space | 점프 |
| Shift | 대시 |
| 좌클릭 (탭) | 스윙 (연타하면 내려베기와 올려베기 교대) |
| 좌클릭 (누르기) | 차지, 떼면 내려찍기 |
| 우클릭 | 패링 |
| Tab | 편집실 (무기 편집) |
| Esc | 일시정지 / 메뉴 |
| Backspace | 튜토리얼 건너뛰기 (리허설 중) |
| 메뉴: W / S, Enter | 선택 이동 / 확정 (일시정지 화면 Esc로 재개) |

참고: 코드상 H = 히트박스 표시(디버그), 마우스 휠 = 줌, 숫자키/R/E/F2 = 개발용 단축키가 있다 (확인 필요: 제출본에서 노출 여부). 게임 내 조작 카드(FCMenuWidget.cpp ControlKeys/ControlActs)에는 A/D, Space, Shift, LMB, RMB, Tab, Esc, H가 나온다. Backspace는 리허설 HUD 하단에 "Backspace: skip tutorial"로 표기되며 FCPencilCharacter.cpp에서 바인딩 확인했다. 대시는 코드상 LeftShift 키다.

### 특징
- 무게가 손맛이 되는 무기 편집: 도트의 질량, 무게중심, 관성모멘트를 실시간 표시하고 도트별 데미지 히트맵을 제공
- 스윙, 차지, 패링 모두 무기 관성에 따라 속도와 판정이 달라짐
- 보스 2명: Nekormancer(마술쇼, 고양이 돌진을 패링해 되돌리기), 말뚝이(탈춤, 장단 박자에 맞춘 부채 쓸기 패링, 50%에서 탈이 갈라짐)
- 보스 코어: Nekormancer의 코어를 무기에 편집해 넣으면 타격 시 고양이가 추가 타격
- 테이크 구조: 슬레이트, CUT!, THAT'S A WRAP!, 장면 선택, 베스트 테이크 저장
- 무대 뒤 리허설 튜토리얼 (6단계, 건너뛰기 가능)
- 잉크 외곽선과 라인 보일링(사람이 다시 그린 오차)이 일렁이는 흑백 기반 룩, 콘 스포트라이트의 어두운 극장
- 국악 타악기와 굿거리 BGM(직접 합성)
- 히트스톱, 임팩트 프레임 등 타격 연출. 저사양/연출 축소 옵션 존재 (확인 필요: 메뉴 위치)

### 알려진 제한 (정직하게)
- 최종전 "Director's Cut"은 구현하지 못했고 엔딩 카드로 대체했다. 장면 선택에 locked로 표시됨.
- 말뚝이 그림은 절차적으로 생성한 임시 스프라이트 (확인 필요: 최종본에서 교체 여부)
- 게임패드 미지원 (확인 필요), Windows 전용

### 시스템 요구 사항
- OS: Windows 10/11 64-bit (확인 필요)
- CPU: [placeholder]
- GPU: [placeholder] (제작 PC에서 구동 확인한 GPU를 기재)
- RAM: [placeholder] (패키지 실행 시 약 1.2GB 사용 확인됨, 11/12 측정)
- 저장 공간: 약 0.5GB (빌드 454~455MB 보고, 11/13) (확인 필요: 최종 크기)
- 해상도: [placeholder]

### 크레딧과 라이선스
아래 "Credits & Licenses" 절(영문)을 그대로 사용한다. 한글 병기가 필요하면 번역하되 CC BY 표기 문구는 원문 그대로 둘 것.

### AI 도구 사용 고지
- Claude Code (Anthropic): 개발 에이전트. 게임플레이 코드, 머티리얼과 툴링 스크립트 작성에 사용
- Unreal MCP: 에이전트가 언리얼 에디터를 조작
- Meshy (text-to-3D): 소품 3종(트렁크, 실크햇, 청사초롱). 플랜에 따라 CC BY 4.0 표기 필요 (확인 필요)
- 절차적 Python 생성(생성형 AI 아님): 말뚝이 임시 스프라이트, 2D 소품 카드, 국악 타악기 음색, 굿거리 BGM
- 외부 샘플을 쓰지 않은 부분과 쓴 부분은 아래 크레딧 표에서 구분

---

## English

### Title
DIRECTOR'S CUT (working title)

### Pitch
Re-shoot a scrapped picture's cut characters with a weapon you drew yourself, where every dot's weight becomes the feel of every swing.

### Short description
A pencil named Pencilius returns to a scrapped picture to fight the characters that got cut. Each boss fight is one take: die and it's "CUT!", win and it's "THAT'S A WRAP!". In the Editing Room you paint a weapon on a grid; its mass, center of mass and moment of inertia become swing speed, charge speed, parry timing and damage, with a per-dot damage heatmap so you can see why. Fight through two stages in a dark theatre of ink-drawn, boiling lines: a magic show and a talchum (Korean mask dance) courtyard.

### Controls
| Key | Action |
|---|---|
| A / D | Move |
| Space | Jump |
| Shift | Dash |
| LMB (tap) | Swing (tap repeatedly to alternate downward and upward slashes) |
| LMB (hold) | Charge; release to slam |
| RMB | Parry |
| Tab | Editing Room (edit your weapon) |
| Esc | Pause / menu |
| Backspace | Skip the tutorial (during rehearsal) |
| Menu: W / S, Enter | Move selection / confirm |

Note for the page author: the in-game controls card also lists H (show hitboxes, a debug aid). Mouse wheel zoom and number keys/R/E/F2 exist as dev shortcuts in code (확인 필요: whether to mention them).

### Features
- Weapon editing where weight is feel: live mass, center of mass and moment of inertia, plus a per-dot damage heatmap
- Swing, charge and parry speeds all depend on the weapon's inertia
- Two bosses: Nekormancer (magic show; parry the charging cat back at him) and Malttugi (talchum; parry fan sweeps on the jangdan beat, the mask cracks at 50%)
- Boss core: edit Nekormancer's core into your weapon and a cat joins in on your hits
- Take structure: slate, CUT!, THAT'S A WRAP!, scene select, best take saved
- Backstage rehearsal tutorial (6 steps, skippable)
- Ink outlines with line boil (a "redrawing error" look), cone spotlights in a dark theatre
- Synthesized Korean percussion (janggu, kkwaenggwari, buk, jing) and a gutgeori rhythm BGM loop
- Hit-stop and impact frames; reduced-effects option (확인 필요: menu location)

### Known limitations
- The planned final fight "Director's Cut" was not built; an ending card replaces it (it still appears as "locked" in scene select).
- Malttugi's art is procedurally generated placeholder art (확인 필요: replaced in the final build?).
- Windows only. Gamepad: not supported (확인 필요).

### System requirements
- OS: Windows 10/11 64-bit (확인 필요)
- CPU: [placeholder]
- GPU: [placeholder]
- RAM: [placeholder] (about 1.2 GB measured in a packaged smoke run)
- Storage: about 0.5 GB (packaged build reported at 454-455 MB; 확인 필요: final size)

### Credits & Licenses

**Engine and tools**
- Unreal Engine 5.9 (MegaJam Preview), Unreal MCP
- Claude Code (Anthropic)
- Polyfork (polyfork.dev): low-poly model source
- Blender (mesh conversion), Meshy (text-to-3D) (확인 필요: Blender and Aseprite usage per credits.md "if used")

**Music and sound (CC BY: attributions verbatim)**
- "Mischief Maker" by Kevin MacLeod (incompetech.com), licensed under CC BY 4.0
- "Olde Timey" by Kevin MacLeod (incompetech.com), licensed under CC BY 4.0 (first 2:30 used)
- Drum roll by Kevin MacLeod (incompetech.com), CC BY 3.0
- Applause: Blender Foundation (Yo Frankie!), CC-BY 3.0 (via OpenGameArt, submitted by LeeZH)
- Slide whistle by Joe DeShon, CC-BY 3.0 (OpenGameArt)
- Shimmer by Berklee College of Music, CC-BY 3.0 (OpenGameArt)

**Music and sound (CC0 / public domain / unattributed, listed for transparency)**
- Kenney "Impact Sounds" and "Interface Sounds" (kenney.nl), CC0
- "Long Drum Roll with Cymbal Crash at End" (Wikimedia Commons), CC0
- "CrashCymbalSample" (Wikimedia Commons), public domain
- "Cartoon Punch Slowed" (Wikimedia Commons), CC0
- OpenGameArt CC0: Playing Card Sounds, Bell dings/chimes, BOING!, Swishes Sound Pack (qubodup), Muffled Distant Explosion (Nenad Simic, submitted by Cokabear)
- Whoosh effects and all Korean percussion SFX and the madang BGM: synthesized in-house (ffmpeg noise / procedural Python), no third-party samples

**3D models and textures**
- Set props: Polyfork (polyfork.dev), free models; meshes are CC BY 4.0 (확인 필요: exact per-asset author names for the attribution line. Kits used per credits.md: Halloween Night, Symphony Stagecraft, and the general set-prop packs)
- Paper textures Paper001 and Paper003: ambientCG, CC0
- 3D props generated with Meshy (meshy.ai): trunk, top hat, cheongsachorong. (확인 필요: account plan. If free plan: "Model created with Meshy, CC BY 4.0" attribution is required; if paid: no attribution required, but keep the AI disclosure)

**Fonts (SIL OFL 1.1)**
- Gochi Hand, Patrick Hand, Silkscreen (Google Fonts)

**Epic Games content**
- UE TopDown template, Level Prototyping, Mannequin: Epic Games, UE EULA (prototype content; credits.md says "to be replaced", 확인 필요: whether any remains visible in the shipped maps)

**Pre-jam work (disclosed)**
- Game design ideas from the artist's own earlier Unity prototype AniDoodle (Jan 2026); sprites for the pencil character "Pencilius" (32x32 sheet) and the Nekormancer boss parts (body, hands, bait, cat; 4-frame boil sheets). All code was written during the jam.

### AI tools disclosure
- **Claude Code (Anthropic)** was the main development agent: C++ gameplay (weapon physics, boss AI, UI), post-process material builders and packaging scripts. Direction, art criteria and final decisions were human.
- **Unreal MCP** let the agent drive the Unreal Editor (level setup, material compile, PIE testing).
- **Meshy text-to-3D (preview mode)** produced three props (trunk, top hat, cheongsachorong), used as flat toon set pieces.
- **Procedural Python (not generative AI)** made Malttugi's placeholder sprites, 2D set cards, synthesized Korean percussion and the gutgeori BGM.
- No generative AI was used for music, voice or the pre-jam sprites (확인 필요: confirm with the author).
