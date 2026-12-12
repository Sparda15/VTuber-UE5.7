#include "VTuberPanel.h"
#include "CameraTrackingComponent.h"
#include "Async/Async.h"
#include "Misc/CoreDelegates.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Widgets/Input/STextComboBox.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Text/STextBlock.h"
#include "Styling/CoreStyle.h"

namespace
{
using FChoice = TSharedPtr<FString>;
class SVTuberControls : public SCompoundWidget
{
    TWeakObjectPtr<UCameraTrackingComponent> Source;
    FString Exe, Preferred, Message;
    TArray<FChoice> Cameras, Sizes, Rates;
    TSharedPtr<STextComboBox> Camera, Size, Rate;
    TSharedPtr<SCheckBox> Preview;
    FProcHandle Process;
    TFuture<FString> Scan;
    bool bStarting = false;

    bool Idle() const { return !Scan.IsValid() && !Process.IsValid(); }
    void Stop()
    {
        if (Process.IsValid())
        {
            if (FPlatformProcess::IsProcRunning(Process)) FPlatformProcess::TerminateProc(Process, true);
            FPlatformProcess::CloseProc(Process);
        }
        Message = TEXT("Seguimiento detenido");
    }
    void Refresh(bool bStart)
    {
        if (!Idle()) return;
        bStarting = bStart;
        Message = TEXT("Buscando cámaras...");
        Scan = Async(EAsyncExecution::ThreadPool, [Path = Exe]()
        {
            FString Output, Errors;
            int32 Code = -1;
            if (!FPlatformProcess::ExecProcess(*Path, TEXT("-l 1"), &Code, &Output, &Errors,
                                              *FPaths::GetPath(Path), true) || Code != 0)
                return FString();
            return Output;
        });
    }
    void FinishScan()
    {
        const FChoice Old = Camera->GetSelectedItem();
        TArray<FString> Lines;
        Scan.Get().ParseIntoArrayLines(Lines);
        Scan = TFuture<FString>();
        Camera->ClearSelection();
        Cameras.Reset();
        for (const FString& Line : Lines)
        {
            FString Id, Name;
            if (Line.Split(TEXT(": "), &Id, &Name) && Id.IsNumeric() && !Name.IsEmpty())
                Cameras.Add(MakeShared<FString>(FString::Printf(TEXT("%s  [%d]"), *Name, FCString::Atoi(*Id))));
        }
        Cameras.Sort([](const FChoice& A, const FChoice& B){ return *A < *B; });
        Camera->RefreshOptions();
        FChoice Match;
        int32 Count = 0;
        for (const auto& Item : Cameras)
        {
            FString Name, Index;
            Item->Split(TEXT("  ["), &Name, &Index, ESearchCase::CaseSensitive, ESearchDir::FromEnd);
            if (Name == Preferred || (Preferred.IsEmpty() && Cameras.Num() == 1))
            {
                Match = Item;
                ++Count;
            }
        }
        if (Count == 1) Camera->SetSelectedItem(Match);
        else if (bStarting && Old && Cameras.ContainsByPredicate([&](const FChoice& C){ return *C == *Old; }))
        {
            for (const auto& C : Cameras) if (*C == *Old) Camera->SetSelectedItem(C);
        }
        Message = Cameras.IsEmpty() ? TEXT("Sin cámaras. Revisa OpenSeeFace.") :
                  Camera->GetSelectedItem() ? TEXT("Listo para iniciar") : TEXT("Selecciona una cámara");
        UE_LOG(LogTemp, Display, TEXT("VTuber panel: %d devices"), Cameras.Num());
        if (!bStarting || !Camera->GetSelectedItem()) return;
        if (!Old || *Old != *Camera->GetSelectedItem())
        {
            Message = TEXT("Lista modificada. Revisa la cámara.");
            return;
        }
        FString Name, Index, W, H;
        Old->Split(TEXT("  ["), &Name, &Index, ESearchCase::CaseSensitive, ESearchDir::FromEnd);
        Size->GetSelectedItem()->Split(TEXT(" x "), &W, &H);
        const FString Args = FString::Printf(TEXT("-c %d -W %d -H %d -F %d -v %d -i 127.0.0.1 -p 11573 -s 1"),
            FCString::Atoi(*Index), FCString::Atoi(*W), FCString::Atoi(*H),
            FCString::Atoi(**Rate->GetSelectedItem()), Preview->IsChecked() ? 1 : 0);
        Process = FPlatformProcess::CreateProc(*Exe, *Args, false, false, true, nullptr, 0,
                                               *FPaths::GetPath(Exe), nullptr);
        if (!Process.IsValid()) Message = TEXT("No se pudo iniciar OpenSeeFace");
    }
public:
    SLATE_BEGIN_ARGS(SVTuberControls) {}
    SLATE_END_ARGS()
    ~SVTuberControls() override { Stop(); }
    void Tick(const FGeometry& Geometry, double Now, float Delta) override
    {
        SCompoundWidget::Tick(Geometry, Now, Delta);
        if (!Source.IsValid()) { Stop(); return; }
        if (Scan.IsValid() && Scan.IsReady()) FinishScan();
        if (Process.IsValid() && !FPlatformProcess::IsProcRunning(Process))
        {
            Stop();
            Message = TEXT("OpenSeeFace terminó. Revisa la cámara.");
        }
    }
    void Construct(const FArguments&, UCameraTrackingComponent* Tracking)
    {
        Source = Tracking;
        FCoreDelegates::OnPreExit.AddSP(this, &SVTuberControls::Stop);
        Exe = FPlatformMisc::GetEnvironmentVariable(TEXT("VTUBER_TRACKER"));
        Preferred = FPlatformMisc::GetEnvironmentVariable(TEXT("VTUBER_CAMERA"));
        for (auto Value : {TEXT("640 x 360"), TEXT("640 x 480"), TEXT("1280 x 720")}) Sizes.Add(MakeShared<FString>(Value));
        for (auto Value : {TEXT("24"), TEXT("30"), TEXT("60")}) Rates.Add(MakeShared<FString>(Value));
        auto Label = [](const TCHAR* Value) { return SNew(STextBlock).Text(FText::FromString(Value)).ColorAndOpacity(FLinearColor(.6f,.8f,.9f)); };
        auto Options = SNew(SVerticalBox).IsEnabled_Lambda([this]{ return Idle(); });
        Options->AddSlot().AutoHeight().Padding(0,8,0,4)[Label(TEXT("Cámara"))];
        Options->AddSlot().AutoHeight()
        [SNew(SHorizontalBox)
            + SHorizontalBox::Slot().FillWidth(1)[SAssignNew(Camera, STextComboBox).OptionsSource(&Cameras)
            .OnSelectionChanged_Lambda([this](FChoice Item, ESelectInfo::Type)
            {
                if (Item)
                {
                    FString Id;
                    Item->Split(TEXT("  ["), &Preferred, &Id, ESearchCase::CaseSensitive, ESearchDir::FromEnd);
                    Message = TEXT("Listo para iniciar");
                }
            })]
            + SHorizontalBox::Slot().AutoWidth().Padding(5,0)[SNew(SButton).Text(FText::FromString(TEXT("Actualizar")))
                .OnClicked_Lambda([this]{ Refresh(false); return FReply::Handled(); })]];
        Options->AddSlot().AutoHeight().Padding(0,9,0,4)
        [SNew(SHorizontalBox)
            + SHorizontalBox::Slot().FillWidth(2)[Label(TEXT("Resolución"))]
            + SHorizontalBox::Slot().FillWidth(1).Padding(6,0)[Label(TEXT("FPS"))]];
        Options->AddSlot().AutoHeight()
        [SNew(SHorizontalBox)
            + SHorizontalBox::Slot().FillWidth(2)[SAssignNew(Size, STextComboBox).OptionsSource(&Sizes).InitiallySelectedItem(Sizes[0])]
            + SHorizontalBox::Slot().FillWidth(1).Padding(6,0)[SAssignNew(Rate, STextComboBox).OptionsSource(&Rates).InitiallySelectedItem(Rates[0])]];
        Options->AddSlot().AutoHeight().Padding(0,10)[SAssignNew(Preview, SCheckBox)[Label(TEXT(" Vista previa en otra ventana"))]];
        ChildSlot[SNew(SBox).WidthOverride(320)
        [SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(FLinearColor(.015f,.033f,.052f,.97f)).Padding(15)
        [SNew(SVerticalBox)
            + SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold",16)).Text(FText::FromString(TEXT("Seguimiento facial")))]
            + SVerticalBox::Slot().AutoHeight().Padding(0,5)[SNew(STextBlock).AutoWrapText(true).ColorAndOpacity(FLinearColor(.2f,.9f,.75f))
            .Text_Lambda([this]{ return FText::FromString(Process.IsValid() ? (Source.IsValid() && Source->HasTrackedFace() ? TEXT("Rostro detectado") : TEXT("Esperando rostro...")) : Message); })]
            + SVerticalBox::Slot().AutoHeight()[Options]
            + SVerticalBox::Slot().AutoHeight()[SNew(SHorizontalBox)
                + SHorizontalBox::Slot().FillWidth(1)[SNew(SButton).HAlign(HAlign_Center).ContentPadding(7).Text(FText::FromString(TEXT("Iniciar")))
                    .IsEnabled_Lambda([this]{ return Idle() && Camera->GetSelectedItem().IsValid(); })
                    .OnClicked_Lambda([this]{ Refresh(true); return FReply::Handled(); })]
                + SHorizontalBox::Slot().FillWidth(1).Padding(5,0,0,0)[SNew(SButton).HAlign(HAlign_Center).ContentPadding(7).Text(FText::FromString(TEXT("Detener")))
                    .IsEnabled_Lambda([this]{ return Process.IsValid(); }).OnClicked_Lambda([this]{ Stop(); return FReply::Handled(); })]]
            + SVerticalBox::Slot().AutoHeight().Padding(0,6,0,0)[SNew(SButton).HAlign(HAlign_Center).ContentPadding(6).Text(FText::FromString(TEXT("Calibrar postura neutra")))
                .IsEnabled_Lambda([this]{ return Process.IsValid() && Source.IsValid() && Source->HasTrackedFace(); })
                .OnClicked_Lambda([this]{ if (Source.IsValid()) Source->CalibrateNeutralPose(); return FReply::Handled(); })]
        ]]];
        Refresh(false);
    }
};
}

void ShowVTuberPanel(UCameraTrackingComponent* Tracking)
{
    auto* World = Tracking->GetWorld();
    auto* PC = World->GetFirstPlayerController();
    if (!PC || !World->GetGameViewport()) return;
    PC->bShowMouseCursor = true;
    PC->SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false));
    World->GetGameViewport()->AddViewportWidgetContent(
        SNew(SBox).HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(16)[SNew(SVTuberControls, Tracking)], 20);
}
