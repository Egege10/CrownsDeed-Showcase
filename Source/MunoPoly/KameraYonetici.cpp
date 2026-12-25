#include "KameraYonetici.h"
#include "Camera/CameraComponent.h"
#include "Components/SceneComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetMathLibrary.h"

AKameraYonetici::AKameraYonetici()
{
	PrimaryActorTick.bCanEverTick = true;

	SahneKoku = CreateDefaultSubobject<USceneComponent>(TEXT("SahneKoku"));
	RootComponent = SahneKoku;

	KameraBileseni = CreateDefaultSubobject<UCameraComponent>(TEXT("KameraBileseni"));
	KameraBileseni->SetupAttachment(RootComponent);
}

void AKameraYonetici::BeginPlay()
{
	Super::BeginPlay();

	// Oyuncu kamerasını bu aktöre kilitle
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (PC)
	{
		PC->SetViewTarget(this);
	}

	KamerayiZaraOdakla(true); // YENİ: Oyun zarlara odakli baslar
}

void AKameraYonetici::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// 1. Durum: Yumuşak geçiş süzülmesi (Coroutine mantığı)
	if (bGecisYapiliyorMu)
	{
		GecenGecisZamani += DeltaTime;
		float Alfa = FMath::Clamp(GecenGecisZamani / HedefGecisSuresi, 0.0f, 1.0f);
		float SmoothAlfa = FMath::SmoothStep(0.0f, 1.0f, Alfa);

		FVector AnlikHedefPos = GecisHedefPos;
		FQuat AnlikHedefRot = GecisHedefRot;

		// Eğer piyon takip ediliyorsa ve piyon hareketliyse hedefi anlık güncelle
		if (MevcutMod == EKameraModu::PiyonTakip && IsValid(TakipEdilenPiyon))
		{
			AnlikHedefPos = HesaplaPiyonKameraPozisyonu();
			AnlikHedefRot = HesaplaPiyonKameraRotasyonu(AnlikHedefPos);
		}

		SetActorLocation(FMath::Lerp(GecisBaslangicPos, AnlikHedefPos, SmoothAlfa));
		SetActorRotation(FQuat::Slerp(GecisBaslangicRot, AnlikHedefRot, SmoothAlfa));

		if (GecenGecisZamani >= HedefGecisSuresi)
		{
			SetActorLocation(AnlikHedefPos);
			SetActorRotation(AnlikHedefRot);
			bGecisYapiliyorMu = false;
		}
		return;
	}

	// 2. Durum: LateUpdate piyon takip mantığı
	if (MevcutMod == EKameraModu::PiyonTakip && IsValid(TakipEdilenPiyon))
	{
		FVector HedefPos = HesaplaPiyonKameraPozisyonu();
		FQuat HedefRot = HesaplaPiyonKameraRotasyonu(HedefPos);

		// VInterpTo ve RInterpTo ile akıcı takip
		FVector YeniPos = FMath::VInterpTo(GetActorLocation(), HedefPos, DeltaTime, TakipHizi);
		FRotator YeniRot = FMath::RInterpTo(GetActorRotation(), HedefRot.Rotator(), DeltaTime, TakipHizi);

		SetActorLocation(YeniPos);
		SetActorRotation(YeniRot);
	}
}

FVector AKameraYonetici::HesaplaPiyonKameraPozisyonu() const
{
	if (!TakipEdilenPiyon) return GetActorLocation();

	FVector Ileri = TakipEdilenPiyon->GetActorForwardVector();
	FVector Sag = TakipEdilenPiyon->GetActorRightVector();
	FVector Yukari = FVector::UpVector;

	return TakipEdilenPiyon->GetActorLocation()
		- (Ileri * ArkaMesafe)
		+ (Sag * SagOfset)
		+ (Yukari * GozHizasiYukseklik);
}

FQuat AKameraYonetici::HesaplaPiyonKameraRotasyonu(const FVector& KameraKonumu) const
{
	if (!TakipEdilenPiyon) return GetActorQuat();

	FVector OdakNoktasi = TakipEdilenPiyon->GetActorLocation()
		+ (TakipEdilenPiyon->GetActorForwardVector() * OdakIleriMesafe)
		+ (FVector::UpVector * OdakYukseklik);

	FVector BakisYonu = OdakNoktasi - KameraKonumu;
	if (BakisYonu.IsNearlyZero())
	{
		return GetActorQuat();
	}

	return FRotationMatrix::MakeFromX(BakisYonu).ToQuat();
}

void AKameraYonetici::KamerayiTahtayaOdakla(bool bAninda)
{
	MevcutMod = EKameraModu::TahtaGenel;
	TakipEdilenPiyon = nullptr;

	if (bAninda)
	{
		bGecisYapiliyorMu = false;
		SetActorLocation(TahtaGenelPozisyon);
		SetActorRotation(TahtaGenelRotasyon);
	}
	else
	{
		HedefeGecisBaslat(TahtaGenelPozisyon, TahtaGenelRotasyon.Quaternion(), GecisSuresi);
	}
}

void AKameraYonetici::KamerayiZaraOdakla(bool bAninda)
{
	if (!ZarKameraNoktasi) return;

	MevcutMod = EKameraModu::ZarAlani;
	TakipEdilenPiyon = nullptr;
	bGecisYapiliyorMu = false;

	// Piyon görüntüsünü Blueprint view target ile alıyor; zar görüntüsü de view target olarak geri verilir.
	if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
	{
		PC->SetViewTargetWithBlend(ZarKameraNoktasi, bAninda ? 0.0f : 0.8f);
	}
}

void AKameraYonetici::KamerayiPiyonaOdakla(AActor* PiyonActor)
{
	if (!PiyonActor) return;

	TakipEdilenPiyon = PiyonActor;
	MevcutMod = EKameraModu::PiyonTakip;

	FVector HedefPos = HesaplaPiyonKameraPozisyonu();
	FQuat HedefRot = HesaplaPiyonKameraRotasyonu(HedefPos);

	HedefeGecisBaslat(HedefPos, HedefRot, GecisSuresi);
}

void AKameraYonetici::HedefeGecisBaslat(const FVector& HedefPos, const FQuat& HedefRot, float Sure)
{
	bGecisYapiliyorMu = true;
	GecenGecisZamani = 0.0f;
	HedefGecisSuresi = FMath::Max(Sure, 0.05f);

	GecisBaslangicPos = GetActorLocation();
	GecisBaslangicRot = GetActorQuat();

	GecisHedefPos = HedefPos;
	GecisHedefRot = HedefRot;
}