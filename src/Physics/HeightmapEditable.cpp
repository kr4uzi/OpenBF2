/* RECON: partial 33:3689 */ #line 1 "Physics/HeightmapEditable.cpp"
 
 
#include <iostream>
#include "HeightmapEditable.h"
#include "../Platform/X87Compat.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <string>

#include "../Core/Debug.h"
#include "../Core/EventManager.h"
#include "../Core/Ids.h"
#include "../Game/IEventListener.h"
#include "../Geom/HeightmapEventNode.h"
#include "../IO/File/FileManager.h"
#include "../IO/File/IFileSystem.h"
#include "../IO/Stream/IStream.h"

namespace dice {
namespace hfe {
namespace world {

 

 
 
HeightmapEditable::HeightmapEditable()
    : m_editBuffer(0)
    , m_modified(false)
{
}

 
 
 
HeightmapEditable::~HeightmapEditable()
{
}

IHeightmapEditable::~IHeightmapEditable()
{
}

 
 
 
IBase* HeightmapEditable::create(unsigned int iid, IBase* outer)
{
    if (outer != 0)
        return 0;

    HeightmapEditable* self = new HeightmapEditable();
    IBase* result = static_cast<IBase*>(self->queryInterface(iid));
    if (!result)
        self->release();
    return result;
}

 

void HeightmapEditable::addRef()
/* RECON: different 33:43501 */ {
    const int refs = m_refCount + 1;
    m_refCount = refs;
}
int  HeightmapEditable::getRef() { return m_refCount; }

 
 
int HeightmapEditable::release()
{
    const int refs = --m_refCount;
    if (refs == 0)
        delete this;
    return refs;
}

 
 
void* HeightmapEditable::queryInterface(unsigned int iid) const
{
    if (iid == IID_IHeightmapEditable)
        return static_cast<IHeightmapEditable*>(const_cast<HeightmapEditable*>(this));
    if (iid == io::IID_IConsoleSaveable)
        return static_cast<io::IConsoleSaveable*>(const_cast<HeightmapEditable*>(this));
    if (iid == IID_IBase)
        return static_cast<IHeightmap*>(const_cast<HeightmapEditable*>(this));
    if (iid == IID_IHeightmap)
        return static_cast<IHeightmap*>(const_cast<HeightmapEditable*>(this));
    return 0;
}

 

 
 
bool HeightmapEditable::loadHeightData(const std::string& name)
{
    Heightmap::loadHeightData(name);

    if (m_editBuffer)
        delete[] m_editBuffer;
    m_editBuffer = new unsigned char[m_sizeX * m_sizeZ * m_bitResolution / 8];
                     
}

 
 
 
 
bool HeightmapEditable::saveHeightData(const std::string& name) const
{
    if (!m_heightData)
        return false;

    std::string fileName(name);
    if (fileName.length() == 0)
        fileName.assign(m_name);

    io::IStream* stream = io::fileManager->open(fileName, (io::IFileSystem::FileMode)0,
                                                (io::IFileSystem::FileAccess)2, 0);
    if (!stream)
        return false;

    const unsigned int bytes = m_sizeX * m_sizeZ * m_bitResolution / 8;
    const unsigned int written = stream->write(m_heightData, bytes);
    stream->release();
    return written == bytes;
}

 
 
 
static int stub_10(int*) /* RECON: stub 33:11194 */ { int a[40]; a[0] = 0; a[1] = 0; stub_10(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_10(a); } return x+y+z; }  
bool HeightmapEditable::saveMaterialData(const std::string& name) const
{
    if (!m_materialData)
        return false;

    io::IStream* stream = io::fileManager->open(name, (io::IFileSystem::FileMode)0,
                                                (io::IFileSystem::FileAccess)2, 0);
    if (!stream)
        return false;

    const int sizeX = m_sizeX;
    const int sizeZ = m_sizeZ;
    const int scale = m_materialScale;
    const int bytes = sizeX * sizeZ * scale;
    const int written = stream->write(m_materialData, bytes);
    stream->release();
    return written == bytes;
}

 
 
 
 
bool HeightmapEditable::createHeightData(int height)
{
    if (m_heightData)
        delete[] static_cast<unsigned char*>(m_heightData);
    if (m_editBuffer)
        delete[] m_editBuffer;

    const unsigned int bytes = m_sizeX * m_sizeZ * m_bitResolution / 8;
    m_heightData = new unsigned char[bytes];
    m_editBuffer = new unsigned char[bytes];
    if (!m_heightData || !m_editBuffer)
        return false;

    height = static_cast<int>(static_cast<float>(height) / m_scale.y);
    for (int i = 0; i < m_sizeX * m_sizeZ; ++i)
    {
        switch (m_bitResolution)
        {
        case 8:
            static_cast<unsigned char*>(m_heightData)[i] = static_cast<unsigned char>(height);
            break;
        case 16:
            static_cast<unsigned short*>(m_heightData)[i] = static_cast<unsigned short>(height);
            break;
        default:
            Debug(DEBUGTYPE_6, "Physics/HeightmapEditable.cpp", 90, "")
                << "Heightmap bit depth of " << m_bitResolution << " is not supported.";
            break;
        }
        m_editBuffer[i] = 0;
    }
    createQuadTree(m_sizeX);
    return true;
}

 
 
bool HeightmapEditable::createMaterialData(int material)
{
    if (m_materialData)
        delete[] m_materialData;

    const unsigned int bytes = m_sizeX * m_sizeZ * m_materialScale;
    m_materialData = new unsigned char[bytes];
    memset(m_materialData, material, bytes);
    return true;
}

 
bool HeightmapEditable::makeScript(io::IStream*)
{
    return false;
}

 

bool  HeightmapEditable::getModified() const          { return m_modified; }
void  HeightmapEditable::setModified(bool modified)    { m_modified = modified; }
void* HeightmapEditable::getHeightData()               { return m_heightData; }

 
 
 
static int stub_17(int*) /* RECON: stub 33:43573 */ { int a[40]; a[0] = 0; a[1] = 0; stub_17(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_17(a); } return x+y+z; }  
void HeightmapEditable::setHeightData(void* data)
{
    if (m_heightData)
        delete[] static_cast<unsigned char*>(m_heightData);

    const unsigned int bytes = m_sizeX * m_sizeZ * m_bitResolution / 8;
    m_heightData = new unsigned char[bytes];
    memcpy(m_heightData, data, bytes);
    createQuadTree(m_sizeX);

    geom::HeightmapEventNode* node = new geom::HeightmapEventNode(100);
    node->setAffectedArea(Vec4(static_cast<float>(1 - m_halfSizeX),
                               static_cast<float>(1 - m_halfSizeZ),
                               static_cast<float>(m_halfSizeX - 1),
                               static_cast<float>(m_halfSizeZ - 1)));
    eventManager->postEvent(ECEditor, node, 0.0f);
}

 
 
static inline int maxValue(int a, int b)
/* RECON: unverified */ {
    return a > b ? a : b;
}

static inline int minValue(int a, int b)
/* RECON: unverified */ {
    return a > b ? b : a;
}

void HeightmapEditable::addHeight(int x, int z, int delta, int flags)
/* RECON: different 33:63727 */ {
    BF_ASSERT(m_heightData);
    int value = getHeightFromGrid(x, z);
    value += delta;
    int ceiling = 0;
    switch (m_bitResolution)
    {
    case 8:
        ceiling = 255;
        break;
    case 16:
        ceiling = 0xFF00;
        break;
    default:
        Debug(DEBUGTYPE_6, "Physics/HeightmapEditable.cpp", 135)
            << "Heightmap bit depth of " << m_bitResolution << " is not supported.";
        break;
    }

    value = maxValue(value, 0);
    value = minValue(value, ceiling);
    setHeight(x, z, static_cast<unsigned short>(value), flags);
    m_modified = true;
}

 
static int stub_21(int*) /* RECON: stub 33:63727 */ { int a[40]; stub_21(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_21(a); } return x+y+z; }  
int HeightmapEditable::getHeightFromGrid(int x, int z) const
{
    BF_ASSERT(m_heightData);
    if (x < -m_halfSizeX || x > m_halfSizeX)
        return 0;
    if (z < -m_halfSizeZ || z > m_halfSizeZ)
        return 0;

    int result = 0;
    switch (m_bitResolution)
    {
    case 8:
        result = static_cast<const unsigned char*>(m_heightData)
            [(z + m_halfSizeZ) * m_sizeX + (x + m_halfSizeX)];
        break;
    case 16:
        result = static_cast<const unsigned short*>(m_heightData)
            [(z + m_halfSizeZ) * m_sizeX + (x + m_halfSizeX)];
        break;
    default:
        Debug(DEBUGTYPE_6, "Physics/HeightmapEditable.cpp", 181)
            << "Heightmap bit depth of " << m_bitResolution << " is not supported.";
        break;
    }
    return result;
}

 

 
 
 
 
void HeightmapEditable::setHeight(int x, int z, unsigned short height, int flags)
/* RECON: different 33:43573 */ {
    const int index = m_halfSizeX + x + m_sizeX * (m_halfSizeZ + z);
    if (m_bitResolution == 8)
    {
        unsigned char* sample = static_cast<unsigned char*>(m_heightData) + index;
        const unsigned char value = static_cast<unsigned char>(height);
        if (((flags & 1) != 0 || value <= *sample) && ((flags & 2) != 0 || value >= *sample))
        {
            *sample = value;
            updateQuadtreeAt(x, z, height);
            m_modified = true;
        }
    }
    else if (m_bitResolution == 16)
    {
        unsigned short* sample = static_cast<unsigned short*>(m_heightData) + index;
        if (((flags & 1) != 0 || height <= *sample) && ((flags & 2) != 0 || height >= *sample))
        {
            *sample = height;
            updateQuadtreeAt(x, z, height);
            m_modified = true;
        }
    }
    else
    {
        Debug(DEBUGTYPE_6, "Physics/HeightmapEditable.cpp", 221, __FUNCTION__)
            << "Heightmap bit depth of " << m_bitResolution << " is not supported.";
        updateQuadtreeAt(x, z, height);
        m_modified = true;
    }
}

 
void HeightmapEditable::setHeightRaw(int x, int z, unsigned short height)
{
    setHeight(x, z, height, 3);
}

 
 
 
 
 
 
 
 
 
void HeightmapEditable::updateQuadtreeAt(int x, int z, unsigned short height)
/* RECON: different 33:57456 */ {
    BF_ASSERT(m_quadTree);
    const int shift = m_bitResolution - 8;
    const unsigned short rounded = static_cast<unsigned short>(height + (1 << shift) - 1);
    const unsigned char value = static_cast<unsigned char>(rounded >> shift);
    for (int level = 0; level < m_quadTreeLevels; ++level)
    {
        const int cellX = (x + m_halfSizeX) / (1 << (m_quadTreeLevels - level));
        const int cellZ = (z + m_halfSizeZ) / (1 << (m_quadTreeLevels - level));
        const int index = cellZ * (1 << level) + cellX;
        if (value > m_quadTree[level][index])
            m_quadTree[level][index] = value;
    }
}

 
 
void HeightmapEditable::setHeightInWorldCoords(float x, float z, float height)
{
    setHeightInLocalCoords(x - static_cast<float>(m_posX), z - static_cast<float>(m_posZ), height, 3);
}

 
 
 
void HeightmapEditable::setWorldScaledHeightInWorldCoords(float x, float z, float height, int flags)
{
    const float gridHeight = height * m_invScale.y;
    setHeightInLocalCoords(x - static_cast<float>(m_posX), z - static_cast<float>(m_posZ),
                           gridHeight, flags);
}

 
 
void HeightmapEditable::setHeightInLocalCoords(float x, float z, float height, int flags)
{
#if DEDICATED && !defined(_MSC_VER)
     
     
    
    const float gx=((float)((((m_invScale.x))*((x))))),gz=((float)((((m_invScale.z))*((z)))));
    const int ix=((int)(::floorf(gx))),iz=((int)(::floorf(gz)));
    const float fx=((float)(fabsf((((gx))-((static_cast<float>(ix)))))));
    const float fz=std::fabs(((float)((((gz))-((static_cast<float>(iz)))))));
    const float rounded=((float)((((height))+((.5f)))));
    const float ceiling=static_cast<float>((1 << getBitResolution()) - 1);
    float value=0;
    if (!(0.0f>rounded)) value=rounded>ceiling?ceiling:rounded;
    if (fx<.01f && fz<.01f) setHeight(ix,iz,static_cast<unsigned short>(value),flags);
    else if (fx>.99f && fz<.01f) setHeight(ix+1,iz,static_cast<unsigned short>(value),flags);
    else if (fx<.01f && fz>.99f) setHeight(ix,iz+1,static_cast<unsigned short>(value),flags);
    else if (fx>.99f && fz>.99f) setHeight(ix+1,iz+1,static_cast<unsigned short>(value),flags);
#else
    const float gx = x * m_invScale.x;
    const float gz = z * m_invScale.z;
    const int ix = static_cast<int>(floorf(gx));
    const int iz = static_cast<int>(floorf(gz));
    const float fx = fabsf(gx - static_cast<float>(ix));
    const float fz = fabsf(gz - static_cast<float>(iz));
    const float ceiling = static_cast<float>((1 << getBitResolution()) - 1);
    const float value = std::max(0.0f, std::min(height + 0.5f, ceiling));
    const unsigned short sample = static_cast<unsigned short>(static_cast<int>(value));

    if (fx < 0.01f && fz < 0.01f)
        setHeight(ix, iz, sample, flags);
    else if (fx > 0.99f && fz < 0.01f)
        setHeight(ix + 1, iz, sample, flags);
    else if (fx < 0.01f && fz > 0.99f)
        setHeight(ix, iz + 1, sample, flags);
    else if (fx > 0.99f && fz > 0.99f)
        setHeight(ix + 1, iz + 1, sample, flags);
#endif
}

}  
}  
}  
