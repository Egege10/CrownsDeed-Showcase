#include "PiyonKontrol.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "KameraYonetici.h"
#include "KareVerisi.h"
#include "KartGosterici.h"
#include "Kismet/KismetMathLibrary.h"
#include "Net/UnrealNetwork.h"
#include "SiraYonetici.h"
#include "TahtaDizici.h"
#include "TekZar.h"
#include "TurkceMetin.h"
#include "TimerManager.h"

APiyonKontrol::APiyonKontrol() {
  PrimaryActorTick.bCanEverTick = true;
  bReplicates = true;
  bAlwaysRelevant = true;
  // Adımlar mesajla gelir; ikinci bir hareket kaynağı onlarla çekişmesin.
  SetReplicatingMovement(false);

  SahneKoku = CreateDefaultSubobject<USceneComponent>(TEXT("SahneKoku"));
  RootComponent = SahneKoku;

  PiyonMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PiyonMesh"));
  PiyonMesh->SetupAttachment(RootComponent);
}

void APiyonKontrol::BeginPlay() {
  Super::BeginPlay();

  if (HasAuthority()) {
    DurumuAyarla(ETurDurumu::ZarBekleniyor);
    bIflasEttiMi = false;
  }

  BakiyeGuncelle();

  if (KameraYoneticiRef) {
    KameraYoneticiRef->KamerayiZaraOdakla(true);
  }
}

void APiyonKontrol::GetLifetimeReplicatedProps(
    TArray<FLifetimeProperty> &OutLifetimeProps) const {
  Super::GetLifetimeReplicatedProps(OutLifetimeProps);
  DOREPLIFETIME(APiyonKontrol, OyuncuAdi);
  DOREPLIFETIME(APiyonKontrol, OyuncuRengi);
  DOREPLIFETIME(APiyonKontrol, Bakiye);
  DOREPLIFETIME(APiyonKontrol, SuAnkiDurum);
  DOREPLIFETIME(APiyonKontrol, UzerindeDurulanKare);
  DOREPLIFETIME(APiyonKontrol, MenuSeviyesi);
  DOREPLIFETIME(APiyonKontrol, MenuBakiyesi);
  DOREPLIFETIME(APiyonKontrol, SuAnkiKareIndeksi);
  DOREPLIFETIME(APiyonKontrol, ZindandaKalanTur);
  DOREPLIFETIME(APiyonKontrol, bIflasEttiMi);
}

void APiyonKontrol::NotifyControllerChanged() {
  Super::NotifyControllerChanged();
  YerelKurulumuHaberVer();
}

void APiyonKontrol::OnRep_OyuncuAdi() { YerelKurulumuHaberVer(); }

// SiraYonetici işaretçisi ancak yerel kurulumda dolar: yöneticiyi haritadan bul.
void APiyonKontrol::YerelKurulumuHaberVer() {
  for (TActorIterator<ASiraYonetici> It(GetWorld()); It; ++It) {
    It->YerelKurulumuDene();
  }
}

void APiyonKontrol::OnRep_OyuncuRengi() {
  OnOyuncuRengiDegisti.Broadcast(OyuncuRengi);
}

void APiyonKontrol::OnRep_Bakiye() {
  BakiyeGuncelle();
  MenuyuYenile();
}

void APiyonKontrol::DurumuAyarla(ETurDurumu Yeni) {
  SuAnkiDurum = Yeni;
  // Sıra değişimiyle birlikte gitsin: ayrı gelirse biten turda ZAR AT parlar.
  ForceNetUpdate();
  OnRep_SuAnkiDurum();
}

void APiyonKontrol::OnRep_SuAnkiDurum() {
  ZarDugmesiniYenile();
  MenuyuYenile();
}

// İflas paneli yalnızca iflas edenin ekranında çıkar. Bağlananda bilgi oyun sonu
// mesajından sonra gelebilir: onun yazısı kalsın.
void APiyonKontrol::OnRep_IflasEttiMi() {
  const bool bOyunBitti =
      IsValid(SiraYonetici) && SiraYonetici->OyunBittiMi();
  if (bIflasEttiMi && IsLocallyControlled() && !bOyunBitti) {
    OnIflasEtti.Broadcast();
  }
}

static int32 KareSeviyesi(const AKareVerisi *Kare) {
  return Kare->bSatinAlindiMi ? Kare->EvSayisi : -1;
}

void APiyonKontrol::MenuyuYenile() {
  if (SuAnkiDurum != ETurDurumu::KareAksiyonuBekleniyor) {
    if (bMenuAcildi) {
      bMenuAcildi = false;
      OnMenuleriKapat.Broadcast();
    }
    return;
  }
  // Menü kareyi ve bakiyeyi açılırken bir kez okur: ikisi de güncel olmalı.
  if (bMenuAcildi || !IsLocallyControlled() || !IsValid(UzerindeDurulanKare) ||
      KareSeviyesi(UzerindeDurulanKare) != MenuSeviyesi ||
      Bakiye != MenuBakiyesi) {
    return;
  }
  bMenuAcildi = true;
  if (UzerindeDurulanKare->bSatinAlindiMi) {
    OnGelistirmeMenusuAc.Broadcast(UzerindeDurulanKare);
  } else {
    OnSatinAlmaMenusuAc.Broadcast(UzerindeDurulanKare);
  }
}

void APiyonKontrol::MenuyuBekle() {
  MenuSeviyesi = KareSeviyesi(UzerindeDurulanKare);
  MenuBakiyesi = Bakiye;
  DurumuAyarla(ETurDurumu::KareAksiyonuBekleniyor);
}

void APiyonKontrol::ZarDugmesiniYenile() {
  const bool bSirada =
      !IsValid(SiraYonetici) || SiraYonetici->GetAktifPiyon() == this;
  OnZarAtilabilirDegisti.Broadcast(
      IsLocallyControlled() && bSirada && !bIflasEttiMi &&
      SuAnkiDurum == ETurDurumu::ZarBekleniyor);
}

void APiyonKontrol::Sunucu_ZarAt_Implementation() { ZarAtmaEyleminiBaslat(); }

