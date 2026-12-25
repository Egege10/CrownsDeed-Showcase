#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "KareVerisi.h"
#include "KartGosterici.generated.h"

class UStaticMeshComponent;
class UWidgetComponent;

// Çekilen kartı desteden kameranın önüne uçurur, okutur ve geri götürür.
// Yalnızca görseldir: tur akışı bu aktörü beklemez, eksikse oyun aynen sürer.
UCLASS()
class MUNOPOLY_API AKartGosterici : public AActor {
  GENERATED_BODY()

public:
  AKartGosterici();

  virtual void Tick(float DeltaTime) override;

  // Kader Küresi ve Musibet dışındaki tiplerde bir şey yapmaz.
  void KartiGoster(EKareTipi DesteTipi, const FKartVerisi &Kart,
                   float ToplamSure);

  void Gizle();

  // Ağı ve ön yüz arayüzü haritadaki aktörde seçilir.
  UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Kart")
  TObjectPtr<UStaticMeshComponent> KartMesh;

  UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Kart")
  TObjectPtr<UWidgetComponent> KartYuzu;

  // Kart, arka yüz malzemesini de çekildiği desteden alır.
  UPROPERTY(EditInstanceOnly, Category = "Kart")
  TObjectPtr<AActor> KaderDestesi;

  UPROPERTY(EditInstanceOnly, Category = "Kart")
  TObjectPtr<AActor> MusibetDestesi;

private:
  // Kartın kamera önündeki duruşu; oyuncu, kamera ya da ekran yoksa false.
  bool DurusuHesapla(FTransform &Durus) const;

  FTransform BaslangicDonusumu;
  FQuat SonDurusDonusu = FQuat::Identity;
  float GecenSure = 0.f;
  float GosterimSuresi = 0.f;
};
