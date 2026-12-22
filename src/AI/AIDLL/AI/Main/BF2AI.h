#line 1 "AI/AIDLL/AI/Main/BF2AI.h"
 
 

#ifndef AI_AIDLL_AI_MAIN_BF2AI_H         
#define AI_AIDLL_AI_MAIN_BF2AI_H

namespace dice {
namespace hfe {
namespace ai {

 
 
class IAI
{
public:
    IAI();
    virtual ~IAI();

    virtual bool init()                             = 0;     
    virtual bool clear()                            = 0;     
    virtual bool shutdown()                         = 0;     
    virtual int  getSettingsFromMenu(bool fromMenu) = 0;      
    virtual int  update(double dt)                  = 0;      
    virtual bool isInitialized() const              = 0;     
    virtual bool isShuttingDown() const             = 0;     
};

 
 
class BF2AI : public IAI
{
public:
    BF2AI();
    virtual ~BF2AI();

    virtual bool init();
    virtual bool clear();
    virtual bool shutdown();
    virtual int  getSettingsFromMenu(bool fromMenu);
    virtual int  update(double dt);
    virtual bool isInitialized() const;
    virtual bool isShuttingDown() const;

private:
       
     
      bool m_initialized;
     
     
      bool m_shuttingDown;
       
};

}  
}  
}  

#endif  
