#include "TekZar.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Kismet/KismetMathLibrary.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"

// dice_011'in pivotu kÃ¼pÃ¼n merkezinde deÄŸil; zarÄ± gÃ¶rÃ¼nen merkezine gÃ¶re taÅŸÄ±.
static void MerkeziTasi(AActor *Zar, const UPrimitiveComponent *Mesh,
                        const FVector &HedefMerkez) {
  Zar->AddActorWorldOffset(HedefMerkez - Mesh->Bounds.Origin);
}

ATekZar::ATekZar() {
  PrimaryActorTick.bCanEverTick = false;
  bReplicates = true;
  bAlwaysRelevant = true;
  SetReplicatingMovement(true);
  SetNetUpdateFrequency(60.f);

  ZarMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ZarMesh"));
  RootComponent = ZarMesh;

  ZarMesh->SetSimulatePhysics(false);
  ZarMesh->SetEnableGravity(true);
  ZarMesh->SetCollisionProfileName(TEXT("BlockAllDynamic"));
  ZarMesh->bReturnMaterialOnMove = true;
  ZarMesh->BodyInstance.bUseCCD = true;
}

void ATekZar::GetLifetimeReplicatedProps(
    TArray<FLifetimeProperty> &OutLifetimeProps) const {
  Super::GetLifetimeReplicatedProps(OutLifetimeProps);
  DOREPLIFETIME(ATekZar, bZarDurdu);
}

void ATekZar::OnRep_ReplicatedMovement() {
  // Son duruş DurusuUygula ile tam gelir; yuvarlanmış hareket onu kaydırmasın.
  // Ondan önce duran zar ise son düzeltmesini buradan alır.
  if (!bZarDurdu || !bDurusUygulandi) {
    // Super fiziği yalnızca bRepPhysics değişince açar; paket kaybında o
    // değişim zar dururken gelip atlanmış olabilir.
    SyncReplicatedPhysicsSimulation();
    Super::OnRep_ReplicatedMovement();
  }
}

void ATekZar::OnRep_ZarDurdu() {
  // Yeni atış: hareketi yeniden izle.
  if (!bZarDurdu) {
    bDurusUygulandi = false;
  }
}

void ATekZar::BeginPlay() {
  Super::BeginPlay();

  Yuzler.Empty();

  // KALÄ°BRASYON: Log 1/6 diyordu ama gÃ¶rselde 5/2 gÃ¶rmÃ¼ÅŸtÃ¼k. Z eksenini
  // gÃ¼ncelledik.
  Yuzler.Add(FYuzYon(5, FVector::UpVector));   // +Z (Eskiden 1'di)
  Yuzler.Add(FYuzYon(2, FVector::DownVector)); // -Z (Eskiden 6'ydÄ±)

  // BoÅŸa Ã§Ä±kan 1 ve 6'yÄ± X eksenine kaydÄ±rdÄ±k.
  Yuzler.Add(FYuzYon(4, FVector::ForwardVector));  // +X (Eskiden 2'ydi)
  Yuzler.Add(FYuzYon(3, FVector::BackwardVector)); // -X (Eskiden 5'ti)

  Yuzler.Add(FYuzYon(6, FVector::RightVector)); // +Y
  Yuzler.Add(FYuzYon(1, FVector::LeftVector));  // -Y
}

void ATekZar::Firlat(FVector BaslangicPozisyonu, FVector AtisKuvveti,
                     FVector DonmeTorku) {
  if (!HasAuthority())
    return;

  GetWorld()->GetTimerManager().ClearTimer(TH_BaslangicGecikmesi);
  GetWorld()->GetTimerManager().ClearTimer(TH_DurmaKontrol);

  bZarDurdu = false;
  GecenKontrolZamani = 0.0f;

  SetActorRotation(UKismetMathLibrary::RandomRotator(true));

  // Zar tahtanÄ±n iÃ§inde doÄŸmasÄ±n: tahta yÃ¼zeyinin Ã¼stÃ¼nde, dÃ¶nse de taÅŸmayacaÄŸÄ±
  // yÃ¼ksekliÄŸe konur.
  FVector Merkez = BaslangicPozisyonu;
  FHitResult Zemin;
  if (GetWorld()->LineTraceSingleByObjectType(
          Zemin, BaslangicPozisyonu + FVector(0.f, 0.f, 1000.f),
          BaslangicPozisyonu - FVector(0.f, 0.f, 1000.f),
          FCollisionObjectQueryParams(ECC_WorldStatic))) {
    Merkez.Z = Zemin.ImpactPoint.Z + ZarMesh->Bounds.SphereRadius + 10.f;
  }
  MerkeziTasi(this, ZarMesh, Merkez);

  ZarMesh->SetSimulatePhysics(true);
  ZarMesh->SetPhysicsLinearVelocity(FVector::ZeroVector);
  ZarMesh->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector);

  ZarMesh->AddImpulse(AtisKuvveti, NAME_None, true);
  ZarMesh->AddAngularImpulseInDegrees(DonmeTorku, NAME_None, true);

  GetWorld()->GetTimerManager().SetTimer(
      TH_BaslangicGecikmesi, this, &ATekZar::DurmaKontroluBaslat, 0.8f, false);
}

