#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "KareVerisi.h"
#include "TekZar.h"
#include "PiyonKontrol.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UStaticMeshComponent;
class AKameraYonetici;
class ASiraYonetici;
class ATahtaDizici;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnSatinAlmaMenusuAc, AKareVerisi *,
                                            Kare);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnGelistirmeMenusuAc,
                                            AKareVerisi *, Kare);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnMenuleriKapat);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnBakiyeGuncellendi, int32,
                                            YeniBakiye);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnIflasEtti);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnYetersizBakiye, FString, Mesaj);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnZarSonucuGoster, int32,
                                            ToplamZar);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnZarSonucuGizle);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnZarAtilabilirDegisti, bool,
                                            bAtilabilir);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnOyuncuRengiDegisti, FLinearColor,
                                            Renk);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnOlayBildirimi, FString,
                                             OlayBasligi, FString,
                                             OlayAciklamasi);

UENUM(BlueprintType)
enum class ETurDurumu : uint8 {
  ZarBekleniyor,
  ZarAtiliyor,
  PiyonYuruyor,
  KareAksiyonuBekleniyor,
  KareEtkisiUygulaniyor,
  TurBitti
};

UCLASS()
class MUNOPOLY_API APiyonKontrol : public APawn {
  GENERATED_BODY()

public:
  APiyonKontrol();

protected:
  virtual void BeginPlay() override;

public:
  virtual void Tick(float DeltaTime) override;
  virtual void SetupPlayerInputComponent(
      class UInputComponent *PlayerInputComponent) override;
  virtual void GetLifetimeReplicatedProps(
      TArray<FLifetimeProperty> &OutLifetimeProps) const override;
  virtual void NotifyControllerChanged() override;

  UFUNCTION(BlueprintCallable, Category = "Ekonomi")
  bool MulkSatinAl(class AKareVerisi *HedefKare);

  UFUNCTION(BlueprintCallable, Category = "Ekonomi")
  void SatinAlmayiKapat();

  // --- BİLEŞENLER ---
  UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bilesenler")
  USceneComponent *SahneKoku = nullptr;

  UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bilesenler")
  UStaticMeshComponent *PiyonMesh = nullptr;

  UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Kamera")
  USpringArmComponent *KameraKolu = nullptr;

  UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Kamera")
  UCameraComponent *TakipKamerasi = nullptr;

  // --- REFERANSLAR ---
  UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Referanslar")
  AKameraYonetici *KameraYoneticiRef = nullptr;

  UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Referanslar")
  ATahtaDizici *TahtaDiziciRef = nullptr;

  // Oyun başında sıra yöneticisi atar; yoksa piyon tek başına oynar.
  UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Referanslar")
  TObjectPtr<ASiraYonetici> SiraYonetici;

  // Aynı karedeki piyonlar üst üste binmesin diye kare merkezinden kayma.
  FVector KareKaymasi = FVector::ZeroVector;

  // --- ZAR SİSTEMİ ---
  UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Zar Sistemi")
  ATekZar *Zar1Ref = nullptr;

  UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Zar Sistemi")
  ATekZar *Zar2Ref = nullptr;

  UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Zar Sistemi")
  AActor *ZarAtisNoktasi = nullptr;

