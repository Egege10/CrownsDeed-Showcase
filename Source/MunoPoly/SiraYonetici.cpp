#include "SiraYonetici.h"
#include "Blueprint/UserWidget.h"
#include "EngineUtils.h"
#include "KameraYonetici.h"
#include "KartGosterici.h"
#include "KurulumEkrani.h"
#include "Net/UnrealNetwork.h"
#include "OyunKurulumu.h"
#include "OyunModu.h"
#include "PiyonKontrol.h"
#include "TahtaDizici.h"
#include "TimerManager.h"
#include "TurkceMetin.h"

ASiraYonetici::ASiraYonetici() {
  PrimaryActorTick.bCanEverTick = false;
  bReplicates = true;
  bAlwaysRelevant = true;
}

void ASiraYonetici::GetLifetimeReplicatedProps(
    TArray<FLifetimeProperty> &OutLifetimeProps) const {
  Super::GetLifetimeReplicatedProps(OutLifetimeProps);
  DOREPLIFETIME(ASiraYonetici, Oyuncular);
  DOREPLIFETIME(ASiraYonetici, AktifPiyon);
  DOREPLIFETIME(ASiraYonetici, bOyunBasladi);
}

void ASiraYonetici::BeginPlay() {
  Super::BeginPlay();
  // Piyonların ve harita Blueprint'inin (0,2 sn gecikmeli) kurulumu bitsin.
  GetWorldTimerManager().SetTimer(TH_Baslat, this, &ASiraYonetici::Hazirla,
                                  0.5f, false);
}

void ASiraYonetici::Hazirla() {
  bHaritaHazir = true;
  UOyunKurulumu *Kurulum = GetGameInstance()->GetSubsystem<UOyunKurulumu>();
  // "Yeniden Oyna" işareti bir kez geçerli: kalırsa kopan ya da reddedilen bir
  // bağlantıdan sonra oyun kurulum ekranı açılmadan başlar.
  const bool bOyunHazir = Kurulum->bOyunHazir && !OnlineMi();
  Kurulum->bOyunHazir = false;
  if (!HasAuthority()) {
    YerelKurulumuDene();
    return;
  }

  TArray<FString> Figurler;
  for (TActorIterator<APiyonKontrol> It(GetWorld()); It; ++It) {
    Figurler.Add(It->FigurAdi);
  }
  // Haritadaki aktör sırası her açılışta aynı değil.
  Figurler.Sort();
  Kurulum->VarsayilanlariKur(Figurler);

  APlayerController *PC = GetWorld()->GetFirstPlayerController();
  if (bOyunHazir || !KurulumSinifi || !IsValid(PC)) {
    OyunuBaslat();
    return;
  }

  UKurulumEkrani *Ekran = CreateWidget<UKurulumEkrani>(PC, KurulumSinifi);
  Ekran->OnBasla.BindUObject(this, &ASiraYonetici::OyunuBaslat);
  Ekran->AddToViewport();
  PC->SetShowMouseCursor(true);
  PC->SetInputMode(FInputModeUIOnly());
}

void ASiraYonetici::OyunuBaslat() {
  TArray<APiyonKontrol *> Piyonlar;
  for (TActorIterator<APiyonKontrol> It(GetWorld()); It; ++It) {
    Piyonlar.Add(*It);
  }

  // Sıra, kurulumdaki satır sırasıdır; seçilmeyen figürler masadan kalkar.
  const UOyunKurulumu *Kurulum =
      GetGameInstance()->GetSubsystem<UOyunKurulumu>();
  for (int32 i = 0;
       i < Kurulum->OyuncuSayisi && i < Kurulum->Secimler.Num(); ++i) {
    const FOyuncuSecimi &Secim = Kurulum->Secimler[i];
    for (APiyonKontrol *P : Piyonlar) {
      if (P->FigurAdi == Secim.Figur && !Oyuncular.Contains(P)) {
        P->OyuncuAdi = Secim.Ad;
        P->OyuncuRengi = Secim.Renk;
        Oyuncular.Add(P);
        break;
      }
    }
  }
  if (Oyuncular.Num() == 0) {
    return;
  }

  AOyunModu *Mod = GetWorld()->GetAuthGameMode<AOyunModu>();
  if (Mod) {
    Mod->bOyunBasladi = true;
  }
  if (Mod && OnlineMi()) {
    // Kuran 1. satırdır, diğerleri bağlanma sırasıyla oturur.
    const TArray<TObjectPtr<APlayerController>> &Baglananlar =
        Mod->GetBaglananlar();
    for (int32 i = 0; i < Oyuncular.Num() && i < Baglananlar.Num(); ++i) {
      // Possess, bağlananın kamerasını sonradan piyona çekmesin.
      Baglananlar[i]->bAutoManageActiveCameraTarget = false;
      Baglananlar[i]->Possess(Oyuncular[i]);
    }
  }

  bOyunBasladi = true;
  YerelKurulumuDene();
  SirayiVer(Oyuncular[0]);
}

