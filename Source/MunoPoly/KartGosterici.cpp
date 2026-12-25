#include "KartGosterici.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextBlock.h"
#include "Components/WidgetComponent.h"
#include "Components/WidgetSwitcher.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "TurkceMetin.h"

namespace {
// Akışın payları (3 saniyelik gösterimde 0,7 / 1,7 / 0,6 sn).
constexpr float UcusPayi = 0.7f / 3.f;
constexpr float DonusPayi = 0.6f / 3.f;

constexpr float KameraUzakligi = 120.f; // cm
constexpr float UcusKavisi = 150.f;     // cm

// Ekran yüksekliğinin payı olarak kartın üst ve alt kenarı. Üstteki boşluk
// olay panelinindir.
constexpr float EkranUstu = 0.235f;
constexpr float EkranAlti = 0.955f;
} // namespace

AKartGosterici::AKartGosterici() {
  PrimaryActorTick.bCanEverTick = true;
  PrimaryActorTick.bStartWithTickEnabled = false;
  // Kamera bu gruptan önce güncellenir; kart ekranda bir kare geride kalmaz.
  PrimaryActorTick.TickGroup = TG_PostUpdateWork;

  KartMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("KartMesh"));
  RootComponent = KartMesh;
  KartMesh->SetMobility(EComponentMobility::Movable);
  KartMesh->SetCollisionProfileName(TEXT("NoCollision"));
  KartMesh->SetCastShadow(false);

  // Ön yüz kartın alt yüzüne (-Z) oturur; yazının üstü +X yönündedir.
  KartYuzu = CreateDefaultSubobject<UWidgetComponent>(TEXT("KartYuzu"));
  KartYuzu->SetupAttachment(KartMesh);
  KartYuzu->SetRelativeLocationAndRotation(FVector(0.f, 0.f, -1.f),
                                           FRotator(-90.f, 0.f, 0.f));
  KartYuzu->SetRelativeScale3D(FVector(1.f / 3.f));
  KartYuzu->SetDrawSize(FVector2D(690.f, 1035.f));
  // Kare yüzleriyle aynı ton: arayüz ışıksız, sahnenin pozlaması yüksek.
  KartYuzu->SetTintColorAndOpacity(FLinearColor(0.08f, 0.08f, 0.08f));
  KartYuzu->SetTickWhenOffscreen(true);
  KartYuzu->SetTickMode(ETickMode::Disabled);
  KartYuzu->SetCollisionProfileName(TEXT("NoCollision"));
  KartYuzu->SetCastShadow(false);

  SetHidden(true);
}

void AKartGosterici::KartiGoster(EKareTipi DesteTipi, const FKartVerisi &Kart,
                                 float ToplamSure) {
  Gizle();

  const bool bMusibet = DesteTipi == EKareTipi::Musibet;
  if ((!bMusibet && DesteTipi != EKareTipi::KaderKuresi) || ToplamSure <= 0.f) {
    return;
  }

  const AActor *Deste = bMusibet ? MusibetDestesi : KaderDestesi;
  const UStaticMeshComponent *DesteMesh =
      IsValid(Deste) ? Deste->FindComponentByClass<UStaticMeshComponent>()
                     : nullptr;
  UUserWidget *Yuz = KartYuzu->GetUserWidgetObject();
  FTransform Durus;
  if (!DesteMesh || !KartMesh->GetStaticMesh() || !IsValid(Yuz) ||
      !DurusuHesapla(Durus)) {
    return;
  }

  if (UWidgetSwitcher *Desen =
          Cast<UWidgetSwitcher>(Yuz->GetWidgetFromName(TEXT("Sw_Deste")))) {
    Desen->SetActiveWidgetIndex(bMusibet ? 1 : 0);
  }
  if (UTextBlock *Ad =
          Cast<UTextBlock>(Yuz->GetWidgetFromName(TEXT("Txt_KartAdi")))) {
    Ad->SetText(FText::FromString(TurkceBuyukHarf(Kart.KartAdi)));
  }
  if (UTextBlock *Aciklama =
          Cast<UTextBlock>(Yuz->GetWidgetFromName(TEXT("Txt_KartAciklamasi")))) {
    Aciklama->SetText(FText::FromString(Kart.KartAciklamasi));
  }
  KartMesh->SetMaterial(0, DesteMesh->GetMaterial(0));

  // Destenin en üstündeki kartın yeri.
  FVector DesteUstu = DesteMesh->Bounds.Origin;
  DesteUstu.Z += DesteMesh->Bounds.BoxExtent.Z;
  BaslangicDonusumu = FTransform(Deste->GetActorQuat(), DesteUstu);

  SonDurusDonusu = Durus.GetRotation();
  SonDurusDonusu.EnforceShortestArcWith(BaslangicDonusumu.GetRotation());
  GecenSure = 0.f;
  GosterimSuresi = ToplamSure;

  SetActorTransform(BaslangicDonusumu);
  KartYuzu->SetTickMode(ETickMode::Enabled);
  SetActorHiddenInGame(false);
  SetActorTickEnabled(true);
}

