#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "TPSGameMode.generated.h"

class APowerPanel;
class AExitGate;
class ATPSAIEnemyCharacter;

enum class EShiftState : uint8 { Active, Paused, Escaped, Offline };

UCLASS()
class TPSPROJECT_API ATPSGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    ATPSGameMode();
    virtual void BeginPlay() override;
    bool IsPlaying() const { return State == EShiftState::Active; }
    void PanelOnline(APowerPanel* Panel);
    void Finish(bool Won);
    void TogglePause();
    void Retry();
    EShiftState State = EShiftState::Active;
    int32 Online = 0;
    bool IsArena() const { return Wave > 0; }
    const TArray<TWeakObjectPtr<ATPSAIEnemyCharacter>>& GetWaveEnemies() const { return WaveEnemies; }
    static constexpr int32 WaveCount = 3;
    int32 Wave = 0;
    int32 Remaining = 0;
    int32 Eliminations = 0;
    float NextWaveTime = 0;
    float StartTime = 0;
    UPROPERTY()
    TArray<TObjectPtr<APowerPanel>> Panels;
    UPROPERTY()
    TObjectPtr<AExitGate> Gate;
private:
    TArray<TWeakObjectPtr<ATPSAIEnemyCharacter>> WaveEnemies;
    void SpawnWave();
    UFUNCTION()
    void EnemyDown();
    FTimerHandle WaveTimer;
    UFUNCTION()
    void PlayerDied();
    UPROPERTY()
    TSubclassOf<class ATPSAIEnemyCharacter> RobotClass;
};
