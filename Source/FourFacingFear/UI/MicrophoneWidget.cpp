// Four Facing Fear

#include "MicrophoneWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/ButtonSlot.h"
#include "Components/ProgressBar.h"
#include "Components/ScrollBox.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/GameInstance.h"
#include "IndexedButton.h"
#include "Styling/CoreStyle.h"
#include "Voice/MicrophoneSubsystem.h"

#define LOCTEXT_NAMESPACE "Microphone"

void UMicrophoneWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	const float ListWidth = 620.0f;

	UVerticalBox* Box = WidgetTree->ConstructWidget<UVerticalBox>();
	WidgetTree->RootWidget = Box;

	UTextBlock* Title = WidgetTree->ConstructWidget<UTextBlock>();
	Title->SetText(LOCTEXT("Title", "MICROPHONE"));
	Title->SetFont(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"), 16.0f));
	Title->SetJustification(ETextJustify::Center);
	Box->AddChildToVerticalBox(Title)->SetPadding(FMargin(0.0f, 16.0f, 0.0f, 4.0f));

	// About five microphones are visible, the others are reached by scrolling
	DeviceList = WidgetTree->ConstructWidget<UScrollBox>();
	DeviceList->SetAlwaysShowScrollbar(true);
	USizeBox* ListSize = WidgetTree->ConstructWidget<USizeBox>();
	ListSize->SetWidthOverride(ListWidth);
	ListSize->SetMaxDesiredHeight(160.0f);
	ListSize->AddChild(DeviceList);
	Box->AddChildToVerticalBox(ListSize)->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 8.0f));

	LevelBar = WidgetTree->ConstructWidget<UProgressBar>();
	USizeBox* BarSize = WidgetTree->ConstructWidget<USizeBox>();
	BarSize->SetWidthOverride(ListWidth);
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
	RebuildList();
}

void UMicrophoneWidget::NativeDestruct()
{
	if (UMicrophoneSubsystem* Microphones = GetMicrophones())
	{
		Microphones->StopTest();
	}

	Super::NativeDestruct();
}

void UMicrophoneWidget::RebuildList()
{
	const UMicrophoneSubsystem* Microphones = GetMicrophones();
	if (!Microphones)
	{
		return;
	}

	// Keep the position in the list when a microphone is picked
	const float ScrollOffset = DeviceList->GetScrollOffset();
	const FString ActiveDevice = Microphones->GetActiveDevice();

	DeviceList->ClearChildren();
	ShownDevices = Microphones->GetDevices();

	for (int32 Index = 0; Index < ShownDevices.Num(); ++Index)
	{
		const bool bActive = ShownDevices[Index] == ActiveDevice;

		FString DeviceName = ShownDevices[Index];
		if (DeviceName == Microphones->GetDefaultDevice())
		{
			DeviceName += TEXT("  [Windows default]");
		}

		UTextBlock* Label = WidgetTree->ConstructWidget<UTextBlock>();
		Label->SetText(FText::FromString(DeviceName));
		Label->SetFont(FCoreStyle::GetDefaultFontStyle(bActive ? TEXT("Bold") : TEXT("Regular"), 14.0f));
		Label->SetColorAndOpacity(FSlateColor(FLinearColor::Black));

		UIndexedButton* Button = WidgetTree->ConstructWidget<UIndexedButton>();
		Button->Setup(Index, FOnIndexedButtonClicked::CreateUObject(this, &UMicrophoneWidget::HandleDeviceClicked));
		Button->SetBackgroundColor(bActive ? FLinearColor(0.2f, 1.0f, 0.3f) : FLinearColor(0.6f, 0.6f, 0.6f));

		if (UButtonSlot* LabelSlot = Cast<UButtonSlot>(Button->AddChild(Label)))
		{
			LabelSlot->SetHorizontalAlignment(HAlign_Left);
		}
		DeviceList->AddChild(Button);
	}

	DeviceList->SetScrollOffset(ScrollOffset);
}

void UMicrophoneWidget::HandleDeviceClicked(int32 Index)
{
	UMicrophoneSubsystem* Microphones = GetMicrophones();
	if (Microphones && ShownDevices.IsValidIndex(Index))
	{
		Microphones->SelectDevice(ShownDevices[Index]);
		RecentLevel = 0.0f;

		// Rebuild on the next tick: the clicked button is part of the list
		TimeToRefresh = 0.0f;
		ShownDevices.Reset();
	}
}

void UMicrophoneWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	UMicrophoneSubsystem* Microphones = GetMicrophones();
	if (!Microphones)
	{
		return;
	}

	// Follow the microphones that get plugged or unplugged
	TimeToRefresh -= InDeltaTime;
	if (TimeToRefresh <= 0.0f)
	{
		TimeToRefresh = 2.0f;
		Microphones->RefreshDevices();
		Microphones->StartTest();

		if (ShownDevices != Microphones->GetDevices())
		{
			RebuildList();
		}
	}

	const float Level = Microphones->UpdateTestLevel();
	RecentLevel = FMath::Max(Level, FMath::FInterpTo(RecentLevel, 0.0f, InDeltaTime, 0.7f));

	// The square root makes quiet voices easier to see
	LevelBar->SetPercent(FMath::Sqrt(Level));
	UpdateMessage();
}

void UMicrophoneWidget::UpdateMessage()
{
	const UMicrophoneSubsystem* Microphones = GetMicrophones();

	FText Message;
	FLinearColor Color(1.0f, 0.1f, 0.05f);

	if (Microphones->GetActiveDevice().IsEmpty())
	{
		Message = LOCTEXT("None", "No microphone found: plug one in");
	}
	else if (!Microphones->IsTestRunning())
	{
		Message = LOCTEXT("CannotOpen", "This microphone cannot be opened: restart the game or pick another one");
	}
	else if (RecentLevel > UMicrophoneSubsystem::GetVoiceThreshold())
	{
		Message = LOCTEXT("Heard", "Your microphone works");
		Color = FLinearColor(0.1f, 0.9f, 0.2f);
	}
	else if (RecentLevel > 0.002f)
	{
		Message = LOCTEXT("Quiet", "Speak to test it. If the bar stays orange, raise its volume in Windows");
		Color = FLinearColor(1.0f, 0.5f, 0.05f);
	}
	else
	{
		Message = LOCTEXT("Silent", "No sound at all: pick another one, or check the Windows privacy settings");
	}

	MessageText->SetText(Message);
	MessageText->SetColorAndOpacity(FSlateColor(Color));
	LevelBar->SetFillColorAndOpacity(Color);
}

#undef LOCTEXT_NAMESPACE
