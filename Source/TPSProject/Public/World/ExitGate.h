#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ExitGate.generated.h"

UCLASS()
class TPSPROJECT_API AExitGate : public AActor
{
    GENERATED_BODY()
public:
    AExitGate();
    void Restore(int32 Index, FVector PanelLocation, bool AllOnline);
    virtual void Tick(float Delta) override;
protected:
    virtual void BeginPlay() override;
private:
    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UStaticMeshComponent> Door;
    UPROPERTY()
    TArray<TObjectPtr<UStaticMeshComponent>> Lamps;
};
