# 대기 중 수정 (UI 에이전트 작업 후 바로 적용)

1. 스텐실: UFCSpriteComponent 생성 시 SetRenderCustomDepth(true) + SetCustomDepthStencilValue(1). 도트 무기 메시도 동일(외곽선 제외). PP_InkOutline은 스텐실 25>0.5 주변을 건너뜀(완료), r.CustomDepth=3(완료).
2. 1회 재생 스프라이트: M_SpriteFlipbook에 Loop(1=반복, 0=1회 후 마지막 프레임 유지)·StartTime 파라미터 추가(완료). UFCSpriteComponent에 PlayOnce(Tex, Frames, FPS) → Loop=0, StartTime=GetWorld()->GetTimeSeconds(), SetSprite는 Loop=1.
3. Nekormancer 사망: Nekormancer_Dead = 5프레임(1280×256, 프레임 256), 1회 재생 FPS 6, 마지막 프레임 후 0.4초 뒤 몸체·손·미끼 숨김. 손·미끼도 사망 시 페이드/숨김.
4. 연필 공격 스프라이트(Pencilius_Attack_1, 3프레임)도 PlayOnce로 스트라이크 시작에 맞춰 재생.
