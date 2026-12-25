#include "OyunModu.h"
#include "GameFramework/PlayerController.h"

namespace {
constexpr int32 EnFazlaOyuncu = 4;
}

AOyunModu::AOyunModu() { DefaultPawnClass = nullptr; }

void AOyunModu::PreLogin(const FString &Options, const FString &Address,
                         const FUniqueNetIdRepl &UniqueId,
                         FString &ErrorMessage) {
  Super::PreLogin(Options, Address, UniqueId, ErrorMessage);
  if (ErrorMessage.IsEmpty()) {
    ErrorMessage = KatilmaEngeli();
  }
}

// PreLogin'den sonra oyuncu haritayı yükler; oyun o arada başlamış olabilir.
APlayerController *AOyunModu::Login(UPlayer *NewPlayer, ENetRole InRemoteRole,
                                    const FString &Portal,
                                    const FString &Options,
                                    const FUniqueNetIdRepl &UniqueId,
                                    FString &ErrorMessage) {
  ErrorMessage = KatilmaEngeli();
  return ErrorMessage.IsEmpty()
             ? Super::Login(NewPlayer, InRemoteRole, Portal, Options, UniqueId,
                            ErrorMessage)
             : nullptr;
}

void AOyunModu::PostLogin(APlayerController *NewPlayer) {
  Baglananlar.Add(NewPlayer);
  Super::PostLogin(NewPlayer);
}

void AOyunModu::Logout(AController *Exiting) {
  Baglananlar.Remove(Cast<APlayerController>(Exiting));
  Super::Logout(Exiting);
}

void AOyunModu::HandleStartingNewPlayer_Implementation(
    APlayerController *NewPlayer) {}

FString AOyunModu::KatilmaEngeli() const {
  if (bOyunBasladi) {
    return TEXT("Oyun başladı, artık katılınamaz.");
  }
  if (Baglananlar.Num() >= EnFazlaOyuncu) {
    return TEXT("Oyun dolu.");
  }
  return FString();
}
