#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PowerPanel.generated.h"

UCLASS()
class TPSPROJECT_API APowerPanel : public AActor
{
    GENERATED_BODY()
public:
    APowerPanel();
    UPROPERTY(EditInstanceOnly, BlueprintReadOnly, meta=(ClampMin="0", ClampMax="2"))
    int32 Index = 0;
    UPROPERTY(BlueprintReadOnly)
    int32 Charge = 0;
    virtual float TakeDamage(float Amount, const FDamageEvent& Event, AController* InstigatorController, AActor* Source) override;
protected:
    virtual void BeginPlay() override;
private:
    UPROPERTY()
    TArray<TObjectPtr<UStaticMeshComponent>> Cells;
};
