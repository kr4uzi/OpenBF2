#line 1 "Game/GameLogic/VoiceMessages.h"
 
 
 
 
#ifndef GAME_GAMELOGIC_VOICEMESSAGES_H      
#define GAME_GAMELOGIC_VOICEMESSAGES_H

#include "../../Core/WeakPtr.h"
#include "../../Sound/ISoundEvaluator.h"
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace dice {
namespace hfe {

 struct Vec3; 

namespace world { class Soldier; class IObject; }
class ISoundEngine;
class ISound;

class VoiceMessages
{
     
     
    friend class GameLogic;

public:
     
    VoiceMessages(const std::string& team1RadioPath, const std::string& team2RadioPath,
                  const std::string& voPath);
    ~VoiceMessages();

     
    void setVolumes(float voVolume, float radioVolume);
    int  addMessage(const std::string& name);
    int  addRadioVoice(const std::string& voice, const std::string& radioSample,
                       const std::string& text, const std::string& localVOSample,
                       int voFlags);
    int  addRadioFilter(const std::string& name, const std::string& sample);
    int  addHelpMessage(const std::string& name, const std::string& sample);

     
    bool finalize(ISoundEngine* engine);

     
     
     
    bool namesToIds(int* messageId, int* voiceId, int* filterId,
                    const std::string& message, const std::string& voice,
                    const std::string& filter);
    int  getDefaultFilter() const;
    std::string getSpeech(int speechId);
    int  getSpeechId(int message, int voice);
    int  messageVoiceIndex(int message, int voice);
    int  teamToIndex(int team);

     
     
     
    int  playRadioMessage(int, int, int, int);
    int  playRadioMessage(int, const std::string&, const std::string&,
                          const std::string&);
    int  playSoldierVO(int, int, int, const Vec3&, world::Soldier*);
    int  playHelpMessage(const std::string&);  
    bool isHelpVOPlaying() const;
    int  getFreeVOSoundIndex(const Vec3&, world::Soldier*);

     
     
     
    struct SpeechRange
    {
        short first;
        short count;
    };

private:
    void appendSlash(std::string* path);

    std::string m_radioPath[2];                              
    std::string m_voPath;                                    
    float       m_voVolume;                                  
    float       m_radioVolume;                               
    FixedVolumeEvaluator m_volumeEvaluator;                  
    std::map<std::string, int> m_messages;                   
    std::map<std::string, int> m_voices;                     
    std::map<std::string, int> m_radioFilters;               
    std::map<std::string, int> m_helpMessages;               
    std::vector<std::string> m_speechTexts;                  
    std::vector<std::string> m_radioSamples[2];              
    std::vector<std::string> m_filterSamples;                
    std::vector<std::string> m_helpSamples;                  
    SpeechRange m_speech[256 * 8];                           
    ISound*     m_filterSound;                               
    ISound*     m_radioSound[2];                             
    ISound*     m_helpSound;                                 
    std::vector<std::pair<std::string, int> > m_localVO[2];  
    ISound*     m_localVOSound[2][2];                        
    WeakPtr<world::IObject> m_voSpeaker[2];                  
    float       m_voRange;                                   
};

}  
}  

#endif  
