#include "UI/NightHUD.h"
#include "AI/TPSAIEnemyCharacter.h"
#include "CanvasItem.h"
#include "Engine/Font.h"
#include "Core/TPSGameMode.h"
#include "World/PowerPanel.h"
#include "World/ExitGate.h"
#include "Player/TPSPlayerCharacter.h"
#include "Components/TPSCombatComponent.h"
#include "Components/TPSHealthComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"

void ANightHUD::DrawHUD()
{
    Super::DrawHUD();
    auto* Game = GetWorld()->GetAuthGameMode<ATPSGameMode>();
    auto* Player = Cast<ATPSPlayerCharacter>(GetOwningPawn());
    if (!Player || !Game || !Canvas || !PlayerOwner || !Canvas->SizeX || !Canvas->SizeY) return;
    const float W = Canvas->SizeX, H = Canvas->SizeY;
    const float S = FMath::Min(W/1280.f,H/720.f);
    const float Time = GetWorld()->GetTimeSeconds();
    const float X = W*.5f, Y = H*.5f;
    const auto* Power = Player->CombatComponent;
    const FLinearColor White = FLinearColor::White;
    static const FLinearColor Orange = FLinearColor::FromSRGBColor(FColor(255, 125, 32));
    const FLinearColor Track(1,1,1,.26f);
    FSlateFontInfo Font = GEngine->GetMediumFont()->GetLegacySlateFontInfo();
    const float BaseSize = Font.Size;
    auto Text = [&](FStringView Value, float Left, float Mid, float Size, FLinearColor Color, bool Center=false)
    {
        Font.Size = FMath::Max(1, FMath::RoundToInt(BaseSize*Size*S));
        FCanvasTextStringViewItem Item(FVector2D(Left, Mid), Value, Font, Color);
        Item.bCentreX = Center;
        Item.bCentreY = true;
        // Only the glyphs cast a shadow. The scene stays visible behind every label.
        const float Offset = FMath::Max(1.f, S);
        Item.EnableShadow(FLinearColor(0,0,0,.85f), FVector2D(Offset,Offset));
        Canvas->DrawItem(Item);
    };
    auto Box = [&](float Left, float Top, float Width, float Height, FLinearColor Color)
    {
        if (Width > 0) DrawRect(Color,Left,Top,Width*S,Height*S);
    };
    auto Number = [&](int32 Value, float MidX, float MidY, float Size, FLinearColor Color)
    {
        TCHAR Digits[16];
        FCString::Snprintf(Digits, UE_ARRAY_COUNT(Digits), TEXT("%02d"), Value);
        Text(Digits, MidX, MidY, Size, Color, true);
    };

    if (!Game->IsPlaying())
    {
        const bool Paused = Game->State==EShiftState::Paused;
        const bool Won = Game->State==EShiftState::Escaped;
        const int32 Seconds = FMath::Max(0, int32(Time - Game->StartTime));
        const int32 Accuracy = Power->Shots ? FMath::RoundToInt(100.f*Power->Hits/Power->Shots) : 0;
        Text(FString::Printf(TEXT("%02d:%02d"),Seconds/60,Seconds%60), X,Y-92*S,1.4f,Orange,true);
        Text(Paused ? TEXT("일시정지") : Won ? TEXT("구역 확보") : TEXT("작전 실패"), X,Y-46*S,2.9f,White,true);
        Box(X-19*S,Y-6*S,38,3,Orange);
        Text(FString::Printf(TEXT("처치  %d      센서 명중  %d      명중률  %d%%"),Game->Eliminations,Power->CriticalHits,Accuracy),
            X,Y+31*S,1.25f,White,true);
        Text(Paused ? TEXT("[P] 계속하기      [ENTER] 다시 시작") : TEXT("[ENTER] 다시 시작"), X,Y+86*S,1.15f,White,true);
        return;
    }

    if (Game->IsArena())
    {
        Text(TEXT("WAVE"),36*S,47*S,1.25f,White);
        Number(Game->Wave,110*S,46*S,1.85f,Orange);
        Text(TEXT("/"),133*S,47*S,1.15f,White);
        Number(Game->WaveCount,157*S,47*S,1.18f,White);
        Text(TEXT("잔여"),W-205*S,47*S,1.18f,White);
        Number(Game->Remaining,W-151*S,46*S,1.55f,Orange);
        Text(TEXT("처치"),W-103*S,47*S,1.18f,White);
        Number(Game->Eliminations,W-49*S,46*S,1.55f,White);
        if (Game->NextWaveTime>Time)
            Text(FString::Printf(TEXT("다음 웨이브   %d"), FMath::CeilToInt(Game->NextWaveTime-Time)),X,H*.25f,1.5f,Orange,true);

        const FVector Origin = Player->GetActorLocation();
        const FQuat View = PlayerOwner->GetControlRotation().Quaternion();
        for (const auto& Entry : Game->GetWaveEnemies())
        {
            const auto* Enemy = Entry.Get();
            if (!Enemy || Enemy->HealthComponent->IsDead()) continue;
            const bool Warning = Enemy->IsAttacking();
            const FVector Location = Enemy->GetActorLocation();
            // Reuse the view already calculated for this HUD pass.
            const FVector At = Canvas->Project(Location + FVector(0,0,103));
            if (At.Z<=0 || At.X<15*S || At.X>W-15*S || At.Y<12*S || At.Y>H-20*S)
            {
                const FVector Delta = Location - Origin;
                if (Warning || Game->Remaining==1 || Delta.SizeSquared2D()<550*550)
                {
                    const FVector Local = View.UnrotateVector(Delta);
                    const FVector2D D = FVector2D(Local.Y, -Local.X).GetSafeNormal();
                    FVector2D P=FVector2D(X,Y)+D*(147*S);
                    for (int Sign : {-1,1})
                        DrawLine(P.X,P.Y,P.X-(D.X*10+Sign*D.Y*6)*S,P.Y-(D.Y*10-Sign*D.X*6)*S,Warning ? Orange : White,2*S);
                }
                continue;
            }
            if (Warning)
            {
                const float Size = 9*S;
                DrawLine(At.X-Size,At.Y,At.X,At.Y-Size,Orange,3*S);
                DrawLine(At.X+Size,At.Y,At.X,At.Y-Size,Orange,3*S);
                if (Enemy->IsRanged() && FVector::DistSquared(Enemy->LockedPosition,Origin)<75*75)
                    DrawLine(At.X,At.Y+4*S,At.X,At.Y+11*S,Orange,3*S);
            }
            const float Health = Enemy->HealthComponent->GetHealthPercent();
            if (Health<1.f)
            {
                Box(At.X-19*S,At.Y+15*S,38,3,Track);
                Box(At.X-19*S,At.Y+15*S,38*Health,3,Orange);
            }
        }
    }
    else
    {
        const bool Open = Game->Gate && Game->Online==Game->Panels.Num();
        Text(Open ? TEXT("탈출구로 이동") : FString::Printf(TEXT("전원 복구   %d / %d"),Game->Online,Game->Panels.Num()),36*S,47*S,1.2f,White);
        for (const auto& Panel : Game->Panels)
        {
            if (!IsValid(Panel) || Panel->Charge>=3) continue;
            const FVector At = Canvas->Project(Panel->GetActorLocation()+FVector(0,0,165));
            if (At.Z>0)
                Text(FString::Printf(TEXT("%c   %d/3"),'A'+Panel->Index,Panel->Charge),At.X,At.Y,1.2f,White,true);
        }
        if (Open)
        {
            const FVector At = Canvas->Project(Game->Gate->GetActorLocation()+FVector(0,0,300));
            if (At.Z>0)
                Text(TEXT("EXIT"),At.X,At.Y,1.2f,Orange,true);
        }
    }

    const float HP = FMath::Clamp(Player->HealthComponent->GetHealthPercent(),0.f,1.f);
    const FLinearColor HealthColor = HP<=.25f ? Orange : White;
    const float Baseline = H-60*S;
    Box(36*S,Baseline-2*S,16,4,Orange);
    Box(42*S,Baseline-8*S,4,16,Orange);
    Number(FMath::RoundToInt(Player->HealthComponent->CurrentHealth),96*S,Baseline,2.2f,HealthColor);
    Box(36*S,H-34*S,148,4,Track);
    Box(36*S,H-34*S,148*HP,4,HealthColor);

    const bool Charging = Power->IsCharging();
    const bool Low = Power->Energy<=4;
    Number(Power->Energy,W-155*S,Baseline-2*S,2.65f,Low ? Orange : White);
    if (Charging || !Power->Energy)
        Text(Charging ? TEXT("충전 중") : TEXT("[R] 충전"),W-77*S,Baseline,1.18f,Orange,true);
    else
    {
        Text(TEXT("/"),W-119*S,Baseline,1.4f,Orange);
        Number(Power->Capacity,W-88*S,Baseline,1.4f,White);
        Text(TEXT("AUTO"),W-64*S,Baseline, .85f,White);
    }
    const float Fill = Charging ? Power->RechargeProgress() : float(Power->Energy)/Power->Capacity;
    Box(W-184*S,H-34*S,148,4,Track);
    Box(W-184*S,H-34*S,148*Fill,4,Charging || Low ? Orange : White);

    if (Time-Player->LastDamageTime<.34f)
    {
        DrawRect(Orange,0,0,W,2*S);
        DrawRect(Orange,0,H-2*S,W,2*S);
        DrawRect(Orange,0,0,2*S,H);
        DrawRect(Orange,W-2*S,0,2*S,H);
    }
    const float Gap = (Player->bAiming ? 3.f : 6.f) + Power->GetSpread()*(Player->bAiming ? 22.f : 13.f);
    Box(X-1.5f*S,Y-1.5f*S,3,3,Orange);
    for (int Sign : {-1,1})
    {
        DrawLine(X+Sign*Gap*S,Y,X+Sign*(Gap+7)*S,Y,White,1.7f*S);
        DrawLine(X,Y+Sign*Gap*S,X,Y+Sign*(Gap+7)*S,White,1.7f*S);
        if (Time-Power->LastHitTime<.16f)
            for (int J : {-1,1})
                DrawLine(X+Sign*6*S,Y+J*6*S,X+Sign*14*S,Y+J*14*S,Power->bWeakHit ? Orange : White,2.5f*S);
    }
    if (Time-Power->LastKillTime<.65f)
        Text(Power->bWeakHit ? TEXT("센서 파괴") : TEXT("처치"),X,Y+47*S,1.2f,Orange,true);
}
