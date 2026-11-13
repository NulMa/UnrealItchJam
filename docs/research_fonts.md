# 폰트 리서치 (DIRECTOR'S CUT)

현재: Gochi Hand(타이틀) / Patrick Hand(본문) / Silkscreen(HUD). 사용자 불만족.

## 조사 한계 (솔직히)
- 웹 검색 결과: Cuphead/Hollow Knight/Hades/Don't Starve의 인게임 UI 폰트는 공식 확인된 출처가 없고 대부분 SEO성 글. 확인된 건 Inscryption이 Marksman 계열(유료, itch.io 포스트의 비공식 증언) 정도. 따라서 "그 게임들이 쓴 폰트를 그대로" 접근은 불가 -> 분위기 기준으로 무료 대체재를 골랐음.
- 환경에서 렌더 스크린샷을 만들거나 볼 수 없었음. 아래 "화면 묘사"는 글자 형태에 대한 서술이며 실제 렌더 확인이 아님. 채택 전 UE에서 Slate 테스트 필수.
- 참고 소스: https://madegooddesigns.com/hollow-knight-font/ , https://itch.io/post/5758519 , https://www.creativebloq.com/3d/video-game-design/game-font-library-where-have-you-been-all-my-life (Game Font Library, 추가 조사 권장)

## 공통 진단
Gochi Hand/Patrick Hand는 둘 다 "둥근 마커 낙서" 계열이라 위계가 없고 잉크+옛종이+극장 느낌(빈티지 영화)이 안 난다. Silkscreen은 대문자 위주라 작은 숫자/소문자 가독성이 약함. 해결: 타이틀은 두꺼운 개성 서체, 본문은 타자기/단정한 손글씨, HUD 숫자는 가독성 우선 픽셀, 한글은 별도 폰트 폴백.

## 한글 폰트 평가 (모두 OFL, Google Fonts)
| 폰트 | 느낌 | 용도 판단 |
|---|---|---|
| Gaegu | 얇은 손글씨, 읽기 쉬움, 라틴 포함 | 본문 한글 1순위 (Patrick Hand 대체 가능) |
| Gowun Dodum | 단정한 고딕 | 작은 UI/대사, 안전한 선택 |
| Black Han Sans | 굵은 포스터 고딕 | 탈춤 스테이지 타이틀/CUT! 스탬프 |
| Do Hyeon | 굵은 둥근 간판체 | HUD 한글 라벨, 타이틀 대안 |
| Nanum Pen/Brush Script, Gamja Flower, Hi Melody, Jua, East Sea Dokdo | 붓/손글씨/귀여움 | 미다운로드. East Sea Dokdo(거친 붓)는 탈춤 연출 부제 후보. Jua/Gamja는 너무 귀여워 톤 불일치 가능 |
주의: 한글 폰트는 파일이 큼(Gaegu 3MB, Gowun 7MB). UE에서 서브셋/Composite Font 권장.

## 후보 페어링

### 페어링 A (추천): "잉크 포스터 + 대본"
- 타이틀: **Londrina Solid** (OFL) https://fonts.google.com/specimen/Londrina+Solid  - 굵고 손으로 그린 듯한 대문자, 잉크 낙서와 결이 맞고 "SCENE 1 · TAKE 3"/"CUT!"에 힘이 있음. 화면: 두꺼운 획, 살짝 불규칙한 모서리, 스탬프 같은 인상.
- 본문/튜토리얼 대본: **Courier Prime** Regular/Bold (OFL) https://fonts.google.com/specimen/Courier+Prime  - 시나리오 업계 표준 타자기체(스크립트 시트에 딱). 화면: 고정폭, 종이에 찍힌 듯.
- HUD 숫자: **Pixelify Sans** (OFL, 가변 weight) https://fonts.google.com/specimen/Pixelify+Sans  - 소문자/숫자 구분 명확, 픽셀 히어로와 일치. Silkscreen보다 작은 크기에서 읽기 쉬움.
- 한글: **Gaegu** Regular/Bold (본문/대사) + **Black Han Sans** (스테이지2 타이틀) https://fonts.google.com/specimen/Gaegu , https://fonts.google.com/specimen/Black+Han+Sans
- 장점: 위계 뚜렷, 전부 OFL. 단점: Courier Prime 본문은 길면 딱딱 -> 짧은 문장 위주.

### 페어링 B: "빈티지 영화관"
- 타이틀: Special Elite (타자기 스탬프, Apache 2.0, 상용 가능) https://fonts.google.com/specimen/Special+Elite  ※ 지저분한 잉크 번짐 텍스처가 내장된 글자체. 큰 타이틀에 좋고 작은 크기엔 비추.
- 본문: Courier Prime, HUD: VT323 (OFL, 밝은 CRT 느낌, 숫자 가독성 보통) https://fonts.google.com/specimen/VT323
- 한글: Gowun Dodum (+ 타이틀 한글은 Black Han Sans)
- 장점: 가장 "문서/영화 제작실" 분위기. 단점: 전부 타자기라 단조, 타이틀 한글 매칭 약함.

### 페어링 C: "굵은 간판 + 한글 통일"
- 타이틀: Do Hyeon (라틴+한글 한 폰트로 통일) https://fonts.google.com/specimen/Do+Hyeon
- 본문: Gowun Dodum, HUD: Pixelify Sans, 한글 부제: East Sea Dokdo(선택)
- 장점: 한/영 시각 일관, 한 가족으로 관리 쉬움. 단점: 영화 빈티지 개성은 가장 약함.

## 추천 결론
A 채택 후 UE에서 TitleCard/HUD/튜토리얼 3화면을 실제로 렌더해 비교. 타이틀 대안 후보(미다운로드, 시도 가치): Bungee/Rubik Dirt/Fredericka the Great/Limelight.

## 다운로드 위치
C:\Dev\UnrealItchJam\RawAssets\Fonts\candidates\
LondrinaSolid-Regular.ttf, CourierPrime-Regular/Bold.ttf, PixelifySans[wght].ttf, Gaegu-Regular/Bold.ttf, BlackHanSans-Regular.ttf (A), + SpecialElite-Regular.ttf, VT323-Regular.ttf (B), GowunDodum-Regular.ttf, DoHyeon-Regular.ttf (C).
라이선스: OFL_*.txt (폰트별), Special Elite는 LICENSE_specialelite.txt (Apache 2.0). OFL: 상용 사용/임베드 가능, 폰트 자체 단독 판매 금지, 개작 시 Reserved Name 주의.
