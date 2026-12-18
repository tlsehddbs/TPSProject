#include "World/ExitGate.h"
#include "Core/TPSGameMode.h"
#include "Engine/StaticMesh.h"
#include "Components/StaticMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "NightEffects.h"

AExitGate::AExitGate()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = false;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Frame")));
    Door = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Shutter"));
    Door->SetupAttachment(RootComponent);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    Door->SetStaticMesh(Cube.Object);
    Door->SetRelativeScale3D(FVector(.35,4,3.6));
    Door->SetRelativeLocation(FVector(0,0,180));
    Door->SetCollisionProfileName(TEXT("BlockAll"));
}

void AExitGate::BeginPlay()
{
    Super::BeginPlay();
    Night::Paint(Door,FLinearColor(.08,.16,.24));
    for (int32 I=0; I<3; ++I)
        Lamps.Add(Night::Block(RootComponent,FVector(-27,125*(I-1),383),FVector(8,105,18),Night::Orange,2));
    for (int32 I=-1; I<=1; I+=2)
        Night::Block(RootComponent,FVector(-22,205*I,182),FVector(10,10,364),Night::Cyan,2);
    for (int I=0; I<8; ++I)
        Night::Block(Door,FVector(-52,0,-42+12*I),FVector(3,395,6),Night::Steel);
}

void AExitGate::Restore(int32 Index, FVector PanelLocation, bool AllOnline)
{
    if (Lamps.IsValidIndex(Index)) Night::Paint(Lamps[Index],Night::Cyan,5);
    const FVector Source = GetActorTransform().InverseTransformPosition(PanelLocation);
    const double Lane = -85. - Index*42.;
    const double Socket = (Index-1)*125.;
    Night::Block(RootComponent,FVector((Source.X+Lane)*.5,Source.Y,2),
        FVector(FMath::Abs(Source.X-Lane)+6,7,1),Night::Cyan,3);
    Night::Block(RootComponent,FVector(Lane,(Socket+Source.Y)*.5,2),
        FVector(7,FMath::Abs(Socket-Source.Y)+6,1),Night::Cyan,3);
    Night::Block(RootComponent,FVector(Lane*.5,Socket,2),
        FVector(-Lane,7,1),Night::Cyan,3);
    if (!AllOnline) return;
    Night::Sound(this,TEXT("Gate"));
    SetActorTickEnabled(true);
}

void AExitGate::Tick(float Delta)
{
    Super::Tick(Delta);
    const double Height = FMath::Min(555.,Door->GetRelativeLocation().Z + Delta*320.);
    Door->SetRelativeLocation(FVector(0,0,Height));
    auto* Pawn = UGameplayStatics::GetPlayerPawn(this,0);
    if (!Pawn || Height<400) return;
    const FVector Local = GetActorTransform().InverseTransformPosition(Pawn->GetActorLocation());
    if (Local.X>=0 && Local.X<350 && FMath::Abs(Local.Y)<200 && Local.Z<350)
        if (auto* Game=GetWorld()->GetAuthGameMode<ATPSGameMode>()) Game->Finish(true);
}
