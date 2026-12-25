#include "KareVerisi.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/UnrealNetwork.h"
#include "PiyonKontrol.h"

namespace {
// Figür ~140 cm. Sancak ve en yüksek bina ondan biraz kısa kalır.
constexpr float SancakHedefBoyu = 120.0f;
constexpr float BinaHedefBoyu = 130.0f; // son seviye; alt seviyeler aynı ölçeği alır

float HedefBoyOlcegi(const UStaticMesh *Mesh, float HedefBoy) {
  const float Boy = IsValid(Mesh) ? Mesh->GetBoundingBox().GetSize().Z : 0.0f;
  return Boy > KINDA_SMALL_NUMBER ? HedefBoy / Boy : 1.0f;
}
} // namespace

AKareVerisi::AKareVerisi() {
  PrimaryActorTick.bCanEverTick = true;
  bReplicates = true;
  bAlwaysRelevant = true;

  SahneKoku = CreateDefaultSubobject<USceneComponent>(TEXT("SahneKoku"));
  RootComponent = SahneKoku;

  KareMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("KareMesh"));
  KareMesh->SetupAttachment(RootComponent);

  BinaMeshBileseni =
      CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BinaMeshBileseni"));
  BinaMeshBileseni->SetupAttachment(RootComponent);
  BinaMeshBileseni->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void AKareVerisi::BeginPlay() {
  Super::BeginPlay();

  if (KareMesh && KareMesh->GetMaterial(0)) {
    DinamikMateryal = KareMesh->CreateAndSetMaterialInstanceDynamic(0);
  }
  if (bSatinAlindiMi) {
    GorseliYenile();
  }
}

void AKareVerisi::GetLifetimeReplicatedProps(
    TArray<FLifetimeProperty> &OutLifetimeProps) const {
  Super::GetLifetimeReplicatedProps(OutLifetimeProps);
  DOREPLIFETIME(AKareVerisi, bSatinAlindiMi);
  DOREPLIFETIME(AKareVerisi, SahipAdi);
  DOREPLIFETIME(AKareVerisi, OyuncuRengi);
  DOREPLIFETIME(AKareVerisi, SahipPiyon);
  DOREPLIFETIME(AKareVerisi, EvSayisi);
  DOREPLIFETIME(AKareVerisi, bOtelVarMi);
  DOREPLIFETIME(AKareVerisi, KiraBedeli);
  DOREPLIFETIME(AKareVerisi, bZiyafetAktifMi);
  DOREPLIFETIME(AKareVerisi, ArdisikZiyafetSayisi);
}

void AKareVerisi::OnRep_MulkDurumu() {
  GorseliYenile();
  // Bu kareye inen piyonun menüsü karenin güncel durumunu bekliyor olabilir.
  for (TActorIterator<APiyonKontrol> It(GetWorld()); It; ++It) {
    It->MenuyuYenile();
  }
}

void AKareVerisi::Tick(float DeltaTime) { Super::Tick(DeltaTime); }

void AKareVerisi::CokluEvInsaEt(int32 Adet) {
  if (bOtelVarMi || Adet <= 0)
    return;

  const int32 EskiEvSayisi = EvSayisi;
  EvSayisi = FMath::Clamp(EvSayisi + Adet, 0, 3);
  const int32 EklenenEv = EvSayisi - EskiEvSayisi;
  if (EklenenEv <= 0)
    return;

  KiraBedeli += (EvBasiKiraArtisi * EklenenEv);
  GorseliYenile();
  UE_LOG(LogTemp, Log, TEXT("%s binasi seviye %d oldu. Yeni kira: %d TL"),
         *KareAdi, EvSayisi, KiraBedeli);
}

void AKareVerisi::OtelInsaEt() {
  if (bOtelVarMi)
    return;

  bOtelVarMi = true;
  KiraBedeli += OtelKiraBonusu;
  GorseliYenile();
  UE_LOG(LogTemp, Log, TEXT("%s son seviyeye yukseldi. Yeni kira: %d TL"),
         *KareAdi, KiraBedeli);
}

float AKareVerisi::GetirRenkCarpani() const {
  switch (RenkGrubuKodu) {
  case 1:
    return 1.1f;
  case 2:
    return 1.2f;
  case 3:
    return 1.3f;
  case 4:
    return 1.4f;
  case 5:
    return 1.5f;
  case 6:
    return 1.6f;
  case 7:
    return 1.8f;
  case 8:
    return 2.0f;
  default:
    return 1.0f;
  }
}

int32 AKareVerisi::BinaKiraPayi() const {
  return EvBasiKiraArtisi * EvSayisi + (bOtelVarMi ? OtelKiraBonusu : 0);
}

