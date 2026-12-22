/* RECON: partial 33:944 */ #line 1 "Game/GameLogic/VoiceMessages.cpp"
 
 
 

#include "VoiceMessages.h"
#include "../../Core/StringUtil.h"       
#include "../../Sound/BfSound.h"         
#include "../../Sound/NullSound.h"       
#include "../../Math/Vec3.h"             
#include "../Objects/Game/Soldier.h"     
#include <cmath>                         
#include <cstdlib>                       
#include <cstring>                       
#include "../../Platform/MsvcRand.h"   

namespace dice {
namespace hfe {

namespace {
 
 
world::Soldier* iobjectToSoldier(world::IObject* object)
/* RECON: unverified */ {
    return static_cast<world::Soldier*>(object);
}
}  

 
bool VoiceMessages::isHelpVOPlaying() const
{
    return m_helpSound && m_helpSound->isPlaying();
}

 
 
 
VoiceMessages::VoiceMessages(const std::string& team1RadioPath, const std::string& team2RadioPath,
                             const std::string& voPath)
    : m_voVolume(1.0f),                                       
      m_radioVolume(1.0f),                                    
      m_filterSound(0),                                       
      m_helpSound(0),                                         
      m_voRange(15.0f)                                        
/* RECON: different 33:28969 33:39402 */ {
    m_radioSound[0] = 0;                                      
    m_radioSound[1] = 0;
    for (int team = 0; team < 2; ++team)                      
        for (int k = 0; k < 2; ++k)
            m_localVOSound[team][k] = 0;

    m_radioPath[0] = team1RadioPath;                          
    m_radioPath[1] = team2RadioPath;                          
    appendSlash(m_radioPath[0]);                              
    appendSlash(m_radioPath[1]);
    m_voPath = voPath;                                        
    appendSlash(m_voPath);

    std::memset(m_speech, 0xFF, sizeof(m_speech));            
                                                              
}

 
 
VoiceMessages::~VoiceMessages()
/* RECON: different 33:12593 33:61485 */ {
    for (int team = 0; team < 2; ++team)
    {
        if (m_radioSound[team])
            m_radioSound[team]->release();                    
        for (int k = 0; k < 2; ++k)
            if (m_localVOSound[team][k])
                m_localVOSound[team][k]->release();
    }
    if (m_filterSound)
        m_filterSound->release();
    if (m_helpSound)
        m_helpSound->release();
}

 
 
void VoiceMessages::appendSlash(std::string& path)
/* RECON: unverified */ {
    if (!path.empty() && path[path.size() - 1] != '/')
        path.append(1, '/');
}

 
 
 
void VoiceMessages::setVolumes(float voVolume, float radioVolume)
/* RECON: different 33:36146 */ {
    float vo;
    if (voVolume < 0.0f)
        vo = 0.0f;
    else
        vo = (voVolume <= 1.0f) ? voVolume : 1.0f;
    m_voVolume = vo;                                          

    float radio;
    if (0.0f > radioVolume)
        radio = 0.0f;
    else
        radio = (radioVolume > 1.0f) ? 1.0f : radioVolume;
    m_radioVolume = radio;                                    
}

 
 
 
 
int VoiceMessages::addMessage(const std::string& name)
/* RECON: different 33:19296 */ {
    const unsigned int id = static_cast<unsigned int>(m_messages.size());    
    if (id > 0xFF)
        return -1;
    m_messages[name] = static_cast<int>(id);
    return static_cast<int>(id);
}

 
 
 
 
int VoiceMessages::addRadioVoice(const std::string& voice, const std::string& radioSample,
                                 const std::string& text, const std::string& localVOSample,
                                 int voFlags)
/* RECON: different 33:60091 */ {
    if (m_voices.size() > 7 || m_messages.empty())
        return -1;

    std::map<std::string, int>::iterator v = m_voices.find(voice);
    if (v == m_voices.end())
    {
        const int voiceIndex = static_cast<int>(m_voices.size());      
        m_voices[voice] = voiceIndex;
        v = m_voices.find(voice);
    }

    const int speechId = static_cast<int>(m_speechTexts.size());
    SpeechRange& cell = m_speech[messageVoiceIndex(static_cast<int>(m_messages.size()) - 1,
                                                   v->second)];        
    if (cell.first < 0)                                                
    {
        cell.first = static_cast<short>(speechId);
        cell.count = 0;
    }
    else
    {
        if (g_bfSound->engine()->getQualityLevel() == 2)
            return -1;
        if (speechId != cell.first + cell.count)
            return -1;
    }

    for (int team = 0; team < 2; ++team)
    {
        if (!radioSample.empty())
            m_radioSamples[team].push_back(m_radioPath[team] + radioSample);
        else
            m_radioSamples[team].push_back(std::string());

        if (!localVOSample.empty())
            m_localVO[team].push_back(std::make_pair(m_radioPath[team] + localVOSample, voFlags));
        else
            m_localVO[team].push_back(std::make_pair(std::string(), 1));
    }

    m_speechTexts.push_back(text);
    ++cell.count;                                                      
    return speechId;
}

 
 
 
int VoiceMessages::addRadioFilter(const std::string& name, const std::string& sample)
/* RECON: different 33:11227 */ {
    const int index = static_cast<int>(m_filterSamples.size());        
    m_radioFilters[name] = index;                                      
    m_filterSamples.push_back(sample);                                 
    return index;
}

 
 
int VoiceMessages::addHelpMessage(const std::string& name, const std::string& sample)
/* RECON: different 33:16913 */ {
    const int index = static_cast<int>(m_helpSamples.size());          
    m_helpMessages[getLowerCase(name)] = index;                        
    if (!sample.empty())
        m_helpSamples.push_back(m_voPath + sample);                    
    else
        m_helpSamples.push_back(std::string());
    return index;
}

 
 
 
 
bool VoiceMessages::finalize(ISoundEngine* engine)
/* RECON: different 33:31298 */ {
    std::vector<const char*> names;
    names.reserve(m_radioSamples[0].size());

     
    for (unsigned int i = 0; i < m_filterSamples.size(); ++i)
        names.push_back(m_filterSamples[i].c_str());
    {
        ISoundTemplate* t = engine->createTemplate();                          
        t->setLoopCount(1);                                                    
        t->setIs3dSound(false);                                                
        t->setFilenames(names.empty() ? 0 : &names[0], static_cast<int>(names.size()));    
        t->setReverbLevel(0.0f);                                               
        t->setGlobalEffectLevel(1.0f);                                         
        m_filterSound = t->createSound();                                      
        m_filterSound->setVolumeEvaluator(&m_volumeEvaluator, &m_radioVolume);    
        t->setIsUsed();                                                        
        t->release();                                                          
    }

     
    for (int team = 0; team < 2; ++team)
    {
        names.clear();
        for (unsigned int i = 0; i < m_radioSamples[team].size(); ++i)
        {
            const std::string& s = m_radioSamples[team][i];
            names.push_back(s.empty() ? 0 : s.c_str());
        }
        ISoundTemplate* t = engine->createTemplate();
        t->setLoopCount(1);
        t->setIs3dSound(false);
        t->setFilenames(names.empty() ? 0 : &names[0], static_cast<int>(names.size()));
        t->setReverbLevel(0.0f);
        t->setIsUsed();                                                        
        t->setGlobalEffectLevel(1.0f);
        m_radioSound[team] = t->createSound();                                 
        m_radioSound[team]->setVolumeEvaluator(&m_volumeEvaluator, &m_radioVolume);
        t->release();
    }

     
    if (g_bfSound->engine()->getQualityLevel() != 2)                           
    {
        for (int team = 0; team < 2; ++team)
        {
            names.clear();
            for (unsigned int i = 0; i < m_localVO[team].size(); ++i)
            {
                const std::string& s = m_localVO[team][i].first;
                names.push_back(s.empty() ? 0 : s.c_str());
            }
            ISoundTemplate* t = engine->createTemplate();
            t->setLoopCount(1);
            t->setIs3dSound(true);
            t->setFilenames(names.empty() ? 0 : &names[0], static_cast<int>(names.size()));
            t->setReverbLevel(1.0f);
            t->setGlobalEffectLevel(1.0f);
            t->setMinDistance(3.0f);                                           
            t->setStopType(0);                                                 
            t->setIsUsed();
            for (int k = 0; k < 2; ++k)                                        
            {
                m_localVOSound[team][k] = t->createSound();
                m_localVOSound[team][k]->setVolumeEvaluator(&m_volumeEvaluator, &m_voVolume);
            }
            t->release();
        }
    }

     
    names.clear();
    for (unsigned int i = 0; i < m_helpSamples.size(); ++i)
    {
        const std::string& s = m_helpSamples[i];
        names.push_back(s.empty() ? 0 : s.c_str());
    }
    {
        ISoundTemplate* t = engine->createTemplate();
        t->setLoopCount(1);
        t->setIs3dSound(false);
        t->setFilenames(names.empty() ? 0 : &names[0], static_cast<int>(names.size()));
        t->setReverbLevel(0.0f);
        t->setGlobalEffectLevel(0.0f);
        t->setStopType(0);
        t->setVolumeGroup(2);                                                  
        t->setIsUsed();
        m_helpSound = t->createSound();                                        
        t->release();
    }

     
    m_radioSamples[0].clear();
    m_radioSamples[1].clear();
    m_filterSamples.clear();
    m_helpSamples.clear();
    return true;
}

 
 
 
bool VoiceMessages::namesToIds(int* messageId, int* voiceId, int* filterId,
                               const std::string& message, const std::string& voice,
                               const std::string& filter)
/* RECON: different 33:33235 */ {
    if (messageId)
    {
        std::map<std::string, int>::iterator it = m_messages.find(message);
        *messageId = (it == m_messages.end()) ? -1 : it->second;
    }
    if (voiceId)
    {
        std::map<std::string, int>::iterator it = m_voices.find(voice);
        *voiceId = (it == m_voices.end()) ? -1 : it->second;
    }
    if (filterId)
    {
        if (!filter.empty())
        {
            std::map<std::string, int>::iterator it = m_radioFilters.find(filter);
            *filterId = (it == m_radioFilters.end()) ? -1 : it->second;
        }
        else
        {
            *filterId = -2;
        }
    }
    return (!messageId || *messageId != -1)
        && (!voiceId   || *voiceId   != -1)
        && (!filterId  || *filterId  != -1);
}

 
 
int VoiceMessages::getDefaultFilter() const
{
    return m_radioFilters.empty() ? -2 : 0;
}

 
 
 
int VoiceMessages::playRadioMessage(int team, int message, int voice, int filter)
/* RECON: different 33:20983 */ {
    const int teamIndex = teamToIndex(team);
    if (teamIndex < 0)
        return -1;

    const int speechId = getSpeechId(message, voice);
    if (m_radioSound[teamIndex]->playSample(speechId, 1) && filter >= 0)
    {
        const float* const radioInfo =
            static_cast<const float*>(m_radioSound[teamIndex]->getSampleInfo(speechId));
        const float* const filterInfo =
            static_cast<const float*>(m_filterSound->getSampleInfo(filter));
        if (!radioInfo || !filterInfo)
            return -1;

        int loopCount = 1;
        if (filterInfo[1] > 0.0f)
        {
            loopCount = static_cast<int>((radioInfo[1] - filterInfo[0]) / filterInfo[1]) + 1;
            if (loopCount <= 0)
                loopCount = 1;
        }
        m_filterSound->playSample(filter, loopCount);
    }
    return speechId;
}

int VoiceMessages::playRadioMessage(int team, const std::string& message,
                                    const std::string& voice, const std::string& filter)
{
    int messageId;
    int voiceId;
    int filterId;
    if (!namesToIds(&messageId, &voiceId, &filterId, message, voice, filter))
        return -1;
    return playRadioMessage(team, messageId, voiceId, filterId);
}

 
 
int VoiceMessages::playHelpMessage(const std::string& key)
/* RECON: different 33:32141 */ {
    const __typeof__(m_helpMessages.find(getLowerCase(key))) message = m_helpMessages.find(getLowerCase(key));
    if (message == m_helpMessages.end())
        return -1;
    const int id = message->second;
    ISoundTemplate* soundTemplate = m_helpSound->getTemplate();
    if (g_bfSound->getVolumeForGroup(soundTemplate->getVolumeGroup()) > 0.05f)
    {
        m_helpSound->stop();
        m_helpSound->playSample(id, 1);
    }
    return id;
}

 
std::string VoiceMessages::getSpeech(int speechId)
/* RECON: different 33:64504 */ {
    if (speechId >= 0 && static_cast<unsigned int>(speechId) < m_speechTexts.size())
        return m_speechTexts[speechId];
    return std::string();
}

int VoiceMessages::getSpeechId(int message, int voice)
/* RECON: different 33:43867 */ {
    const SpeechRange& cell = m_speech[messageVoiceIndex(message, voice)];
    if (cell.first < 0 || cell.count <= 0)
        return -1;
    if (cell.count > 1)
        return cell.first + bf2crt::rand() % cell.count;
    return cell.first;
}

int VoiceMessages::messageVoiceIndex(int message, int voice)
{
    return voice | (8 * message);
}

int VoiceMessages::teamToIndex(int team)
/* RECON: different 33:36653 */ {
    if (static_cast<unsigned int>(team - 1) < 2)
        return team - 1;
    return -1;
}

 
 
 
int VoiceMessages::playSoldierVO(int team, int message, int voice, const Vec3& listener,
                                 world::Soldier* soldier)
/* RECON: different 33:12344 */ {
    const int speechId = getSpeechId(message, voice);
    if (speechId < 0)
        return -1;

    const int teamIndex = teamToIndex(soldier->getTeam());                 
    int fileCount = 0;                                                      
    const char** const files =
        m_localVOSound[teamIndex][0]->getTemplate()->getFilenames(&fileCount);    
    if (!files)
        return -1;
    if (!files[speechId])
        return -1;

    const int flags = m_localVO[0][speechId].second;
    if (!(flags & 1) && soldier->getTeam() != team)                         
        return -1;
    if (!(flags & 2))
    {
        const Vec3& position = soldier->getAbsolutePosition();             
        const float dx = position.x - listener.x;
        const float dy = position.y - listener.y;
        const float dz = position.z - listener.z;
        if (std::sqrt(dz * dz + (dy * dy + dx * dx)) > m_voRange)           
            return -1;
    }

    soldier->say(0, 0);
    const int slot = getFreeVOSoundIndex(listener, soldier);
    if (slot < 0)
        return -1;
    m_voSpeaker[slot] = soldier->getWeakPtr();                              
    soldier->say(m_localVOSound[teamIndex][slot], speechId);
    return speechId;
}

 
 
 
 
int VoiceMessages::getFreeVOSoundIndex(const Vec3& listener, world::Soldier* soldier)
/* RECON: different 33:19815 */ {
    for (int slot = 0; slot <= 1; ++slot)
    {
        bool playing = false;
        for (int team = 0; team <= 1; ++team)
            playing |= m_localVOSound[team][slot]->isPlaying();           
        if (!playing)
            m_voSpeaker[slot] = WeakPtr<world::IObject>();
    }

    for (int slot = 0; slot <= 1; ++slot)
    {
        if (!m_voSpeaker[slot].get())
        {
            for (int team = 0; team <= 1; ++team)
                m_localVOSound[team][slot]->stop();                        
            return slot;
        }
    }

    float farthest = -1.0f;                                                
    int farthestSlot = -1;
    for (int slot = 0; slot <= 1; ++slot)
    {
        const Vec3& position =
            iobjectToSoldier(m_voSpeaker[slot].get())->getAbsolutePosition();    
        const float dx = position.x - listener.x;
        const float dy = position.y - listener.y;
        const float dz = position.z - listener.z;
        const float distanceSq = dz * dz + (dy * dy + dx * dx);
        if (distanceSq > farthest)
        {
            farthest = distanceSq;
            farthestSlot = slot;
        }
    }

    const Vec3& position = soldier->getAbsolutePosition();                 
    const float dx = listener.x - position.x;
    const float dy = listener.y - position.y;
    const float dz = listener.z - position.z;
    const float distanceSq = dz * dz + (dy * dy + dx * dx);
    if (!(farthest > distanceSq))
        return -1;

    iobjectToSoldier(m_voSpeaker[farthestSlot].get())->say(0, 0);
    m_voSpeaker[farthestSlot] = WeakPtr<world::IObject>();
    return farthestSlot;
}

}  
}  
