# LESSONS

잼 진행 중 얻은 노하우. 날짜와 함께 한 줄씩 쌓는다. 잼 후 00_ProjectSettings로 이관하고, Glass Box 개발 로그 재료로도 쓴다.

- 11/12 UE 5.9 Preview 첫 실행: MCP 서버는 에디터 실행 후 약 80초 뒤 8000번 포트에서 응답. 노트북(Iris Xe)은 셰이더 컴파일이 길다.
- 11/12 Tripo 잼 크레딧은 Studio(웹) 전용이고 API는 별도 종량제. Meshy Pro는 웹과 API가 크레딧을 공유한다.
- 11/12 데스크톱 VS 2022가 17.1(MSVC 14.31)로 오래돼 있었다. UE 5.9 전에 `setup.exe update --passive`로 17.14 업데이트. 새 PC는 VS 버전부터 확인.
- 11/12 UE 5.9 MCP: TopDown 템플릿 복사로 프로젝트 생성(공유 팩 LevelPrototyping·Characters는 Content/<마운트명>/에 넣어야 함). 에디터 실행 후 약 60초 뒤 8000 포트 응답(HTTP 405 = 정상). 세션 시작 때 에디터가 꺼져 있으면 /mcp로 재연결 필요.
