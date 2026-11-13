#include "FCDotWeapon.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"

AFCDotWeapon::AFCDotWeapon()
{
	PrimaryActorTick.bCanEverTick = false;
	Mesh = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Mesh"));
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetCastShadow(false);
	Mesh->SetRenderCustomDepth(true);  // excluded from the PP ink/grade pass: the player's weapon stays crisp and bright
	Mesh->SetCustomDepthStencilValue(2);  // player stencil (occlusion reveal)
	SetRootComponent(Mesh);

	Trail = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Trail"));
	Trail->SetupAttachment(Mesh);
	Trail->SetUsingAbsoluteLocation(true);
	Trail->SetUsingAbsoluteRotation(true);
	Trail->SetUsingAbsoluteScale(true);
	Trail->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Trail->SetCastShadow(false);
}

void AFCDotWeapon::SetFlash(float F)
{
	if (MID) MID->SetScalarParameterValue(TEXT("Flash"), F);
}

void AFCDotWeapon::UpdateTrail(const TArray<FVector>& Inner, const TArray<FVector>& Tip)
{
	const int32 N = FMath::Min(Inner.Num(), Tip.Num());
	if (N < 2) { Trail->ClearAllMeshSections(); return; }
	if (!Trail->GetMaterial(0))
	{
		if (UMaterialInterface* M = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/FinalCut/Materials/M_TrailVC.M_TrailVC")))
			Trail->SetMaterial(0, M);
	}
	TArray<FVector> V, Nrm; TArray<int32> T; TArray<FVector2D> UV; TArray<FLinearColor> C; TArray<FProcMeshTangent> Tan;
	for (int32 i = 0; i < N; ++i)
	{
		const float A = 0.75f * (float)i / (float)(N - 1);
		V.Add(Inner[i]); V.Add(Tip[i]);
		Nrm.Add(FVector(0, 1, 0)); Nrm.Add(FVector(0, 1, 0));
		UV.Add(FVector2D(0, 0)); UV.Add(FVector2D(1, 0));
		C.Add(FLinearColor(0.16f, 0.14f, 0.12f, A * 0.5f)); C.Add(FLinearColor(0.16f, 0.14f, 0.12f, A));
		if (i > 0)
		{
			const int32 b = (i - 1) * 2;
			T.Append({ b, b + 1, b + 2, b + 1, b + 3, b + 2 });
		}
	}
	Trail->CreateMeshSection_LinearColor(0, V, T, Nrm, UV, C, Tan, false);
}

TArray<FString> AFCDotWeapon::PresetArt(int32 I, FString& Name)
{
	switch (I)
	{
	case 0: Name = TEXT("Dagger");
		return { TEXT("..g.www."),
				 TEXT("Hggwwwww"),
				 TEXT("..g.....") };
	case 1: Name = TEXT("Longsword");
		return { TEXT("...g............"),
				 TEXT("....wwwwwwwwwwww"),
				 TEXT("Hggggwwwwwwwwwww"),
				 TEXT("...g............") };
	case 2: Name = TEXT("Hammer");
		return { TEXT(".............bbbbb"),
				 TEXT(".............bbbbb"),
				 TEXT("Hwwwwwwwwwwwwbbbbb"),
				 TEXT(".............bbbbb"),
				 TEXT(".............bbbbb") };
	default: Name = TEXT("Scythe");
		return { TEXT("...........bbbbbb."),
				 TEXT("..........bb....bb"),
				 TEXT("Hwwwwwwwwwb.......") };
	}
}

void AFCDotWeapon::BuildPreset(int32 Index)
{
	FString Name;
	TArray<FString> Rows = PresetArt(FMath::Clamp(Index, 0, PresetCount - 1), Name);
	BuildFromArt(Rows, Name);
}

// [H3] 5..10 = special parts (masses from FCProgression.cpp part table: thread 0.5, launcher 6, lead 7, feather 0.3, echo 2, booster 4)
const float AFCDotWeapon::CellMassTable[11] = { 0.f, 2.f, 3.f, 3.5f, 1.5f, 0.5f, 6.f, 7.f, 0.3f, 2.f, 4.f };

static const FLinearColor CellColor[] = { FLinearColor::Black, FLinearColor(0.88f, 0.85f, 0.78f), FLinearColor(0.55f, 0.53f, 0.50f), FLinearColor(0.12f, 0.11f, 0.10f), FLinearColor(0.95f, 0.45f, 0.12f),
	// [H3] parts: thread (cyan), launcher (dark red), lead (slate blue), feather (pale), echo (violet), booster (yellow)
	FLinearColor(0.21f, 0.88f, 0.88f), FLinearColor(0.55f, 0.08f, 0.06f), FLinearColor(0.20f, 0.24f, 0.34f), FLinearColor(0.97f, 0.96f, 0.92f), FLinearColor(0.50f, 0.30f, 0.80f), FLinearColor(0.98f, 0.80f, 0.15f) };
FLinearColor AFCDotWeapon::CellColorOf(int32 V) { return CellColor[FMath::Clamp(V, 0, 10)]; }

// [H3]
int32 AFCDotWeapon::ValOfChar(TCHAR C)
{
	switch (C)
	{
	case 'w': return 1; case 'g': case 'H': return 2; case 'b': return 3; case 'k': return 4;
	case 't': return 5; case 'l': return 6; case 'p': return 7; case 'f': return 8; case 'e': return 9; case 'r': return 10;
	default: return 0;
	}
}

TCHAR AFCDotWeapon::CharOfVal(int32 V)
{
	static const TCHAR Ch[] = { '.', 'w', 'g', 'b', 'k', 't', 'l', 'p', 'f', 'e', 'r' };
	return (V >= 0 && V <= 10) ? Ch[V] : '.';
}

void AFCDotWeapon::FloodConnect(int32 NumRows, int32 NumCols, TFunctionRef<int32(int32, int32)> Val, const FIntPoint& Start, TArray<uint8>& Reach, bool bThread)
{
	Reach.Init(0, NumRows * NumCols);
	if (Start.X < 0 || Start.Y < 0 || Start.X >= NumRows || Start.Y >= NumCols || !Val(Start.X, Start.Y)) return;
	TArray<FIntPoint> Stack; Stack.Add(Start); Reach[Start.X * NumCols + Start.Y] = 1;
	auto Try = [&](int32 r, int32 c)
	{
		if (r < 0 || c < 0 || r >= NumRows || c >= NumCols || Reach[r * NumCols + c] || !Val(r, c)) return;
		Reach[r * NumCols + c] = 1; Stack.Add(FIntPoint(r, c));
	};
	while (Stack.Num())
	{
		const FIntPoint P = Stack.Pop();
		Try(P.X + 1, P.Y); Try(P.X - 1, P.Y); Try(P.X, P.Y + 1); Try(P.X, P.Y - 1);
		if (!bThread) continue;
		const bool bT = Val(P.X, P.Y) == ThreadVal;
		for (int32 dr = -3; dr <= 3; ++dr)
			for (int32 dc = -3; dc <= 3; ++dc)
			{
				const int32 r = P.X + dr, c = P.Y + dc;
				if ((dr || dc) && r >= 0 && c >= 0 && r < NumRows && c < NumCols && (bT || Val(r, c) == ThreadVal)) Try(r, c);
			}
	}
}

bool AFCDotWeapon::ComputeProps(const TArray<FString>& Rows, FFCWeaponProps& P)
{
	P = FFCWeaponProps();
	const int32 H = FMath::Min(Rows.Num(), MaxGrid);
	auto Val = [&](int32 r, int32 c) -> int32
	{
		if (r < 0 || r >= H || c < 0 || c >= MaxGrid || !Rows[r].IsValidIndex(c)) return 0;
		return ValOfChar(Rows[r][c]);  // [H3] parts
	};
	auto CellPos = [&](int32 r, int32 c) { return FVector2D((c + 0.5f) * CellCm, (H - 1 - r + 0.5f) * CellCm); };

	FIntPoint Hd(-1, -1);
	for (int32 r = 0; r < H && Hd.X < 0; ++r)
		for (int32 c = 0; c < MaxGrid; ++c)
			if (Rows[r].IsValidIndex(c) && Rows[r][c] == 'H') { Hd = FIntPoint(r, c); break; }
	for (int32 r = 0; r < H && Hd.X < 0; ++r)
		for (int32 c = 0; c < MaxGrid; ++c)
			if (Val(r, c)) { Hd = FIntPoint(r, c); break; }
	if (Hd.X < 0) return false;
	P.Handle = Hd;
	const FVector2D HP = CellPos(Hd.X, Hd.Y);

	float TipD2 = 0.f; FVector2D Tip = FVector2D::ZeroVector;
	for (int32 r = 0; r < H; ++r)
		for (int32 c = 0; c < MaxGrid; ++c)
			if (Val(r, c)) { FVector2D d = CellPos(r, c) - HP; if (d.SizeSquared() > TipD2) { TipD2 = d.SizeSquared(); Tip = d; } }
	const float Phi = TipD2 > 0.f ? FMath::Atan2(Tip.Y, Tip.X) : 0.f;
	P.Cp = FMath::Cos(Phi); P.Sp = FMath::Sin(Phi);
	const float Cp = P.Cp, Sp = P.Sp;
	P.Reach = FMath::Sqrt(TipD2) / 100.f;

	// [H3] Thread: cells reached only through a thread link ("tethered") deal -20% (per column, by mass share).
	TArray<uint8> Strict, Threaded;
	bool bAnyThread = false;
	for (int32 r = 0; r < H && !bAnyThread; ++r) for (int32 c = 0; c < MaxGrid; ++c) if (Val(r, c) == ThreadVal) { bAnyThread = true; break; }
	if (bAnyThread)
	{
		FloodConnect(H, MaxGrid, Val, Hd, Strict, false);
		FloodConnect(H, MaxGrid, Val, Hd, Threaded, true);
	}
	TMap<int32, float> TetherMass;

	FVector2D MR = FVector2D::ZeroVector;
	TMap<int32, int32> ColVal;
	TMap<int32, FVector> Col;  // key = column index, value = (mass, m*x, m*z)
	const float S = CellCm / 100.f;
	P.CellCol.Init(INT32_MIN, H * MaxGrid);
	for (int32 r = 0; r < H; ++r)
		for (int32 c = 0; c < MaxGrid; ++c)
		{
			const int32 v = Val(r, c);
			if (!v) continue;
			const float m = CellMassTable[v];
			const FVector2D d = CellPos(r, c) - HP;
			const FVector2D p(d.X * Cp + d.Y * Sp, -d.X * Sp + d.Y * Cp);  // rotated, cm
			P.Mass += m; MR += m * p;
			P.Inertia += m * ((p.SizeSquared() / 10000.f) + S * S / 6.f);
			const int32 Key = FMath::RoundToInt(p.X / CellCm);
			Col.FindOrAdd(Key) += FVector(m, m * p.X, m * p.Y);
			{ int32& CV = ColVal.FindOrAdd(Key); if (CellMassTable[v] > CellMassTable[FMath::Clamp(CV, 0, 10)]) CV = v; }
			P.CellCol[r * MaxGrid + c] = Key;
			if (bAnyThread && Threaded[r * MaxGrid + c] && !Strict[r * MaxGrid + c] && v != ThreadVal) TetherMass.FindOrAdd(Key) += m;  // [H3]
		}
	P.COM = P.Mass > 0.f ? MR / P.Mass / 100.f : FVector2D::ZeroVector;
	Col.KeySort([](int32 A, int32 B) { return A < B; });
	for (const TPair<int32, FVector>& KV : Col)
	{
		FFCColumn C; C.Mass = KV.Value.X; C.Pos = FVector2D(KV.Value.Y, KV.Value.Z) / KV.Value.X; C.DistM = C.Pos.Size() / 100.f; C.Val = FMath::Max(1, ColVal.FindRef(KV.Key));
		if (C.Mass > 0.f) C.DmgMul = 1.f - 0.2f * FMath::Clamp(TetherMass.FindRef(KV.Key) / C.Mass, 0.f, 1.f);  // [H3]
		P.Columns.Add(C);
		P.ColKeys.Add(KV.Key);
	}
	P.bValid = true;
	return true;
}

void AFCDotWeapon::BuildFromArt(const TArray<FString>& Rows, const FString& Name)
{
	PresetName = Name;
	Art = Rows;
	Columns.Reset();
	Mesh->ClearAllMeshSections();
	const int32 H = FMath::Min(Rows.Num(), MaxGrid);
	auto Val = [&](int32 r, int32 c) -> int32
	{
		if (r < 0 || r >= H || c < 0 || c >= MaxGrid || !Rows[r].IsValidIndex(c)) return 0;
		return ValOfChar(Rows[r][c]);  // [H3] parts
	};
	auto CellPos = [&](int32 r, int32 c) { return FVector2D((c + 0.5f) * CellCm, (H - 1 - r + 0.5f) * CellCm); };

	FFCWeaponProps P;
	if (!ComputeProps(Rows, P)) return;
	const FVector2D HP = CellPos(P.Handle.X, P.Handle.Y);
	const float Cp = P.Cp, Sp = P.Sp;
	auto RotXZ = [&](const FVector& V) { return FVector(V.X * Cp + V.Z * Sp, V.Y, -V.X * Sp + V.Z * Cp); };
	Reach = P.Reach; Mass = P.Mass; Inertia = P.Inertia; COM = P.COM; Columns = P.Columns;

	// Mesh: one box per cell, faces against neighbours omitted.
	struct FFace { FVector N, U, V; int32 Dr, Dc; };
	static const FFace Faces[6] = {
		{ FVector(1, 0, 0), FVector(0, 1, 0), FVector(0, 0, 1), 0, 1 },
		{ FVector(-1, 0, 0), FVector(0, 0, 1), FVector(0, 1, 0), 0, -1 },
		{ FVector(0, 1, 0), FVector(0, 0, 1), FVector(1, 0, 0), 0, 0 },
		{ FVector(0, -1, 0), FVector(1, 0, 0), FVector(0, 0, 1), 0, 0 },
		{ FVector(0, 0, 1), FVector(1, 0, 0), FVector(0, 1, 0), -1, 0 },
		{ FVector(0, 0, -1), FVector(0, 1, 0), FVector(1, 0, 0), 1, 0 } };
	const FVector HE(CellCm * 0.5f, ThickCm * 0.5f, CellCm * 0.5f);
	TArray<FVector> Vtx, Nrm; TArray<int32> Tri; TArray<FVector2D> UV; TArray<FLinearColor> Clr; TArray<FProcMeshTangent> Tan;
	for (int32 r = 0; r < H; ++r)
		for (int32 c = 0; c < MaxGrid; ++c)
		{
			const int32 v = Val(r, c);
			if (!v) continue;
			const FVector2D d = CellPos(r, c) - HP;
			const FVector Ctr(d.X, 0.f, d.Y);
			for (const FFace& F : Faces)
			{
				if ((F.Dr || F.Dc) && Val(r + F.Dr, c + F.Dc)) continue;
				const int32 Base = Vtx.Num();
				const float SU[4] = { -1, 1, 1, -1 }, SV[4] = { -1, -1, 1, 1 };
				for (int32 k = 0; k < 4; ++k)
				{
					Vtx.Add(RotXZ(Ctr + (F.N + F.U * SU[k] + F.V * SV[k]) * HE));
					Nrm.Add(RotXZ(F.N)); UV.Add(FVector2D::ZeroVector); Clr.Add(CellColor[v]);
				}
				Tri.Append({ Base, Base + 1, Base + 2, Base, Base + 2, Base + 3 });
			}
		}
	Mesh->CreateMeshSection_LinearColor(0, Vtx, Tri, Nrm, UV, Clr, Tan, false);
	if (!MID)
	{
		UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/FinalCut/Materials/M_WeaponVC.M_WeaponVC"));
		if (!Base) { UE_LOG(LogTemp, Error, TEXT("FC: M_WeaponVC missing")); Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/EngineDebugMaterials/VertexColorMaterial")); }
		if (Base) MID = UMaterialInstanceDynamic::Create(Base, this);
	}
	if (MID) Mesh->SetMaterial(0, MID);
}

void AFCDotWeapon::SetPose(const FVector& HandleWorld, float ThetaDeg, bool bFacingRight)
{
	SetActorLocationAndRotation(HandleWorld, FQuat(FRotator(ThetaDeg, bFacingRight ? 0.f : 180.f, 0.f)));
}
