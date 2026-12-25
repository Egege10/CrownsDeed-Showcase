#include "ZarFizik.h"
#include "Components/StaticMeshComponent.h"
#include "Kismet/KismetMathLibrary.h"
#include "TimerManager.h"


AZarFizik::AZarFizik() {
  PrimaryActorTick.bCanEverTick = true;

  ZarMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ZarMesh"));
  RootComponent = ZarMesh;

  ZarMesh->SetSimulatePhysics(false);
  ZarMesh->SetEnableGravity(true);
  ZarMesh->SetCollisionProfileName(TEXT("BlockAllDynamic"));
  ZarMesh->BodyInstance.bUseCCD = true;
}

void AZarFizik::BeginPlay() {
  Super::BeginPlay();

  YuzRotasyonlari.Empty();
  YuzRotasyonlari.Add(FRotator(0.0f, 0.0f, 0.0f));   // 1
  YuzRotasyonlari.Add(FRotator(0.0f, 90.0f, 0.0f));  // 2
  YuzRotasyonlari.Add(FRotator(-90.0f, 0.0f, 0.0f)); // 3
  YuzRotasyonlari.Add(FRotator(90.0f, 0.0f, 0.0f));  // 4
  YuzRotasyonlari.Add(FRotator(0.0f, -90.0f, 0.0f)); // 5
  YuzRotasyonlari.Add(FRotator(0.0f, 0.0f, 180.0f)); // 6
}

void AZarFizik::ZariFirlat(int32 HedefSayi, FVector FirlatmaNoktasi) {
  if (!ZarMesh || !GetWorld())
    return;

  bAtildiMi = true;
  bRotasyonDuzeltiliyor = false;
  InterpAlfa = 0.0f;

  GetWorld()->GetTimerManager().ClearTimer(TH_Yavaslatma);
  GetWorld()->GetTimerManager().ClearTimer(TH_HizalamaBaslat);

  SetActorLocation(FirlatmaNoktasi);

  ZarMesh->SetSimulatePhysics(true);

  FVector RastgeleKuvvet = FVector(FMath::RandRange(-200.0f, 200.0f),
                                   FMath::RandRange(-200.0f, 200.0f),
                                   FMath::RandRange(300.0f, 500.0f));

  FVector RastgeleTork = FVector(FMath::RandRange(2000.0f, 5000.0f),
                                 FMath::RandRange(2000.0f, 5000.0f),
                                 FMath::RandRange(2000.0f, 5000.0f));

  ZarMesh->SetPhysicsLinearVelocity(RastgeleKuvvet);
  ZarMesh->SetPhysicsAngularVelocityInDegrees(RastgeleTork);

  GetWorld()->GetTimerManager().SetTimer(TH_Yavaslatma, this,
                                         &AZarFizik::HiziYavaslat, 0.7f, false);

  FTimerDelegate TimerDel;
  TimerDel.BindUObject(this, &AZarFizik::HizalamayiBaslat, HedefSayi);
  GetWorld()->GetTimerManager().SetTimer(TH_HizalamaBaslat, TimerDel, 1.0f,
                                         false);
}

void AZarFizik::HiziYavaslat() {
  if (ZarMesh && ZarMesh->IsSimulatingPhysics()) {
    ZarMesh->SetPhysicsLinearVelocity(ZarMesh->GetPhysicsLinearVelocity() *
                                      0.2f);
    ZarMesh->SetPhysicsAngularVelocityInDegrees(
        ZarMesh->GetPhysicsAngularVelocityInDegrees() * 0.2f);
  }
}

void AZarFizik::HizalamayiBaslat(int32 HedefSayi) {
  if (!ZarMesh)
    return;

  ZarMesh->SetPhysicsLinearVelocity(FVector::ZeroVector);
  ZarMesh->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector);
  ZarMesh->SetSimulatePhysics(false);

  int32 Indeks = FMath::Clamp(HedefSayi - 1, 0, 5);
  if (!YuzRotasyonlari.IsValidIndex(Indeks))
    return;

  BaslangicRotasyon = GetActorQuat();
  HedefRotasyon = YuzRotasyonlari[Indeks].Quaternion();

  InterpAlfa = 0.0f;
  bRotasyonDuzeltiliyor = true;
}

void AZarFizik::Tick(float DeltaTime) {
  Super::Tick(DeltaTime);

  if (bRotasyonDuzeltiliyor) {
    InterpAlfa += DeltaTime * 5.0f;

    FQuat YeniRot = FQuat::Slerp(BaslangicRotasyon, HedefRotasyon,
                                 FMath::Clamp(InterpAlfa, 0.0f, 1.0f));
    SetActorRotation(YeniRot);

    if (InterpAlfa >= 1.0f) {
      bRotasyonDuzeltiliyor = false;
      bAtildiMi = false;
    }
  }
}