void AKartGosterici::Gizle() {
  SetActorTickEnabled(false);
  SetActorHiddenInGame(true);
  KartYuzu->SetTickMode(ETickMode::Disabled);
}

void AKartGosterici::Tick(float DeltaTime) {
  Super::Tick(DeltaTime);

  GecenSure += DeltaTime;
  const float Oran = GecenSure / GosterimSuresi;
  FTransform Durus;
  if (Oran >= 1.f || !DurusuHesapla(Durus)) {
    Gizle();
    return;
  }

  // 0 = destede, 1 = kameranın önünde.
  const float Yakinlik = FMath::InterpEaseInOut(
      0.f, 1.f,
      FMath::Min3(Oran / UcusPayi, 1.f, (1.f - Oran) / DonusPayi), 2.f);

  // Kamera süzülürken en kısa dönüş yönü değişip kartı sıçratmasın.
  FQuat DurusDonusu = Durus.GetRotation();
  DurusDonusu.EnforceShortestArcWith(SonDurusDonusu);
  SonDurusDonusu = DurusDonusu;

  FVector Konum = FMath::Lerp(BaslangicDonusumu.GetLocation(),
                              Durus.GetLocation(), Yakinlik);
  Konum.Z += UcusKavisi * FMath::Sin(UE_PI * Yakinlik);
  const FQuat Donus = FQuat::SlerpFullPath(BaslangicDonusumu.GetRotation(),
                                           DurusDonusu, Yakinlik);
  const FVector Olcek =
      FMath::Lerp(FVector::OneVector, Durus.GetScale3D(), Yakinlik);
  SetActorTransform(FTransform(Donus, Konum, Olcek));
}

bool AKartGosterici::DurusuHesapla(FTransform &Durus) const {
  const APlayerController *PC =
      GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
  const UStaticMesh *Ag = KartMesh->GetStaticMesh();
  if (!IsValid(PC) || !IsValid(PC->PlayerCameraManager) || !Ag) {
    return false;
  }

  int32 En = 0, Boy = 0;
  PC->GetViewportSize(En, Boy);
  FVector Yakin, UstYon, AltYon;
  if (En <= 0 || Boy <= 0 ||
      !PC->DeprojectScreenPositionToWorld(En * 0.5f, Boy * EkranUstu, Yakin,
                                          UstYon) ||
      !PC->DeprojectScreenPositionToWorld(En * 0.5f, Boy * EkranAlti, Yakin,
                                          AltYon)) {
    return false;
  }

  const FVector Kamera = PC->PlayerCameraManager->GetCameraLocation();
  const FRotationMatrix Bakis(PC->PlayerCameraManager->GetCameraRotation());
  const FVector Ileri = Bakis.GetUnitAxis(EAxis::X);
  const FVector Ust = UstYon * (KameraUzakligi / (UstYon | Ileri));
  const FVector Alt = AltYon * (KameraUzakligi / (AltYon | Ileri));
  const double KartBoyu = Ag->GetBounds().BoxExtent.X * 2.0;

  Durus = FTransform(
      FRotationMatrix::MakeFromXZ(Bakis.GetUnitAxis(EAxis::Z), Ileri).ToQuat(),
      Kamera + (Ust + Alt) * 0.5, FVector(FVector::Dist(Ust, Alt) / KartBoyu));
  return true;
}
