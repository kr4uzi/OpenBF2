/* RECON: partial */ #line 1 "Scene/Object/ICuller.h"
 
 
 

#ifndef SCENE_OBJECT_ICULLER_H
#define SCENE_OBJECT_ICULLER_H

#include <utility>
#include <vector>

#include "../../Core/IBase.h"
#include "../../Math/Vec3.h"

namespace dice {
namespace hfe {

class Frustum;

namespace world {

class IObject;
class ObjectPredicator;
class CullerObject;

class ICuller : public IBase
{
public:
    virtual unsigned int getClassID() const = 0;                          
    virtual CullerObject* createObject(const Vec3& position, float radius,
                                       IObject* object) = 0;              

     
     
    virtual int getNumberOfObjects() /* RECON: unverified */ { return 0; }                        

    virtual void initQuadTree(const Vec3& centre, float childOffset,
                              float minimumWidth, float width) = 0;       
    virtual void destroyObject(CullerObject* object) = 0;                 
    virtual CullerObject* updateObject(CullerObject* object,
                                       const Vec3& position,
                                       float radius) = 0;                 
    virtual void optimize() = 0;                                          
    virtual void clear() = 0;                                             
    virtual void getAllObjects(std::vector<IObject*>& out) = 0;           

#if defined(_WIN32)
     
    virtual void getObjects(const Frustum& frustum,
                            std::vector<IObject*>& visible,
                            std::vector<IObject*>& allVisible,
                            ObjectPredicator* predicator) = 0;
    virtual void getObjects(const Vec3& minimum, const Vec3& maximum,
                            std::vector<IObject*>& out,
                            ObjectPredicator* predicator) = 0;
    virtual void getObjects(const Vec3& centre, float radius,
                            std::vector<IObject*>& out,
                            ObjectPredicator* predicator) = 0;
    virtual void getObjects(const Vec3& from, const Vec3& to,
                            std::vector<std::pair<float, IObject*> >& out) = 0;
#else
     
    virtual void getObjects(const Vec3& from, const Vec3& to,
                            std::vector<std::pair<float, IObject*> >& out) = 0;
    virtual void getObjects(const Vec3& centre, float radius,
                            std::vector<IObject*>& out,
                            ObjectPredicator* predicator) = 0;
    virtual void getObjects(const Vec3& minimum, const Vec3& maximum,
                            std::vector<IObject*>& out,
                            ObjectPredicator* predicator) = 0;
    virtual void getObjects(const Frustum& frustum,
                            std::vector<IObject*>& visible,
                            std::vector<IObject*>& allVisible,
                            ObjectPredicator* predicator) = 0;
#endif

    virtual void clearGetObjects() = 0;                                   
    virtual void appendGetObjects(const Vec3& centre, float radius,
                                  std::vector<IObject*>& out,
                                  ObjectPredicator* predicator) = 0;      

     
     
    virtual ~ICuller() /* RECON: unverified */ {}
};

 
 
 
class CullerObject
{
public:
    explicit CullerObject(ICuller* culler) : m_culler(culler) /* RECON: unverified */ {}

    virtual ICuller* getCuller() { return m_culler; }                     
    virtual CullerObject* getCullerObject() { return this; }              
    virtual void destroyObject() { m_culler->destroyObject(this); }       
    virtual CullerObject* updateObject(const Vec3& position, float radius)
    {
        return m_culler->updateObject(this, position, radius);            
    }

protected:
     
    ~CullerObject() /* RECON: unverified */ {}
    ICuller* m_culler;
};

}  
}  
}  

#endif  
