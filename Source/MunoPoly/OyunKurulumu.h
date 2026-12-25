#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "OyunKurulumu.generated.h"

// Bir oyuncunun başlangıç seçimi.
USTRUCT(BlueprintType)
struct FOyuncuSecimi {
  GENERATED_BODY()

  UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kurulum")
  FString Ad;

  UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kurulum")
  FLinearColor Renk = FLinearColor::White;

  // Haritadaki piyonun FigurAdi değeri.
  UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kurulum")
  FString Figur;
};

// Oyuncu seçimlerini tutar. Harita yeniden açılınca silinmez: "Yeniden Oyna"
// aynı oyuncularla başlar, ana menü son girilen adları hatırlar.
UCLASS()
class MUNOPOLY_API UOyunKurulumu : public UGameInstanceSubsystem {
  GENERATED_BODY()

public:
  // Her figür için bir seçim; oyuna ilk OyuncuSayisi tanesi katılır.
  UPROPERTY()
  TArray<FOyuncuSecimi> Secimler;

  int32 OyuncuSayisi = 4;

  // "Yeniden Oyna" yazar: sonraki harita açılışında oyun doğrudan başlar.
  bool bOyunHazir = false;

  // Seçimler henüz yoksa verilen figürlerle doldurur.
  void VarsayilanlariKur(const TArray<FString> &Figurler);
};
