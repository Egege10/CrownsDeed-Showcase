#include "KurulumEkrani.h"
#include "Components/Button.h"
#include "Components/EditableTextBox.h"
#include "Components/TextBlock.h"
#include "Engine/GameInstance.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "OyunKurulumu.h"
#include "OyunModu.h"
#include "TurkceMetin.h"

namespace {
constexpr int32 EnUzunAd = 14;
const FLinearColor SeciliRenk(0.32f, 0.15f, 0.025f);
const FLinearColor BosRenk(0.085f, 0.062f, 0.04f);
} // namespace

// --- UOyuncuSatiri ---

void UOyuncuSatiri::NativeOnInitialized() {
  Super::NativeOnInitialized();
  Btn_Renk->OnClicked.AddDynamic(this, &UOyuncuSatiri::RenkTiklandi);
  Btn_Figur->OnClicked.AddDynamic(this, &UOyuncuSatiri::FigurTiklandi);
  Kutu_Ad->OnTextChanged.AddDynamic(this, &UOyuncuSatiri::AdDegisti);
}

void UOyuncuSatiri::Goster(const FOyuncuSecimi &Secim) {
  Kutu_Ad->SetText(FText::FromString(Secim.Ad));
  Btn_Renk->SetBackgroundColor(Secim.Renk);
  Txt_Figur->SetText(FText::FromString(TurkceBuyukHarf(Secim.Figur)));
}

FString UOyuncuSatiri::GetAd() const {
  return Kutu_Ad->GetText().ToString().TrimStartAndEnd();
}

void UOyuncuSatiri::RenkTiklandi() { OnRenkTiklandi.ExecuteIfBound(); }

void UOyuncuSatiri::FigurTiklandi() { OnFigurTiklandi.ExecuteIfBound(); }

void UOyuncuSatiri::AdDegisti(const FText &Metin) {
  const FString Ad = Metin.ToString();
  if (Ad.Len() > EnUzunAd) {
    Kutu_Ad->SetText(FText::FromString(Ad.Left(EnUzunAd)));
  }
}

// --- UKurulumEkrani ---

void UKurulumEkrani::NativeConstruct() {
  Super::NativeConstruct();
  Satirlar = {Satir_1, Satir_2, Satir_3, Satir_4};
  for (int32 i = 0; i < Satirlar.Num(); ++i) {
    Satirlar[i]->OnRenkTiklandi.BindUObject(this, &UKurulumEkrani::SiradakiRenk,
                                            i);
    Satirlar[i]->OnFigurTiklandi.BindUObject(
        this, &UKurulumEkrani::SiradakiFigur, i);
  }
  Btn_Iki->OnClicked.AddUniqueDynamic(this, &UKurulumEkrani::IkiTiklandi);
  Btn_Uc->OnClicked.AddUniqueDynamic(this, &UKurulumEkrani::UcTiklandi);
  Btn_Dort->OnClicked.AddUniqueDynamic(this, &UKurulumEkrani::DortTiklandi);
  Btn_Basla->OnClicked.AddUniqueDynamic(this, &UKurulumEkrani::BaslaTiklandi);
  Btn_Cikis->OnClicked.AddUniqueDynamic(this, &UKurulumEkrani::CikisTiklandi);
  Yenile();
}

UOyunKurulumu *UKurulumEkrani::GetKurulum() const {
  return GetGameInstance()->GetSubsystem<UOyunKurulumu>();
}

void UKurulumEkrani::IkiTiklandi() { SayiSec(2); }
void UKurulumEkrani::UcTiklandi() { SayiSec(3); }
void UKurulumEkrani::DortTiklandi() { SayiSec(4); }

void UKurulumEkrani::SayiSec(int32 Sayi) {
  AdlariOku();
  GetKurulum()->OyuncuSayisi = Sayi;
  Yenile();
}

// Renk ve figür, sırada onu tutan satırla değiş tokuş edilir: hep tek kişide
// kalır ve dört oyuncuyken de değiştirilebilir.
void UKurulumEkrani::SiradakiRenk(int32 Satir) {
  AdlariOku();
  TArray<FOyuncuSecimi> &S = GetKurulum()->Secimler;
  if (S.IsValidIndex(Satir)) {
    Swap(S[Satir].Renk, S[(Satir + 1) % S.Num()].Renk);
  }
  Yenile();
}

void UKurulumEkrani::SiradakiFigur(int32 Satir) {
  AdlariOku();
  TArray<FOyuncuSecimi> &S = GetKurulum()->Secimler;
  if (S.IsValidIndex(Satir)) {
    Swap(S[Satir].Figur, S[(Satir + 1) % S.Num()].Figur);
  }
  Yenile();
}

