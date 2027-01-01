#include "Player/UI/TownHUD.h"
#include "Core/Character/TownCharacterBase.h"
#include "Core/Inventory/TownInventoryComponent.h"
#include "Core/Inventory/TownStorageComponent.h"
#include "Core/Wallet/TownWalletComponent.h"
#include "Engine/World.h"
#include "Player/Catalog/TownCatalogView.h"
#include "Player/Catalog/TownFurnitureBookComponent.h"
#include "Player/UI/TownCanvas.h"
#include "Town/Decoration/TownDecorationSubsystem.h"
#include "Town/Museum/TownMuseumSubsystem.h"
#include "Town/Shop/TownShopSubsystem.h"

namespace TownBookUI
{
using namespace TownUI;
const FLinearColor Paper=FLinearColor::FromSRGBColor(FColor(255,253,244));
const FLinearColor Fern=FLinearColor::FromSRGBColor(FColor(30,98,86));
const FLinearColor Faded=FLinearColor::FromSRGBColor(FColor(119,147,132));
const FLinearColor Sand=FLinearColor::FromSRGBColor(FColor(238,231,208));
const FLinearColor Plum=FLinearColor::FromSRGBColor(FColor(172,76,55));
const FLinearColor Seafoam=FLinearColor::FromSRGBColor(FColor(226,243,225));

void Emblem(const FBagCanvas& UI,float X,float Y)
{
    UI.Box(X-28,Y-28,56,56,28,Teal);
    UI.Box(X-17,Y-11,34,26,4,Ink);
    UI.Box(X-17,Y-14,16,26,4,Cream);
    UI.Box(X+1,Y-14,16,26,4,Honey);
    UI.Box(X+5,Y-14,6,13,1,Plum);
    for (int32 I=0;I<3;++I) UI.Box(X-13,Y-7+I*5,8,2,1,Mint);
}

void Parcel(const FBagCanvas& UI,float X,float Y)
{
    UI.Box(X-85,Y+57,170,17,8,Mint);
    for (float Side : {-1.f,1.f})
    {
        UI.Box(X+19*Side-21,Y-63,42,31,15,Teal);
        UI.Box(X+19*Side-12,Y-55,24,17,8,Seafoam);
        UI.Box(X+79*Side-4,Y-20*Side-7,8,14,4,Honey);
        UI.Box(X+79*Side-7,Y-20*Side-4,14,8,4,Honey);
    }
    UI.Box(X-55,Y-21,110,84,12,Fern);
    UI.Box(X-55,Y-25,110,82,12,Teal);
    UI.Box(X-62,Y-37,124,27,8,Fern);
    UI.Box(X-62,Y-40,124,24,8,Teal);
    UI.Box(X-10,Y-40,20,97,3,Honey);
    UI.Box(X-26,Y-12,52,52,26,Cream);
    UI.Text(TEXT("?"),X,Y+14,39,Ink);
}

void GroupList(const FBagCanvas& UI,const UTownCatalogView& View,const UTownFurnitureBookComponent& Book,float X,float Y)
{
    // Every section stays above the recent discovery.
    const float Step=FMath::Min(52.f,460.f/int32(ETownFurnitureGroup::Count)),High=Step-7;
    for (int32 I=0;I<int32(ETownFurnitureGroup::Count);++I)
    {
        const auto Group=ETownFurnitureGroup(I);
        const int32 Found=Book.Count(Group),Total=TownItems::Furniture(Group).Num();
        const bool Selected=View.Group()==Group;
        const float Top=Y+I*Step;
        const bool Hover=UI.Hover(X,Top,213,High);
        const bool Complete=Total>0 && Found==Total;
        UI.Box(X,Top,213,High,15,Selected ? Teal : Hover ? Pale : Cream);
        UI.Box(X+11,Top+High*.5f-7,14,14,7,Complete ? Honey : Selected ? Mint : Sand);
        if (!Complete && Found) UI.Box(X+14,Top+High*.5f-4,8,8,4,Selected ? Honey : Teal);
        UI.Text(TownItems::GroupName(Group).ToString(),X+85,Top+High*.5f,21,Selected ? Cream : Ink,114);
        UI.Box(X+149,Top+High*.5f-14,55,29,12,Complete ? Honey : Selected ? Fern : Seafoam);
        UI.Text(FString::Printf(TEXT("%d/%d"),Found,Total),X+176,Top+High*.5f,17,Selected && !Complete ? Cream : Ink,46);
        UI.Hit(FName(TEXT("CatalogGroup"),I+1),X,Top,213,High);
    }
}

void Counter(const FBagCanvas& UI,int32 Known,int32 Total,float X,float Y)
{
    UI.Text(FString::Printf(TEXT("발견   %d / %d"),Known,Total),X+65,Y+11,23,Fern,140);
    const float Width=212.f;
    UI.Box(X+146,Y+4,Width,14,7,Sand);
    if (Known && Total>0)
    {
        const float Filled=Width*Known/Total;
        UI.Box(X+146,Y+4,Filled,14,FMath::Min(7.f,Filled*.5f),Teal);
    }
    for (int32 I=1;I<4;++I) UI.Box(X+146+I*Width*.25f,Y+4,2,14,0,Cream);
}

void Navigation(const FBagCanvas& UI,const UTownCatalogView& View,float CX,float Y)
{
    if (View.Pages()==1)
    {
        UI.Text(TEXT("새로 얻으면 그 자리에 그림이 나타나요"),CX,Y+20,19,Fern,452);
        return;
    }
    UI.Button(TEXT("CatalogPrev"),TEXT("이전"),CX-161,Y,86,40,Pale);
    UI.Text(FString::Printf(TEXT("%d  /  %d"),View.Page()+1,View.Pages()),CX,Y+20,23,Ink,128);
    UI.Button(TEXT("CatalogNext"),TEXT("다음"),CX+75,Y,86,40,Pale);
}
}