void APiyonKontrol::ZarAtmaEyleminiBaslat() {
  UE_LOG(LogTemp, Warning,
         TEXT("Sinyal Geldi: Zar atma fonksiyonu tetiklendi!"));

  if (!HasAuthority()) {
    Sunucu_ZarAt();
    return;
  }
  if (SuAnkiDurum != ETurDurumu::ZarBekleniyor || bIflasEttiMi)
    return;
  if (IsValid(SiraYonetici) && SiraYonetici->GetAktifPiyon() != this)
    return;
  if (!Zar1Ref || !Zar2Ref || !ZarAtisNoktasi)
    return;

  DurumuAyarla(ETurDurumu::ZarAtiliyor);
  Herkese_ZarAtiliyor();

  TWeakObjectPtr<APiyonKontrol> WeakThis(this);
  GetWorld()->GetTimerManager().SetTimer(
      TH_FirlatmaGecikmesi, FTimerDelegate::CreateLambda([WeakThis]() {
        APiyonKontrol *Self = WeakThis.Get();
        if (!IsValid(Self) || !IsValid(Self->Zar1Ref) ||
            !IsValid(Self->Zar2Ref) || !IsValid(Self->ZarAtisNoktasi) ||
            !Self->GetWorld()) {
          return;
        }

        // Zarlar iç içe doğup birbirini fırlatmasın: aralarında bir zar boyu kalır.
        const float ZarAraligi =
            Self->Zar1Ref->ZarMesh->Bounds.SphereRadius + 10.f;
        FVector Z1Pos = Self->ZarAtisNoktasi->GetActorLocation() +
                        FVector(0, -ZarAraligi, 0);
        FVector AtisKuvveti1 = FVector(FMath::RandRange(50.f, 150.f),
                                       FMath::RandRange(-100.f, 100.f),
                                       FMath::RandRange(150.f, 250.f));
        FVector Tork1 = FVector(FMath::RandRange(500.f, 2000.f),
                                FMath::RandRange(500.f, 2000.f),
                                FMath::RandRange(500.f, 2000.f));
        Self->Zar1Ref->Firlat(Z1Pos, AtisKuvveti1, Tork1);

        FVector Z2Pos = Self->ZarAtisNoktasi->GetActorLocation() +
                        FVector(0, ZarAraligi, 0);
        FVector AtisKuvveti2 = FVector(FMath::RandRange(50.f, 150.f),
                                       FMath::RandRange(-100.f, 100.f),
                                       FMath::RandRange(150.f, 250.f));
        FVector Tork2 = FVector(FMath::RandRange(500.f, 2000.f),
                                FMath::RandRange(500.f, 2000.f),
                                FMath::RandRange(500.f, 2000.f));
        Self->Zar2Ref->Firlat(Z2Pos, AtisKuvveti2, Tork2);

        Self->GetWorld()->GetTimerManager().SetTimer(
            Self->TH_ZarKontrol, Self, &APiyonKontrol::ZarDurmaKontrolu, 0.1f,
            true);
      }),
      1.2f, false);
}

void APiyonKontrol::Herkese_ZarAtiliyor_Implementation() {
  if (KameraYoneticiRef) {
    KameraYoneticiRef->KamerayiZaraOdakla();
  }
}

void APiyonKontrol::ZarDurmaKontrolu() {
  if (Zar1Ref->ZarDurduMu() && Zar2Ref->ZarDurduMu()) {
    GetWorld()->GetTimerManager().ClearTimer(TH_ZarKontrol);

    int32 Z1 = Zar1Ref->ZarDegeriniAl();
    int32 Z2 = Zar2Ref->ZarDegeriniAl();
    AtilanToplamZar = Z1 + Z2;

    UE_LOG(LogTemp, Log, TEXT("🎲 Zarlar Durdu! Gelen: %d ve %d (Toplam: %d)"),
           Z1, Z2, AtilanToplamZar);

    Herkese_ZarSonucu(Zar1Ref->DurusuAl(), Zar2Ref->DurusuAl());

    GetWorld()->GetTimerManager().SetTimer(
        TH_PiyonaGecis, this, &APiyonKontrol::PiyonaGecisYap, 2.0f, false);
  }
}

// Sonuç yazısı değerleri zarlardan okur: önce zarlar.
void APiyonKontrol::Herkese_ZarSonucu_Implementation(FZarDurusu Durus1,
                                                     FZarDurusu Durus2) {
  if (IsValid(Zar1Ref) && IsValid(Zar2Ref)) {
    Zar1Ref->DurusuUygula(Durus1);
    Zar2Ref->DurusuUygula(Durus2);
  }
  OnZarSonucuGoster.Broadcast(Durus1.Sayi + Durus2.Sayi);
}

void APiyonKontrol::Herkese_ZarGizle_Implementation() {
  OnZarSonucuGizle.Broadcast();
  if (KameraYoneticiRef) {
    KameraYoneticiRef->KamerayiPiyonaOdakla(this);
  }
}

void APiyonKontrol::PiyonaGecisYap() {
  Herkese_ZarGizle();
  ZarSonucuIleYuru(AtilanToplamZar);
}

void APiyonKontrol::ZarSonucuIleYuru(int32 ToplamZar) {
  if (!HasAuthority() || SuAnkiDurum != ETurDurumu::ZarAtiliyor || bIflasEttiMi)
    return;

  if (ZindandaKalanTur > 0) {
    ZindandaKalanTur--;
    UE_LOG(LogTemp, Warning, TEXT("🔒 %s zindanda! Kalan Tur: %d"), *OyuncuAdi,
           ZindandaKalanTur);

    OlayiBildirVeTuruBitir(
        TEXT("Karanlık Zindan"),
        FString::Printf(TEXT("Zindandasın, bu tur yürüyemezsin. Kalan ceza turu: %d"),
                        ZindandaKalanTur));
    return;
  }

  KalanAdimSayisi = ToplamZar;
  DurumuAyarla(ETurDurumu::PiyonYuruyor);

  GetWorld()->GetTimerManager().SetTimer(TH_BaslangicBekleme, this,
                                         &APiyonKontrol::AdimAt, 2.0f, false);
}