  // --- OYUNCU DURUMU ---
  // Kurulum ekranında bu adla seçilir; haritadaki her piyonda farklıdır.
  UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "Oyuncu Durumu")
  FString FigurAdi;

  UPROPERTY(EditAnywhere, BlueprintReadWrite, ReplicatedUsing = OnRep_OyuncuAdi,
            Category = "Oyuncu Durumu")
  FString OyuncuAdi;

  UPROPERTY(EditAnywhere, BlueprintReadWrite,
            ReplicatedUsing = OnRep_OyuncuRengi, Category = "Oyuncu Durumu")
  FLinearColor OyuncuRengi = FLinearColor::White;

  UPROPERTY(EditAnywhere, BlueprintReadWrite, ReplicatedUsing = OnRep_Bakiye,
            Category = "Oyuncu Durumu")
  int32 Bakiye = 1500;

  UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Replicated,
            Category = "Oyuncu Durumu")
  int32 ZindandaKalanTur = 0;

  UPROPERTY(VisibleAnywhere, BlueprintReadOnly,
            ReplicatedUsing = OnRep_IflasEttiMi, Category = "Oyuncu Durumu")
  bool bIflasEttiMi = false;

  UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Oyuncu Durumu")
  bool bMistikSecimAktifMi = false;

  // Yalnızca DurumuAyarla yazar.
  UPROPERTY(VisibleAnywhere, BlueprintReadOnly,
            ReplicatedUsing = OnRep_SuAnkiDurum, Category = "Oyuncu Durumu")
  ETurDurumu SuAnkiDurum = ETurDurumu::ZarBekleniyor;

  UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Oyuncu Durumu")
  int32 TamamlananTurSayisi = 0;

  // --- DELEGATES ---
  UPROPERTY(BlueprintAssignable, Category = "Arayuz")
  FOnSatinAlmaMenusuAc OnSatinAlmaMenusuAc;

  UPROPERTY(BlueprintAssignable, Category = "Arayuz")
  FOnGelistirmeMenusuAc OnGelistirmeMenusuAc;

  UPROPERTY(BlueprintAssignable, Category = "Arayuz")
  FOnMenuleriKapat OnMenuleriKapat;

  UPROPERTY(BlueprintAssignable, Category = "Arayuz")
  FOnBakiyeGuncellendi OnBakiyeGuncellendi;

  UPROPERTY(BlueprintAssignable, Category = "Arayuz")
  FOnIflasEtti OnIflasEtti;

  UPROPERTY(BlueprintAssignable, Category = "Arayuz")
  FOnYetersizBakiye OnYetersizBakiye;

  UPROPERTY(BlueprintAssignable, Category = "Arayuz")
  FOnZarSonucuGoster OnZarSonucuGoster;

  UPROPERTY(BlueprintAssignable, Category = "Arayuz")
  FOnZarSonucuGizle OnZarSonucuGizle;

  // Zar atma düğmesi bununla görünür/gizlenir.
  UPROPERTY(BlueprintAssignable, Category = "Arayuz")
  FOnZarAtilabilirDegisti OnZarAtilabilirDegisti;

  // Arayüz oyuncunun rengini bununla alır.
  UPROPERTY(BlueprintAssignable, Category = "Arayuz")
  FOnOyuncuRengiDegisti OnOyuncuRengiDegisti;

  UPROPERTY(BlueprintAssignable, Category = "Arayuz")
  FOnOlayBildirimi OnOlayBildirimi;

  // --- OLAY KART TABLOLARI (Opsiyonel DataTable, boşsa yerleşik olaylar
  // çalışır) ---
  UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Olay Tablolari")
  UDataTable *KaderKartTablosu = nullptr;

  UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Olay Tablolari")
  UDataTable *MusibetKartTablosu = nullptr;

  UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Olay Tablolari")
  UDataTable *ArenaKartTablosu = nullptr;

  // --- YÜRÜYÜŞ & KARE DEĞİŞKENLERİ ---
  UPROPERTY(Replicated)
  int32 SuAnkiKareIndeksi = 0;

  int32 KalanAdimSayisi = 0;
  bool bHareketEdiyorMu = false;
  int32 AtilanToplamZar = 0;

  FVector AdimBaslangicKonumu = FVector::ZeroVector;
  FVector AdimHedefKonumu = FVector::ZeroVector;
  FRotator AdimBaslangicRotasyonu = FRotator::ZeroRotator;
  FRotator AdimHedefRotasyonu = FRotator::ZeroRotator;
  float GecenAdimZamani = 0.f;

  UPROPERTY(EditAnywhere, Category = "Yurume Ayarlari")
  float AdimSuresi = 0.4f;

  UPROPERTY(EditAnywhere, Category = "Yurume Ayarlari")
  float ZiplamaYuksekligi = 60.0f;

  // Olay mesajı ekranda bu kadar kalır, tur da o sürenin sonunda biter.
  UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arayuz",
            meta = (ClampMin = "0.5", Units = "Seconds"))
  float OlayMesajiSuresi = 3.0f;

  UPROPERTY(Replicated)
  AKareVerisi *UzerindeDurulanKare = nullptr;

  // Menü açılırken kuranın gördüğü bina seviyesi (sahipsizse -1) ve bakiye. Kare
  // ayrı aktördür, güncellemesi piyondan sonra gelebilir: bağlanan bunları bekler.
  // Menü beklenirken Bakiye değişmemeli: ikisi tutmazsa bağlananda menü açılmaz.
  UPROPERTY(Replicated)
  int32 MenuSeviyesi = -1;

  UPROPERTY(Replicated)
  int32 MenuBakiyesi = 0;

  FTimerHandle TH_BaslangicBekleme;
  FTimerHandle TH_SonrakiAdim;
  FTimerHandle TH_YetersizBakiyeTimer;
  FTimerHandle TH_FirlatmaGecikmesi;
  FTimerHandle TH_ZarKontrol;
  FTimerHandle TH_PiyonaGecis;
  FTimerHandle TH_OlayBekleme;

  int32 OlayZincirSayaci = 0;

  // --- YARDIMCI FONKSİYONLAR ---
  void DurumuAyarla(ETurDurumu Yeni);

  // ZAR AT yalnızca bu ekranın piyonunda, sırası gelmişken ve zar beklenirken açık.
  void ZarDugmesiniYenile();

  // Mülk menüsünü bu ekranın piyonunda, seçim beklenirken bir kez açar; durum
  // bitince kapatır.
  void MenuyuYenile();

  // Bağlananda isteği kurana yollar; denetimler kuranda.
  UFUNCTION(BlueprintCallable, Category = "Mekanik")
  void ZarAtmaEyleminiBaslat();

  void ZarDurmaKontrolu();
  void PiyonaGecisYap();

  UFUNCTION(BlueprintCallable, Category = "Mekanik")
  void ZarSonucuIleYuru(int32 ToplamZar);

  void AdimAt();
  void KareAksiyonunuGerceklestir(AKareVerisi *InilenKare);

  UFUNCTION(BlueprintCallable, Category = "Mekanik")
  void TuruBitir();

  void BakiyeGuncelle();
  bool BakiyeKontrolEt();
  void IflasEt();
  void YetersizBakiyeUyarisiGoster(const FString &Mesaj);
  void KapatPaneliVeBitir();

  void MenuyuBekle();
  void YonetMulkAksiyonu();
  void YonetLoncaAksiyonu();
  void YonetZiyafetAksiyonu();
  void YonetKaderKuresiAksiyonu();
  void YonetMusibetAksiyonu();
  void YonetArenaAksiyonu();

  void KartiUygula(const FKartVerisi &Kart, const FString &KategoriBasligi,
                   EKareTipi DesteTipi);
  void KareyeIsinla(int32 HedefIndeks, bool bBaslangicOduluVer,
                    bool bHedefAksiyonuCalistir);
  void OlayiBildir(const FString &Baslik, const FString &Aciklama);
  void OlayiBildirVeTuruBitir(const FString &Baslik, const FString &Aciklama);

  UFUNCTION(BlueprintCallable, Category = "Arayuz Islemleri")
  void ButonSecildi_IlkSatinAl(int32 EklenecekEvSayisi);

  UFUNCTION(BlueprintCallable, Category = "Arayuz Islemleri")
  void ButonSecildi_EvGelistir(int32 EklenecekEvSayisi);

  UFUNCTION(BlueprintCallable, Category = "Arayuz Islemleri")
  void ButonSecildi_OteleGelistir();

  UFUNCTION(BlueprintCallable, Category = "Arayuz Islemleri")
  void ButonSecildi_PasGec();

  TArray<AKareVerisi *> GetirOyuncununMulkleri();
  int32 HesaplaSahipOlunanLoncaSayisi(const APiyonKontrol *Sahip);
  int32 HesaplaMulkVergisi();

