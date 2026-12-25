#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "OyunModu.generated.h"

// Bağlananları karşılar. Piyonu kendisi vermez, sıra yöneticisi verir.
UCLASS()
class MUNOPOLY_API AOyunModu : public AGameModeBase {
  GENERATED_BODY()

public:
  AOyunModu();

  virtual void PreLogin(const FString &Options, const FString &Address,
                        const FUniqueNetIdRepl &UniqueId,
                        FString &ErrorMessage) override;
  virtual APlayerController *Login(UPlayer *NewPlayer, ENetRole InRemoteRole,
                                   const FString &Portal,
                                   const FString &Options,
                                   const FUniqueNetIdRepl &UniqueId,
                                   FString &ErrorMessage) override;
  virtual void PostLogin(APlayerController *NewPlayer) override;
  virtual void Logout(AController *Exiting) override;

  // Kuran ilk, sonra bağlanma sırasıyla.
  const TArray<TObjectPtr<APlayerController>> &GetBaglananlar() const {
    return Baglananlar;
  }

  // Oyun başlayınca yeni bağlantı alınmaz.
  bool bOyunBasladi = false;

protected:
  virtual void
  HandleStartingNewPlayer_Implementation(APlayerController *NewPlayer) override;

private:
  // Yeni oyuncu alınamıyorsa nedeni, alınabiliyorsa boş.
  FString KatilmaEngeli() const;

  UPROPERTY()
  TArray<TObjectPtr<APlayerController>> Baglananlar;
};
