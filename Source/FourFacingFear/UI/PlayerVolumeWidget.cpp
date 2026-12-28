// Four Facing Fear

#include "PlayerVolumeWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/SizeBox.h"
#include "Components/Slider.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Misc/ConfigCacheIni.h"
#include "Styling/CoreStyle.h"
#include "Voice/ProximityVoiceComponent.h"

void UPlayerVolumeRow::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	WidgetTree->RootWidget = WidgetTree->ConstructWidget<UHorizontalBox>();

	NameText = WidgetTree->ConstructWidget<UTextBlock>();
	NameText->SetFont(FCoreStyle::GetDefaultFontStyle(TEXT("Regular"), 16.0f));
	AddColumn(NameText, 220.0f);

	VolumeSlider = WidgetTree->ConstructWidget<USlider>();
	VolumeSlider->SetMaxValue(UProximityVoiceComponent::MaxPlayerVolume);
	VolumeSlider->OnValueChanged.AddDynamic(this, &UPlayerVolumeRow::HandleValueChanged);
	AddColumn(VolumeSlider, 280.0f);

	VolumeText = WidgetTree->ConstructWidget<UTextBlock>();
	VolumeText->SetFont(FCoreStyle::GetDefaultFontStyle(TEXT("Regular"), 16.0f));
	AddColumn(VolumeText, 70.0f);
}

void UPlayerVolumeRow::AddColumn(UWidget* Content, float ColumnWidth)
{
	USizeBox* ColumnSize = WidgetTree->ConstructWidget<USizeBox>();
	ColumnSize->SetWidthOverride(ColumnWidth);
	ColumnSize->AddChild(Content);

	UHorizontalBoxSlot* ColumnSlot = CastChecked<UHorizontalBox>(WidgetTree->RootWidget)->AddChildToHorizontalBox(ColumnSize);
	ColumnSlot->SetPadding(FMargin(8.0f, 3.0f));
	ColumnSlot->SetVerticalAlignment(VAlign_Center);
}

void UPlayerVolumeRow::Setup(APlayerState* InPlayerState)
{
	PlayerState = InPlayerState;
	NameText->SetText(FText::FromString(InPlayerState->GetPlayerName()));

	const float Volume = UProximityVoiceComponent::GetPlayerVolume(InPlayerState);
	VolumeSlider->SetValue(Volume);
	UpdateText(Volume);
}

void UPlayerVolumeRow::HandleValueChanged(float Value)
{
	UProximityVoiceComponent::SetPlayerVolume(PlayerState.Get(), Value);
	UpdateText(Value);
}

void UPlayerVolumeRow::UpdateText(float Volume)
{
	VolumeText->SetText(FText::FromString(FString::Printf(TEXT("%d %%"), FMath::RoundToInt32(Volume * 100.0f))));
}

void UPlayerVolumeWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	Rows = WidgetTree->ConstructWidget<UVerticalBox>();
	WidgetTree->RootWidget = Rows;
}

void UPlayerVolumeWidget::NativeDestruct()
{
	// Save the volumes once the menu is closed
	GConfig->Flush(false, GGameUserSettingsIni);

	Super::NativeDestruct();
}

void UPlayerVolumeWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	const AGameStateBase* GameState = GetWorld()->GetGameState();
	if (!GameState)
	{
		return;
	}

	// The unique id is needed to find the volume, and can arrive a bit later
	TArray<TWeakObjectPtr<APlayerState>> Players;
	for (APlayerState* OtherPlayer : GameState->PlayerArray)
	{
		if (OtherPlayer && OtherPlayer != GetOwningPlayerState() && OtherPlayer->GetUniqueId().IsValid())
		{
			Players.Add(OtherPlayer);
		}
	}

	if (Players == ShownPlayers)
	{
		return;
	}
	ShownPlayers = Players;

	Rows->ClearChildren();
	for (const TWeakObjectPtr<APlayerState>& OtherPlayer : Players)
	{
		UPlayerVolumeRow* Row = CreateWidget<UPlayerVolumeRow>(this);
		Row->Setup(OtherPlayer.Get());
		Rows->AddChildToVerticalBox(Row);
	}
}
