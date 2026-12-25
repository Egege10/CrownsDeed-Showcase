#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ZarFizik.generated.h"

class UStaticMeshComponent;

UCLASS()
class MUNOPOLY_API AZarFizik : public AActor
{
	GENERATED_BODY()

public:
	AZarFizik();

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

public:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Zar|Bilesenler")
	UStaticMeshComponent* ZarMesh;

	// Dışarıdan hedeflenen sayıyı ve fırlatma noktasını alarak animasyonlu fizik başlatır
	UFUNCTION(BlueprintCallable, Category = "Zar|Mekanik")
	void ZariFirlat(int32 HedefSayi, FVector FirlatmaNoktasi);

	UFUNCTION(BlueprintPure, Category = "Zar|Durum")
	bool AtildiMi() const { return bAtildiMi; }

private:
	UPROPERTY(VisibleAnywhere, Category = "Zar|Durum")
	bool bAtildiMi = false;

	// 1-6 arasındaki yüzlerin hedef FRotator değerleri (UE5 Pitch, Yaw, Roll)
	TArray<FRotator> YuzRotasyonlari;

	// Zamanlayıcılar (Coroutine karşılığı)
	FTimerHandle TH_Yavaslatma;
	FTimerHandle TH_HizalamaBaslat;

	// Rotasyon interpolasyonu kontrol değişkenleri
	bool bRotasyonDuzeltiliyor = false;
	FQuat BaslangicRotasyon;
	FQuat HedefRotasyon;
	float InterpAlfa = 0.0f;

	void HiziYavaslat();
	void HizalamayiBaslat(int32 HedefSayi);
};