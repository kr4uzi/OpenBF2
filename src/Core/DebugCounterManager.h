/* RECON: partial */ #line 1 "Core/DebugCounterManager.h"
 
 
 
 

#ifndef CORE_DEBUGCOUNTERMANAGER_H      
#define CORE_DEBUGCOUNTERMANAGER_H

#include <string>
#include <vector>

#include "IBase.h"
#include "../Game/IEventListener.h"      
#include "../Math/Vec3.h"                
                                         
                                         

namespace dice {
namespace hfe {

 
 
 
class IDebugCounter;

 
 
 
class IDebugCounterManager : public IBase
{
public:
    virtual void reset()                            = 0;    
    virtual void update()                           = 0;    
    virtual void draw()                             = 0;    
    virtual void enable(bool on)                    = 0;    
    virtual void setColor(const Vec3& color)        = 0;    
    virtual void setPosition(int x, int y)          = 0;    
    virtual void setYSpacing(int spacing)           = 0;    
    virtual void graphEnable(const std::string& counterName) = 0;    
    virtual void graphDisable()                     = 0;    
    virtual void setGraphFunction(const std::string& fn)     = 0;    
    virtual const std::string& getGraphFunction() const      = 0;    
    virtual void graphPos(int x, int y)             = 0;    
    virtual void graphSize(int width, int height)   = 0;    
    virtual void graphMinMax(int min, int max)      = 0;    

     
    virtual ~IDebugCounterManager() /* RECON: unverified */ {}
};

class DebugCounterManager : public IDebugCounterManager, public IEventListener
{
public:
    DebugCounterManager();

     
    virtual void addRef();                                           
    virtual int  getRef();                                           
    virtual int  release();                                          
    virtual void* queryInterface(unsigned int iid) const;            

    virtual void reset();                                            
    virtual void update();                                           
    virtual void draw();                                             
    virtual void enable(bool on);                                    
    virtual void setColor(const Vec3& color);                        
    virtual void setPosition(int x, int y);                          
    virtual void setYSpacing(int spacing);                           
    virtual void graphEnable(const std::string& counterName);        
    virtual void graphDisable();                                     
    virtual void setGraphFunction(const std::string& fn);            
    virtual const std::string& getGraphFunction() const;             
    virtual void graphPos(int x, int y);                             
    virtual void graphSize(int width, int height);                   
    virtual void graphMinMax(int min, int max);                      

    virtual ~DebugCounterManager();                                  


     
    virtual void handleEvent(EventCategory category, unsigned int id,
                             EventNode* node, void* userData);

     
     
    static IDebugCounter* add(IDebugCounter* counter);
    static bool           remove(const char* name);
    static IDebugCounter* get(int index);
    static IDebugCounter* getCounterByName(const char* name);

     
     
    float getValueFromFunction();

     
    static IBase* create(unsigned int iid, IBase* outer);

     
    static std::vector<IDebugCounter*> m_counterVec;

private:
     
      volatile int         m_refCount;           
                                                  
      bool        m_enabled;            
                                                  
      int         m_color;              
      int         m_posX;               
      int         m_posY;               
      int         m_ySpacing;           
      std::string m_graphCounterName;   
      void*       m_graph;              
      void*       m_graphRenderer;      
      std::string m_graphFunction;      
                                                  
                                                  
      int         m_graphYOffset;       
                                                  
      int         m_graphPosX;          
      int         m_graphPosY;          
      int         m_graphWidth;         
      int         m_graphHeight;        
      int         m_graphMin;
      int         m_graphMax;           
      char*       m_textBuffer;         
                                                  
                                                  
};

}  
}  

#endif  