int32 AKareVerisi::HesaplaGuncelKira() const {
  if (!bZiyafetAktifMi) {
    return KiraBedeli;
  }

  if (ArdisikZiyafetSayisi >= 3) {
    return KiraBedeli * 5;
  } else if (ArdisikZiyafetSayisi == 2) {
    int32 Bonus =
        FMath::RoundToInt(SatinAlmaFiyati * 1.0f * GetirRenkCarpani());
    return KiraBedeli + Bonus;
  } else {
    int32 Bonus =
        FMath::RoundToInt(SatinAlmaFiyati * 0.5f * GetirRenkCarpani());
    return KiraBedeli + Bonus;
  }
}

void AKareVerisi::ZiyafetUygula(bool bAyniMulk) {
  bZiyafetAktifMi = true;
  if (bAyniMulk) {
    ArdisikZiyafetSayisi++;
  } else {
    ArdisikZiyafetSayisi = 1;
  }
  UE_LOG(
      LogTemp, Log,
      TEXT(
          "🍖 %s uzerinde Ziyafet kuruldu! Seri: %d. Kat - Guncel Kira: %d TL"),
      *KareAdi, ArdisikZiyafetSayisi, HesaplaGuncelKira());
}

void AKareVerisi::ZiyafetiKaldir() {
  bZiyafetAktifMi = false;
  ArdisikZiyafetSayisi = 0;
}

void AKareVerisi::MulkuSatinAl(const FString &YeniSahip,
                               FLinearColor SahipRengi) {
  bSatinAlindiMi = true;
  SahipAdi = YeniSahip;
  OyuncuRengi = SahipRengi;

  GorseliYenile();
}

void AKareVerisi::SahipsizBirak() {
  KiraBedeli -= BinaKiraPayi();
  EvSayisi = 0;
  bOtelVarMi = false;
  bSatinAlindiMi = false;
  SahipAdi.Empty();
  SahipPiyon = nullptr;
  ZiyafetiKaldir();

  GorseliYenile();
  UE_LOG(LogTemp, Log, TEXT("%s sahipsiz kaldi. Kira: %d TL"), *KareAdi,
         KiraBedeli);
}

void AKareVerisi::GorseliYenile() {
  if (DinamikMateryal) {
    if (bSatinAlindiMi) {
      DinamikMateryal->SetVectorParameterValue(TEXT("BaseColor"), OyuncuRengi);
      DinamikMateryal->SetVectorParameterValue(TEXT("Color"), OyuncuRengi);
    } else {
      DinamikMateryal->ClearParameterValues();
    }
  }

  if (!BinaMeshBileseni)
    return;

  if (!bSatinAlindiMi) {
    BinaMeshBileseni->SetHiddenInGame(true);
    return;
  }

  // Bina yokken sahiplik bayrağı; seviye 1-3 EvSeviyeN, son seviye OtelMesh.
  UStaticMesh *SecilenMesh = SahiplikPiyonuMesh;
  if (bOtelVarMi)
    SecilenMesh = OtelMesh;
  else if (EvSayisi == 1)
    SecilenMesh = EvSeviye1Mesh;
  else if (EvSayisi == 2)
    SecilenMesh = EvSeviye2Mesh;
  else if (EvSayisi >= 3)
    SecilenMesh = EvSeviye3Mesh;

  // Model atanmamışsa eldeki görünümü koru.
  if (!SecilenMesh) {
    UE_LOG(LogTemp, Warning, TEXT("%s: bu seviyenin modeli atanmamis."),
           *KareAdi);
    return;
  }

  BinaMeshBileseni->SetStaticMesh(SecilenMesh);
  // Sancak ve binalar aynı bileşende: ölçeği takılan modele göre ver.
  const bool bSancakMi = SecilenMesh == SahiplikPiyonuMesh;
  const UStaticMesh *OlcuMesh =
      (bSancakMi || !IsValid(OtelMesh)) ? SecilenMesh : OtelMesh;
  BinaMeshBileseni->SetWorldScale3D(FVector(HedefBoyOlcegi(
      OlcuMesh, bSancakMi ? SancakHedefBoyu : BinaHedefBoyu)));
  // Bezi sahibin rengine boya: binada 0., bayrakta 1. malzeme (0. direk). Bayrağın
  // kendi bezi kırmızı dokulu; onun yerine binanın sancak malzemesi takılır. Önceki
  // modelin boyası öbür malzemelerde kalmasın diye her çizimde baştan kurulur.
  BinaMeshBileseni->EmptyOverrideMaterials();
  if (IsValid(EvSeviye1Mesh)) {
    if (UMaterialInstanceDynamic *BezMat =
            BinaMeshBileseni->CreateDynamicMaterialInstance(
                bSancakMi ? 1 : 0, EvSeviye1Mesh->GetMaterial(0))) {
      BezMat->SetVectorParameterValue(TEXT("Color"), OyuncuRengi);
    }
  }
  BinaMeshBileseni->SetVisibility(true);
  BinaMeshBileseni->SetHiddenInGame(false);
}