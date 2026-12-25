#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "KareVerisi.h"
#include "TahtaDizici.generated.h"

class USceneComponent;
class AKareVerisi;

// 40 karenin temel kurulum verilerini tutan struct
USTRUCT(BlueprintType)
struct FKareBilgiVerisi
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString Ad;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EKareTipi Tip;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Renk;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Fiyat;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Kira;

	FKareBilgiVerisi()
		: Ad(TEXT("")), Tip(EKareTipi::Mulk), Renk(0), Fiyat(0), Kira(0) {
	}

	FKareBilgiVerisi(const FString& InAd, EKareTipi InTip, int32 InRenk, int32 InFiyat, int32 InKira)
		: Ad(InAd), Tip(InTip), Renk(InRenk), Fiyat(InFiyat), Kira(InKira) {
	}
};

UCLASS()
class MUNOPOLY_API ATahtaDizici : public AActor
{
	GENERATED_BODY()

public:
	ATahtaDizici();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bilesenler")
	USceneComponent* SahneKoku;

	// Standart kare aktör sınıfı (BP_KareVerisi)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tahta Ayarlari")
	TSubclassOf<AKareVerisi> OrnekKareClass;

	// YENİ: Köşeler için tamamen farklı bir tasarım/BP kullanmak istersen (Boş bırakırsan OrnekKareClass kullanır)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tahta Ayarlari|Kose Ozellestirme")
	TSubclassOf<AKareVerisi> OzelKoseClass;

	// YENİ: 4 Ana Köşenin (Başlangıç, Zindan, Arena, Mistik) diğer karelere göre büyüklük çarpanı
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tahta Ayarlari|Kose Ozellestirme")
	FVector KoseBoyutCarpani = FVector(1.35f, 1.35f, 1.2f);

	// YENİ: Standart mülk ve kader küresi kartlarının boyutu (Dikdörtgen görünüm için ayarlanabilir)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tahta Ayarlari|Kose Ozellestirme")
	FVector StandartKareBoyutu = FVector(1.0f, 1.0f, 1.0f);

	// Kareler arası mesafe
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tahta Ayarlari")
	float KareAraligi = 110.0f;

	// Karelerin Z eksenindeki yükseklik konumu
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tahta Ayarlari")
	float YPozisyonuZemin = 0.0f;

	// Dizilen 40 karenin referans listesi
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Tahta Ayarlari")
	TArray<AKareVerisi*> SiraliKarelerListesi;

	// Ziyafetin kurulu olduğu kare; tahtada en çok bir tane olur.
	TWeakObjectPtr<AKareVerisi> AktifZiyafetKaresi;

	// 40 kareyi sahneye dizen ve köşeleri büyüten fonksiyon
	UFUNCTION(CallInEditor, BlueprintCallable, Category = "Tahta Fonksiyonlari")
	void KareleriOtomatikDiz();

	// 40 karenin ad, tip, kira ve renk verilerini dolduran fonksiyon
	UFUNCTION(CallInEditor, BlueprintCallable, Category = "Tahta Fonksiyonlari")
	void KareBilgileriniDoldur();

protected:
	virtual void BeginPlay() override;
};