void APiyonKontrol::AdimAt() {
  if (!TahtaDiziciRef || TahtaDiziciRef->SiraliKarelerListesi.Num() == 0) {
    TuruBitir();
    return;
  }

  if (KalanAdimSayisi <= 0) {
    bHareketEdiyorMu = false;
    if (TahtaDiziciRef->SiraliKarelerListesi.IsValidIndex(SuAnkiKareIndeksi)) {
      KareAksiyonunuGerceklestir(
          TahtaDiziciRef->SiraliKarelerListesi[SuAnkiKareIndeksi]);
    } else {
      TuruBitir();
    }
    return;
  }

  SuAnkiKareIndeksi =
      (SuAnkiKareIndeksi + 1) % TahtaDiziciRef->SiraliKarelerListesi.Num();

  if (SuAnkiKareIndeksi == 0) {
    TamamlananTurSayisi++;
    Bakiye += 100;
    BakiyeGuncelle();
    UE_LOG(LogTemp, Log,
           TEXT("🏁 Baslangic Sunagi'ndan gecildi! Tur: %d (+100 TL)"),
           TamamlananTurSayisi);
  }

  AKareVerisi *HedefKare =
      TahtaDiziciRef->SiraliKarelerListesi[SuAnkiKareIndeksi];
  if (!IsValid(HedefKare)) {
    TuruBitir();
    return;
  }

  KalanAdimSayisi--;
  const FVector Baslangic = GetActorLocation();
  const FVector KareNoktasi = HedefKare->GetActorLocation() + KareKaymasi;
  Herkese_Adim(Baslangic, FVector(KareNoktasi.X, KareNoktasi.Y, Baslangic.Z));
}

void APiyonKontrol::Herkese_Adim_Implementation(FVector Baslangic,
                                                FVector Hedef) {
  AdimBaslangicKonumu = Baslangic;
  AdimHedefKonumu = Hedef;

  FVector BakisYonu = (AdimHedefKonumu - AdimBaslangicKonumu).GetSafeNormal();
  if (!BakisYonu.IsNearlyZero()) {
    AdimHedefRotasyonu = FRotationMatrix::MakeFromX(BakisYonu).Rotator();
    AdimBaslangicRotasyonu = GetActorRotation();
  }

  GecenAdimZamani = 0.0f;
  bHareketEdiyorMu = true;
}

void APiyonKontrol::Herkese_Yerlestir_Implementation(FVector Konum) {
  // Bağlananda son adım hâlâ sürüyor olabilir; piyonu geri çekmesin.
  if (bHareketEdiyorMu) {
    bHareketEdiyorMu = false;
    SetActorRotation(AdimHedefRotasyonu);
  }
  SetActorLocation(Konum);
}

void APiyonKontrol::Tick(float DeltaTime) {
  Super::Tick(DeltaTime);

  if (bHareketEdiyorMu) {
    GecenAdimZamani += DeltaTime;
    float T = FMath::Clamp(GecenAdimZamani / FMath::Max(AdimSuresi, 0.01f),
                           0.0f, 1.0f);

    FVector AnlikPos = FMath::Lerp(AdimBaslangicKonumu, AdimHedefKonumu, T);

    SetActorLocation(AnlikPos);

    // Quaternion Slerp ile kusursuz pürüzsüz rota dönüşü
    FRotator AnlikRot = FQuat::Slerp(AdimBaslangicRotasyonu.Quaternion(),
                                     AdimHedefRotasyonu.Quaternion(), T)
                            .Rotator();
    SetActorRotation(AnlikRot);

    if (T >= 1.0f) {
      SetActorLocation(AdimHedefKonumu);
      SetActorRotation(AdimHedefRotasyonu);
      bHareketEdiyorMu = false;
      // Sonraki adımı kuran hesaplar.
      if (HasAuthority()) {
        AdimAt();
      }
    }
  }
}

void APiyonKontrol::KareAksiyonunuGerceklestir(AKareVerisi *InilenKare) {
  UzerindeDurulanKare = InilenKare;
  if (!UzerindeDurulanKare) {
    TuruBitir();
    return;
  }

  UE_LOG(LogTemp, Log, TEXT("📍 %s karesine inildi."),
         *UzerindeDurulanKare->KareAdi);

  switch (UzerindeDurulanKare->Tip) {
  case EKareTipi::Baslangic:
    Bakiye += 50;
    UE_LOG(LogTemp, Log, TEXT("🏁 Baslangic Sunagi bereketi: +50 TL"));
    OlayiBildirVeTuruBitir(TEXT("Başlangıç Sunağı"),
                           TEXT("Sunağın bereketiyle +50 TL ek ödül kazandın!"));
    return;

  case EKareTipi::Mulk:
    YonetMulkAksiyonu();
    return;

  case EKareTipi::Lonca:
    YonetLoncaAksiyonu();
    return;

  case EKareTipi::Ziyafet:
    YonetZiyafetAksiyonu();
    return;

  case EKareTipi::Zindan:
    UE_LOG(LogTemp, Log, TEXT("🔒 Ziyaretci olarak Zindana ugrandi."));
    OlayiBildirVeTuruBitir(TEXT("Karanlık Zindan"),
                           TEXT("Zindana yalnızca ziyaretçi olarak uğradın."));
    return;

  case EKareTipi::MistikYolculuk:
    bMistikSecimAktifMi = true;
    UE_LOG(LogTemp, Log, TEXT("🌀 Mistik Yolculuk aktif!"));
    OlayiBildirVeTuruBitir(TEXT("Mistik Yolculuk"),
                           TEXT("Mistik geçitte kısa bir mola verdin."));
    return;

  case EKareTipi::Vergi: {
    int32 OdenecekVergi = (SuAnkiKareIndeksi == 4) ? 50 : HesaplaMulkVergisi();
    Bakiye -= OdenecekVergi;
    UE_LOG(LogTemp, Log, TEXT("💸 Vergi odendi: -%d TL"), OdenecekVergi);
    OlayiBildirVeTuruBitir(
        UzerindeDurulanKare->KareAdi,
        FString::Printf(TEXT("Krallık hazinesine %d TL vergi ödedin."),
                        OdenecekVergi));
    return;
  }

  case EKareTipi::Musibet:
    YonetMusibetAksiyonu();
    return;

  case EKareTipi::Hazine: {
    const int32 HazineSecenekleri[] = {100, 150, 200};
    int32 KazanilanHazine = HazineSecenekleri[FMath::RandRange(0, 2)];
    Bakiye += KazanilanHazine;
    UE_LOG(LogTemp, Log, TEXT("💰 Hazine bulundu: +%d TL"), KazanilanHazine);
    OlayiBildirVeTuruBitir(
        TEXT("Hazine Sandığı"),
        FString::Printf(TEXT("Sandıktan %d TL değerinde altın çıktı!"),
                        KazanilanHazine));
    return;
  }

  case EKareTipi::KaderKuresi:
    YonetKaderKuresiAksiyonu();
    return;

  case EKareTipi::Arena:
    YonetArenaAksiyonu();
    return;

  default:
    break;
  }

  BakiyeGuncelle();

  if (BakiyeKontrolEt()) {
    TuruBitir();
  }
}