void ATekZar::DurmaKontroluBaslat() {
  GetWorld()->GetTimerManager().SetTimer(
      TH_DurmaKontrol, this, &ATekZar::DurmaKontrolAdimi, 0.1f, true);
}

void ATekZar::DurmaKontrolAdimi() {
  GecenKontrolZamani += 0.1f;

  const float CizgiselHizKaresi =
      ZarMesh->GetPhysicsLinearVelocity().SizeSquared();
  const float AcisalHizKaresi =
      ZarMesh->GetPhysicsAngularVelocityInDegrees().SizeSquared();

  if ((CizgiselHizKaresi < MaxCizgiselHizKaresi &&
       AcisalHizKaresi < MaxAcisalHizKaresi) ||
      GecenKontrolZamani >= MaxBeklemeZamani) {
    GetWorld()->GetTimerManager().ClearTimer(TH_DurmaKontrol);
    ZariBitirVeHizala();
  }
}

void ATekZar::ZariBitirVeHizala() {
  if (!ZarMesh || !GetWorld())
    return;

  ZarMesh->SetPhysicsLinearVelocity(FVector::ZeroVector);
  ZarMesh->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector);
  ZarMesh->SetSimulatePhysics(false);

  FVector KazananLokalYon;
  GelenSayi = HesaplaUstYuz(KazananLokalYon);

  // Kendiliğinden duran zar zaten bir yüzünün üstünde yatıyor. Model kendi
  // ekseninde eğik olduğu için eksene hizalamak onu yamultur; yalnızca süre
  // dolup zorla durdurulursa hizala.
  if (GecenKontrolZamani < MaxBeklemeZamani) {
    bZarDurdu = true;
    return;
  }

  FVector DunyaKazananYon = ZarMesh->GetComponentTransform()
                                .TransformVectorNoScale(KazananLokalYon)
                                .GetSafeNormal();
  FQuat HizalamaQuat =
      FQuat::FindBetweenNormals(DunyaKazananYon, FVector::UpVector);
  FQuat YeniRotasyon = HizalamaQuat * ZarMesh->GetComponentQuat();
  const FVector Merkez = ZarMesh->Bounds.Origin;
  SetActorRotation(YeniRotasyon);
  MerkeziTasi(this, ZarMesh, Merkez);

  FHitResult HitResult;
  const float YariBoyutZ = ZarMesh->Bounds.BoxExtent.Z;
  FVector Baslangic = Merkez;
  FVector Bitis = Merkez - FVector(0.f, 0.f, YariBoyutZ + 150.f);

  FCollisionQueryParams TraceParams;
  TraceParams.AddIgnoredActor(this);

  if (GetWorld()->LineTraceSingleByChannel(HitResult, Baslangic, Bitis,
                                           ECC_Visibility, TraceParams)) {
    MerkeziTasi(this, ZarMesh, FVector(Merkez.X, Merkez.Y, HitResult.ImpactPoint.Z + YariBoyutZ));
  }

  bZarDurdu = true;
}

FZarDurusu ATekZar::DurusuAl() const {
  FZarDurusu Durus;
  Durus.Konum = GetActorLocation();
  Durus.Donus = GetActorQuat();
  Durus.Sayi = GelenSayi;
  return Durus;
}

void ATekZar::DurusuUygula(const FZarDurusu &Durus) {
  ZarMesh->SetSimulatePhysics(false);
  SetActorLocationAndRotation(Durus.Konum, Durus.Donus, false, nullptr,
                              ETeleportType::TeleportPhysics);
  GelenSayi = Durus.Sayi;
  bZarDurdu = true;
  bDurusUygulandi = true;
}

int32 ATekZar::HesaplaUstYuz(FVector &OutEnUygunLokalYon) {
  int32 EnIyiDeger = 1;
  float EnYuksekDot = -2.0f;
  OutEnUygunLokalYon = FVector::UpVector;

  for (const FYuzYon &Yuz : Yuzler) {
    FVector DunyaYonu =
        ZarMesh->GetComponentTransform().TransformVectorNoScale(Yuz.Yon);
    float DotSonuc = FVector::DotProduct(DunyaYonu, FVector::UpVector);

    if (DotSonuc > EnYuksekDot) {
      EnYuksekDot = DotSonuc;
      EnIyiDeger = Yuz.Deger;
      OutEnUygunLokalYon = Yuz.Yon;
    }
  }

  return EnIyiDeger;
}