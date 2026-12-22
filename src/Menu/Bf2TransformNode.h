#line 1 "Menu/Bf2TransformNode.h"
 
 
#ifndef MENU_BF2TRANSFORMNODE_H
#define MENU_BF2TRANSFORMNODE_H
#include "../External/BFMeme/TransformNode.h"
#if !DEDICATED
namespace dice { namespace meme {
class Bf2TransformNode : public TransformNode {
public:
     
     
    Bf2TransformNode(const char* name, int x, int y, int width, int height);
    ~Bf2TransformNode() ;                          
    TypeDescriptor* getType() ;
    unsigned int getObjectSize() ;
    const char* getName() ;
    bool setName(const char*) ;
    bool slot_0x24() ;                             
    bool update(System*, const NodeState*, const Rect*, float) ;
    static TypeDescriptor* getClassType();

     
     
    bool setSizeForHud(float width, float height);         
    bool setPositionForHud(float x, float y);              
     
     
    bool setPositionBindingForHud(int index, int* value);
    bool setOffsetForHud(int x, int y);                    
protected:
    char* m_name;                                         
    uint32_t m_field028;                              
     
     
    int m_offsetX;                                        
    int m_offsetY;                                        
     
     
    int* m_positionX;                                     
    int* m_positionY;                                     
};
#if defined(BF2_IMAGE_EDITOR) && BF2_IMAGE_EDITOR
 
 
 
extern void (*editorHudNodeUpdated)(Bf2TransformNode* node, float x, float y, float width, float height);
#endif
} }
#endif
#endif