void ATownHUD::DrawCatalog(ATownController* PC,ATownCharacterBase* User)
{
    using namespace TownBookUI;
    const auto* View=PC->CatalogView();
    const auto* Book=User->FindComponentByClass<UTownFurnitureBookComponent>();
    if (!View || !Book) return;
    FBagCanvas UI(*this,Canvas,PC);
    const float X=(UI.Width-1160)*.5f,Y=(UI.Height-626)*.5f;
    DrawRect(FLinearColor(.013f,.037f,.042f,.56f),0,0,Canvas->SizeX,Canvas->SizeY);
    // Chapters stick out of the top of the book like index tabs.
    const auto Chapters=View->Chapters();
    for (int32 I=0;I<Chapters.Num();++I)
    {
        const float L=X+44+I*124;
        const bool bOn=View->Chapter()==Chapters[I];
        UI.Box(L,Y-38,116,76,18,bOn ? Cream : UI.Hover(L,Y-38,116,38) ? Honey : Mint);
        UI.Text(View->ChapterName(Chapters[I]),L+58,Y-17,22,bOn ? Ink : Fern,104);
        UI.Hit(FName(TEXT("CatalogChapter"),I+1),L,Y-38,116,37);
    }
    UI.Box(X-3,Y+6,1166,629,39,Ink);
    UI.Box(X,Y,1160,626,37,Cream);
    Emblem(UI,X+53,Y+46);
    UI.Text(View->ChapterName(View->Chapter())+TEXT(" 도감"),X+159,Y+46,35,Ink,150);
    if (View->ShowsFurniture()) Counter(UI,Book->Count(),TownItems::Furniture().Num(),X+267,Y+35);
    else Counter(UI,Book->CountFinds(View->Chapter()),View->List().Num(),X+267,Y+35);
    if (View->ShowsFurniture() && View->CanClaim(PC)) UI.Button(TEXT("CatalogGifts"),TEXT("이사 선물 받기"),X+652,Y+24,176,44,Honey);
    if (const auto* Wallet=User->FindComponentByClass<UTownWalletComponent>())
        UI.Coins(UTownWalletComponent::Format(Wallet->Balance()).ToString(),X+843,Y+27,154);
    UI.Button(TEXT("CatalogClose"),TEXT("G   닫기"),X+1011,Y+24,122,44,Teal);
    UI.Box(X+24,Y+85,1112,2,0,Pale);
    if (!View->ShowsFurniture()) { DrawFinds(PC,User,X,Y); return; }
    GroupList(UI,*View,*Book,X+21,Y+101);
    const auto All=TownItems::Furniture();
    const FName Recent=Book->LatestDiscovery();
    const int32 Number=All.Find(Recent)+1;
    if (Number>0)
    {
        const float L=X+21,Top=Y+567;
        UI.Box(L,Top,213,40,20,UI.Hover(L,Top,213,40) ? Honey : Mint);
        UI.Box(L+5,Top+3,34,34,17,Paper);
        UI.Icon(Icons.FindRef(Recent),L+22,Top+20,31);
        UI.Text(FString::Printf(TEXT("최근 발견   %02d번"),Number),L+119,Top+20,19,Fern,147);
        UI.Text(TEXT(">"),L+195,Top+20,19,Fern);
        UI.Hit(FName(TEXT("CatalogRecent"),Number),L,Top,213,40);
    }
    else UI.Text(TEXT("종류별 수집 기록"),X+127,Y+588,18,Fern);

    const auto List=TownItems::Furniture(View->Group());
    const bool Wide=List.Num()<=6;
    const int32 Columns=Wide ? 3 : 4;
    const float StepX=588.f/Columns,StepY=Wide ? 234.f : 156.f;
    const float W=StepX-10,H=StepY-10;
    const int32 First=View->Page()*View->PerPage;
    for (int32 Pos=0;Pos<View->PerPage && List.IsValidIndex(First+Pos);++Pos)
    {
        const int32 Index=First+Pos;
        const auto Id=List[Index];
        const int32 Serial=All.Find(Id)+1;
        const float L=X+252+(Pos%Columns)*StepX,T=Y+102+(Pos/Columns)*StepY;
        const float CX=L+W*.5f,CY=T+H*.5f;
        const bool Found=Book->Knows(Id),Chosen=View->Selection()==Index,Hover=UI.Hover(L,T,W,H);
        UI.Box(L,T,W,H,22,Chosen ? Teal : Hover ? Honey : Found ? Pale : Sand);
        UI.Box(L+4,T+4,W-8,H-8,18,Chosen ? Seafoam : Hover ? Cream : Found ? Paper : Pale);
        UI.Text(FString::Printf(TEXT("%02d"),Serial),L+23,T+21,16,Chosen ? Fern : Faded,36);
        if (Found)
        {
            const int32 Owned=User->Inventory->Count(Id);
            UI.Icon(Icons.FindRef(Id),CX,CY-7,Wide ? 157 : 99);
            UI.Text(TownItems::Find(Id)->Name.ToString(),CX,T+H-(Wide ? 26 : 20),Wide ? 22 : 18,Ink,W-16);
            if (Owned>0)
            {
                UI.Box(L+W-44,T+10,34,23,11,Teal);
                UI.Text(FString::Printf(TEXT("×%d"),Owned),L+W-27,T+21,15,Cream,30);
            }
        }
        else
        {
            const float Radius=Wide ? 41.f : 28.f;
            UI.Box(CX-Radius,CY-Radius,Radius*2,Radius*2,Radius,Chosen ? Mint : Cream);
            UI.Text(TEXT("?"),CX,CY,Wide ? 46 : 36,Chosen ? Fern : Faded);
        }
        UI.Hit(FName(TEXT("CatalogCard"),Serial),L,T,W,H);
    }
    Navigation(UI,*View,X+541,Y+567);

    const float L=X+853,CX=L+141;
    UI.Box(L,Y+101,282,502,28,Seafoam);
    const FName Item=View->Selected();
    const int32 Serial=All.Find(Item)+1;
    const auto* Spec=TownItems::Find(Item);
    if (!Spec) return;
    UI.Box(CX-103,Y+118,206,33,16,Mint);
    UI.Text(FString::Printf(TEXT("No. %02d    %s"),Serial,*TownItems::GroupName(Spec->Group).ToString()),
        CX,Y+134,18,Fern,188);
    const auto Note=View->Notice();
    if (!Book->Knows(Item))
    {
        Parcel(UI,CX,Y+257);
        UI.Text(TEXT("아직 만나지 못했어요"),CX,Y+356,25,Ink,246);
        UI.Text(TEXT("가판대에서 구입하거나"),CX,Y+407,20,Fern);
        UI.Text(TEXT("작업대에서 만들어 보세요."),CX,Y+436,20,Fern);
        UI.Box(CX-109,Y+478,218,2,0,Mint);
        UI.Text(Note.IsEmpty() ? TEXT("한 번 얻으면 계속 기록돼요.") : Note,CX,Y+533,19,Fern,251);
        return;
    }

    UI.Icon(Icons.FindRef(Item),CX,Y+246,174);
    UI.Text(Spec->Name.ToString(),CX,Y+354,27,Ink,254);
    UI.Text(Spec->Description.ToString(),CX,Y+388,19,Fern,256);
    const auto Size=Spec->Footprint;
    const int32 Owned=GetWorld()->GetSubsystem<UTownDecorationSubsystem>()->Available(User,Item);
    const auto* Storage=User->FindComponentByClass<UTownStorageComponent>();
    const int32 Held=User->Inventory->Count(Item),Kept=Storage ? Storage->Count(Item) : 0;
    UI.Box(L+16,Y+411,119,35,16,Cream);
    UI.Text(FString::Printf(TEXT("%d × %d 칸"),Size.X,Size.Y),L+75,Y+428,19,Ink,109);
    UI.Box(L+145,Y+411,121,35,16,Cream);
    UI.Text(Kept ? FString::Printf(TEXT("가방 %d · 창고 %d"),Held,Kept) : FString::Printf(TEXT("가방  %d개"),Held),L+205,Y+428,19,Ink,110);
    const auto* Shop=GetWorld()->GetSubsystem<UTownShopSubsystem>();
    const auto State=Shop->CheckOrder(User,Item);
    const auto Price=UTownWalletComponent::Format(Spec->Price).ToString();
    if (View->Confirming())
    {
        UI.Text(Price+TEXT("으로 한 개 주문할까요?"),CX,Y+482,20,Ink,251);
        UI.Button(TEXT("CatalogCancel"),TEXT("취소"),L+17,Y+519,92,46,Cream);
        UI.Button(FName(TEXT("CatalogConfirm"),Serial),TEXT("주문 확정"),L+117,Y+519,148,46,Teal);
        return;
    }
    if (Owned>0 && GetWorld()->GetSubsystem<UTownDecorationSubsystem>()->IsAvailable())
        UI.Button(FName(TEXT("CatalogPlace"),Serial),TEXT("배치하기"),L+17,Y+461,248,45,Teal);
    else UI.Text(Owned>0 ? TEXT("지금은 배치할 수 없어요") : TEXT("가방에 남은 가구가 없어요"),CX,Y+483,18,Fern,244);
    if (State==ETownTradeResult::Ok)
        UI.Button(FName(TEXT("CatalogOrder"),Serial),TEXT("재주문   ·   ")+Price,L+17,Y+515,248,41,Honey);
    else UI.Text(State==ETownTradeResult::NoSpace ? FString(TEXT("가방에 빈칸이 필요해요")) :
        Price+TEXT("   ·   잔액 부족"),CX,Y+536,18,Plum,248);
    UI.Text(Note.IsEmpty() ? TEXT("집 안과 섬 어디든 놓을 수 있어요") : Note,CX,Y+578,17,Fern,251);
}