void ASiraYonetici::OnRep_Sira() {
  YerelKurulumuDene();
  if (bYerelKuruldu && AktifPiyon != GosterilenPiyon) {
    SirayiGoster();
  }
}

void ASiraYonetici::YerelKurulumuDene() {
  // Bağlananda henüz yüklenmemiş piyon listede boş görünür.
  if (bYerelKuruldu || !bHaritaHazir || !bOyunBasladi ||
      Oyuncular.Num() == 0 || Oyuncular.Contains(nullptr)) {
    return;
  }
  // Aynı bilgisayarda piyon her sırada değişir; onu SirayiVer verir.
  APiyonKontrol *Yerel = YerelPiyon();
  if (OnlineMi() && !Oyuncular.Contains(Yerel)) {
    return;
  }
  // Adlar kurulumda hiç boş kalmaz; boşsa daha gelmedi. İlk sıra mesajı adı yazar.
  for (const APiyonKontrol *P : Oyuncular) {
    if (P->OyuncuAdi.IsEmpty()) {
      return;
    }
  }
  bYerelKuruldu = true;

  TArray<APiyonKontrol *> Piyonlar;
  for (TActorIterator<APiyonKontrol> It(GetWorld()); It; ++It) {
    Piyonlar.Add(*It);
  }
  for (APiyonKontrol *P : Piyonlar) {
    if (!Oyuncular.Contains(P)) {
      P->SetActorHiddenInGame(true);
      P->SetActorEnableCollision(false);
      P->SetActorTickEnabled(false);
    }
  }

  if (APlayerController *PC = GetWorld()->GetFirstPlayerController()) {
    PC->SetShowMouseCursor(true);
    FInputModeGameAndUI Kip;
    Kip.SetHideCursorDuringCapture(false);
    PC->SetInputMode(Kip);
  }

  // shortcut: satın alma menüsünü harita Blueprint'i tek piyona bağlıyor; o
  // bağlantı tüm piyonlara kopyalanır. Menü GetPlayerPawn(0) ile sıradakini bulur.
  APiyonKontrol *MenuKaynagi = nullptr;
  for (APiyonKontrol *P : Piyonlar) {
    if (P->OnSatinAlmaMenusuAc.IsBound()) {
      MenuKaynagi = P;
      break;
    }
  }

  static const FVector2D Koseler[] = {{1, 1}, {1, -1}, {-1, 1}, {-1, -1}};
  for (int32 i = 0; i < Oyuncular.Num(); ++i) {
    APiyonKontrol *P = Oyuncular[i];
    P->SiraYonetici = this;
    const FVector2D K = Koseler[i % UE_ARRAY_COUNT(Koseler)] * KareKaymasi;
    P->KareKaymasi = FVector(K.X, K.Y, 0.f);

    if (MenuKaynagi && P != MenuKaynagi) {
      P->OnSatinAlmaMenusuAc = MenuKaynagi->OnSatinAlmaMenusuAc;
      P->OnMenuleriKapat = MenuKaynagi->OnMenuleriKapat;
    }

    if (IsValid(P->TahtaDiziciRef) &&
        P->TahtaDiziciRef->SiraliKarelerListesi.IsValidIndex(
            P->SuAnkiKareIndeksi)) {
      const AKareVerisi *Kare =
          P->TahtaDiziciRef->SiraliKarelerListesi[P->SuAnkiKareIndeksi];
      if (IsValid(Kare)) {
        const FVector Merkez = Kare->GetActorLocation() + P->KareKaymasi;
        P->SetActorLocation(
            FVector(Merkez.X, Merkez.Y, P->GetActorLocation().Z));
      }
    }
  }

  if (OnlineMi()) {
    // ClientRestart bundan sonra gelirse kamerayı piyona çekmesin.
    GetWorld()->GetFirstPlayerController()->bAutoManageActiveCameraTarget =
        false;
    if (IsValid(Yerel->KameraYoneticiRef)) {
      Yerel->KameraYoneticiRef->KamerayiZaraOdakla(true);
    }
    HudKur(Yerel);
    SirayiGoster();
  }
}

void ASiraYonetici::SonrakiOyuncu() {
  TArray<APiyonKontrol *> Kalanlar;
  for (APiyonKontrol *P : Oyuncular) {
    if (IsValid(P) && !P->bIflasEttiMi) {
      Kalanlar.Add(P);
    }
  }

  if (Kalanlar.Num() <= 1) {
    if (Kalanlar.Num() == 1) {
      APiyonKontrol *Kazanan = Kalanlar[0];
      SirayiVer(Kazanan);
      // Oyun bitti: boşluk tuşu da zar atamasın.
      Kazanan->DurumuAyarla(ETurDurumu::TurBitti);
      Herkese_OyunBitti(Kazanan->OyuncuAdi);
    }
    return;
  }

  int32 Sonraki = Oyuncular.IndexOfByKey(AktifPiyon);
  do {
    Sonraki = (Sonraki + 1) % Oyuncular.Num();
  } while (!Kalanlar.Contains(Oyuncular[Sonraki]));
  SirayiVer(Oyuncular[Sonraki]);
}

