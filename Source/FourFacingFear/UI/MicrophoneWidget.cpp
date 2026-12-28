// Four Facing Fear

#include "MicrophoneWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/ProgressBar.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/GameInstance.h"
#include "Styling/CoreStyle.h"
#include "Voice/MicrophoneSubsystem.h"

#define LOCTEXT_NAMESPACE "Microphone"

void UMicrophoneWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	UVerticalBox* Box = WidgetTree->ConstructWidget<UVerticalBox>();
	WidgetTree->RootWidget = Box;

	DeviceLabel = WidgetTree->ConstructWidget<UTextBlock>();
	DeviceLabel->SetFont(FCoreStyle::GetDefaultFontStyle(TEXT("Regular"), 16.0f));
	DeviceLabel->SetColorAndOpacity(FSlateColor(FLinearColor::Black));
	DeviceLabel->SetJustification(ETextJustify::Center);

	UButton* Button = WidgetTree->ConstructWidget<UButton>();
	Button->AddChild(DeviceLabel);
	Button->OnClicked.AddDynamic(this, &UMicrophoneWidget::HandleClicked);
	Box->AddChildToVerticalBox(Button)->SetPadding(FMargin(0.0f, 16.0f, 0.0f, 6.0f));

	LevelBar = WidgetTree->ConstructWidget<UProgressBar>();
	USizeBox* BarSize = WidgetTree->ConstructWidget<USizeBox>();
	BarSize->SetWidthOverride(420.0f);
	BarSize->SetHeightOverride(14.0f);
	BarSize->AddChild(LevelBar);
	Box->AddChildToVerticalBox(BarSize);

	MessageText = WidgetTree->ConstructWidget<UTextBlock>();
	MessageText->SetFont(FCoreStyle::GetDefaultFontStyle(TEXT("Regular"), 14.0f));
	MessageText->SetJustification(ETextJustify::Center);
	Box->AddChildToVerticalBox(MessageText)->SetPadding(FMargin(0.0f, 6.0f));
}

UMicrophoneSubsystem* UMicrophoneWidget::GetMicrophones() const
{
	const UGameInstance* GameInstance = GetGameInstance();
	return GameInstance ? GameInstance->GetSubsystem<UMicrophoneSubsystem>() : nullptr;
}

void UMicrophoneWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (UMicrophoneSubsystem* Microphones = GetMicrophones())
	{
		Microphones->RefreshDevices();
		Microphones->StartTest();
	}
	UpdateLabel();
}

void UMicrophoneWidget::NativeDestruct()
{
	if (UMicrophoneSubsystem* Microphones = GetMicrophones())
	{
		Microphones->StopTest();
	}

	Super::NativeDestruct();
}

void UMicrophoneWidget::HandleClicked()
{
	if (UMicrophoneSubsystem* Microphones = GetMicrophones())
	{
		Microphones->SelectNextDevice();
	}
	RecentLevel = 0.0f;
	UpdateLabel();
}

void UMicrophoneWidget::UpdateLabel()
{
	const UMicrophoneSubsystem* Microphones = GetMicrophones();
	const FString Device = Microphones ? Microphones->GetActiveDevice() : FString();

	DeviceLabel->SetText(Device.IsEmpty()
		? LOCTEXT("NoDevice", "Microphone: none (click to search again)")
		: FText::Format(LOCTEXT("Device", "Microphone: {0} (click to change)"), FText::FromString(Device)));
}

void UMicrophoneWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	UMicrophoneSubsystem* Microphones = GetMicrophones();
	if (!Microphones)
	{
		return;
	}

	const float Level = Microphones->UpdateTestLevel();
	RecentLevel = FMath::Max(Level, FMath::FInterpTo(RecentLevel, 0.0f, InDeltaTime, 0.7f));

	const bool bHeard = RecentLevel > UMicrophoneSubsystem::GetVoiceThreshold();
	const FLinearColor Green(0.1f, 0.9f, 0.2f);
	const FLinearColor Orange(1.0f, 0.5f, 0.05f);
	const FLinearColor Red(1.0f, 0.1f, 0.05f);

	// The square root makes quiet voices easier to see
	LevelBar->SetPercent(FMath::Sqrt(Level));
	LevelBar->SetFillColorAndOpacity(bHeard ? Green : Orange);

	FText Message;
	FLinearColor Color = Red;

	if (Microphones->GetActiveDevice().IsEmpty())
	{
		Message = LOCTEXT("None", "No microphone found: plug one in");
	}
	else if (!Microphones->IsTestRunning())
	{
		Message = LOCTEXT("CannotOpen", "This microphone cannot be opened: restart the game or pick another one");
	}
	else if (bHeard)
	{
		Message = LOCTEXT("Heard", "Your microphone works");
		Color = Green;
	}
	else if (RecentLevel > 0.002f)
	{
		Message = LOCTEXT("Quiet", "Speak to test it. If the bar stays orange, raise its volume in Windows");
		Color = Orange;
	}
	else
	{
		Message = LOCTEXT("Silent", "No sound at all: check the mute button and the Windows privacy settings");
	}

	MessageText->SetText(Message);
	MessageText->SetColorAndOpacity(FSlateColor(Color));
}

#undef LOCTEXT_NAMESPACE