void ATownHUD::DrawFinds(ATownController* PC,ATownCharacterBase* User,float X,float Y)
{
    using namespace TownBookUI;
    FBagCanvas UI(*this,Canvas,PC);
    const auto* View=PC->CatalogView();
    const auto* Book=User->FindComponentByClass<UTownFurnitureBookComponent>();
    const auto* Museum=GetWorld()->GetSubsystem<UTownMuseumSubsystem>();
    const auto List=View->List(),All=UTownFurnitureBookComponent::Finds();
    // A short chapter gets larger cards.
    const bool Wide=List.Num()<=8;
    const int32 Columns=Wide ? 4 : 5;
    const float StepX=808.f/Columns,StepY=Wide ? 230.f : 115.f;
    const float W=StepX-10,H=StepY-10;
    const int32 First=View->Page()*View->PageSize();
    for (int32 Pos=0;Pos<View->PageSize() && List.IsValidIndex(First+Pos);++Pos)
    {
        const FName Id=List[First+Pos];
        const float L=X+28+(Pos%Columns)*StepX,T=Y+102+(Pos/Columns)*StepY,CX=L+W*.5f;
        const bool Found=Book->Knows(Id),Chosen=View->Selection()==First+Pos,Hover=UI.Hover(L,T,W,H);
        UI.Box(L,T,W,H,22,Chosen ? Teal : Hover ? Honey : Found ? Pale : Sand);
        UI.Box(L+4,T+4,W-8,H-8,18,Chosen ? Seafoam : Hover ? Cream : Found ? Paper : Pale);
        if (Found)
        {
            UI.Icon(Icons.FindRef(Id),CX,T+H*.5f-(Wide ? 14 : 9),Wide ? 142 : 74);
            UI.Text(TownItems::Find(Id)->Name.ToString(),CX,T+H-(Wide ? 28 : 17),Wide ? 23 : 17,Ink,W-16);
            // Handed to the museum.
            if (Museum->Has(Id))
            {
                UI.Box(L+W-32,T+10,20,20,10,Honey);
                UI.Box(L+W-26,T+16,8,8,4,Cream);
            }
        }
        else
        {
            const float Radius=Wide ? 41.f : 27.f;
            UI.Box(CX-Radius,T+H*.5f-Radius,Radius*2,Radius*2,Radius,Chosen ? Mint : Cream);
            UI.Text(TEXT("?"),CX,T+H*.5f,Wide ? 46 : 33,Chosen ? Fern : Faded);
        }
        UI.Hit(FName(TEXT("CatalogFind"),All.Find(Id)+1),L,T,W,H);
    }
    Navigation(UI,*View,X+430,Y+571);

    const float L=X+853,CX=L+141;
    UI.Box(L,Y+101,282,502,28,Seafoam);
    const FName Item=View->Selected();
    const auto* Spec=TownItems::Find(Item);
    if (!Spec) return;
    UI.Box(CX-103,Y+118,206,33,16,Mint);
    UI.Text(FString::Printf(TEXT("No. %02d    %s"),View->Selection()+1,*View->ChapterName(View->Chapter())),CX,Y+134,18,Fern,188);
    if (!Book->Knows(Item))
    {
        const FName Chapter=View->Chapter();
        Parcel(UI,CX,Y+257);
        UI.Text(TEXT("아직 만나지 못했어요"),CX,Y+356,25,Ink,246);
        UI.Text(Chapter==TEXT("Fruit") ? TEXT("섬의 과일나무를 흔들어 보세요.") : Chapter==TEXT("Fish") ? (TownItems::Find(Item)->bSea ? TEXT("해변에서 바다로 낚싯대를 던져 보세요.") : TEXT("연못가에서 낚싯대를 던져 보세요.")) :
            Chapter==TEXT("Season") ? TEXT("계절마다 잠자리채로 잡아 보세요.") :
            Chapter==TEXT("Insect") ? TEXT("잠자리채로 갑충을 잡아 보세요.") :
            Chapter==TEXT("Fossil") ? TEXT("풀밭의 별자국을 돋보기로 살펴보세요.") : TEXT("섬에서 줍거나 가판대에서 구해요."),CX,Y+420,19,Fern,250);
        return;
    }
    UI.Icon(Icons.FindRef(Item),CX,Y+246,174);
    UI.Text(Spec->Name.ToString(),CX,Y+354,27,Ink,254);
    UI.Text(Spec->Description.ToString(),CX,Y+388,19,Fern,256);
    const auto* Storage=User->FindComponentByClass<UTownStorageComponent>();
    UI.Box(L+16,Y+415,119,35,16,Cream);
    UI.Text(FString::Printf(TEXT("가방  %d개"),User->Inventory->Count(Item)),L+75,Y+432,19,Ink,109);
    UI.Box(L+145,Y+415,121,35,16,Cream);
    UI.Text(FString::Printf(TEXT("창고  %d개"),Storage ? Storage->Count(Item) : 0),L+205,Y+432,19,Ink,110);
    if (Spec->SalePrice()>0) UI.Text(TEXT("팔 때 한 개에 ")+Money(Spec->SalePrice()),CX,Y+484,19,Ink,244);
    if (!Spec->bCollectible) return;
    const bool bGiven=Museum->Has(Item);
    UI.Box(L+17,Y+518,248,44,21,bGiven ? Honey : Cream);
    UI.Text(bGiven ? TEXT("박물관에 전시 중이에요") : TEXT("박물관이 기다리고 있어요"),CX,Y+540,19,Ink,230);
}