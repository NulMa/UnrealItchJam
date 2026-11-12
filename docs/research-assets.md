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
