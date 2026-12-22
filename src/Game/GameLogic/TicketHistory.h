/* RECON: partial */ #line 1 "Game/GameLogic/TicketHistory.h"
 
 

#ifndef GAME_GAMELOGIC_TICKETHISTORY_H      
#define GAME_GAMELOGIC_TICKETHISTORY_H

#include <string>
#include <vector>

namespace dice {
namespace hfe {

struct TicketHistory
{
    struct Ticket                                     
    {
        struct Pair                                   
        {
            std::string text;                         
            int         value;                        
        };

        std::string string0;                          
        std::string string4;                          
        int         dword8;                           
        int         dwordC;                           
        int         dword10;                          
        Pair        pair[2];                          

         
         
        Ticket() /* RECON: unverified */ {}
         
        Ticket(const Ticket&) /* RECON: unverified */ {}
    };

    std::vector<Ticket> tickets;                      
};

}  
}  

#endif  
