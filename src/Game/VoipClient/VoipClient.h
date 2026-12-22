/* RECON: partial */ #line 1 "Game/VoipClient/VoipClient.h"
 
 
 
 
#ifndef BF2_GAME_VOIPCLIENT_VOIPCLIENT_H
#define BF2_GAME_VOIPCLIENT_VOIPCLIENT_H

#include <cstddef>
#include <cstdint>
#include <vector>

 
 
 
struct GVIDevice;

namespace dice {
namespace hfe {

typedef struct ::GVIDevice* VoipDevice;                        
typedef void (*VoipUnpluggedCallback)(VoipDevice device);      

 
 
#if defined(_WIN32)
typedef uintptr_t VoipSocket;
#else
typedef int VoipSocket;
#endif
struct VoipSockAddr { uint8_t bytes[16]; };

 
 
 
class VoipBandPassFilter
{
public:
    VoipBandPassFilter();                                                
     
    void reset();
     
     
    double process(double sample, double limit);
     
    void setup(double gain, double frequency, double sampleRate, double bandwidth, bool enabled);

    double m_b0;                     
    double m_b1;                     
    double m_b2;                     
    double m_a1;                     
    double m_a2;                     
    double m_x1;                     
    double m_x2;                     
    double m_y1;                     
    double m_y2;                     
    bool   m_enabled;                
    double m_gain;                   
    double m_frequency;              
    double m_sampleRate;             
    double m_bandwidth;              
};
#if defined(_M_IX86)

#endif

class VoipClient
{
public:
    VoipClient();                                                        
    virtual ~VoipClient();                                               

    virtual void   setServerAddress(uint32_t address, uint16_t port);   
    virtual bool   openSocket();                                         
    virtual bool   initVoice();                                          
    virtual bool   setCodec(int quality);                                
    virtual bool   setCaptureThreshold(float threshold);                 
    virtual bool   getCaptureThreshold(double* threshold);               
    virtual bool   setPlaybackVolume(float volume);                      
    virtual bool   setCaptureVolume(float volume);                       
    virtual double getCaptureVolume();                                   
    virtual double getPlaybackVolume();                                  
    virtual bool   startSession(uint32_t address, uint16_t port, uint16_t localPort,
                                int quality, bool useMixer);             
    virtual bool   startTest(int quality, bool useMixer);                
    virtual bool   isTesting();                                          
    virtual bool   isActive();                                           
    virtual bool   getCaptureLevel(double* level);                       
    virtual void   setHeaderMode(uint8_t mode, uint8_t channel);    
    virtual bool   useChannelListHeader();                               
    virtual void   setSendEnabled(bool enabled);                         
    virtual void   setReceiveEnabled(bool enabled);                      
    virtual bool   setEnabled(bool enabled);                             
    virtual void   setKeepAliveEnabled(bool enabled);                    
    virtual bool   sendKeepAlive();                                      
    virtual void   setKeepAliveInterval(float seconds);                  
    virtual void   setPlayerId(uint16_t id);                        
    virtual bool   update();                                             
    virtual bool   shutdown();                                           
    virtual int    sendCaptured(uint8_t* packet, int* length);      
    virtual bool   handleIncoming(uint8_t* packet, int length, uint16_t* sender);   
    virtual bool   think(int* receiveError, int* sendError);             
    virtual int    sendPacket(uint8_t* packet, int* length);        
    virtual void   onCaptureLevel(double level);                         
    virtual void   onVoiceEnded();                                       
    virtual void   onIncomingHandled(uint16_t* sender);             
    virtual float  getVoiceTimeout();                                    
    virtual void   setVoiceTimeout(float milliseconds);                  
    virtual void   setUnpluggedCallback(VoipDevice device, VoipUnpluggedCallback callback);   
    virtual void   closeSocket();                                        

     
     
     
    bool setLocalLoopback(bool on)
    /* RECON: unverified */ {
        if (on)
            startTest(3, true);                                                  
        if (!m_active && !m_testing)
            return false;
        m_localLoopback = on;
        if (on)
            m_loopbackSilent = false;
        return true;
    }

     
    bool initMixer();                                                    
    void localLoopbackThink();                                           
    bool writeHeader(uint8_t* packet, int* length);                 
    bool writeChannelHeader(uint8_t* packet, int* length);          
    bool writeChannelListHeader(uint8_t* packet, int* length);      
    bool keepAliveTick();                                                
    void deviceUnplugged(VoipDevice device);                               
    static void unpluggedCallback(VoipDevice device);                      

     
    static uint32_t tickCount();

     
     
    bool               m_active;               
    bool               m_testing;              
    uint16_t      m_playerId;             
    uint32_t      m_serverAddress;        
    uint16_t      m_serverPort;           
    uint16_t      m_localPort;            
    bool               m_useMixer;             
    int                m_quality;              
    int                m_encodedFrameSize;     
    VoipSocket         m_socket;               
    VoipSockAddr       m_serverSockAddr;       
    VoipSockAddr       m_localSockAddr;        
    VoipDevice           m_captureDevice;        
    VoipDevice           m_playbackDevice;       
    bool               m_deviceLost;           
    uint8_t       m_headerMode;           
    uint8_t       m_channel;              
    double             m_initialThreshold;     
    bool               m_sendEnabled;          
    bool               m_receiveEnabled;       
    bool               m_keepAliveEnabled;     
    float              m_keepAliveInterval;    
    bool               m_unused60;             
    bool               m_capturing;            
    double             m_captureLevel;         
    double             m_captureStart;         
    double             m_lastCapture;          
    float              m_voiceTimeout;         
    uint32_t      m_channelListAllocator; 
    std::vector<uint8_t> m_channelList;   
    bool               m_localLoopback;        
    bool               m_loopbackSilent;       
    int                m_savedMonitorMute;     
    int                m_savedBoost;           

    static VoipClient* s_instance;                                       
    static uint32_t s_lastKeepAlive;                                
};
#if defined(_M_IX86)



#endif

}  
}  

#endif
