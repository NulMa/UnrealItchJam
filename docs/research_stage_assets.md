# 스테이지 에셋 리서치 (Stage 0 / 1 / 2 + 하회탈 보스)

작성: 2026-11-13. 웹 검색 기반 조사만 수행(다운로드·결제·계정 생성 없음).
**검증 수준 표기**: [확인] = 페이지/문서에서 직접 확인, [미확인] = 검색 스니펫만, 가격/라이선스는 구매·다운로드 전에 해당 페이지에서 반드시 재확인.
제한 사항: 검색 도구가 Fab/Sketchfab 페이지의 실시간 가격을 보여주지 못했다. 따라서 "무료"라고 단정한 Fab 항목은 하나도 없다. 사용자가 Fab 로그인 상태에서 `가격 = 무료` 필터로 확인해야 한다.

---
## 0. 요약 (먼저 읽기)

| 구분 | 지금 바로 가능 (무료·계정 불필요) | 사용자 승인 필요 (계정/결제/키) |
|---|---|---|
| 공통 소품/재질 | Kenney Furniture Kit (CC0), Poly Haven (CC0), ambientCG (CC0, 이미 사용 중) | Fab 유료 팩, CGTrader 유료 |
| Stage 0 사무실 | Kenney Furniture Kit + Poly Haven 소품 | Fab "Free for the month" 중 사무실/스튜디오 팩 (Epic 계정 필요) |
| Stage 1 극장 | (무료 극장 모듈 팩은 확인 못 함) | Fab 극장 환경(유료), 또는 Meshy로 소품 생성(크레딧 보유) |
| Stage 2 한옥 | KCISA 3D(Sketchfab, 라이선스 페이지 확인 필요), 국가유산포털 3D 데이터(공공누리, 형식 확인 필요) | Fab "Deog-iz Korean Joseon Assets" 등(가격 미확인), CGTrader 한옥(약 $4~29) |
| 하회탈 보스 | Sketchfab CC 마스크 중 하회탈 검색(현재 CC 하회탈 못 찾음) | 이미지 생성 AI(GPT Image / Nano Banana via Meshy API 등) |

핵심 판단(비판적): 이 게임은 **흑백 잉크선 + 종이 + 평면화된 세트**이므로, 3D 팩의 텍스처 품질은 중요하지 않다. 중요한 건 **실루엣과 외곽선이 잘 나오는 모듈형 메시**다. 따라서 값비싼 포토리얼 팩(Nanite 대형 환경)은 오히려 엔진 부하·5.9 호환 위험만 키운다. 저폴리/스타일라이즈드 팩이 유리하다.

---
## 1. Stage 0 — 대기실 / 제작 사무실

필요: 책상, 의자, 대본 더미, 클래퍼보드, 의상 랙, 사물함, 전구 거울, 커피, 포스터, 서류함.

