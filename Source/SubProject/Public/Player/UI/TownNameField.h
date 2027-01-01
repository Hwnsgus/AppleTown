#pragma once

#include "Framework/Text/TextLayout.h"
#include "Subsystems/LocalPlayerSubsystem.h"
#include "Widgets/Layout/Anchors.h"
#include "TownNameField.generated.h"

// One line of text typed by this player, with the system's Korean input. The HUD draws the frame and says where it is.
UCLASS()
class SUBPROJECT_API UTownNameField : public ULocalPlayerSubsystem
{
    GENERATED_BODY()
public:
    virtual void Deinitialize() override;

    // The hint stands in the empty field. Whoever begins hears about Enter and Escape.
    void Begin(const FString& Initial,const FText& Hint,FSimpleDelegate Enter,FSimpleDelegate Escape);
    void Finish();
    bool IsOpen() const { return bOpen; }
    FString Text() const;
    void Fill(const FString& Words);
    // Takes effect with the next frame, after the click that asked for it.
    void Focus() { bWantsFocus=true; }

    // Called while the field is on screen. Edges are fractions of the viewport, the font size is in pixels.
    void Place(const FBox2f& Edges,float FontPixels);
    // Closes a field whose page has disappeared.
    void Sweep();

    // The keys of whoever began last.
    FSimpleDelegate OnEnter;
    FSimpleDelegate OnEscape;

private:
    FString Draft;
    FAnchors Area;
    float FontSize=20;
    uint64 LastFrame=0;
    bool bOpen=false;
    bool bWantsFocus=false;
    TSharedPtr<class SConstraintCanvas> Layer;
    TSharedPtr<class SEditableText> Entry;
};
