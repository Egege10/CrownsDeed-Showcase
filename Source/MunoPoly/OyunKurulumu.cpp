#include "OyunKurulumu.h"

void UOyunKurulumu::VarsayilanlariKur(const TArray<FString> &Figurler) {
  if (Secimler.Num() > 0) {
    return;
  }

  // Kırmızı, mavi, sarı, yeşil.
  static const FLinearColor Renkler[] = {FLinearColor(0.784f, 0.065f, 0.042f),
                                         FLinearColor(0.068f, 0.235f, 0.871f),
                                         FLinearColor(0.905f, 0.672f, 0.068f),
                                         FLinearColor(0.073f, 0.515f, 0.122f)};
  for (int32 i = 0; i < Figurler.Num() && i < UE_ARRAY_COUNT(Renkler); ++i) {
    FOyuncuSecimi &S = Secimler.AddDefaulted_GetRef();
    S.Ad = FString::Printf(TEXT("%d. Oyuncu"), i + 1);
    S.Renk = Renkler[i];
    S.Figur = Figurler[i];
  }
  OyuncuSayisi = Secimler.Num();
}
