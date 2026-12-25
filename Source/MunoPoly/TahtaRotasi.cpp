#include "TahtaRotasi.h"
#include "Components/SceneComponent.h"
#include "DrawDebugHelpers.h"
#include "KareVerisi.h"


ATahtaRotasi::ATahtaRotasi() {
  // Editör açıkken çizgi çizebilmesi için Tick açık olmalı
  PrimaryActorTick.bCanEverTick = true;
  PrimaryActorTick.bStartWithTickEnabled = true;

  SahneKoku = CreateDefaultSubobject<USceneComponent>(TEXT("SahneKoku"));
  RootComponent = SahneKoku;
}

void ATahtaRotasi::Tick(float DeltaTime) {
  Super::Tick(DeltaTime);

#if WITH_EDITOR
  // Unity OnDrawGizmos mantığının UE5 DrawDebugLine karşılığı (yalnızca Editör görünümünde)
  if (!bRotayiCiz || KarelerListesi.Num() < 2) {
    return;
  }

  UWorld *Dunya = GetWorld();
  if (!Dunya || Dunya->WorldType != EWorldType::Editor)
    return;

  for (int32 i = 0; i < KarelerListesi.Num(); ++i) {
    AKareVerisi *SuAnkiKare = KarelerListesi[i];
    AKareVerisi *SonrakiKare = KarelerListesi[(i + 1) % KarelerListesi.Num()];

    if (IsValid(SuAnkiKare) && IsValid(SonrakiKare)) {
      // Zemin seviyesinden hafif yukarıda çizilsin (zemin içine gömülmemesi
      // için +10 cm)
      FVector Baslangic =
          SuAnkiKare->GetActorLocation() + FVector(0.f, 0.f, 10.f);
      FVector Bitis = SonrakiKare->GetActorLocation() + FVector(0.f, 0.f, 10.f);

      // Editör ekranında yeşil rota çizgisi çizer
      DrawDebugLine(Dunya, Baslangic, Bitis, CizgiRengi,
                    false, // Kalıcı olmasın, her frame yenilensin
                    -1.0f, // Ömür (Tick yenilediği için -1)
                    0,     // Derinlik önceliği
                    CizgiKalinligi);

      // Rota yönünü gösteren yön oku (Direction Arrow)
      FVector Yon = (Bitis - Baslangic).GetSafeNormal();
      DrawDebugDirectionalArrow(Dunya, Baslangic, Baslangic + (Yon * 40.0f),
                                30.0f, FColor::Yellow, false, -1.0f, 0,
                                CizgiKalinligi * 0.8f);
    }
  }
#endif
}