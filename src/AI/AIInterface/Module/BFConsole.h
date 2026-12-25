/* RECON: partial */ #line 1 "AI/AIInterface/Module/BFConsole.h"
 

#ifndef AI_AIINTERFACE_MODULE_BFCONSOLE_H
#define AI_AIINTERFACE_MODULE_BFCONSOLE_H

#include <map>
#include <list>
#include <string>

namespace dice {
namespace hfe {
class ConsoleObject;
namespace ai {

 
std::list<ConsoleObject*>& kitTemplateConsoleObjects();

class AIEventListener;

 
 

#ifndef ENUMFWD_AIRadioMessageType
#define ENUMFWD_AIRadioMessageType
enum AIRadioMessageType {};
#endif


 
struct AIRadioMessageSettings
{
      unsigned char m_opaque0[4];     
      float m_modifier;               
      float m_maxSendPeriod;          
      float m_receiveTimeToLive;      
};

class BFConsole
{
public:
    BFConsole();
    ~BFConsole();

    void createSingletons();
    void clearSingletons();
    void aiMainInit();
    void reset();
    void addAIRadioMessage(const std::string& name, float a, float b, float c);
    bool getAIMessageSettings(int, AIRadioMessageSettings&);
    bool getVoiceFromAiMessageType(AIRadioMessageType, int&);
     
    std::string code(const std::string& command);

     
    static void* getSinglePlayerInstance();

     
     
     
    void setSkipBulkClear(bool value) /* RECON: unverified */ { m_skipBulkClear = value; }

    static BFConsole* m_instance;            

private:
      unsigned char m_unknown0;    
      bool m_skipBulkClear;
      bool m_singletonsCreated;
       

     
      AIEventListener* m_aiEventListener;

     
      std::map<std::string, AIRadioMessageType>           m_radioMessageTypes;
      std::map<unsigned char, AIRadioMessageSettings>     m_messageSettings;
      std::map<AIRadioMessageType, unsigned char>         m_messageVoices;
};

 
 
class IBFModuleCourier
{
public:
    IBFModuleCourier();
    virtual ~IBFModuleCourier();
    virtual void initSingletons() = 0;
    virtual void clearSingletons() = 0;
    virtual void aiMainInit() = 0;
    virtual void reset() = 0;
    virtual bool getAIMessageSettings(int, AIRadioMessageSettings&) = 0;
    virtual bool getVoiceFromAiMessageType(AIRadioMessageType, int&) = 0;
};

class BFModuleCourier : public IBFModuleCourier
{
public:
    BFModuleCourier();
    virtual ~BFModuleCourier();
    virtual void initSingletons();
    virtual void clearSingletons();
    virtual void aiMainInit();
    virtual void reset();
    virtual bool getAIMessageSettings(int, AIRadioMessageSettings&);
    virtual bool getVoiceFromAiMessageType(AIRadioMessageType, int&);
};

}  
}  
}  

#endif  
