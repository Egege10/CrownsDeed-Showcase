#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "KameraYonetici.generated.h"

class UCameraComponent;
class USceneComponent;

UENUM(BlueprintType)
enum class EKameraModu : uint8
{
	TahtaGenel UMETA(DisplayName = "Tahta Genel"),
	ZarAlani UMETA(DisplayName = "Zar Alani"),
	PiyonTakip UMETA(DisplayName = "Piyon Takip")
};

UCLASS()
class MUNOPOLY_API AKameraYonetici : public AActor
{
	GENERATED_BODY()

public:
	AKameraYonetici();

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

public:
	// Sahnedeki kamera bileşeni
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Kamera|Bilesenler")
	USceneComponent* SahneKoku = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Kamera|Bilesenler")
	UCameraComponent* KameraBileseni = nullptr;

	// 1. Tahta Genel Bakış Konumu (UE santimetre birimlerine göre ölçekli)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kamera|Tahta Genel")
	FVector TahtaGenelPozisyon = FVector(0.0f, -2600.0f, 3800.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kamera|Tahta Genel")
	FRotator TahtaGenelRotasyon = FRotator(-55.0f, 90.0f, 0.0f);

	// 2. Zar Alanı Konumu
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Kamera|Zar Alani")
	AActor* ZarKameraNoktasi = nullptr;

	// 3. Masada Oturan Oyuncu / Omuz Açısı (cm cinsinden)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kamera|Piyon Takip")
	float ArkaMesafe = 400.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kamera|Piyon Takip")
	float SagOfset = 280.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kamera|Piyon Takip")
	float GozHizasiYukseklik = 180.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kamera|Piyon Takip")
	float OdakYukseklik = 80.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kamera|Piyon Takip")
	float OdakIleriMesafe = 250.0f;

	// Geçiş Yumuşaklığı
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kamera|Gecis")
	float GecisSuresi = 1.2f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kamera|Gecis")
	float TakipHizi = 4.0f;

	// Dışarıdan çağrılacak kamera fonksiyonları
	UFUNCTION(BlueprintCallable, Category = "Kamera|Kontrol")
	void KamerayiTahtayaOdakla(bool bAninda = false);

	UFUNCTION(BlueprintCallable, Category = "Kamera|Kontrol")
	void KamerayiZaraOdakla(bool bAninda = false); // YENİ: Anında geçiş parametresi eklendi

	UFUNCTION(BlueprintCallable, Category = "Kamera|Kontrol")
	void KamerayiPiyonaOdakla(AActor* PiyonActor);

	UFUNCTION(BlueprintPure, Category = "Kamera|Kontrol")
	EKameraModu GetMevcutMod() const { return MevcutMod; }

private:
	UPROPERTY()
	AActor* TakipEdilenPiyon = nullptr;

	EKameraModu MevcutMod = EKameraModu::TahtaGenel;

	// Geçiş hesaplama değişkenleri (Coroutine yerine Tick entegrasyonu)
	bool bGecisYapiliyorMu = false;
	float GecenGecisZamani = 0.0f;
	float HedefGecisSuresi = 1.2f;

	FVector GecisBaslangicPos;
	FQuat GecisBaslangicRot;
	FVector GecisHedefPos;
	FQuat GecisHedefRot;

	FVector HesaplaPiyonKameraPozisyonu() const;
	FQuat HesaplaPiyonKameraRotasyonu(const FVector& KameraKonumu) const;
	void HedefeGecisBaslat(const FVector& HedefPos, const FQuat& HedefRot, float Sure);
};