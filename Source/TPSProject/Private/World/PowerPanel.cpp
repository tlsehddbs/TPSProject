#include "World/PowerPanel.h"
#include "Core/TPSGameMode.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "NightEffects.h"

APowerPanel::APowerPanel()
{
    auto* Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Panel"));
    SetRootComponent(Body);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    Body->SetStaticMesh(Cube.Object);
    Body->SetRelativeScale3D(FVector(.4,1.75,2.4));
    Body->SetCollisionProfileName(TEXT("BlockAll"));
}

void APowerPanel::BeginPlay()
{
    Super::BeginPlay();
    Night::Paint(CastChecked<UStaticMeshComponent>(RootComponent),Night::Steel);
    for (int32 I=0; I<3; ++I)
        Cells.Add(Night::Block(RootComponent,FVector(-53,(I-1)*26,3),FVector(4,34,100),FLinearColor(.28,.5,.65),.75));
    Night::Block(RootComponent,FVector(-53,0,38),FVector(5,150,5),Night::Cyan,2);
}

float APowerPanel::TakeDamage(float Amount, const FDamageEvent& Event, AController* InstigatorController, AActor* Source)
{
    auto* Game = GetWorld()->GetAuthGameMode<ATPSGameMode>();
    if (!Game || !Game->IsPlaying() || Amount<=0 || Charge>=Cells.Num()) return 0;
    Night::Paint(Cells[Charge],Night::Cyan,5);
    ++Charge;
    Night::Sound(this,Charge==3 ? TEXT("Restore") : TEXT("Cell"));
    if (Charge==3) Game->PanelOnline(this);
    return Amount;
}
