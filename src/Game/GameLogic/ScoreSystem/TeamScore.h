/* RECON: partial */ #line 1 "Game/GameLogic/ScoreSystem/TeamScore.h"
 
 
 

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

    void reset()
    /* RECON: unverified */ {
        m_block[0]  = 0;
        m_block[1]  = 0;
        m_block[2]  = 0;
        m_block[5]  = 0;
        m_block[7]  = 0;
        m_block[8]  = 0;
        m_block[9]  = 0;
        m_block[10] = 0;
        m_block[11] = 0;
        setTickets(0);
        m_block[12] = 0;
    }

     
     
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