private:
  // Bu ekranın kurulumu bu piyonu bekliyor olabilir.
  void YerelKurulumuHaberVer();

  UFUNCTION()
  void OnRep_OyuncuAdi();

  UFUNCTION()
  void OnRep_OyuncuRengi();

  UFUNCTION()
  void OnRep_Bakiye();

  UFUNCTION()
  void OnRep_SuAnkiDurum();

  UFUNCTION()
  void OnRep_IflasEttiMi();

  // Yalnızca bu bilgisayarda: menü bu durum için açıldı.
  bool bMenuAcildi = false;

  // --- İSTEKLER (bağlanandan kurana) ---
  UFUNCTION(Server, Reliable)
  void Sunucu_ZarAt();

  UFUNCTION(Server, Reliable)
  void Sunucu_IlkSatinAl(int32 EklenecekEvSayisi);

  UFUNCTION(Server, Reliable)
  void Sunucu_EvGelistir(int32 EklenecekEvSayisi);

  UFUNCTION(Server, Reliable)
  void Sunucu_OteleGelistir();

  UFUNCTION(Server, Reliable)
  void Sunucu_PasGec();

  // --- GÖSTERİLER (kurandan bütün ekranlara) ---
  UFUNCTION(NetMulticast, Reliable)
  void Herkese_ZarAtiliyor();

  UFUNCTION(NetMulticast, Reliable)
  void Herkese_ZarSonucu(FZarDurusu Durus1, FZarDurusu Durus2);

  UFUNCTION(NetMulticast, Reliable)
  void Herkese_ZarGizle();

  // Ara hareketi her ekran kendi Tick'inde çizer.
  UFUNCTION(NetMulticast, Reliable)
  void Herkese_Adim(FVector Baslangic, FVector Hedef);

  UFUNCTION(NetMulticast, Reliable)
  void Herkese_Yerlestir(FVector Konum);

  UFUNCTION(NetMulticast, Reliable)
  void Herkese_KartGoster(EKareTipi DesteTipi, FKartVerisi Kart, float Sure);

  // --- YALNIZCA PİYONUN SAHİBİNE ---
  UFUNCTION(Client, Reliable)
  void Sahibe_YetersizBakiye(const FString &Mesaj);
};