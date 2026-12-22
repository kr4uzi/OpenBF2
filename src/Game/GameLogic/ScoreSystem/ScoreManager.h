/* RECON: partial */ #line 1 "Game/GameLogic/ScoreSystem/ScoreManager.h"
 
 

#ifndef GAME_GAMELOGIC_SCORESYSTEM_SCOREMANAGER_H      
#define GAME_GAMELOGIC_SCORESYSTEM_SCOREMANAGER_H

#include "../../../Core/IBase.h"     
#include "../../../Core/Ids.h"       
#include "../../../IO/Network/NetworkableBase.h"
#include "TeamScore.h"               

namespace dice {
namespace hfe {

namespace world {

class IPlayer;

 
 
 
class IScoreManager : public IBase
{
public:
    virtual TeamScore* getTeamScore(unsigned int team) = 0;
    virtual void  setWinner(unsigned char w) = 0;
    virtual int   getWinner() = 0;
    virtual void  forceSetWinner(unsigned char w) = 0;
    virtual void  setVictoryType(unsigned char t) = 0;
    virtual int   getVictoryType() = 0;
    virtual void  setHealScoreLimit(float v) = 0;
    virtual float getHealScoreLimit() = 0;
    virtual void  setRepairScoreLimit(float v) = 0;
    virtual float getRepairScoreLimit() = 0;
    virtual void  setAmmoScoreLimit(float v) = 0;
    virtual float getAmmoScoreLimit() = 0;
    virtual void  setTeamDamageLimit(float v) = 0;
    virtual float getTeamDamageLimit() = 0;
    virtual void  setTeamVehicleDamageLimit(float v) = 0;
    virtual float getTeamVehicleDamageLimit() = 0;
    virtual void  reset() = 0;

protected:
    ~IScoreManager() /* RECON: unverified */ {}
};

class ScoreManager : public IScoreManager, public io::NetworkableBase
{
public:
     
    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int iid) const;

    ScoreManager();

     
    virtual TeamScore* getTeamScore(unsigned int team);
    virtual void  setWinner(unsigned char w);
    virtual int   getWinner();
    virtual void  forceSetWinner(unsigned char w);            
    virtual void  setVictoryType(unsigned char t);
    virtual int   getVictoryType();

     
    virtual void  setHealScoreLimit(float v);
    virtual float getHealScoreLimit();
    virtual void  setRepairScoreLimit(float v);
    virtual float getRepairScoreLimit();
    virtual void  setAmmoScoreLimit(float v);
    virtual float getAmmoScoreLimit();
    virtual void  setTeamDamageLimit(float v);
    virtual float getTeamDamageLimit();
    virtual void  setTeamVehicleDamageLimit(float v);
    virtual float getTeamVehicleDamageLimit();

    virtual void  reset();
    virtual ~ScoreManager();

     
     
     
    virtual bool  init(void* arg);
    virtual void  updateStateMask(unsigned int* mask);
    virtual bool  getNetUpdate(io::BitStream& s, io::BaseLineData* baseLine,
                               unsigned int a, int b);
    virtual void  setNetUpdate(io::BitStream& s, float t, bool b,
                               io::BaseLineData* baseLine, int i);
    virtual unsigned int getMinimumBitSize() const;

     
    virtual void setDeath(int v);               virtual int getDeath();                
    virtual void setKill(int v);                virtual int getKill();                 
    virtual void setAssistKill(int v);          virtual int getAssistKill();           
    virtual void setInDirectKill(int v);        virtual int getInDirectKill();         
    virtual void setTK(int v);                  virtual int getTK();                   
    virtual void setHeal(int v);                virtual int getHeal();                 
    virtual void setSoldierRevive(int v);       virtual int getSoldierRevive();        
    virtual void setRepair(int v);              virtual int getRepair();               
    virtual void setAmmo(int v);                virtual int getAmmo();                 
    virtual void setVehicleRevive(int v);       virtual int getVehicleRevive();        
    virtual void setFlagCapture(int v);         virtual int getFlagCapture();          
    virtual void setFlagReturn(int v);          virtual int getFlagReturn();           
    virtual void setControlPointCapture(int v); virtual int getControlPointCapture();  
    virtual void setObjective(int v);           virtual int getObjective();            
    virtual void setDriverPassenger(int v);     virtual int getDriverPassenger();      
    virtual void setTeamDamage(int v);          virtual int getTeamDamage();           
    virtual void setTeamVehicleDamage(int v);   virtual int getTeamVehicleDamage();    

    static IBase* create(unsigned int iid, IBase* outer);

    void removeAll();

protected:
     
     
      int   m_refCount;                  

     
      int   m_death;                     
      int   m_kill;                      
      int   m_assistKill;                
      int   m_inDirectKill;              
      int   m_TK;                        
      int   m_heal;                      
      int   m_soldierRevive;             
      int   m_repair;                    
      int   m_vehicleRevive;             
      int   m_ammo;                      
      int   m_flagCapture;               
      int   m_flagReturn;                
      int   m_controlPointCapture;       
      int   m_objective;                 
      int   m_driverPassenger;           
      int   m_teamDamage;                
      int   m_teamVehicleDamage;         

     
      float m_healScoreLimit;            
      float m_repairScoreLimit;          
      float m_ammoScoreLimit;            
      float m_teamDamageLimit;           
      float m_teamVehicleDamageLimit;    

      unsigned char m_winner;            
      unsigned char m_victoryType;       

     
     
    TeamScore m_teamScore1;                      
    TeamScore m_teamScore2;                      

     
      unsigned char* m_scoreBuffer;   
};

}  
}  
}  

#endif  
