#pragma once

#include "CoreMinimal.h"

// Cinzel'de küçük harf yok: "i" noktasız "I" gibi çiziliyor. Cinzel ile
// gösterilecek metni Türkçe kurallarla önceden büyük harfe çevir.
// Türkçe harfler towupper'ın yereline bırakılmadan açıkça eşlenir.
inline FString TurkceBuyukHarf(const FString &Metin) {
  static const TCHAR Kucuk[] = TEXT("i\u0131\u015F\u011F\u00FC\u00F6\u00E7\u00E2\u00EE\u00FB");
  static const TCHAR Buyuk[] = TEXT("\u0130I\u015E\u011E\u00DC\u00D6\u00C7\u00C2\u00CE\u00DB");

  FString Sonuc = Metin;
  for (TCHAR &Harf : Sonuc) {
    bool bEslendi = false;
    for (int32 i = 0; i < UE_ARRAY_COUNT(Kucuk) - 1; ++i) {
      if (Harf == Kucuk[i]) {
        Harf = Buyuk[i];
        bEslendi = true;
        break;
      }
    }
    if (!bEslendi) {
      Harf = FChar::ToUpper(Harf);
    }
  }
  return Sonuc;
}
