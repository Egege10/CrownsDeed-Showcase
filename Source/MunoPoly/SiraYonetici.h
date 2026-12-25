#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SiraYonetici.generated.h"

class APiyonKontrol;
class UKurulumEkrani;
class UOyunSonuEkrani;
class UUserWidget;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnSiraDegisti, APiyonKontrol *,
                                            AktifPiyon);

// Haritadaki piyonları sırayla oynatır; arayüzler GetPlayerPawn(0) kullanır.
// Aynı bilgisayarda sırası gelen piyon oyuncunun kontrolüne geçer ve HUD ona göre
// yeniden kurulur. Online'da herkes tek piyonu ve tek HUD'u oyun boyunca tutar.
UCLASS()
class MUNOPOLY_API ASiraYonetici : public AActor {
  GENERATED_BODY()

public:
  ASiraYonetici();

  virtual void GetLifetimeReplicatedProps(
      TArray<FLifetimeProperty> &OutLifetimeProps) const override;

  // Sırası biten piyon çağırır.
  void SonrakiOyuncu();

  UFUNCTION(BlueprintPure, Category = "Sira")
  APiyonKontrol *GetAktifPiyon() const;

  bool OnlineMi() const;

  bool OyunBittiMi() const { return bOyunBitti; }

  // Bu ekranın piyonu; henüz verilmediyse nullptr.
  APiyonKontrol *YerelPiyon() const;

  // Bu ekranın piyonlarını, girdisini ve HUD'unu bir kez kurar. Gerekenler ağdan
  // farklı sıralarla gelebilir: her biri gelince çağrılır, eksik varsa çıkar.
  void YerelKurulumuDene();

  // Sıradaki oyuncuyu bu ekranın arayüzüne bildirir.
  void SirayiGoster();

  // Konu olan oyuncunun olayını bütün ekranlara yollar; izleyenler başlıkta
  // onun adını görür. bSahipHaric: konu olan oyuncu mesajı görmez.
  void OlayYolla(APiyonKontrol *Konu, const FString &Baslik,
                 const FString &Aciklama, bool bSahipHaric = false);

  UPROPERTY(BlueprintAssignable, Category = "Sira")
  FOnSiraDegisti OnSiraDegisti;

  UPROPERTY(EditAnywhere, Category = "Sira")
  TSubclassOf<UUserWidget> HudSinifi;

  UPROPERTY(EditAnywhere, Category = "Sira")
  TSubclassOf<UKurulumEkrani> KurulumSinifi;

  UPROPERTY(EditAnywhere, Category = "Sira")
  TSubclassOf<UOyunSonuEkrani> OyunSonuSinifi;

  // Aynı karedeki piyonlar birbirine girmesin diye kare merkezinden kayma.
  UPROPERTY(EditAnywhere, Category = "Sira", meta = (Units = "Centimeters"))
  float KareKaymasi = 60.f;

protected:
  virtual void BeginPlay() override;

private:
  // Harita hazır olunca her bilgisayarda çalışır. Kuranda, kurulum yapılmadıysa
  // ekranını açar, yapıldıysa oyunu başlatır.
  void Hazirla();
  void OyunuBaslat();
  void SirayiVer(APiyonKontrol *P);
  void HudKur(APiyonKontrol *P);

  UFUNCTION()
  void OnRep_Sira();

  // Ad mesajla gider: çoğaltılan ad daha gelmemiş olabilir.
  UFUNCTION(NetMulticast, Reliable)
  void Herkese_Olay(APiyonKontrol *Konu, const FString &Ad,
                    const FString &Baslik, const FString &Aciklama,
                    bool bSahipHaric);

  // Oyun sonu ekranını her bilgisayarda açar.
  UFUNCTION(NetMulticast, Reliable)
  void Herkese_OyunBitti(const FString &Kazanan);

  UPROPERTY(ReplicatedUsing = OnRep_Sira)
  TArray<TObjectPtr<APiyonKontrol>> Oyuncular;

  UPROPERTY()
  TObjectPtr<UUserWidget> AktifHud;

  UPROPERTY(ReplicatedUsing = OnRep_Sira)
  TObjectPtr<APiyonKontrol> AktifPiyon;

  UPROPERTY(ReplicatedUsing = OnRep_Sira)
  bool bOyunBasladi = false;

  // Yalnızca bu bilgisayarda:
  bool bHaritaHazir = false;
  bool bYerelKuruldu = false;
  bool bOyunBitti = false;
  TWeakObjectPtr<APiyonKontrol> GosterilenPiyon;

  FTimerHandle TH_Baslat;
};
