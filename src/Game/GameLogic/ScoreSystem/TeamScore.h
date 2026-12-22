#line 1 "Game/GameLogic/ScoreSystem/TeamScore.h"
 
 
 

#ifndef GAME_GAMELOGIC_SCORESYSTEM_TEAMSCORE_H      
#define GAME_GAMELOGIC_SCORESYSTEM_TEAMSCORE_H

struct qr2_buffer_s;

namespace dice {
namespace hfe {
namespace io { class BitStream; }
class ServerGameLogic;    
class HudInformationLayer;
class SwiffHost;          
void qr2_player_team_key_callback(int, int, qr2_buffer_s*, void*);

namespace world {

 
class TeamScore
{
     
     
    friend class ::dice::hfe::ServerGameLogic;
    friend class ::dice::hfe::HudInformationLayer;
     
    friend void ::dice::hfe::qr2_player_team_key_callback(int, int, qr2_buffer_s*, void*);
     
     
     
    friend class ::dice::hfe::SwiffHost;

public:
    TeamScore();

    void setTickets(int);                  
    void subTicket(int);                   
    void setTicketState(int);
    void setTicketBleed(bool);

     
     
    bool writeStateToStream(io::BitStream*);
    bool readStateFromStream(io::BitStream*);

private:
     
     
     
    friend class ScoreManager;

      int  m_teamId;             
                                           
                                           
      int  m_block[16];          
      char _gap44[0x40];         
public:
     
     
      int  m_tickets;            
private:
      int  m_roundsWon;          
                                           
                                           
      int  m_ticketState;
      bool m_ticketBleed;
};

}  
}  
}  

#endif  
