/* RECON: partial */ #line 1 "Menu/IMenuLogic.h"
 
 

#ifndef MENU_IMENULOGIC_H            
#define MENU_IMENULOGIC_H

#include "../Core/IBase.h"

namespace dice {
namespace hfe {

class BF2Console;
namespace io { class GameInput; }
namespace ui { class ISwiffPlayer; struct ISwiffHost; struct ISwiffRender; }    

class IMenuLogic : public IBase          
{                                        
public:                                  
    virtual unsigned int getClassId() const = 0;             
    virtual bool         init() = 0;                         
                                                             
    virtual void         deactivate() = 0;                   
    virtual ui::ISwiffPlayer* getSwiffPlayer() const = 0;    
    virtual ui::ISwiffHost*   getSwiffHost() const = 0;      
    virtual ui::ISwiffRender* getSwiffRender() const = 0;    
    virtual void         update(double wallDelta) = 0;       
    virtual bool         beginFrame() = 0;                   
    virtual void         display() = 0;                      
    virtual void         endFrame() = 0;                     
     
     
    virtual void         handleInput(io::GameInput& input) = 0;    
    virtual void         setConsole(BF2Console* console) = 0;      
    virtual BF2Console*  getConsole() const = 0;             
    virtual void         onResize(unsigned int width, unsigned int height) = 0;    
    virtual void         onEscape() = 0;                     
    virtual void         onMouseMove(int x, int y) = 0;      
    virtual void         onMouseButtonDown() = 0;            
    virtual void         onMouseButtonUp() = 0;              
    virtual void         onMouseDoubleClick() = 0;           
    virtual ~IMenuLogic() /* RECON: unverified */ {}                                 
};                                                           
                                                             

}  
}  

#endif  
