#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "GameFramework/Actor.h"
#include "KareVerisi.generated.h"


// --- KART SİSTEMİ ALTYAPISI ---
UENUM(BlueprintType)
enum class EKartEtkisi : uint8 {
  ParaKazan UMETA(DisplayName = "Para Kazan"),
  ParaKaybet UMETA(DisplayName = "Para Kaybet"),
  ZindanaGit UMETA(DisplayName = "Zindana Git"),
  KareyeIlerle UMETA(DisplayName = "Belirli Kareye İlerle"),
  AdimAt UMETA(DisplayName = "Adım İleri/Geri Git")
};

USTRUCT(BlueprintType)
struct FKartVerisi : public FTableRowBase {
  GENERATED_BODY()

  UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kart Verisi")
  FString KartAdi;

  UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kart Verisi")
  FString KartAciklamasi;

  UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kart Verisi")
  EKartEtkisi EtkiTipi = EKartEtkisi::ParaKazan;

  UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kart Verisi")
  int32 EtkiMiktari = 0;
};

// --- KARE SİSTEMİ ALTYAPISI ---
UENUM(BlueprintType)
enum class EKareTipi : uint8 {
  Baslangic,
  Mulk,
  Lonca,
  Ziyafet,
  Zindan,
  MistikYolculuk,
  Vergi,
  Musibet,
  Hazine,
  KaderKuresi,
  Arena
};

UCLASS()
class MUNOPOLY_API AKareVerisi : public AActor {
  GENERATED_BODY()

public:
  AKareVerisi();

protected:
  virtual void BeginPlay() override;

public:
  virtual void Tick(float DeltaTime) override;
  virtual void GetLifetimeReplicatedProps(
      TArray<FLifetimeProperty> &OutLifetimeProps) const override;

  // Bileşenler
  UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bilesenler")
  class USceneComponent *SahneKoku = nullptr;

  UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bilesenler")
  class UStaticMeshComponent *KareMesh = nullptr;

  UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bilesenler")
  class UStaticMeshComponent *BinaMeshBileseni = nullptr;

  // Görsel Ayarlar

  // Görsel Ayarlar altında:
  UPROPERTY(EditDefaultsOnly, Category = "Gorsel Ayarlar")
  class UStaticMesh *SahiplikPiyonuMesh = nullptr;

  UPROPERTY(EditDefaultsOnly, Category = "Gorsel Ayarlar")
  class UStaticMesh *EvSeviye1Mesh = nullptr;

  UPROPERTY(EditDefaultsOnly, Category = "Gorsel Ayarlar")
  class UStaticMesh *EvSeviye2Mesh = nullptr;

  UPROPERTY(EditDefaultsOnly, Category = "Gorsel Ayarlar")
  class UStaticMesh *EvSeviye3Mesh = nullptr;

  UPROPERTY(EditDefaultsOnly, Category = "Gorsel Ayarlar")
  class UStaticMesh *OtelMesh = nullptr;

  UPROPERTY(EditDefaultsOnly, Category = "Gorsel Ayarlar")
  float BinaYukseklikOfseti = 10.0f;

  UPROPERTY(EditDefaultsOnly, Category = "Gorsel Ayarlar")
  FVector BinaOlcegi = FVector(1.0f);

  UPROPERTY()
  class UMaterialInstanceDynamic *DinamikMateryal = nullptr;

  // Temel Kare Özellikleri
  UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kare Ayarlari")
  FString KareAdi;

  UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kare Ayarlari")
  EKareTipi Tip = EKareTipi::Mulk;

  UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kare Ayarlari")
  int32 RenkGrubuKodu = 0;

  // TahtaDizici'nin karta boyadığı renk; satın alma menüsü aynı rengi kullanır.
  UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Kare Ayarlari")
  FLinearColor KartRengi = FLinearColor::White;