// Kirayı öder, sahibe geçen tutarı döndürür. Para yetmezse sahip yalnızca
// eldekini alır; ödeyenin bakiyesi eksiye düşer ve iflas kontrolüne takılır.
static int32 KiraOde(APiyonKontrol *Odeyen, const AKareVerisi *Kare,
                     int32 Kira) {
  const int32 Odenen = FMath::Clamp(Odeyen->Bakiye, 0, Kira);
  Odeyen->Bakiye -= Kira;
  if (IsValid(Kare->SahipPiyon)) {
    Kare->SahipPiyon->Bakiye += Odenen;
    Kare->SahipPiyon->BakiyeGuncelle();
  }
  UE_LOG(LogTemp, Log, TEXT("%s kisisine %d TL kira odendi (kira: %d TL)"),
         *Kare->SahipAdi, Odenen, Kira);
  return Odenen;
}

void APiyonKontrol::YonetMulkAksiyonu() {
  if (!UzerindeDurulanKare->bSatinAlindiMi) {
    if (Bakiye < UzerindeDurulanKare->SatinAlmaFiyati) {
      YetersizBakiyeUyarisiGoster(FString::Printf(
          TEXT("%s: Bakiye Yetersiz! (%s - %d TL)"), *OyuncuAdi,
          *UzerindeDurulanKare->KareAdi, UzerindeDurulanKare->SatinAlmaFiyati));
      return;
    }

    MenuyuBekle();
  } else if (UzerindeDurulanKare->SahipPiyon == this) {
    if (!UzerindeDurulanKare->bOtelVarMi) {
      int32 GerekenMaliyet = (UzerindeDurulanKare->EvSayisi < 3)
                                 ? UzerindeDurulanKare->EvMaliyeti
                                 : UzerindeDurulanKare->OtelMaliyeti;

      if (Bakiye < GerekenMaliyet) {
        YetersizBakiyeUyarisiGoster(FString::Printf(
            TEXT("%s binasını yükseltmek için %d TL gerekli."),
            *UzerindeDurulanKare->KareAdi, GerekenMaliyet));
        return;
      }

      // Tek başına piyonda menüyü dinleyen yoksa tur kilitlenmesin. Online'da
      // bağlananın menüsü kendi ekranında bağlıdır, kuran onu göremez.
      if (IsValid(SiraYonetici) || OnGelistirmeMenusuAc.IsBound()) {
        MenuyuBekle();
      } else {
        OlayiBildirVeTuruBitir(UzerindeDurulanKare->KareAdi,
                               TEXT("Kendi mülkündesin, burada güvendesin."));
      }
    } else {
      OlayiBildirVeTuruBitir(UzerindeDurulanKare->KareAdi,
                             TEXT("Binan en yüksek seviyede: Mabet."));
    }
  } else {
    const int32 Odenen = KiraOde(this, UzerindeDurulanKare,
                                 UzerindeDurulanKare->HesaplaGuncelKira());
    OlayiBildirVeTuruBitir(
        UzerindeDurulanKare->KareAdi,
        FString::Printf(TEXT("%d TL kira ödedin. (Sahibi: %s)"),
                        Odenen, *UzerindeDurulanKare->SahipAdi));
  }
}

void APiyonKontrol::YonetLoncaAksiyonu() {
  if (!UzerindeDurulanKare->bSatinAlindiMi) {
    if (Bakiye >= UzerindeDurulanKare->SatinAlmaFiyati) {
      MenuyuBekle();
    } else {
      YetersizBakiyeUyarisiGoster(
          FString::Printf(TEXT("%s: Lonca icin bakiye yetersiz!"), *OyuncuAdi));
    }
  } else if (UzerindeDurulanKare->SahipPiyon != this) {
    int32 SahipLoncaSayisi =
        HesaplaSahipOlunanLoncaSayisi(UzerindeDurulanKare->SahipPiyon);
    int32 LoncaKirasi =
        25 * FMath::RoundToInt(FMath::Pow(
                 2.0f, (float)FMath::Clamp(SahipLoncaSayisi - 1, 0, 3)));

    const int32 Odenen = KiraOde(this, UzerindeDurulanKare, LoncaKirasi);
    OlayiBildirVeTuruBitir(
        UzerindeDurulanKare->KareAdi,
        FString::Printf(TEXT("%d TL lonca ücreti ödedin. (Sahibi: %s)"),
                        Odenen, *UzerindeDurulanKare->SahipAdi));
  } else {
    TuruBitir();
  }
}

void APiyonKontrol::YonetZiyafetAksiyonu() {
  TArray<AKareVerisi *> Mulkler = GetirOyuncununMulkleri();
  if (Mulkler.Num() == 0) {
    OlayiBildirVeTuruBitir(
        TEXT("Krallık Ziyafeti"),
        TEXT("Henüz bir mülkün olmadığı için ziyafet düzenlenemedi."));
    return;
  }

  AKareVerisi *HedefMulk = Mulkler[0];
  // Mülk listesi tahtadan geldi: TahtaDiziciRef burada dolu.
  TWeakObjectPtr<AKareVerisi> &Aktif = TahtaDiziciRef->AktifZiyafetKaresi;
  bool bAyniMulk = (Aktif.Get() == HedefMulk);

  if (Aktif.IsValid() && !bAyniMulk) {
    Aktif->ZiyafetiKaldir();
  }

  HedefMulk->ZiyafetUygula(bAyniMulk);
  Aktif = HedefMulk;

  OlayiBildirVeTuruBitir(
      TEXT("Krallık Ziyafeti"),
      FString::Printf(TEXT("%s mülkünde ziyafet kuruldu! Yeni kira: %d TL"),
                      *HedefMulk->KareAdi, HedefMulk->HesaplaGuncelKira()));
}

