#line 1 "IO/Input/InputManager.h"
 
 

#ifndef IO_INPUT_INPUTMANAGER_H          
#define IO_INPUT_INPUTMANAGER_H

#include <string>

#include "Input.h"
#include "GameInput.h"
#include "PlayerInput.h"
#include "../../Core/IBase.h"

namespace dice {
namespace hfe {
namespace io {

 
 
class InputManager : public IInputManager
{
public:
    InputManager();

     
    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int iid) const;        

     
    virtual bool  init(unsigned int deviceMask);                 
    virtual bool  shutdown();                                    
    virtual bool  setHasFocus(bool hasFocus, unsigned int deviceMask);   
    virtual void  update(int tick, float deltaTime);             
    virtual bool  registerInputFilter(IInputFilter* filter);     
    virtual bool  unregisterInputFilter(IInputFilter* filter);   
    virtual bool  setGameControlMap(std::string name);           
    virtual bool  setPlayerControlMap(std::string name);         
    virtual std::string getPlayerControlMap();                   
    virtual PlayerInput* getNewPlayerInputSample();              
    virtual GameInput*   getNewGameInputSample();                
    virtual bool  advanceNextUnread();                           
    virtual void  catchUp();                                     
    virtual void  setPlayerInputDelay(int delay);                
    virtual int   getNumEntries();                               

     
    virtual ~InputManager();

     
    static IBase* create(unsigned int iid, IBase* outer);        

private:
    struct InputFilterNode
    {
        IInputFilter* filter;
        InputFilterNode* next;
    };

      volatile int                m_refCount;
      GameInput*         m_spareGameSample;         
      PlayerInput*       m_sparePlayerSample;       
      IControlMap*       m_defaultGameControlMap;
      IControlMap*       m_defaultPlayerControlMap;
      IControlMap*       m_gameControlMap;
      IControlMap*       m_playerControlMap;
      InputFilterNode*   m_filterHead;
      int                m_writeIndex;              
      int                m_nextUnread;              
      int                m_maxEntries;              
      GameInput*         m_gameSamples;
      PlayerInput*       m_playerSamples;
      int                m_playerInputDelay;
};

}  
}  
}  

#endif  