  // Sahiplik ve Ekonomi
  UPROPERTY(EditAnywhere, BlueprintReadWrite,
            ReplicatedUsing = OnRep_MulkDurumu, Category = "Mulk Durumu")
  bool bSatinAlindiMi = false;

  UPROPERTY(EditAnywhere, BlueprintReadWrite,
            ReplicatedUsing = OnRep_MulkDurumu, Category = "Mulk Durumu")
  FString SahipAdi;

  UPROPERTY(EditAnywhere, BlueprintReadWrite,
            ReplicatedUsing = OnRep_MulkDurumu, Category = "Mulk Durumu")
  FLinearColor OyuncuRengi;

  UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mulk Ekonomisi")
  int32 SatinAlmaFiyati = 0;

  UPROPERTY(EditAnywhere, BlueprintReadWrite,
            ReplicatedUsing = OnRep_MulkDurumu, Category = "Mulk Ekonomisi")
  int32 KiraBedeli = 0;

  UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mulk Ekonomisi")
  int32 EvMaliyeti = 0;

  UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mulk Ekonomisi")
  int32 OtelMaliyeti = 0;

  UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mulk Ekonomisi")
  int32 EvBasiKiraArtisi = 0;

  UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mulk Ekonomisi")
  int32 OtelKiraBonusu = 0;

  UPROPERTY(EditAnywhere, BlueprintReadWrite,
            ReplicatedUsing = OnRep_MulkDurumu, Category = "Mulk Durumu")
  class APiyonKontrol *SahipPiyon = nullptr;

  // Geliştirme Durumu
  UPROPERTY(VisibleAnywhere, BlueprintReadOnly,
            ReplicatedUsing = OnRep_MulkDurumu, Category = "Gelistirme Durumu")
  int32 EvSayisi = 0;

  UPROPERTY(VisibleAnywhere, BlueprintReadOnly,
            ReplicatedUsing = OnRep_MulkDurumu, Category = "Gelistirme Durumu")
  bool bOtelVarMi = false;

  UPROPERTY(VisibleAnywhere, BlueprintReadOnly,
            ReplicatedUsing = OnRep_MulkDurumu, Category = "Gelistirme Durumu")
  bool bZiyafetAktifMi = false;

  UPROPERTY(VisibleAnywhere, BlueprintReadOnly,
            ReplicatedUsing = OnRep_MulkDurumu, Category = "Gelistirme Durumu")
  int32 ArdisikZiyafetSayisi = 0;

  // Fonksiyonlar
  UFUNCTION(BlueprintCallable, Category = "Mulk Islemleri")
  void MulkuSatinAl(const FString &YeniSahip, FLinearColor SahipRengi);

  // İflas eden sahibin mülkü: binalar kalkar, kare yeniden satın alınabilir.
  void SahipsizBirak();

  UFUNCTION(BlueprintCallable, Category = "Mulk Islemleri")
  int32 HesaplaGuncelKira() const;

  UFUNCTION(BlueprintCallable, Category = "Mulk Islemleri")
  void CokluEvInsaEt(int32 Adet);

  UFUNCTION(BlueprintCallable, Category = "Mulk Islemleri")
  void OtelInsaEt();

  UFUNCTION(BlueprintCallable, Category = "Mulk Islemleri")
  void ZiyafetUygula(bool bAyniMulk);

  UFUNCTION(BlueprintCallable, Category = "Mulk Islemleri")
  void ZiyafetiKaldir();

  UFUNCTION(BlueprintImplementableEvent, Category = "Kare Guncelleme")
  void KartiGuncelle(const FText &AdText, const FLinearColor &Renk,
                     int32 Fiyat);

  float GetirRenkCarpani() const;

  // KiraBedeli'nin evlerden ve Mabet'ten gelen kısmı.
  int32 BinaKiraPayi() const;

  // Bayrağı, binayı ve boyayı yalnızca karenin durumundan çizer; tekrar
  // çağrılması zararsızdır.
  void GorseliYenile();

private:
  UFUNCTION()
  void OnRep_MulkDurumu();
};