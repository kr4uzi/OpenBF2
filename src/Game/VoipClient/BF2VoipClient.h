#line 1 "Game/VoipClient/BF2VoipClient.h"
 
 
 
 
 
#ifndef BF2_GAME_VOIPCLIENT_BF2VOIPCLIENT_H
#define BF2_GAME_VOIPCLIENT_BF2VOIPCLIENT_H

#include "VoipClient.h"

namespace dice {
namespace hfe {

class BF2VoipClient : public VoipClient
{
public:
    BF2VoipClient();                                                     
    virtual ~BF2VoipClient();                                            

     
    virtual bool startSession(uint32_t address, uint16_t port, uint16_t localPort,
                              int quality, bool useMixer);               
    virtual bool setEnabled(bool enabled);                               
    virtual bool handleIncoming(uint8_t* packet, int length, uint16_t* sender);   
    virtual bool think(int* receiveError, int* sendError);               
    virtual void onCaptureLevel(double level);                           
    virtual void onVoiceEnded();                                         
    virtual void onIncomingHandled(uint16_t* sender);               

     
    virtual bool setUserDisabled(bool disabled);                         
     
     
    virtual bool updateClient();                                         
    virtual bool getUsingLeaderChannel();                                
    virtual bool updateLeaderChannel(bool pressed);                      
    virtual bool getPushToTalkEnabled();                                 
    virtual void setPushToTalkEnabled(bool enabled);                     
    virtual bool getPushToTalkPressed();                                 
    virtual bool setPushToTalk(bool pressed);                            
    virtual void setLocalMuted(bool muted);                              
    virtual void muteFor(double seconds);                                
    virtual void slotC0(int, int);                                       
     
    virtual bool mixerOpen();                                            
    virtual bool mixerHasBoost();                                        
    virtual bool mixerSetBoost(bool enabled);                            
    virtual bool mixerSetCaptureVolume(float volume);                    
    virtual bool mixerGetBoost(bool* enabled);                           
     
     
    virtual bool mixerGetCaptureVolume(float volume);                    
    virtual bool mixerSelectMicrophone();                                
    virtual bool mixerSetMonitorMute(bool muted);                        
    virtual bool isBusy();                                               
    virtual void onDeviceUnplugged(VoipDevice device);                     
    virtual bool squadLeaderChannel(bool pressed);                       
    virtual bool commanderChannel(bool pressed);                         
    virtual void updateTalkDucking();                                    
    virtual bool captureBacklogLow();                                    
    virtual bool canTransmit();                                          

     
     
    static void captureFilter(VoipDevice device, int16_t* audio, uint16_t frameStamp);
    static void unpluggedCallback(VoipDevice device);

    bool   m_usingLeaderChannel;     
    bool   m_pushToTalkPressed;      
    bool   m_pushToTalkEnabled;      
    bool   m_localMuted;             
    double m_talkLimit;              
    double m_mutedAt;                
    double m_muteDuration;           
    bool   m_noSquadsSelected;       
    bool   m_userDisabled;           
    bool   m_internetServer;         

    static VoipBandPassFilter* s_captureFilter;                          
};
#if defined(_M_IX86)

#endif

 
extern BF2VoipClient* bf2VoipClient;

}  
}  

#endif
