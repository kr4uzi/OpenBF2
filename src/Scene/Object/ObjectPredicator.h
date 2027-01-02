/* RECON: partial */ #line 1 "Scene/Object/ObjectPredicator.h"
 
 
 

#ifndef SCENE_OBJECT_OBJECTPREDICATOR_H      
#define SCENE_OBJECT_OBJECTPREDICATOR_H

namespace dice {
namespace hfe {
namespace world {

class IObject;

class ObjectPredicator
{
public:
    virtual bool         predicate(IObject* object) = 0;             
    virtual unsigned int getFlags() const = 0;                       
    virtual bool         performCulling(IObject* object) = 0;        
    virtual bool         predicateSurface(int surface);              
protected:
                                               
};

class ObjectFlagPredicator : public ObjectPredicator
{
public:
#ifdef OBJECT_FLAG_PREDICATOR_OUT_OF_LINE
    explicit ObjectFlagPredicator(unsigned int flags);
#else
    explicit ObjectFlagPredicator(unsigned int flags) : m_flags(flags) /* RECON: unverified */ {}
#endif
    virtual bool         predicate(IObject* object);                 
    virtual unsigned int getFlags() const { return m_flags; }
    virtual bool         performCulling(IObject*) { return true; }

    unsigned int m_flags;                                            
};

 
 
 
class IgnorePredicator : public ObjectPredicator
{
public:
    virtual bool predicate(IObject* object);
     
    virtual unsigned int getFlags() const /* RECON: unverified */ { return m_flags; }
    virtual bool performCulling(IObject*) /* RECON: unverified */ { return true; }

    IObject* m_ignoredRoot;        
    unsigned int m_flags;         
    bool m_ignoreSoldiers;        
};

 
 
class ObjectFlagPredicatorEx : public ObjectPredicator
{
public:
     
    ObjectFlagPredicatorEx(unsigned int flags, unsigned int clearFlags);
    virtual bool         predicate(IObject* object);
    virtual unsigned int getFlags() const /* RECON: unverified */ { return m_flags; }
    virtual bool         performCulling(IObject*) /* RECON: unverified */ { return true; }

    unsigned int m_flags;                                            
    unsigned int m_clearFlags;                                       
};

class ObjectIgnorePredicator : public ObjectFlagPredicator
{
public:
     
    ObjectIgnorePredicator(unsigned int flags, IObject* ignored);
    virtual bool predicate(IObject* object);

    IObject* m_ignored;                                              
};

class PCOIgnorePredicator : public IgnorePredicator
{
public:
    virtual bool predicate(IObject* object);
};

class RootObjectIgnorePredicator : public ObjectFlagPredicator
{
public:
    RootObjectIgnorePredicator(unsigned int flags, IObject* object);    
    virtual bool predicate(IObject* object);

    IObject* m_root;                                                 
};

class ObjectInterfacePredicator : public ObjectFlagPredicator
{
public:
     
    ObjectInterfacePredicator(unsigned int flags, unsigned int iid); // [CHOSEN, not recovered] separate declaration for observed constructor call
    virtual bool predicate(IObject* object);

    unsigned int _unused08;                                          
    unsigned int m_iid;                                              
};

#ifndef OBJECT_INTERFACE_PREDICATOR_DEFER_INLINE // [CHOSEN, not recovered] preserve inlining for existing callers
inline ObjectInterfacePredicator::ObjectInterfacePredicator(unsigned int flags, unsigned int iid) // [CHOSEN, not recovered] definition moved outside class
    : ObjectFlagPredicator(flags), m_iid(iid) /* RECON: unverified */ {} // [CHOSEN, not recovered] existing constructor body retained
#endif // [CHOSEN, not recovered] preserve inlining for existing callers

 
 
 
 
class ObjectIgnoreInterfacePredicator : public ObjectInterfacePredicator
{
public:
    ObjectIgnoreInterfacePredicator(unsigned int flags, unsigned int iid)
        : ObjectInterfacePredicator(flags, iid) /* RECON: unverified */ {}
    virtual bool predicate(IObject* object);
};

 
class PCOPredicator : public ObjectPredicator
{
public:
     
    PCOPredicator() : m_flags(0) /* RECON: unverified */ {}                     
    virtual bool predicate(IObject* object);
     
    virtual unsigned int getFlags() const /* RECON: unverified */ { return m_flags; }
    virtual bool performCulling(IObject*) /* RECON: unverified */ { return true; }
    unsigned int m_flags;  
};

 
 
 
class AbilityPredicator : public ObjectIgnorePredicator
{
public:
    AbilityPredicator(unsigned int flags, IObject* ignored, unsigned int abilityMaterial,
                      bool allowParachute)
        : ObjectIgnorePredicator(flags, ignored)
        , m_abilityMaterial(abilityMaterial)
        , m_allowParachute(allowParachute) /* RECON: unverified */ {}
    virtual bool predicate(IObject* object);

    unsigned int m_abilityMaterial;                                  
    bool         m_allowParachute;                                   
};

 
 
class ProjectileVsTargetPredicator : public ObjectPredicator
{
public:
    ProjectileVsTargetPredicator(unsigned int flags, unsigned int rootExcludeFlags,
                                 IObject* excluded, IObject* excluded2)
        : m_flags(flags), m_rootExcludeFlags(rootExcludeFlags),
          m_excluded(excluded), m_excluded2(excluded2) /* RECON: unverified */ {}
    virtual bool         predicate(IObject* object);
    virtual unsigned int getFlags() const;
    virtual bool         performCulling(IObject* object);            
    virtual bool         predicateSurface(int surface);

    unsigned int m_flags;                                            
    unsigned int m_rootExcludeFlags;                                 
    IObject*     m_excluded;                                         
    IObject*     m_excluded2;                                        
};

}  
}  
}  

#endif  
