#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "KareVerisi.h"
#include "TahtaRotasi.generated.h"

class USceneComponent;

UCLASS()
class MUNOPOLY_API ATahtaRotasi : public AActor
{
	GENERATED_BODY()

public:
	ATahtaRotasi();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Tahta|Bilesenler")
	USceneComponent* SahneKoku;

	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Tahta|Rota")
	TArray<AKareVerisi*> KarelerListesi;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tahta|Gizmo Ayarlari")
	bool bRotayiCiz = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tahta|Gizmo Ayarlari")
	FColor CizgiRengi = FColor::Green;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tahta|Gizmo Ayarlari")
	float CizgiKalinligi = 3.0f;

	virtual bool ShouldTickIfViewportsOnly() const override { return true; }

protected:
	virtual void Tick(float DeltaTime) override;
};