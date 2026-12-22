/* RECON: partial */ #line 1 "Physics/HeightmapEditable.h"
 
 
 
 

#ifndef PHYSICS_HEIGHTMAPEDITABLE_H
#define PHYSICS_HEIGHTMAPEDITABLE_H

#include <string>

#include "../Core/IBase.h"
#include "../IO/Console/IConsoleSaveable.h"
#include "Heightmap.h"

namespace dice {
namespace hfe {
namespace io {
class IStream;
}
namespace world {

 
class IHeightmapEditable : public IBase
{
public:
    virtual ~IHeightmapEditable() /* RECON: unverified */ {}

    virtual bool  createHeightData(int height)                            = 0;
    virtual bool  createMaterialData(int material)                        = 0;
    virtual void  setHeightRaw(int x, int z, unsigned short height)       = 0;
    virtual void* getHeightData()                                         = 0;
    virtual void  setHeightData(void* data)                               = 0;
    virtual void  setHeightInWorldCoords(float x, float z, float height)  = 0;
    virtual void  setWorldScaledHeightInWorldCoords(float x, float z, float height, int flags) = 0;
    virtual void  setHeightInLocalCoords(float x, float z, float height, int flags)            = 0;
    virtual bool  getModified() const                                     = 0;
    virtual void  setModified(bool modified)                              = 0;
};

 
 
 
class HeightmapEditable : public Heightmap, public IHeightmapEditable, public io::IConsoleSaveable
{
public:
    HeightmapEditable();
    virtual ~HeightmapEditable();

    static IBase* create(unsigned int iid, IBase* outer);

     
    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int iid) const;

     
    virtual bool  loadHeightData(const std::string& name);
    virtual bool  saveHeightData(const std::string& name) const;
    virtual bool  getModified() const;
    virtual void  setModified(bool modified);
    virtual bool  saveMaterialData(const std::string& name) const;
    virtual int   getHeightFromGrid(int x, int z) const;

     
    virtual bool  createHeightData(int height);
    virtual bool  createMaterialData(int material);
    virtual void  setHeightRaw(int x, int z, unsigned short height);
    virtual void* getHeightData();
    virtual void  setHeightData(void* data);
    virtual void  setHeightInWorldCoords(float x, float z, float height);
    virtual void  setWorldScaledHeightInWorldCoords(float x, float z, float height, int flags);

    virtual void  setHeightInLocalCoords(float x, float z, float height, int flags);


     
    virtual bool  makeScript(io::IStream* stream);

     
    void addHeight(int x, int z, int delta, int flags);
    void setHeight(int x, int z, unsigned short height, int flags);
    void updateQuadtreeAt(int x, int z, unsigned short height);

private:
      unsigned char* m_editBuffer;
      bool           m_modified;
};

}  
}  
}  

#endif  
