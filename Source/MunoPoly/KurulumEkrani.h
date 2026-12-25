#pragma once

#include "Blueprint/UserWidget.h"
#include "CoreMinimal.h"
#include "KurulumEkrani.generated.h"

class UButton;
class UEditableTextBox;
class UOyunKurulumu;
class UTextBlock;
struct FOyuncuSecimi;

// Kurulum ekranında tek oyuncunun satırı: ad, renk, figür.
UCLASS(Abstract)
class MUNOPOLY_API UOyuncuSatiri : public UUserWidget {
  GENERATED_BODY()

public:
  void Goster(const FOyuncuSecimi &Secim);
  FString GetAd() const;

  DECLARE_DELEGATE(FOnSatirTiklandi);
  FOnSatirTiklandi OnRenkTiklandi;
  FOnSatirTiklandi OnFigurTiklandi;

protected:
  virtual void NativeOnInitialized() override;

private:
  UFUNCTION()
  void RenkTiklandi();
  UFUNCTION()
  void FigurTiklandi();
  UFUNCTION()
  void AdDegisti(const FText &Metin);

  UPROPERTY(meta = (BindWidget))
  TObjectPtr<UEditableTextBox> Kutu_Ad;
  UPROPERTY(meta = (BindWidget))
  TObjectPtr<UButton> Btn_Renk;
  UPROPERTY(meta = (BindWidget))
  TObjectPtr<UButton> Btn_Figur;
  UPROPERTY(meta = (BindWidget))
  TObjectPtr<UTextBlock> Txt_Figur;
};

// Oyun başlamadan oyuncu sayısını, adları, renkleri ve figürleri seçtirir.
// Seçimler UOyunKurulumu'nda durur.
UCLASS(Abstract)
class MUNOPOLY_API UKurulumEkrani : public UUserWidget {
  GENERATED_BODY()

public:
  DECLARE_DELEGATE(FOnBasla);
  FOnBasla OnBasla;

protected:
  virtual void NativeConstruct() override;

private:
  UFUNCTION()
  void IkiTiklandi();
  UFUNCTION()
  void UcTiklandi();
  UFUNCTION()
  void DortTiklandi();
  UFUNCTION()
  void BaslaTiklandi();
  UFUNCTION()
  void CikisTiklandi();

  void SayiSec(int32 Sayi);
  void SiradakiRenk(int32 Satir);
  void SiradakiFigur(int32 Satir);
  void AdlariOku();
  void Yenile();
  UOyunKurulumu *GetKurulum() const;

  UPROPERTY()
  TArray<TObjectPtr<UOyuncuSatiri>> Satirlar;

  UPROPERTY(meta = (BindWidget))
  TObjectPtr<UOyuncuSatiri> Satir_1;
  UPROPERTY(meta = (BindWidget))
  TObjectPtr<UOyuncuSatiri> Satir_2;
  UPROPERTY(meta = (BindWidget))
  TObjectPtr<UOyuncuSatiri> Satir_3;
  UPROPERTY(meta = (BindWidget))
  TObjectPtr<UOyuncuSatiri> Satir_4;
  UPROPERTY(meta = (BindWidget))
  TObjectPtr<UButton> Btn_Iki;
  UPROPERTY(meta = (BindWidget))
  TObjectPtr<UButton> Btn_Uc;
  UPROPERTY(meta = (BindWidget))
  TObjectPtr<UButton> Btn_Dort;
  UPROPERTY(meta = (BindWidget))
  TObjectPtr<UButton> Btn_Basla;
  UPROPERTY(meta = (BindWidget))
  TObjectPtr<UButton> Btn_Cikis;
  UPROPERTY(meta = (BindWidget))
  TObjectPtr<UTextBlock> Txt_Uyari;
};

// Oyun bitince kazananı gösterir; aynı oyuncularla ya da ana menüden devam.
UCLASS(Abstract)
class MUNOPOLY_API UOyunSonuEkrani : public UUserWidget {
  GENERATED_BODY()

public:
  void KazananiYaz(const FString &Ad);

protected:
  virtual void NativeOnInitialized() override;

private:
  UFUNCTION()
  void YenidenTiklandi();
  UFUNCTION()
  void AnaMenuTiklandi();
  void HaritayiYenidenAc(bool bOyunHazir);

  UPROPERTY(meta = (BindWidget))
  TObjectPtr<UTextBlock> Txt_Kazanan;
  UPROPERTY(meta = (BindWidget))
  TObjectPtr<UButton> Btn_Yeniden;
  UPROPERTY(meta = (BindWidget))
  TObjectPtr<UButton> Btn_AnaMenu;
};
