/* RECON: partial */ #line 1 "Game/Objects/StrategicObjectComp.h"
 
 

#ifndef GAME_OBJECTS_STRATEGICOBJECTCOMP_H      
#define GAME_OBJECTS_STRATEGICOBJECTCOMP_H

#include <vector>

#include "../../Math/Vec3.h"
#include "IStrategicObjectComp.h"

namespace dice {
namespace hfe {
class GameLogic;
namespace geom { class NametagManager; }    
namespace world {

class IObject;
class StrategicObjectCompTemplate;
class StrategicObjectHolder;

 
class StrategicObjectComp : public IStrategicObjectComp
{
public:
    explicit StrategicObjectComp(StrategicObjectCompTemplate*);
    void addRef() ;
    int getRef() ;
    int release() ;
    void* queryInterface(unsigned int) const ;
    unsigned int getInterfaceID() const ;
    void init(IObject*) ;
    void destroy() ;
    void setObject(IObject*) ;
    IObject* getObject() const ;
    bool hasUpdate() const ;
    void handleUpdate(float) ;
    const std::string& getStrategicObjectName() ;
    const std::string& getIntactIconName() ;
    const std::string& getDestroyedIconName() ;
    intptr_t getIntactIconPtr() ;
    intptr_t getDestroyedIconPtr() ;
    int getPart() ;
    int getIndex() ;
    void setIndex(int) ;
    void* getHudInfo() ;
    void* getHudIcons() ;
    bool has3dMapIcon() const ;
    int get3dMapIcon() const ;
    bool isOnePiece() const ;
    bool isPartOfDestroyedHolder() const ;
    const Vec3& getHolderPosition() const ;
    virtual ~StrategicObjectComp();  

private:
    friend class ::dice::hfe::GameLogic;
     
     
    friend class ::dice::hfe::geom::NametagManager;
    volatile int m_refCount;                              
    StrategicObjectCompTemplate* m_template;    
    IObject* m_object;                           
    int m_index;                                
    StrategicObjectHolder* m_holder;             
};

class StrategicObjectHolder
{
public:
     
    StrategicObjectHolder();

     
     
     
    void addObject(IObject* object);

     
    void removeObject(IObject* object);

     
     
    IObject* getObjectByIndex(unsigned int index) const;

     
    Vec3 getPosition() const;

     
     
     
     
    int  getNrDestroyedObjects() const /* RECON: unverified */ { return m_nrDestroyedObjects; }
    void setNrDestroyedObjects(int n)  /* RECON: unverified */ { m_nrDestroyedObjects = n; }

    int  getIndex() const /* RECON: unverified */ { return m_index; }         
    void setIndex(int i)  /* RECON: unverified */ { m_index = i; }

private:
    friend class ::dice::hfe::GameLogic;              
      std::vector<IObject*> m_objects;    
      int m_nrObjects;                    
     
      int m_nrDestroyedObjects;
     
     
      int m_index;                        
     
     
     
      float m_float18;
      float m_float1C;
      float m_float20;
};

}  
}  
}  

#endif  
