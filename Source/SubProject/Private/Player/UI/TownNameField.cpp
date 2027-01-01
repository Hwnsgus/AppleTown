#include "Player/UI/TownNameField.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "Widgets/Input/SEditableText.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SConstraintCanvas.h"

void UTownNameField::Deinitialize()
{
    Finish();
    Super::Deinitialize();
}

void UTownNameField::Begin(const FString& Initial,const FText& Hint,FSimpleDelegate Enter,FSimpleDelegate Escape)
{
    Finish();
    OnEnter=MoveTemp(Enter);
    OnEscape=MoveTemp(Escape);
    Draft=Initial;
    bOpen=true;
    bWantsFocus=true;
    LastFrame=GFrameCounter;
    // The key-up of a held key goes to the text field from here on.
    if (auto* PC=GetLocalPlayer()->GetPlayerController(GetWorld())) PC->FlushPressedKeys();
    auto* Viewport=GetLocalPlayer()->ViewportClient.Get();
    if (!Viewport || !FApp::CanEverRender() || !FSlateApplication::IsInitialized()) return;
    const TWeakObjectPtr<UTownNameField> Weak(this);
    SAssignNew(Entry,SEditableText)
        .Text(FText::FromString(Draft))
        .HintText(Hint)
        .ColorAndOpacity(FLinearColor::FromSRGBColor(FColor(45,66,65)))
        .Justification(ETextJustify::Center)
        .ClearKeyboardFocusOnCommit(false)
        .RevertTextOnEscape(false)
        .SelectAllTextWhenFocused(false)
        .Font_Lambda([Weak]
        {
            auto Font=GEngine->GetMediumFont()->GetLegacySlateFontInfo();
            const auto* Field=Weak.Get();
            const float Scale=Field && Field->Layer ? Field->Layer->GetTickSpaceGeometry().Scale : 1.f;
            Font.Size=Field ? FMath::Max(7.f,Field->FontSize/FMath::Max(.1f,Scale)) : 20.f;
            return Font;
        })
        .OnTextCommitted_Lambda([Weak](const FText&,ETextCommit::Type How)
        {
            if (auto* Field=Weak.Get(); Field && How==ETextCommit::OnEnter) Field->OnEnter.ExecuteIfBound();
        })
        .OnKeyDownHandler_Lambda([Weak](const FGeometry&,const FKeyEvent& Key)
        {
            if (Key.GetKey()!=EKeys::Escape) return FReply::Unhandled();
            if (auto* Field=Weak.Get()) Field->OnEscape.ExecuteIfBound();
            return FReply::Handled();
        });
    SAssignNew(Layer,SConstraintCanvas)
        .Visibility(EVisibility::SelfHitTestInvisible)
        + SConstraintCanvas::Slot().Offset(FMargin(0))
            .Anchors(TAttribute<FAnchors>::CreateLambda([Weak]{ return Weak.IsValid() ? Weak->Area : FAnchors(0); }))
        [
            SNew(SBox).VAlign(VAlign_Center)[ Entry.ToSharedRef() ]
        ];
    Viewport->AddViewportWidgetForPlayer(GetLocalPlayer(),Layer.ToSharedRef(),20);
}

void UTownNameField::Finish()
{
    if (!bOpen) return;
    Draft=Text();
    bOpen=bWantsFocus=false;
    if (Layer)
    {
        if (auto* Viewport=GetLocalPlayer()->ViewportClient.Get()) Viewport->RemoveViewportWidgetForPlayer(GetLocalPlayer(),Layer.ToSharedRef());
        if (FSlateApplication::IsInitialized()) FSlateApplication::Get().SetAllUserFocusToGameViewport();
    }
    Entry.Reset();
    Layer.Reset();
}

FString UTownNameField::Text() const
{
    return Entry ? Entry->GetText().ToString() : Draft;
}

void UTownNameField::Fill(const FString& Words)
{
    Draft=Words;
    if (Entry) Entry->SetText(FText::FromString(Words));
    Focus();
}

void UTownNameField::Place(const FBox2f& Edges,float FontPixels)
{
    if (!bOpen) return;
    Area=FAnchors(Edges.Min.X,Edges.Min.Y,Edges.Max.X,Edges.Max.Y);
    FontSize=FontPixels;
    LastFrame=GFrameCounter;
    if (!bWantsFocus || !Entry) return;
    bWantsFocus=false;
    auto& App=FSlateApplication::Get();
    App.SetUserFocus(App.GetUserIndexForKeyboard(),Entry,EFocusCause::SetDirectly);
    Entry->GoTo(ETextLocation::EndOfDocument);
}

void UTownNameField::Sweep()
{
    if (bOpen && GFrameCounter>LastFrame+2) Finish();
}