void APiyonKontrol::YonetKaderKuresiAksiyonu() {
  // Kare tarafsız: kart yarı yarıya Musibet ya da Meleklerin Lütfu destesinden.
  if (FMath::RandBool()) {
    YonetMusibetAksiyonu();
    return;
  }

  if (KaderKartTablosu) {
    TArray<FKartVerisi *> Satirlar;
    KaderKartTablosu->GetAllRows<FKartVerisi>(TEXT("KaderKuresi"), Satirlar);
    if (Satirlar.Num() > 0) {
      const FKartVerisi *Secilen =
          Satirlar[FMath::RandRange(0, Satirlar.Num() - 1)];
      if (Secilen) {
        KartiUygula(*Secilen, TEXT("Meleklerin Lütfu"),
                    EKareTipi::KaderKuresi);
        return;
      }
    }
  }

  TArray<FKartVerisi> VarsayilanKartlar;
  auto Ekle = [&VarsayilanKartlar](const FString &Ad, const FString &Aciklama,
                                   EKartEtkisi Tip, int32 Miktar) {
    FKartVerisi Kart;
    Kart.KartAdi = Ad;
    Kart.KartAciklamasi = Aciklama;
    Kart.EtkiTipi = Tip;
    Kart.EtkiMiktari = Miktar;
    VarsayilanKartlar.Add(Kart);
  };

  Ekle(TEXT("Kraliyet Ödülü"),
       TEXT("Kraliyet elçisi seni ödüllendirdi! (+150 TL)"),
       EKartEtkisi::ParaKazan, 150);
  Ekle(TEXT("Gizli Harita"),
       TEXT("Eski bir haritada altın kesesi buldun! (+100 TL)"),
       EKartEtkisi::ParaKazan, 100);
  Ekle(TEXT("Tüccar Kervanı"),
       TEXT("Kervan ticaretinden kâr payı aldın! (+75 TL)"),
       EKartEtkisi::ParaKazan, 75);
  Ekle(TEXT("Sunağa Işınlanma"),
       TEXT("Kader rüzgarı seni Başlangıç Sunağına taşıdı! (+100 TL)"),
       EKartEtkisi::KareyeIlerle, 0);
  Ekle(TEXT("Rüzgar Desteği"), TEXT("Büyülü rüzgar seni 3 kare ileri taşıdı!"),
       EKartEtkisi::AdimAt, 3);
  Ekle(TEXT("Ziyafet Daveti"), TEXT("Krallık Ziyafetine davet edildin!"),
       EKartEtkisi::KareyeIlerle, 12);

  const FKartVerisi &Secilen =
      VarsayilanKartlar[FMath::RandRange(0, VarsayilanKartlar.Num() - 1)];
  KartiUygula(Secilen, TEXT("Meleklerin Lütfu"), EKareTipi::KaderKuresi);
}

void APiyonKontrol::YonetMusibetAksiyonu() {
  if (MusibetKartTablosu) {
    TArray<FKartVerisi *> Satirlar;
    MusibetKartTablosu->GetAllRows<FKartVerisi>(TEXT("Musibet"), Satirlar);
    if (Satirlar.Num() > 0) {
      const FKartVerisi *Secilen =
          Satirlar[FMath::RandRange(0, Satirlar.Num() - 1)];
      if (Secilen) {
        KartiUygula(*Secilen, TEXT("Musibet Çukuru"), EKareTipi::Musibet);
        return;
      }
    }
  }

  TArray<FKartVerisi> VarsayilanKartlar;
  auto Ekle = [&VarsayilanKartlar](const FString &Ad, const FString &Aciklama,
                                   EKartEtkisi Tip, int32 Miktar) {
    FKartVerisi Kart;
    Kart.KartAdi = Ad;
    Kart.KartAciklamasi = Aciklama;
    Kart.EtkiTipi = Tip;
    Kart.EtkiMiktari = Miktar;
    VarsayilanKartlar.Add(Kart);
  };

  int32 MulkSayisi = GetirOyuncununMulkleri().Num();
  int32 OnarimMasrafi = FMath::Max(50, MulkSayisi * 25);

  Ekle(TEXT("Kaderin Sınavı"), TEXT("Kader küresi bir bedel istedi! (-50 TL)"),
       EKartEtkisi::ParaKaybet, 50);
  Ekle(TEXT("Gölge Hırsızları"),
       TEXT("Gölge hırsızları kesenden 75 TL çaldı!"),
       EKartEtkisi::ParaKaybet, 75);
  Ekle(TEXT("Fırtına Hasarı"),
       FString::Printf(
           TEXT("Fırtına mülklerine zarar verdi! Onarım masrafı: -%d TL"),
           OnarimMasrafi),
       EKartEtkisi::ParaKaybet, OnarimMasrafi);
  Ekle(TEXT("Karanlık Haraç"),
       TEXT("Çukurun bekçisi senden 100 TL haraç kesti!"),
       EKartEtkisi::ParaKaybet, 100);
  Ekle(TEXT("Lanetli Savrulma"),
       TEXT("Musibet rüzgarı seni 3 kare geri savurdu!"), EKartEtkisi::AdimAt,
       -3);
  Ekle(TEXT("Zindana Sürgün"),
       TEXT("Karanlık büyü seni 2 tur boyunca Zindana hapsetti!"),
       EKartEtkisi::ZindanaGit, 2);

  const FKartVerisi &Secilen =
      VarsayilanKartlar[FMath::RandRange(0, VarsayilanKartlar.Num() - 1)];
  KartiUygula(Secilen, TEXT("Musibet Çukuru"), EKareTipi::Musibet);
}