void ASiraYonetici::Herkese_OyunBitti_Implementation(const FString &Kazanan) {
  bOyunBitti = true;
  if (APiyonKontrol *Yerel = YerelPiyon()) {
    Yerel->OnOlayBildirimi.Broadcast(
        TurkceBuyukHarf(TEXT("Oyun Bitti")),
        FString::Printf(TEXT("%s krallığın tek hâkimi oldu!"), *Kazanan));
  }
  if (UOyunSonuEkrani *Ekran =
          OyunSonuSinifi
              ? CreateWidget<UOyunSonuEkrani>(
                    GetWorld()->GetFirstPlayerController(), OyunSonuSinifi)
              : nullptr) {
    Ekran->KazananiYaz(Kazanan);
    Ekran->AddToViewport(10);
  }
}

void ASiraYonetici::SirayiVer(APiyonKontrol *P) {
  AktifPiyon = P;
  ForceNetUpdate();
  APlayerController *PC = GetWorld()->GetFirstPlayerController();
  if (!IsValid(P) || !IsValid(PC)) {
    return;
  }

  if (!OnlineMi()) {
    PC->Possess(P);
    if (IsValid(P->KameraYoneticiRef)) {
      P->KameraYoneticiRef->KamerayiZaraOdakla(true);
    }
    HudKur(P);
  }
  SirayiGoster();
}

void ASiraYonetici::HudKur(APiyonKontrol *P) {
  // HUD bağlantılarını kurulurken GetPlayerPawn(0)'dan alır: yeniden kur.
  if (IsValid(AktifHud)) {
    AktifHud->RemoveFromParent();
  }
  // Eski HUD bellekten silinene dek bağlı kalır ve ikinci bir menü açar.
  P->OnGelistirmeMenusuAc.Clear();
  if (HudSinifi) {
    AktifHud = CreateWidget<UUserWidget>(
        GetWorld()->GetFirstPlayerController(), HudSinifi);
    if (IsValid(AktifHud)) {
      AktifHud->AddToViewport();
    }
  }
}

void ASiraYonetici::SirayiGoster() {
  APiyonKontrol *Yerel = YerelPiyon();
  if (!IsValid(Yerel) || !IsValid(AktifPiyon)) {
    return;
  }
  GosterilenPiyon = AktifPiyon;

  for (TActorIterator<AKartGosterici> It(GetWorld()); It; ++It) {
    It->Gizle();
  }
  if (IsValid(Yerel->KameraYoneticiRef)) {
    Yerel->KameraYoneticiRef->KamerayiZaraOdakla();
  }

  Yerel->OnOyuncuRengiDegisti.Broadcast(Yerel->OyuncuRengi);
  Yerel->BakiyeGuncelle();
  Yerel->ZarDugmesiniYenile();
  if (bOyunBitti) {
    // Bağlananda son sıra, oyun sonu mesajından sonra gelebilir: yazı kalsın.
  } else if (Yerel == AktifPiyon) {
    Yerel->OnOlayBildirimi.Broadcast(
        TurkceBuyukHarf(TEXT("Sıra Sende")),
        FString::Printf(TEXT("%s zar atsın."), *Yerel->OyuncuAdi));
  } else {
    Yerel->OnOlayBildirimi.Broadcast(
        TurkceBuyukHarf(AktifPiyon->OyuncuAdi + TEXT(" oynuyor")), FString());
  }
  OnSiraDegisti.Broadcast(AktifPiyon);
}

void ASiraYonetici::OlayYolla(APiyonKontrol *Konu, const FString &Baslik,
                              const FString &Aciklama, bool bSahipHaric) {
  if (IsValid(Konu)) {
    Herkese_Olay(Konu, Konu->OyuncuAdi, Baslik, Aciklama, bSahipHaric);
  }
}

void ASiraYonetici::Herkese_Olay_Implementation(APiyonKontrol *Konu,
                                                const FString &Ad,
                                                const FString &Baslik,
                                                const FString &Aciklama,
                                                bool bSahipHaric) {
  APiyonKontrol *Yerel = YerelPiyon();
  const bool bSahip = Yerel == Konu;
  // İflas bilgisi son olaydan önce gelebilir: olay iflas yazısının üstüne yazmasın.
  if (!IsValid(Yerel) ||
      (bSahip && (bSahipHaric || Yerel->bIflasEttiMi))) {
    return;
  }
  Yerel->OnOlayBildirimi.Broadcast(
      TurkceBuyukHarf(bSahip ? Baslik : Ad + TEXT(": ") + Baslik), Aciklama);
}

APiyonKontrol *ASiraYonetici::GetAktifPiyon() const { return AktifPiyon; }

bool ASiraYonetici::OnlineMi() const { return GetNetMode() != NM_Standalone; }

APiyonKontrol *ASiraYonetici::YerelPiyon() const {
  const APlayerController *PC = GetWorld()->GetFirstPlayerController();
  return PC ? Cast<APiyonKontrol>(PC->GetPawn()) : nullptr;
}
