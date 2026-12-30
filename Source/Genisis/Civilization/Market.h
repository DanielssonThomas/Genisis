#pragma once
#include "../Roster.h"
#include "../Environment/Timber.h"
#include <string>
#include <vector>

namespace Clearing {
// Permanent roster slots identify parties, even after a birth or death.
struct CampMarket {
    // The charter records a decision. A pledge never moves metal or creates stock.
    struct Currency {
        // The reserve is outside every pack.
        int issued=0,retired=0,reserve=0,sales=0,declines=0;
        std::vector<int> wallets;
        int exchanges=0;
        int proposedAt=-1,issuer=0,accepted=0;
        std::string name;
        ActorSet supporters,opponents;
        static constexpr int requiredExchanges=2;
        static constexpr int bronzePerUnit=1;
        bool adopted() const {return accepted>=2 && accepts(issuer);}
        bool accepts(int id) const {return supporters.contains(id-1);}
        void settled(){
            if(exchanges<requiredExchanges) ++exchanges;
        }
    } currency;

    // A request quotes the current sequence. Settlement always checks the live
    // packs and relationships again. Only the result becomes a durable receipt.
    enum UnitAction : int { DepositUnit, RedeemUnit, OfferUnit, DeclinedUnit };
    struct UnitRequest {
        UnitAction action;
        int actor,peer,sequence,quotedAt;
    };
    struct UnitReceipt {
        int sequence=0,at=0;
        UnitAction action=DepositUnit;
        int actor=0,peer=0,agreement=0;
        Wood species=Unsorted;
    };
    static constexpr int receiptLimit=128;
    std::vector<UnitReceipt> receipts;
};
}
