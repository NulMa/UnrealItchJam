# 대기 중 수정 (UI 에이전트 작업 후 바로 적용)

1. 스텐실: UFCSpriteComponent 생성 시 SetRenderCustomDepth(true) + SetCustomDepthStencilValue(1). 도트 무기 메시도 동일(외곽선 제외). PP_InkOutline은 스텐실 25>0.5 주변을 건너뜀(완료), r.CustomDepth=3(완료).
2. 1회 재생 스프라이트: M_SpriteFlipbook에 Loop(1=반복, 0=1회 후 마지막 프레임 유지)·StartTime 파라미터 추가(완료). UFCSpriteComponent에 PlayOnce(Tex, Frames, FPS) → Loop=0, StartTime=GetWorld()->GetTimeSeconds(), SetSprite는 Loop=1.
3. Nekormancer 사망: Nekormancer_Dead = 5프레임(1280×256, 프레임 256), 1회 재생 FPS 6, 마지막 프레임 후 0.4초 뒤 몸체·손·미끼 숨김. 손·미끼도 사망 시 페이드/숨김.
4. 연필 공격 스프라이트(Pencilius_Attack_1, 3프레임)도 PlayOnce로 스트라이크 시작에 맞춰 재생.
5. 원근(명도): M_SpriteFlipbook에 InkColor 파라미터 있음. UFCSpriteComponent::SetInkColor(FLinearColor) 추가. Nekormancer 본체 = 옅은 흑연(0.30,0.27,0.23), 손·미끼·줄 = 진한 잉크(0.05,0.045,0.04), 고양이 = 진한 잉크, 연필 = 진한 잉크. 깊이에 따라 자동으로: 기준 Y에서 뒤로 갈수록(카메라에서 멀수록) 밝게 하는 헬퍼(DepthInk(Y))를 두고 보스 파츠에 적용.
6. 검은 배경판(FCGameMode의 BG 액터) 제거 — 종이 컨셉에선 PP가 빈 영역을 종이로 처리.
7. 도트 무기는 스텐실 제외(외곽선 받음). 흰 도트가 종이에 묻히지 않게 흰색 0.95 → 0.88 크림, 외곽선으로 구분.
