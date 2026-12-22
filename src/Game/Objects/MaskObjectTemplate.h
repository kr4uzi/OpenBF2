#line 1 "Game/Objects/MaskObjectTemplate.h"
 
 
 
 
#ifndef GAME_OBJECTS_MASKOBJECTTEMPLATE_H
#define GAME_OBJECTS_MASKOBJECTTEMPLATE_H

#include "AnimatedBundleTemplate.h"
#include <iosfwd>

namespace dice {
namespace hfe {

 

#ifndef ENUMDEF_MaskObjectType
#define ENUMDEF_MaskObjectType
enum MaskObjectType
{
    MOTNightVisionGoggles = 0,
    MOTGasMask = 1,
    MOTNoMask = 2
};
#endif


namespace world {

std::ostream& operator<<(std::ostream&, MaskObjectType);
std::istream& operator>>(std::istream&, MaskObjectType&);

struct GameTemplateConsoleAccess;

class MaskObjectTemplate : public AnimatedBundleTemplate
{
public:
    MaskObjectTemplate();
    virtual ~MaskObjectTemplate();
    virtual unsigned int getClassID() const;
    virtual void* queryImplementation(unsigned int);
    virtual IObject* createObject() const;
    virtual bool makeScript(io::IStream*);

     
    void setMaskType(MaskObjectType);
    MaskObjectType getMaskType() const;
#if !DEDICATED
    void setMaskOffset(Vec3 value);
    Vec3 getMaskOffset() const;
#endif

protected:
    friend struct GameTemplateConsoleAccess;
    MaskObjectType m_maskType;  
    Vec3 m_maskOffset;          
};

}  
}  
}  

#endif