void APiyonKontrol::YonetArenaAksiyonu() {
  if (ArenaKartTablosu) {
    TArray<FKartVerisi *> Satirlar;
    ArenaKartTablosu->GetAllRows<FKartVerisi>(TEXT("Arena"), Satirlar);
    if (Satirlar.Num() > 0) {
      const FKartVerisi *Secilen =
          Satirlar[FMath::RandRange(0, Satirlar.Num() - 1)];
      if (Secilen) {
        KartiUygula(*Secilen, TEXT("Arena (Düello Meydanı)"), EKareTipi::Arena);
        return;
      }
    }
  }

  TArray<FKartVerisi> VarsayilanSenaryolar;
  auto Ekle = [&VarsayilanSenaryolar](const FString &Ad,
                                      const FString &Aciklama, EKartEtkisi Tip,
                                      int32 Miktar) {
    FKartVerisi Kart;
    Kart.KartAdi = Ad;
    Kart.KartAciklamasi = Aciklama;
    Kart.EtkiTipi = Tip;
    Kart.EtkiMiktari = Miktar;
    VarsayilanSenaryolar.Add(Kart);
  };

  Ekle(TEXT("Şampiyonluk Düellosu"),
       TEXT("Arenada rakibini alt ettin! Şampiyonluk ödülü: +200 TL"),
       EKartEtkisi::ParaKazan, 200);
  Ekle(TEXT("Gladyatör Bahsi"),
       TEXT("Tribün bahsini kazandın! (+120 TL)"), EKartEtkisi::ParaKazan,
       120);
  Ekle(TEXT("Kıran Kırana Beraberlik"),
       TEXT("Düello berabere bitti, katılım ödülü kazandın! (+50 TL)"),
       EKartEtkisi::ParaKazan, 50);
  Ekle(TEXT("Sert Çarpışma"),
       TEXT("Düelloda yenildin ve şifa masrafı ödedin! (-80 TL)"),
       EKartEtkisi::ParaKaybet, 80);
  Ekle(TEXT("Zafer Yürüyüşü"),
       TEXT("Tribünlerin coşkusuyla 2 kare ileri atıldın!"),
       EKartEtkisi::AdimAt, 2);
  Ekle(TEXT("Arena Cezası"),
       TEXT("Kural dışı hamle! 1 tur Zindana gönderildin."),
       EKartEtkisi::ZindanaGit, 1);

  const FKartVerisi &Secilen =
      VarsayilanSenaryolar[FMath::RandRange(0, VarsayilanSenaryolar.Num() - 1)];
  KartiUygula(Secilen, TEXT("Arena (Düello Meydanı)"), EKareTipi::Arena);
}

void APiyonKontrol::KartiUygula(const FKartVerisi &Kart,
                                const FString &KategoriBasligi,
                                EKareTipi DesteTipi) {
  FString TamBaslik =
      FString::Printf(TEXT("%s: %s"), *KategoriBasligi, *Kart.KartAdi);
  UE_LOG(LogTemp, Warning, TEXT("🃏 [%s] %s"), *TamBaslik,
         *Kart.KartAciklamasi);

  // Etkiden önce: etki turu hemen bitirirse TuruBitir kartı gizler.
  Herkese_KartGoster(DesteTipi, Kart, OlayMesajiSuresi);

  switch (Kart.EtkiTipi) {
  case EKartEtkisi::ParaKazan:
    Bakiye += FMath::Abs(Kart.EtkiMiktari);
    OlayiBildirVeTuruBitir(TamBaslik, Kart.KartAciklamasi);
    break;

  case EKartEtkisi::ParaKaybet:
    Bakiye -= FMath::Abs(Kart.EtkiMiktari);
    OlayiBildirVeTuruBitir(TamBaslik, Kart.KartAciklamasi);
    break;

  case EKartEtkisi::ZindanaGit:
    ZindandaKalanTur = FMath::Max(1, Kart.EtkiMiktari);
    KareyeIsinla(10, false, false);
    OlayiBildirVeTuruBitir(TamBaslik, Kart.KartAciklamasi);
    break;

  case EKartEtkisi::KareyeIlerle: {
    OlayiBildir(TamBaslik, Kart.KartAciklamasi);
    bool bGecisOdulu = (Kart.EtkiMiktari == 0);
    KareyeIsinla(Kart.EtkiMiktari, bGecisOdulu, true);
    break;
  }

  case EKartEtkisi::AdimAt: {
    OlayiBildir(TamBaslik, Kart.KartAciklamasi);
    KareyeIsinla(SuAnkiKareIndeksi + Kart.EtkiMiktari, Kart.EtkiMiktari > 0,
                 true);
    break;
  }

  default:
    OlayiBildirVeTuruBitir(TamBaslik, Kart.KartAciklamasi);
    break;
  }
}

void APiyonKontrol::Herkese_KartGoster_Implementation(EKareTipi DesteTipi,
                                                      FKartVerisi Kart,
                                                      float Sure) {
  for (TActorIterator<AKartGosterici> It(GetWorld()); It; ++It) {
    It->KartiGoster(DesteTipi, Kart, Sure);
  }
}

void APiyonKontrol::KareyeIsinla(int32 HedefIndeks, bool bBaslangicOduluVer,
                                 bool bHedefAksiyonuCalistir) {
  if (!TahtaDiziciRef || TahtaDiziciRef->SiraliKarelerListesi.Num() == 0) {
    BakiyeGuncelle();
    if (BakiyeKontrolEt()) {
      TuruBitir();
    }
    return;
  }

  const int32 KareSayisi = TahtaDiziciRef->SiraliKarelerListesi.Num();
  const bool bBaslangictanGecti =
      bBaslangicOduluVer && (HedefIndeks >= KareSayisi || HedefIndeks == 0);
  const int32 GuvenliIndeks =
      ((HedefIndeks % KareSayisi) + KareSayisi) % KareSayisi;

  SuAnkiKareIndeksi = GuvenliIndeks;

  if (bBaslangictanGecti) {
    TamamlananTurSayisi++;
    Bakiye += 100;
    BakiyeGuncelle();
  }

  AKareVerisi *HedefKare = TahtaDiziciRef->SiraliKarelerListesi[SuAnkiKareIndeksi];
  if (!IsValid(HedefKare)) {
    if (BakiyeKontrolEt()) {
      TuruBitir();
    }
    return;
  }

  const FVector KareNoktasi = HedefKare->GetActorLocation() + KareKaymasi;
  Herkese_Yerlestir(
      FVector(KareNoktasi.X, KareNoktasi.Y, GetActorLocation().Z));

  if (bHedefAksiyonuCalistir && OlayZincirSayaci < 2) {
    OlayZincirSayaci++;
    DurumuAyarla(ETurDurumu::KareEtkisiUygulaniyor);
    TWeakObjectPtr<APiyonKontrol> WeakThis(this);
    TWeakObjectPtr<AKareVerisi> WeakHedef(HedefKare);
    if (GetWorld()) {
      GetWorld()->GetTimerManager().SetTimer(
          TH_OlayBekleme,
          FTimerDelegate::CreateLambda([WeakThis, WeakHedef]() {
            APiyonKontrol *Self = WeakThis.Get();
            AKareVerisi *Kare = WeakHedef.Get();
            if (!IsValid(Self))
              return;
            if (IsValid(Kare)) {
              Self->KareAksiyonunuGerceklestir(Kare);
            } else {
              Self->TuruBitir();
            }
          }),
          OlayMesajiSuresi, false);
    } else {
      KareAksiyonunuGerceklestir(HedefKare);
    }
  } else if (bHedefAksiyonuCalistir) {
    // Zincir burada biter; son kart okunacak kadar beklenir.
    DurumuAyarla(ETurDurumu::KareEtkisiUygulaniyor);
    BakiyeGuncelle();
    if (BakiyeKontrolEt()) {
      GetWorld()->GetTimerManager().SetTimer(
          TH_OlayBekleme, this, &APiyonKontrol::TuruBitir, OlayMesajiSuresi,
          false);
    }
  }
}

