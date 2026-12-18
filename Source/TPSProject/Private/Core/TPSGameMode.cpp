#include "Core/TPSGameMode.h"
#include "Player/TPSPlayerCharacter.h"
#include "Components/TPSHealthComponent.h"
#include "AI/TPSAIEnemyCharacter.h"
#include "World/PowerPanel.h"
#include "World/ExitGate.h"
#include "UI/NightHUD.h"
#include "Kismet/GameplayStatics.h"
#include "EngineUtils.h"
#include "NightEffects.h"
#include "NavigationSystem.h"
#include "TimerManager.h"

ATPSGameMode::ATPSGameMode()
{
    DefaultPawnClass = ATPSPlayerCharacter::StaticClass();
    HUDClass = ANightHUD::StaticClass();
    static ConstructorHelpers::FClassFinder<ATPSAIEnemyCharacter> Robot(TEXT("/Game/TPS/Blueprints/BP_TPSEnemy"));
    RobotClass = Robot.Class;
}

void ATPSGameMode::BeginPlay()
{
    Super::BeginPlay();
    StartTime = GetWorld()->GetTimeSeconds();
    if (auto* Player = Cast<ATPSPlayerCharacter>(UGameplayStatics::GetPlayerPawn(this,0)))
        Player->HealthComponent->OnDeath.AddDynamic(this,&ThisClass::PlayerDied);
    for (TActorIterator<APowerPanel> It(GetWorld()); It; ++It) Panels.Add(*It);
    Gate = Cast<AExitGate>(UGameplayStatics::GetActorOfClass(this,AExitGate::StaticClass()));
    // The service hall uses runtime navigation, including the zones behind the shutter.
    const bool Arena = UGameplayStatics::GetCurrentLevelName(this)==TEXT("L_Bay07");
    if (Gate || Arena)
    {
        if (auto* Nav = UNavigationSystemV1::GetCurrent(GetWorld()))
            Nav->AddDirtyArea(Nav->GetNavigableWorldBounds(), ENavigationDirtyFlag::All, TEXT("NightShiftStart"));
    }
    if (Arena) SpawnWave();
}

void ATPSGameMode::SpawnWave()
{
    if (!IsPlaying() || !RobotClass) return;
    ++Wave;
    WaveEnemies.Reset(Wave + 2);
    NextWaveTime = 0;
    const APawn* Player = UGameplayStatics::GetPlayerPawn(this,0);
    const FVector Origin = Player ? Player->GetActorLocation() : FVector::ZeroVector;
    // Clear lanes between the low crates and the centre aisle.
    const FVector Lanes[] = {
        {1410,68,100},{1190,-805,100},{1560,660,100},{2080,-1080,100},
        {1900,1130,100},{-480,860,100},{-530,-810,100},{-595,45,100}
    };
    FActorSpawnParameters Params;
    Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButDontSpawnIfColliding;
    for (int32 I=0; I<UE_ARRAY_COUNT(Lanes) && Remaining<Wave+2; ++I)
    {
        const FVector Location = Lanes[(I+2*(Wave-1))%UE_ARRAY_COUNT(Lanes)];
        if (FVector::Dist2D(Origin,Location)<560) continue;
        FRotator Facing = (Origin-Location).Rotation();
        Facing.Pitch = 0;
        auto* Enemy=GetWorld()->SpawnActor<ATPSAIEnemyCharacter>(RobotClass,Location,Facing,Params);
        if (!Enemy) continue;
        Enemy->ConfigureWave(Remaining%2==0,Wave);
        WaveEnemies.Add(Enemy);
        Enemy->HealthComponent->OnDeath.AddDynamic(this,&ThisClass::EnemyDown);
        ++Remaining;
    }
    UE_LOG(LogTemp,Display,TEXT("Bay 07 wave %d: %d active"),Wave,Remaining);
    if (!Remaining) Finish(false);
}

void ATPSGameMode::EnemyDown()
{
    if (!IsPlaying() || Remaining<=0) return;
    ++Eliminations;
    if (--Remaining>0) return;
    if (Wave==WaveCount)
    {
        Finish(true);
        return;
    }
    NextWaveTime = GetWorld()->GetTimeSeconds()+2.5f;
    GetWorldTimerManager().SetTimer(WaveTimer,this,&ThisClass::SpawnWave,2.5f,false);
}

void ATPSGameMode::PanelOnline(APowerPanel* Panel)
{
    if (!IsPlaying() || !Panels.Contains(Panel) || !Gate) return;
    ++Online;
    Gate->Restore(Panel->Index,Panel->GetActorLocation(),Online==Panels.Num());
    if (Online==Panels.Num()) return;

    FActorSpawnParameters Params;
    Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
    for (int Side : {-1,1})
    {
        const FVector Spawn(Online==1 ? 1280 : 0, Side*610, 100);
        GetWorld()->SpawnActor<ATPSAIEnemyCharacter>(RobotClass,Spawn,FRotator::ZeroRotator,Params);
    }
}

void ATPSGameMode::PlayerDied()
{
    Finish(false);
}

void ATPSGameMode::Finish(bool Won)
{
    if (!IsPlaying()) return;
    if (Won && (IsArena() ? Wave!=WaveCount || Remaining>0 : !Gate || Online!=Panels.Num())) return;
    State = Won ? EShiftState::Escaped : EShiftState::Offline;
    UE_LOG(LogTemp,Display,TEXT("Night Shift %s, %d eliminations"),Won ? TEXT("cleared") : TEXT("offline"),Eliminations);
    Night::Sound(this,Won ? TEXT("Escape") : TEXT("Offline"));
    UGameplayStatics::SetGamePaused(this,true);
}

void ATPSGameMode::TogglePause()
{
    if (State!=EShiftState::Active && State!=EShiftState::Paused) return;
    const bool Pause = IsPlaying();
    if (UGameplayStatics::SetGamePaused(this,Pause))
        State = Pause ? EShiftState::Paused : EShiftState::Active;
}

void ATPSGameMode::Retry()
{
    if (IsPlaying()) return;
    UGameplayStatics::SetGamePaused(this,false);
    UGameplayStatics::OpenLevel(this,FName(*UGameplayStatics::GetCurrentLevelName(this)));
}
