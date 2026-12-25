#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TekZar.generated.h"

class UStaticMeshComponent;

USTRUCT(BlueprintType)
struct FYuzYon
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Zar")
	int32 Deger;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Zar")
	FVector Yon;

	FYuzYon() : Deger(1), Yon(FVector::UpVector) {}
	FYuzYon(int32 InDeger, FVector InYon) : Deger(InDeger), Yon(InYon) {}
};

// Duran zar: her ekran bunu aynen gösterir.
USTRUCT()
struct FZarDurusu
{
	GENERATED_BODY()

	UPROPERTY()
	FVector Konum = FVector::ZeroVector;

	UPROPERTY()
	FQuat Donus = FQuat::Identity;

	UPROPERTY()
	int32 Sayi = 1;
};

UCLASS()
class MUNOPOLY_API ATekZar : public AActor
{
	GENERATED_BODY()

public:
	ATekZar();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void OnRep_ReplicatedMovement() override;

protected:
	virtual void BeginPlay() override;

public:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Zar|Bilesenler")
	UStaticMeshComponent* ZarMesh;

	// Yalnızca kuranda çalışır; bağlananlar hareketi izler.
	UFUNCTION(BlueprintCallable, Category = "Zar|Mekanik")
	void Firlat(FVector BaslangicPozisyonu, FVector AtisKuvveti, FVector DonmeTorku);

	UFUNCTION(BlueprintPure, Category = "Zar|Mekanik")
	bool ZarDurduMu() const { return bZarDurdu; }

	UFUNCTION(BlueprintPure, Category = "Zar|Mekanik")
	int32 ZarDegeriniAl() const { return GelenSayi; }

	FZarDurusu DurusuAl() const;
	void DurusuUygula(const FZarDurusu& Durus);

	int32 HesaplaUstYuz(FVector& OutEnUygunLokalYon);

private:
	UPROPERTY(VisibleAnywhere, ReplicatedUsing = OnRep_ZarDurdu, Category = "Zar|Durum")
	bool bZarDurdu = true;

	// Yalnızca bu ekranda: son duruş geldi, zar yeni atışa dek ağdan gelen harekete uymaz.
	bool bDurusUygulandi = false;

	UFUNCTION()
	void OnRep_ZarDurdu();

	UPROPERTY(VisibleAnywhere, Category = "Zar|Durum")
	int32 GelenSayi = 1;

	TArray<FYuzYon> Yuzler;

	FTimerHandle TH_BaslangicGecikmesi;
	FTimerHandle TH_DurmaKontrol;

	float GecenKontrolZamani = 0.0f;
	const float MaxBeklemeZamani = 4.0f;

	const float MaxCizgiselHizKaresi = 50.0f;
	const float MaxAcisalHizKaresi = 5.0f;

	void DurmaKontroluBaslat();
	void DurmaKontrolAdimi();
	void ZariBitirVeHizala();
};