### 후보 TOP 3
1. **Kenney Furniture Kit** — CC0, 약 140개 파일, 의자·책상·책장·서랍 등 [확인]. https://kenney.nl/assets/furniture-kit (OpenGameArt 미러: https://opengameart.org/content/furniture-kit). 무료·즉시. 저폴리라 토온 + 외곽선에 잘 어울림. 단점: 클래퍼보드/의상 랙/전구 거울 없음 → 그 부분은 Meshy 텍스트→3D(크레딧 보유, 이미 3종 사용 이력)로 보충.
2. **Poly Haven 모델 + 재질** — CC0, 크레딧 불필요. https://polyhaven.com/models 소품(의자, 캐비닛, 램프, 전화기 등)이 있으나 고폴리 포토스캔이므로 감량 필요. 재질/HDRI는 보조용.
3. **Fab 무료/월간 무료 오피스·스튜디오 소품** — [미확인]. Fab은 Epic이 월별로 무료 팩을 푸는 "Limited-Time Free" 제도가 있으며 최근 한 달에 100~400개 규모 무료 팩이 나오는 경우가 보도됨(예: https://digitalproduction.com/2026/01/08/epic-drops-80-free-temple-assets-on-fab). 이번 달 무료 목록에 사무실/스튜디오가 있는지 사용자가 Fab에서 확인 필요. Fab 표준 라이선스는 게임 포함 상업적 사용 허용(Unreal 전용 콘텐츠는 UE에서만 사용).

참고: 문서 상 클래퍼보드 같은 영화 소품은 무료 팩에서 확인하지 못했다. Meshy 생성이 가장 현실적(preview 모드 + 프로젝트 외곽선 후처리면 충분).

---
## 2. Stage 1 — 실내 공연장 / 극장

필요: 객석, 발코니, 프로시니엄, 커튼, 풋라이트, 오케스트라 피트. 스포트라이트는 여기서만.

### 후보 TOP 3 (모두 가격 미확인)
1. **Concert arena level (Fab 5cabe5f4)** — 중앙 무대, 커튼 배경, 계단식 객석, 커튼 머티리얼, UE 5.3.2 [미확인 가격]. https://www.fab.com/listings/5cabe5f4-4f6d-4c21-bb7d-b12b936e3a83
2. **Digikore Studios Drama Theatre** — 붉은 사이드 커튼, 반원형 객석, UE 5.2+; 게시글에 에픽 무료 에셋을 섞었다고 명시 [미확인 가격]. https://forums.unrealengine.com/t/digikore-studios-drama-theatre/2646054
3. **Meshy 직접 생성 (모듈 단위)** — 객석 한 줄, 발코니 난간, 프로시니엄 프레임, 커튼 스워그. 전체 환경이 아니라 *평면화된 세트*이기 때문에 모듈 5~8개를 반복 배치하면 충분. 이미 크레딧 보유 → 추가 지출 없음. 단점: 조각별 스타일 일관성(외곽선 PP가 통일시켜 줌).

보조: Barrel Bark "Movie Theatre Scene with Foyer" (https://forums.unrealengine.com/t/2588075) — 영화관이라 Stage 1 콘셉트(실내 공연장)와는 약간 다름 [미확인].

판단: 풀 환경 구매는 5.9 호환·용량 위험. 이미 만든 맵에 어울리는 모듈만 필요하므로 **유료 환경은 비추천**, Meshy 생성 + Kenney 의자가 비용 대비 최선.

---
## 3. Stage 2 — 조선 야외 촬영 세트 / 탈춤 마당

필요: 기와·초가 한옥 벽/지붕, 나무 대문, 장승, 멍석, 청사초롱, 북·장구, 소나무, 돌담.

### 후보 TOP 3
1. **Deog-iz — Korean Joseon Assets (Fab 515bedba…)** — 모듈형 한옥 시스템(Roof_Base/Roof_Tile), 사랑방·안방 가구, 부엌 도구, 농기구, 지형·식생·캐릭터. Blender 4.4 .blend 포맷 [확인: 포럼]. 가격/라이선스 미표기 [미확인]. 대문·초롱·북은 언급 없음. https://www.fab.com/listings/515bedba-325d-4dd8-9f70-2b2b78898e04 · https://forums.unrealengine.com/t/deog-iz-korean-joseon-assets-korean-fantasy-world-architecture-elements/2660663 . 모듈형이라 "평면화한 세트 벽"에 가장 적합. .blend이므로 FBX 내보내기 필요(Blender 보유).
2. **KCISA(한국문화정보원) Sketchfab 공식 계정 `kcisameta`** — 24개 모델, 전부 "Download 3D model" 링크가 있음 [확인]: 창원의 집(대문, 소문, 사랑채, 안채, 퇴은정), 수내동 초가집 01/02, 수원화성 장안문, 용고(북), 대취타 복식 등. https://sketchfab.com/kcisameta . **라이선스 종류는 목록에 안 나옴 → 각 모델 페이지에서 확인 필요**(공공누리/CC 표기 예상). 한옥 대문·초가·북이 한 곳에 모여 있어 가장 문화적으로 정확. 실제 사용 전 라이선스 확인이 선행 조건.
3. **국가유산포털 / 공공데이터포털 3D 데이터(공공누리)** — 문화재청(현 국가유산청)이 3D 프린팅용 데이터 186건·1,196점을 무료 개방 [확인: https://m.boannews.com/html/detail.html?idx=76089]. 공공데이터포털에는 국가유산청 3D 모델링(OBJ) 항목이 있음(예: 불국사 다보탑) [확인]. 하회탈 항목은 검색에서 못 찾음. 공공누리 유형은 데이터마다 다름: 제1·제0유형은 상업 이용 가능, **제3유형은 변경 금지**라 우리 같은 후처리(외곽선, 재텍스처)에 위반 소지 → 유형 확인 필수. 3D 프린팅용 STL은 텍스처가 없고 메시 품질이 제각각일 수 있음.

기타 [미확인]:
- Fab Seoul Bukchon Hanok Environment (https://www.fab.com/listings/4c6c5012-5070-464c-bab5-a1c5b9e227fa), Hanok 41종(구 마켓플레이스, https://docs.unrealengine.com/marketplace/ja/product/hanok), ELVIS Warehouse 모듈형 한옥(https://forums.unrealengine.com/t/elvis-warehouse-korean-modular-hanok-campus-office/2738060), Abhijeet Dengale Seoul Alley 시리즈. 대부분 유료로 추정, Nanite/Lumen 대형 환경은 비추천.
- CGTrader 한옥 모델: 저폴리 PBR 약 $4~29 유료(https://www.cgtrader.com/3d-models/architectural/other/korean-traditional-architecture-module). 단품 구매는 가능하나 결제는 사용자 승인 필요.
- itch.io: 한옥/조선 무료 팩 못 찾음.

문화 주의: 소나무, 장승, 멍석, 청사초롱은 Sketchfab/Poly Haven에서 일반 소나무(Poly Haven CC0 식물)로 대체하고, 한국적 요소(초롱, 장승)는 Meshy 생성 + 사용자가 지정한 레퍼런스 이미지 사용을 권장. 청사초롱은 이미 Meshy로 만든 이력이 있음(credits.md).

---
## 4. 하회탈 보스 아트

### 4-1. 문화 정확성 / 존중 (재확인 권장 정보 포함)
- 안동 하회탈 및 병산탈은 **국보 제121호**로 알고 있음(일반 지식, 이번 검색에서 직접 확인하지 못함 → 출처 확인 후 크레딧에 기재 권장). 하회별신굿탈놀이는 중요무형문화재, 하회마을은 2010년 유네스코 세계유산.
- 대표 인물: 양반(귀족, 웃는 얼굴·턱 분리형), 선비, 부네(젊은 여인), 이매(바보·턱 없는 얼굴, 모양이 가장 독특), 초랭이, 각시, 중, 백정, 할미. 보스 소재로는 **양반(웃음)**, **이매(턱 없음, 비대칭)**, **부네(미소)** 가 시각적으로 구별이 쉬움.
- 존중하는 사용: 탈의 이름과 출처를 크레딧/설명에 명시, 풍자·해학이 원래 취지(양반 풍자)임을 반영하고 조롱/혐오 표현으로 쓰지 않기, 탈의 고유 형태(눈 위치, 턱선)를 왜곡하지 않기. 보스 설정이 "연출 감독이 가면을 쓰고 있다"처럼 탈 자체를 해치지 않으면 무난.
- 실제 탈 이미지(박물관 소장품 사진)를 AI 입력 이미지로 쓸 때는 사진의 저작권/공공누리 유형을 확인해야 함. 탈 *디자인* 자체(조선 시대)는 저작권 보호 기간이 지났으나 사진은 별개.

### 4-2. 3D 탈 모델 옵션 (모델이 필요한 경우)
- Sketchfab: CC 라이선스로 확인된 하회탈은 못 찾음. "HJ mask"가 CC BY이나 하회탈인지 불명 [미확인]: https://sketchfab.com/3d-models/hj-mask-ebfda6223f3446aaabb3b76d43791cc2
- CGTrader 유료: Hahoe Tal (https://www.cgtrader.com/3d-models/various/various-models/hahoe-tal-korean-traditional-mask), Korean Hahoetal Mask (https://www.cgtrader.com/3d-models/character/clothing/korean-hahoetal-mask, 약 $4 FBX 보도), 저폴리 로열티프리 버전도 있음. 결제는 사용자 승인 필요.
- 이 프로젝트는 2D 도룡 스타일이므로 3D 탈은 *참고용*으로 충분하며, 굳이 3D가 필요 없을 수 있음.

### 4-3. 2D 낙서풍 보스 스프라이트 — 생성형 AI 경로 비교
조사 결과 (대부분 벤더 블로그 / 일부 커뮤니티 요약. Reddit 원문 접근은 못 했음 → 증언 수준은 낮음):
- 공통 합의: **프레임 간 일관성이 가장 어려움.** 비율, 팔레트, 선 굵기가 흔들린다. 한 장의 "앵커 프레임" 기준으로 편집 모델에 포즈별로 요청하거나, 파츠 분리 방식(머리/탈, 손 2개, 효과)이 더 안정적이라는 의견이 많다(출처: https://abratabia.com/ai-game-art/ai-sprite-sheets.php, https://www.spritecook.ai/blog/animating-sprite-sheets-tips-for-consistency, 커뮤니티 요약에서 Nano Banana 2가 GPT Image 1.5보다 시트 일관성이 낫다는 *일화*).
- **Meshy**: 웹앱 무료 플랜 산출물은 CC BY 4.0 + 출처표시, 유료는 상업 권리 포함 [확인: https://docs.meshy.ai/en/webapp/pricing]. **API 쪽 text-to-image** 모델이 있음: nano-banana 3크레딧, nano-banana-2 6, nano-banana-pro 9, gpt-image-2 9 [확인: https://docs.meshy.ai/en/api/pricing]. 웹앱의 text-to-image 크레딧 비용은 확인 못 함. 즉 *이미 가진 Meshy 크레딧으로 탈 이미지를 생성할 가능성*이 있으나, API 키 발급 가능 여부는 사용자 계정에서 확인 필요.
- **Scenario.gg**: 스프라이트시트 생성 가이드가 있음(Nano Banana, Seedance, Pixverse 모델 사용, 캐릭터 커스텀 모델 학습으로 일관성 확보) [벤더 주장: https://help.scenario.com/en/articles/create-spritesheets-with-scenario]. 신규 계정/결제 필요, 학습형이라 잼 일정(11/16)에 빠듯함.
- **PixelLab / Retro Diffusion**: 픽셀아트 전용. 본 프로젝트는 잉크선 낙서 스타일이므로 **부적합**(픽셀화되면 종이/잉크 룩과 충돌).
- **Leonardo / SDXL / Flux (로컬 or API)**: 일반 이미지 생성은 가능하지만 시트 일관성은 LoRA 학습이나 레퍼런스 고정 기능이 필요. 로컬 GPU 확인 필요(desktop-env 메모 참조). 잼 일정상 학습형은 비추천.
- Tripo / Rodin(Hyper3D) / Luma: 주로 3D 생성. 낙서 2D 시트 용도로는 부적합. 단 이미지→3D로 탈 메시를 만들 때는 Meshy와 유사한 대안.

### 4-4. 권장 경로 (보스 = 파츠 분리형 2D)
핵심 아이디어: 시트 프레임 일관성 문제를 **피한다.** 보스는 어차피 "큰 얼굴 + 손 두 개 + 공격 스프라이트"이므로, 한 번에 시트를 뽑지 말고 **파츠별 단일 이미지**로 만들고 엔진에서 리깅/Flipbook 없이 트랜스폼 애니메이션(이미 보스 파츠 방식: design.md의 "보스 파츠" 항목과 일치).
1. 이미지 생성 모델(Nano Banana / GPT Image 계열)에 프롬프트: "하회탈 양반 mask, hand-drawn black ink doodle on white, thick uneven outline, flat, no shading, isolated on plain background" 로 **정면 얼굴 1장**.
2. 같은 이미지를 레퍼런스로 "left hand open", "right hand fist", "pointing finger", "slam hand" 등 **손 4~6종** 생성 (같은 세션/레퍼런스 고정).
3. 배경 제거(rembg 등 로컬 무료 도구, 계정 불필요) → 투명 PNG → 이미 있는 잉크/종이 PP와 맞춤.
4. 필요하면 사용자 검수 후 선 굵기/색 통일.
5. 이 경로는 AI 도구 목록(대회 요구)에 모델명을 기재해야 함.

대안 경로: Meshy 이미지→3D로 탈 메시를 얻어 외곽선 PP로 렌더 (3D 탈이 이미 있는 Stage 2 연출과 일치, 하지만 낙서 손 2개는 여전히 2D 필요).

---
## 5. 라이선스 / 잼 제출 메모
- CC0 (Kenney, Poly Haven, ambientCG): 표기 불필요, 그래도 credits.md에 기재 권장.
- CC BY (KCISA가 CC BY인 경우, Meshy 무료 산출물): 출처표시 필수. 상업 이용 가능.
- 공공누리 제1유형: 출처표시, 상업 이용·변경 가능. 제3유형: 변경 금지(우리 용도엔 위험). 제4유형: 비상업.
- Fab 표준 라이선스: 게임 포함 가능, 에셋 재배포 금지. Unreal 전용은 UE 내에서만.
- AI 도구는 대회 규정상 사용 목록에 반드시 기재 (Meshy 외 신규 도구 추가 시 같이 기재).
- 사용 전 확인 필요: Sketchfab 모델의 "NoAI" 태그가 있는 모델은 AI 입력용으로 쓰지 말 것.

---
## 6. 최종 권고 (우선순위)
**지금 바로(무료·승인 불필요)**
1. Kenney Furniture Kit(Stage 0) 다운로드 후 시험 — 사용자가 "다운로드 금지"를 풀어주면 즉시.
2. KCISA Sketchfab 모델 페이지에서 라이선스 확인(대문, 초가, 용고, 장안문) — 읽기만 하면 됨.
3. 국가유산포털/공공데이터포털에서 "하회탈" 검색 + 이용조건 확인(읽기만).
4. 보스 파츠 프롬프트 초안 준비.

**사용자 승인 필요**
- Fab 로그인 후 월간 무료/가격 확인, Deog-iz 팩 구매 여부(Stage 2 가장 유력).
- Meshy API 키 또는 웹앱에서 text-to-image 사용 가능 여부 확인(기존 계정, 신규 결제 없음). 이미지 생성이 막히면 다른 이미지 생성 서비스(새 계정) 필요.
- CGTrader 유료 탈/한옥($4~29 선).

**비추천**: 풀 환경 구매(Nanite·Lumen 대형 팩), 픽셀 전용 도구, 학습형 서비스(Scenario 커스텀 학습)는 일정상 무리.

---
## 7. 실제 확보 결과 (2026-11-13 오후)

### 크레딧
시작 잔액 1040 → 종료 710, **총 330 크레딧 사용** (상한 500). 로그: RawAssets/Meshy/_spend_log.txt
- text-to-image 10장 × 3 = 30 (하회탈 시안, 이후 코디네이터 지시로 이미지 작업 중단 — 파일만 보관, 투명화·컨택트시트 미실시)
- text-to-3D preview 15건 × 20 = 300 (13종 + 재시도 2)
- 주의: 무료/현 플랜은 **동시 대기 작업 10개 제한**(HTTP 429 NoMorePendingTasks) → 10개씩 나눠 제출.
- API 확인: text-to-image `POST /openapi/v1/text-to-image` (nano-banana 3, nano-banana-2-lite 3, nano-banana-2 6, gpt-image 9 크레딧), image-to-image `POST /openapi/v1/image-to-image` (reference_image_urls에 data URI 가능, 또는 input_task_id). 출처 docs.meshy.ai/en/api/text-to-image, /image-to-image, /pricing.

### 무료 다운로드 (CC0, 계정 불필요)
| Stage | 에셋 | 경로 | 라이선스 |
|---|---|---|---|
| 0 | Kenney Furniture Kit: 책상(desk, deskCorner), 의자(chair, chairDesk, chairCushion), 소파, 책장, 코트랙(coatRack, coatRackStanding), 램프, TV(vintage), 라디오, 커피머신, 골판지 상자, 휴지통, 화분, 러그 | RawAssets/External/Kenney/furniture-kit/x/Models/FBX format/ | CC0 |
| 0 | Poly Haven: metal_office_desk, SchoolChair_01, plastic_monobloc_chair_01, Sofa_01, painted_wooden_cabinet, standing_chalkboard_01, wall_clock, industrial_wall_lamp, worn_metal_rack(의상 랙 베이스 후보), Megaphone_01, vintage_video_camera | RawAssets/External/PolyHaven/<id>/ (glTF 1k + 텍스처) | CC0 |
| 1 | Poly Haven portable_searchlight(스포트라이트 소품), folding_wooden_stool; Kenney Furniture 의자/벤치 | 위와 동일 | CC0 |
| 2 | Kenney Nature Kit: tree_pine* 다수(소나무 대용), rock/stone*, fence_planks/fence_gate(나무 울타리), log/log_stack, stump, path_stone; Survival Kit: barrel, bucket, box, fence, resource-wood/stone; Holiday Kit: lantern(서양식), rocks, floor-stone | RawAssets/External/Kenney/{nature,survival,holiday}-kit/x/Models/ | CC0 |
| 2 | Poly Haven: wooden_lantern_01(동양풍 나무 등), chinese_stool, chinese_tea_table(낮은 상), painted_wooden_bench, barrel_03 | RawAssets/External/PolyHaven/<id>/ | CC0 |

- Poly Haven 폴리곤: 대부분 0.6k~8k, Megaphone(16k)·vintage_video_camera(19k)·portable_searchlight(19k)는 무거움 → 배경 소품 1~2개만.
- glTF는 Blender로 FBX 변환 필요(meshy_to_fbx.py와 같은 방식, 단 경로가 다름).
- KCISA(Sketchfab kcisameta): 24개 모두 CC BY + 다운로드 허용 표시이나 **다운로드 API가 로그인 없이 401** → 미확보. 받으려면 사용자 Sketchfab 로그인 필요(용고/Gun Drum 등 북 모델 포함 — janggu/buk 대체 가능성 있음).

### Meshy 생성 소품 (RawAssets/Meshy/<name>/SM_meshy_<name>.fbx, 원점 바닥 중앙, cm 단위 — UE에서 100배로 들어오므로 배치 스크립트 보정 필요)
| Stage | name | 높이cm | tris | 품질 메모 |
|---|---|---|---|---|
| 0 | clapperboard | 30 | 2.6k | 양호, 실루엣 명확(줄무늬는 텍스처만 — 잉크 PP에서 안 보일 수 있음) |
| 0 | directors_chair | 110 | 3.4k | 양호, 실루엣 우수 |
| 0 | costume_rack | 170 | 3.9k | 양호(코트 4벌 + 바퀴 달린 랙) |
| 0 | vanity_mirror | 90 | 3.9k | 보통 — 테이블 없이 전구 달린 판만. 벽걸이 거울로 사용 |
| 1 | theatre_seat_row | 100 | 3.8k | 양호, 3석 연결형(현대 극장 의자 느낌) |
| 1 | balcony_rail | 110 | 3.9k | 양호, 난간 동자 실루엣 좋음, 폭 257cm |
| 1 | footlight_row | 40 | 3.6k | 보통 — 후드형 풋라이트가 아니라 4개 스탠드 램프. 무대 앞 소품으로는 가능 |
| 1 | music_stand | 130 | 3.7k | 양호 |
| 2 | buk_drum | 120 | 4.0k | 보통 — 받침대 위 정면 북. 장식이 시계처럼 보이는 부분 있음 |
| 2 | hanok_gate | 350 | 3.8k | 보통 — 대문보다는 작은 기와집 형태, 지붕 면이 거칠다. 원거리 배경용 |
| 2 | jangseung_v2 | 250 | 4.2k | 양호 — 갓 모양 모자 + 웃는 얼굴 2기. 몸통 한글은 의미 없는 가짜 글자(잉크 PP로 뭉개지지 않으면 한국인에게 어색) |
| 2 | straw_mat_roll | 40 | 3.4k | 보통 — 짚단 묶음처럼 보임, 멍석 말이로도 통용 가능 |
| 2 | janggu / janggu_v2 | 45 | 4.0k | **실패** — v1은 북 2개, v2는 원통. 장구 허리 형태 안 나옴. 사용 비추천 → KCISA 또는 2D 처리 |
| 2 | jangseung_pair (v1) | 250 | 4.1k | **사용 금지** — 뿔 달린 오니형 얼굴, 장승과 다름 |

기존 lantern(청사초롱)도 Stage 2에 그대로 사용 가능.

### 하회탈 이미지 (중단됨)
RawAssets/External/meshy_images/hahoe/ 에 PNG 10장(face_a~d, hand_closedfan/openfan×2/fanpoint, chin×2). 검수·투명화·선정 안 함.
