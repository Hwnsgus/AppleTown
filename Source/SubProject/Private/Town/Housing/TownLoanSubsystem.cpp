#include "Town/Housing/TownLoanSubsystem.h"
#include "Core/Character/TownCharacterBase.h"
#include "Core/Wallet/TownWalletComponent.h"
#include "Town/Housing/TownLoanComponent.h"

ETownRepayResult UTownLoanSubsystem::Check(const ATownCharacterBase* User,int32 Amount) const
{
    using E=ETownRepayResult;
    const auto* Loan=User ? User->FindComponentByClass<UTownLoanComponent>() : nullptr;
    const auto* Wallet=User ? User->FindComponentByClass<UTownWalletComponent>() : nullptr;
    if (!Loan || !Wallet || User->IsVisitor() || Loan->Owed()<=0) return E::NoDebt;
    if (Amount<=0) return E::Nothing;
    return Wallet->CanPay(FMath::Min(Amount,Loan->Owed())) ? E::Ok : E::Poor;
}

ETownRepayResult UTownLoanSubsystem::Repay(ATownCharacterBase* User,int32 Amount)
{
    const auto Result=Check(User,Amount);
    if (Result!=ETownRepayResult::Ok) return Result;
    auto* Loan=User->FindComponentByClass<UTownLoanComponent>();
    Amount=FMath::Min(Amount,Loan->Owed());
    verify(User->FindComponentByClass<UTownWalletComponent>()->Pay(Amount) && Loan->Reduce(Amount));
    return Loan->Owed() ? ETownRepayResult::Ok : ETownRepayResult::Cleared;
}