void APiyonKontrol::OlayiBildir(const FString &Baslik,
                                const FString &Aciklama) {
  if (IsValid(SiraYonetici)) {
    SiraYonetici->OlayYolla(this, Baslik, Aciklama);
  } else {
    OnOlayBildirimi.Broadcast(TurkceBuyukHarf(Baslik), Aciklama);
  }
}

void APiyonKontrol::OlayiBildirVeTuruBitir(const FString &Baslik,
                                           const FString &Aciklama) {
  DurumuAyarla(ETurDurumu::KareEtkisiUygulaniyor);
  OlayiBildir(Baslik, Aciklama);
  BakiyeGuncelle();

  if (!BakiyeKontrolEt()) {
    return;
  }

  if (GetWorld()) {
    GetWorld()->GetTimerManager().SetTimer(
        TH_OlayBekleme, this, &APiyonKontrol::TuruBitir, OlayMesajiSuresi,
        false);
  } else {
    TuruBitir();
  }
}

// Seçim yalnızca menü açıkken ve bir kez geçerli: çift tıklama ya da sırası
// geçmiş bir menü para çekmesin, turu bitirmesin.
static bool MenuSecimiGecerliMi(const APiyonKontrol *Piyon) {
  return Piyon->SuAnkiDurum == ETurDurumu::KareAksiyonuBekleniyor &&
         IsValid(Piyon->UzerindeDurulanKare);
}

void APiyonKontrol::Sunucu_IlkSatinAl_Implementation(int32 EklenecekEvSayisi) {
  ButonSecildi_IlkSatinAl(EklenecekEvSayisi);
}

void APiyonKontrol::Sunucu_EvGelistir_Implementation(int32 EklenecekEvSayisi) {
  ButonSecildi_EvGelistir(EklenecekEvSayisi);
}

void APiyonKontrol::Sunucu_OteleGelistir_Implementation() {
  ButonSecildi_OteleGelistir();
}

void APiyonKontrol::Sunucu_PasGec_Implementation() { ButonSecildi_PasGec(); }

void APiyonKontrol::ButonSecildi_IlkSatinAl(int32 EklenecekEvSayisi) {
  if (!HasAuthority()) {
    Sunucu_IlkSatinAl(EklenecekEvSayisi);
    return;
  }
  if (!MenuSecimiGecerliMi(this) || UzerindeDurulanKare->bSatinAlindiMi)
    return;

  // İlk gelişte en fazla 2. seviye; 3. seviye için kareye tekrar gelinir.
  const int32 Adet = UzerindeDurulanKare->Tip == EKareTipi::Mulk
                         ? FMath::Clamp(EklenecekEvSayisi, 0, 2)
                         : 0;
  const int32 ToplamUcret = UzerindeDurulanKare->SatinAlmaFiyati +
                            (UzerindeDurulanKare->EvMaliyeti * Adet);
  if (Bakiye >= ToplamUcret) {
    Bakiye -= ToplamUcret;
    UzerindeDurulanKare->SahipPiyon = this;
    UzerindeDurulanKare->MulkuSatinAl(OyuncuAdi, OyuncuRengi);
    UzerindeDurulanKare->CokluEvInsaEt(Adet);
  }
  KapatPaneliVeBitir();
}

void APiyonKontrol::ButonSecildi_EvGelistir(int32 EklenecekEvSayisi) {
  if (!HasAuthority()) {
    Sunucu_EvGelistir(EklenecekEvSayisi);
    return;
  }
  if (!MenuSecimiGecerliMi(this) || UzerindeDurulanKare->SahipPiyon != this)
    return;

  const int32 Adet =
      FMath::Clamp(EklenecekEvSayisi, 0, 3 - UzerindeDurulanKare->EvSayisi);
  const int32 Maliyet = UzerindeDurulanKare->EvMaliyeti * Adet;
  if (Bakiye >= Maliyet) {
    Bakiye -= Maliyet;
    UzerindeDurulanKare->CokluEvInsaEt(Adet);
  }
  KapatPaneliVeBitir();
}

void APiyonKontrol::ButonSecildi_OteleGelistir() {
  if (!HasAuthority()) {
    Sunucu_OteleGelistir();
    return;
  }
  if (!MenuSecimiGecerliMi(this) || UzerindeDurulanKare->SahipPiyon != this)
    return;

  // Mabet yalnızca 3. seviye evin üstüne kurulur.
  const int32 Maliyet = UzerindeDurulanKare->OtelMaliyeti;
  if (UzerindeDurulanKare->EvSayisi >= 3 && !UzerindeDurulanKare->bOtelVarMi &&
      Bakiye >= Maliyet) {
    Bakiye -= Maliyet;
    UzerindeDurulanKare->OtelInsaEt();
  }
  KapatPaneliVeBitir();
}

void APiyonKontrol::ButonSecildi_PasGec() {
  if (!HasAuthority()) {
    Sunucu_PasGec();
    return;
  }
  if (!MenuSecimiGecerliMi(this))
    return;

  TuruBitir();
}

// Menüyü durum değişimi kapatır.
void APiyonKontrol::KapatPaneliVeBitir() {
  BakiyeGuncelle();

  if (BakiyeKontrolEt()) {
    // Kamera zara dönmeden oyuncu yeni binasını görsün.
    DurumuAyarla(ETurDurumu::KareEtkisiUygulaniyor);
    GetWorld()->GetTimerManager().SetTimer(
        TH_OlayBekleme, this, &APiyonKontrol::TuruBitir, 1.5f, false);
  }
}

