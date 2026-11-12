# 에셋·Meshy 조사 (11/13, 에이전트 B2/B3 — 웹 확인 없이 기억 기반, 사용 전 URL·라이선스 검증 필수)

## BGM
- incompetech (CC-BY 4.0, 크레딧 필요): 보드빌·서커스 — "Merry Go", "Monkeys Spinning Monkeys", "Sneaky Snitch"(마술사), "Run Amok", Ragtime 필터.
- Pixabay Music (Pixabay 라이선스: 상업 OK, 표기 불필요, 단독 재배포 금지, 일부 Content ID 주의).
- 공유마당 gongu.copyright.or.kr (공공누리 1유형/CC0만), 국립국악원·data.go.kr 국악 음원(유형 확인), Wikimedia Commons Category:Gugak.
- FMA·OpenGameArt: CC0/CC-BY만(NC·ND·GPL 제외).
- 실험안: CC0 장단(굿거리·자진모리) 루프 + 보드빌 베이스 레이어.
## SFX
- Freesound CC0 필터: snare drum roll, cymbal crash, applause, crowd gasp, magic sparkle, card shuffle, curtain swoosh, slide whistle, theatre bell; kkwaenggwari, janggu, korean gong, taepyeongso, samulnori(희소).
- Sonniss GDC 번들(로열티프리, 원본 재배포 금지), Pixabay SFX, Zapsplat(무료=표기). BBC SFX는 상업 불가 → 제외.
## VFX/UI/폰트
- Kenney Particle Pack(CC0), OpenGameArt 연기 시트, ambientCG/Poly Haven 잉크·브러시(CC0).
- 폰트(OFL): Rye/Sancreek/Cinzel Decorative(보드빌), Special Elite(타자), 한글 Nanum Brush Script·East Sea Dokdo·Song Myung·Gowun Batang.
## Meshy
- text-to-3d v2(preview→refine), image-to-3d, multi-image-to-3d(탈은 정면·측면 레퍼런스), remesh, retexture. 스타일은 프롬프트로(art_style enum 기대 금지), 공통 스타일 접두어 고정.
- 정점색 미지원 → Blender에서 base color를 정점색으로 베이크(3~5색 양자화) 후 FBX → UE 툰 머티리얼.
- 쉬운 소품: 실크햇, 마술 상자, 지팡이, 트렁크, 토끼, 장구(형태 묘사 필수), 꽹과리, 초롱. 카드 부채·얇은 것은 직접 모델링.

## Meshy 실측 (F4, 11/13, API 호출로 검증)
- 검증된 API: `GET api.meshy.ai/openapi/v1/balance`(무료), `POST /openapi/v2/text-to-3d` body `{mode:"preview", prompt(<=800자), ai_model:"latest"(=Meshy 7.1), should_remesh:true, target_polycount:4000, target_formats:["glb","fbx"]}` -> `{result: task_id}`; `GET /openapi/v2/text-to-3d/{id}` -> status PENDING/IN_PROGRESS/SUCCEEDED/FAILED, `model_urls.{glb,fbx,...}` (서명 URL은 저장 안 함). Bearer 인증. 스크립트: `Game/FinalCut/Tools/meshy_gen.py`(키는 .env에서 런타임 읽음), 변환: `Tools/meshy_to_fbx.py` (Blender 5.3 headless, 바닥 중앙 원점, Z-up/-Y fwd, cm 스케일).
- 비용/시간: preview 20 크레딧 x3 = 60 (잔액 1100 -> 1040). 3개 동시 제출, 약 45~56초에 완료. 재시도 없음.
- 결과(preview, 무텍스처 메시, 약 4k tri): tophat 4007 tri 25cm 높이 / trunk 3675 tri 66x49x60cm / lantern 4122 tri (70cm로 스케일).
- 품질: trunk 양호(끈, 손잡이, 열린 뚜껑 반영) — 실루엣 소품으로 바로 사용 가능. tophat 형태는 좋으나 밴드의 카드가 거의 안 보임(작은 플랩) — 카드는 별도 2D/메시로 추가 권장. lantern은 초롱 몸체는 그럴듯하나 요청한 나무 장대가 없고 술/매듭만 있음 — 장대는 직접 추가(기둥 메시)하거나 프롬프트 수정 재생성 필요. 면이 약간 울퉁불퉁(플랫 셰이딩에서 faceted)하지만 툰/잉크 실루엣에는 무방.
- 라이선스(공식 약관 페이지는 직접 확인 못 함, help.meshy.ai/공식 가격 페이지 검색 요약 기준, 제출 전 재확인 필수): 무료 플랜 산출물은 CC BY 4.0(상업 사용 가능, Meshy 크레딧 표기 필요, 예: "Model created with Meshy - CC BY 4.0"), 유료 플랜은 비공개/상업 이용 자유·표기 불필요. 현재 계정 플랜 확인 후 해당 조항 적용. 잼 제출 시 AI 도구 목록에 "Meshy (text-to-3D)" 기재.