void UKurulumEkrani::AdlariOku() {
  TArray<FOyuncuSecimi> &S = GetKurulum()->Secimler;
  for (int32 i = 0; i < Satirlar.Num() && i < S.Num(); ++i) {
    S[i].Ad = Satirlar[i]->GetAd();
  }
}

void UKurulumEkrani::Yenile() {
  const UOyunKurulumu *K = GetKurulum();
  for (int32 i = 0; i < Satirlar.Num(); ++i) {
    const bool bAcik = i < K->OyuncuSayisi && K->Secimler.IsValidIndex(i);
    Satirlar[i]->SetVisibility(bAcik ? ESlateVisibility::Visible
                                     : ESlateVisibility::Collapsed);
    if (K->Secimler.IsValidIndex(i)) {
      Satirlar[i]->Goster(K->Secimler[i]);
    }
  }
  Btn_Iki->SetBackgroundColor(K->OyuncuSayisi == 2 ? SeciliRenk : BosRenk);
  Btn_Uc->SetBackgroundColor(K->OyuncuSayisi == 3 ? SeciliRenk : BosRenk);
  Btn_Dort->SetBackgroundColor(K->OyuncuSayisi == 4 ? SeciliRenk : BosRenk);
  Txt_Uyari->SetText(FText::GetEmpty());
}

void UKurulumEkrani::BaslaTiklandi() {
  AdlariOku();
  UOyunKurulumu *K = GetKurulum();

  // Oyuncular mesajlarda adla ayırt edilir: adlar dolu ve birbirinden farklı olmalı.
  TSet<FString> Adlar;
  for (int32 i = 0; i < K->OyuncuSayisi && i < K->Secimler.Num(); ++i) {
    const FString Ad = TurkceBuyukHarf(K->Secimler[i].Ad);
    if (Ad.IsEmpty()) {
      Txt_Uyari->SetText(FText::FromString(TEXT("Her oyuncunun bir adı olmalı.")));
      return;
    }
    if (Adlar.Contains(Ad)) {
      Txt_Uyari->SetText(
          FText::FromString(TEXT("İki oyuncu aynı adı kullanamaz.")));
      return;
    }
    Adlar.Add(Ad);
  }

  const AOyunModu *Mod = GetWorld()->GetAuthGameMode<AOyunModu>();
  if (Mod && Mod->GetNetMode() != NM_Standalone &&
      Mod->GetBaglananlar().Num() != K->OyuncuSayisi) {
    Txt_Uyari->SetText(FText::FromString(
        FString::Printf(TEXT("%d oyuncu seçili ama %d kişi bağlı."),
                        K->OyuncuSayisi, Mod->GetBaglananlar().Num())));
    return;
  }

  RemoveFromParent();
  OnBasla.ExecuteIfBound();
}

void UKurulumEkrani::CikisTiklandi() {
  UKismetSystemLibrary::QuitGame(this, GetOwningPlayer(),
                                 EQuitPreference::Quit, false);
}

// --- UOyunSonuEkrani ---

void UOyunSonuEkrani::NativeOnInitialized() {
  Super::NativeOnInitialized();
  Btn_Yeniden->OnClicked.AddDynamic(this, &UOyunSonuEkrani::YenidenTiklandi);
  Btn_AnaMenu->OnClicked.AddDynamic(this, &UOyunSonuEkrani::AnaMenuTiklandi);
  // Online'da yeni oyun ancak yeni bir bağlantıyla kurulur.
  if (GetWorld()->GetNetMode() != NM_Standalone) {
    Btn_Yeniden->SetVisibility(ESlateVisibility::Collapsed);
  }
}

void UOyunSonuEkrani::KazananiYaz(const FString &Ad) {
  Txt_Kazanan->SetText(FText::FromString(TurkceBuyukHarf(Ad)));
}

void UOyunSonuEkrani::YenidenTiklandi() { HaritayiYenidenAc(true); }
void UOyunSonuEkrani::AnaMenuTiklandi() { HaritayiYenidenAc(false); }

void UOyunSonuEkrani::HaritayiYenidenAc(bool bOyunHazir) {
  GetGameInstance()->GetSubsystem<UOyunKurulumu>()->bOyunHazir = bOyunHazir;
  UGameplayStatics::OpenLevel(
      this, FName(*UGameplayStatics::GetCurrentLevelName(this)));
}