void APiyonKontrol::TuruBitir() {
  if (!HasAuthority())
    return;
  // Sırası olmayan piyonun gecikmiş zamanlayıcısı sırayı ya da kamerayı bozmasın.
  if (IsValid(SiraYonetici) && SiraYonetici->GetAktifPiyon() != this)
    return;

  OlayZincirSayaci = 0;
  if (GetWorld()) {
    GetWorld()->GetTimerManager().ClearTimer(TH_OlayBekleme);
  }

  DurumuAyarla(ETurDurumu::ZarBekleniyor);

  for (TActorIterator<AKartGosterici> It(GetWorld()); It; ++It) {
    It->Gizle();
  }

  if (KameraYoneticiRef) {
    KameraYoneticiRef->KamerayiZaraOdakla();
  }

  if (IsValid(SiraYonetici)) {
    SiraYonetici->SonrakiOyuncu();
  }
}

void APiyonKontrol::BakiyeGuncelle() { OnBakiyeGuncellendi.Broadcast(Bakiye); }

bool APiyonKontrol::BakiyeKontrolEt() {
  if (Bakiye < 0) {
    IflasEt();
    return false;
  }
  return true;
}

void APiyonKontrol::IflasEt() {
  bIflasEttiMi = true;
  if (IsValid(TahtaDiziciRef)) {
    for (AKareVerisi *Kare : TahtaDiziciRef->SiraliKarelerListesi) {
      if (IsValid(Kare) && Kare->SahipPiyon == this) {
        Kare->SahipsizBirak();
      }
    }
  }
  // Menü durumu kalırsa ikinci bir pas geç turu erken bitirir.
  DurumuAyarla(ETurDurumu::KareEtkisiUygulaniyor);
  OnRep_IflasEttiMi();

  // İflas mesajı okunduktan sonra sıra kalan oyunculara geçsin.
  if (IsValid(SiraYonetici) && GetWorld()) {
    SiraYonetici->OlayYolla(this, TEXT("İflas"),
                            TEXT("Bütün mülkleri yeniden satışta."), true);
    GetWorld()->GetTimerManager().SetTimer(
        TH_OlayBekleme, this, &APiyonKontrol::TuruBitir, OlayMesajiSuresi,
        false);
  }
}

void APiyonKontrol::YetersizBakiyeUyarisiGoster(const FString &Mesaj) {
  DurumuAyarla(ETurDurumu::KareEtkisiUygulaniyor);
  Sahibe_YetersizBakiye(Mesaj);

  GetWorld()->GetTimerManager().SetTimer(
      TH_YetersizBakiyeTimer, this, &APiyonKontrol::TuruBitir,
      OlayMesajiSuresi, false);
}

void APiyonKontrol::Sahibe_YetersizBakiye_Implementation(const FString &Mesaj) {
  OnYetersizBakiye.Broadcast(Mesaj);
}

TArray<AKareVerisi *> APiyonKontrol::GetirOyuncununMulkleri() {
  TArray<AKareVerisi *> Liste;
  if (!TahtaDiziciRef)
    return Liste;

  for (AKareVerisi *Kare : TahtaDiziciRef->SiraliKarelerListesi) {
    if (IsValid(Kare) && Kare->Tip == EKareTipi::Mulk && Kare->bSatinAlindiMi &&
        Kare->SahipPiyon == this) {
      Liste.Add(Kare);
    }
  }
  return Liste;
}

int32 APiyonKontrol::HesaplaSahipOlunanLoncaSayisi(
    const APiyonKontrol *Sahip) {
  int32 Adet = 0;
  if (!TahtaDiziciRef)
    return Adet;

  for (AKareVerisi *Kare : TahtaDiziciRef->SiraliKarelerListesi) {
    if (IsValid(Kare) && Kare->Tip == EKareTipi::Lonca &&
        Kare->bSatinAlindiMi && Kare->SahipPiyon == Sahip) {
      Adet++;
    }
  }
  return Adet;
}

int32 APiyonKontrol::HesaplaMulkVergisi() {
  int32 ToplamDeger = 0;
  int32 MulkAdedi = 0;
  if (!TahtaDiziciRef)
    return 0;

  for (AKareVerisi *Kare : TahtaDiziciRef->SiraliKarelerListesi) {
    if (IsValid(Kare) &&
        (Kare->Tip == EKareTipi::Mulk || Kare->Tip == EKareTipi::Lonca) &&
        Kare->bSatinAlindiMi && Kare->SahipPiyon == this) {
      MulkAdedi++;
      int32 EkstraYatirim = (Kare->EvSayisi * Kare->EvMaliyeti) +
                            (Kare->bOtelVarMi ? Kare->OtelMaliyeti : 0);
      ToplamDeger += Kare->SatinAlmaFiyati + EkstraYatirim;
    }
  }

  if (MulkAdedi == 0)
    return 0;
  return FMath::RoundToInt(ToplamDeger * 0.20f);
}

// PiyonKontrol.cpp'nin en altı (SetupPlayerInputComponent fonksiyonunun altı)
void APiyonKontrol::SetupPlayerInputComponent(
    UInputComponent *PlayerInputComponent) {
  Super::SetupPlayerInputComponent(PlayerInputComponent);
}

bool APiyonKontrol::MulkSatinAl(AKareVerisi *HedefKare) {
  if (!HasAuthority() || !HedefKare || HedefKare->bSatinAlindiMi ||
      HedefKare->SahipPiyon != nullptr) {
    return false;
  }

  if (Bakiye >= HedefKare->SatinAlmaFiyati) {
    Bakiye -= HedefKare->SatinAlmaFiyati;
    HedefKare->SahipPiyon = this;

    // Karenin görselini ve sahipliğini güncelleyen ana çağrı:
    HedefKare->MulkuSatinAl(OyuncuAdi, OyuncuRengi);

    BakiyeGuncelle();
    OnMenuleriKapat.Broadcast();

    // Kamera zara dönmeden oyuncu yeni binasını görsün.
    DurumuAyarla(ETurDurumu::KareEtkisiUygulaniyor);
    GetWorld()->GetTimerManager().SetTimer(
        TH_OlayBekleme, this, &APiyonKontrol::TuruBitir, 1.5f, false);
    return true;
  }
  return false;
}

void APiyonKontrol::SatinAlmayiKapat() {
  if (!HasAuthority())
    return;
  OnMenuleriKapat.Broadcast();
  TuruBitir();
}