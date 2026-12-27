/* RECON: partial 33:3874 */ #line 1 "Core/DebugCounterManager.cpp"
 
 
 
 
#include <iostream>
#include "DebugCounterManager.h"

#include "ClassManager.h"        
#include "Debug.h"               
#include "EventManager.h"        
#include "Ids.h"                 
                                 
                                 
#include "StringUtil.h"          

#include <cmath>                 

namespace dice {
namespace hfe {

 
extern ClassManager* classManager;

 
std::vector<IDebugCounter*> DebugCounterManager::m_counterVec;
int DebugCounterManager::m_physicsUpdates = 0;

namespace {

 
 
std::vector<std::string> s_textLines;

 
 
int s_updateCount = 0;

 
 
int s_drawResetLimit = 0;

 
 
#if defined(_MSC_VER)
#  define BF2_VCALL __thiscall      
#else
#  define BF2_VCALL                 
#endif

template <class Fn>
inline Fn vslot(void* object, unsigned int byteOffset)
/* RECON: unverified */ {
    return ((Fn)((*reinterpret_cast<void***>(object))[byteOffset / 4]));
}

typedef void        (BF2_VCALL* VFn_v)(void*);
typedef const char* (BF2_VCALL* VFn_name)(void*);
typedef void        (BF2_VCALL* VFn_format)(void*, char*);
typedef float       (BF2_VCALL* VFn_sample)(void*, int);
typedef int         (BF2_VCALL* VFn_count)(void*);
typedef void        (BF2_VCALL* VFn_rect)(void*, const float*);
typedef void        (BF2_VCALL* VFn_range)(void*, float, float);
typedef void        (BF2_VCALL* VFn_int)(void*, int);
typedef void        (BF2_VCALL* VFn_float)(void*, float);
typedef void        (BF2_VCALL* VFn_rgb)(void*, int, int, int);
typedef void*       (BF2_VCALL* VFn_make)(void*);
typedef void        (BF2_VCALL* VFn_ptr)(void*, void*);
typedef void        (BF2_VCALL* VFn_text)(void*, int, int, std::vector<std::string>*, int, int, int);

class IDebugGraphRenderer
{
public:
    virtual void slot0() = 0;
    virtual void slot1() = 0;
    virtual void slot2() = 0;
    virtual void slot3() = 0;
    virtual void addGraph(void* graph) = 0;
    virtual void removeGraph(void* graph) = 0;
};

class IDebugCounterCalls
{
public:
    virtual const char* getName() = 0;
    virtual void reset() = 0;
    virtual void resetAverage() = 0;
    virtual void slot3() = 0;
    virtual void format(char* buffer) = 0;
    virtual float getValue(int index) = 0;
    virtual int getCount() = 0;
};

inline IDebugCounterCalls* counterCalls(IDebugCounter* counter)
/* RECON: unverified */ {
    return reinterpret_cast<IDebugCounterCalls*>(counter);
}

class IDebugGraph
{
public:
    virtual void slot0() = 0;
    virtual void slot1() = 0;
    virtual void slot2() = 0;
    virtual void slot3() = 0;
    virtual void slot4() = 0;
    virtual void slot5() = 0;
    virtual void slot6() = 0;
    virtual void setRange(float min, float max) = 0;
    virtual void slot8() = 0;
    virtual void slot9() = 0;
    virtual void slot10() = 0;
    virtual void slot11() = 0;
    virtual void slot12() = 0;
    virtual void slot13() = 0;
    virtual void slot14() = 0;
    virtual void slot15() = 0;
    virtual void slot16() = 0;
    virtual void setColor(int r, int g, int b) = 0;
};

}  

 
static int stub_2(int*) /* RECON: stub */ { int a[40]; a[0] = 0; stub_2(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_2(a); } return x+y+z; }  
DebugCounterManager::DebugCounterManager()
  : m_refCount(1),
    m_enabled(false),
    m_color(0),
    m_posX(0),
    m_posY(0),
    m_ySpacing(0),
    m_graphCounterName(""),       
    m_graph(0),
    m_graphRenderer(0),
    m_graphFunction("0"),         
    m_graphYOffset(0),
    m_graphPosX(0),
    m_graphPosY(0),
    m_graphWidth(400),            
    m_graphHeight(200),           
    m_graphMin(-100),
    m_graphMax(100),
    m_textBuffer(0)               
/* RECON: different 33:67214 */ {
     
    eventManager->registerEvent(ECCore, 5, "ECCoreCEDrawDebugCounters");

     
    if (!eventManager->registerEventHandler(ECCore, this, 0))
    {
         
        Debug(DEBUGTYPE_6, "Core/DebugCounterManager.cpp", 45)
            << "Failed to register DebugCounterManager as event handler for ECCore.";
    }

     
     
    m_textBuffer = new char[1024];
}

 
DebugCounterManager::~DebugCounterManager()
{
     
    eventManager->unregisterEvent(ECCore, 5);
    eventManager->unregisterEventHandler(ECCore, this);

     
    if (m_graph)
        static_cast<IDebugGraphRenderer*>(m_graphRenderer)->removeGraph(m_graph);

     
    delete m_textBuffer;

    const int n = static_cast<int>(m_counterVec.size());
    for (int i = 0; i < n; ++i)
    {
         
         
        if (m_counterVec[i])
            ::operator delete(m_counterVec[i]);
    }

     
     
}

 
 
IDebugCounter* DebugCounterManager::add(IDebugCounter* counter)
/* RECON: different 33:40857 */ {
    const int n = static_cast<int>(m_counterVec.size());

    for (int i = 0; i < n; ++i)
    {
        if (m_counterVec[i])
        {
             
            const char* existingName = counterCalls(m_counterVec[i])->getName();
            const char* addedName    = counterCalls(counter)->getName();

            if (compareIgnoreCase(addedName, existingName) == 0)
            {
                ::operator delete(counter);
                return m_counterVec[i];
            }
        }
    }

     
    for (int i = 0; i < n; ++i)
    {
        if (!m_counterVec[i])
        {
            m_counterVec[i] = counter;
            return counter;
        }
    }

    m_counterVec.push_back(counter);
    return counter;
}

 
static int stub_5(int*) /* RECON: stub 33:40857 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; a[3] = 0; stub_5(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_5(a); } return x+y+z; }  
bool DebugCounterManager::remove(const char* name)
{
    const int n = static_cast<int>(m_counterVec.size());

    for (int i = 0; i < n; ++i)
    {
        if (m_counterVec[i])
        {
            const char* counterName = counterCalls(m_counterVec[i])->getName();
            if (compareIgnoreCase(name, counterName))           
            {
                ::operator delete(m_counterVec[i]);
                m_counterVec[i] = 0;
                return true;
            }
        }
    }
    return false;
}

 
IDebugCounter* DebugCounterManager::get(int index)
/* RECON: different 33:13292 */ {
    return m_counterVec[index];
}

 
void DebugCounterManager::reset()
{
    m_physicsUpdates = 0;

    const int n = static_cast<int>(m_counterVec.size());
    for (int i = 0; i < n; ++i)
    {
        if (m_counterVec[i])
        {
            counterCalls(m_counterVec[i])->reset();
            counterCalls(m_counterVec[i])->resetAverage();
        }
    }
}

 
 
void DebugCounterManager::draw()
/* RECON: different 33:34859 */ {
    if (!m_enabled)
        return;

     
    IBase* writer = classManager->getSingleton(std::string("DebugTextWriterFixed"));
    if (writer)
    {
        const int n = static_cast<int>(m_counterVec.size());

         
        s_textLines.reserve(n);

         
        s_textLines.push_back(formatString("%-30s %10s %10s", "Tag", "This frame", "Average"));

        for (int i = 0; i < n; ++i)
        {
            IDebugCounter* c = m_counterVec[i];
            if (c)
            {
                vslot<VFn_v>(c, 0x0C)(c);                                    
                vslot<VFn_format>(c, 0x10)(c, m_textBuffer);                 
                s_textLines.push_back(std::string(m_textBuffer));
            }
        }

        vslot<VFn_int>(writer, 0x20)(writer, m_color);
        vslot<VFn_text>(writer, 0x28)(writer, m_posX, m_posY,
                                      &s_textLines, m_ySpacing, 0, 0);

         
         
        s_textLines.resize(0);
    }

     
    if (m_graphCounterName.compare("") != 0)
    {
        if (m_graphRenderer)
        {
            if (m_graph)
            {
                 
                vslot<VFn_float>(m_graph, 0x40)(m_graph, getValueFromFunction());

                 
                 
                 
                const int offset = (m_ySpacing + 12)
                                 * (static_cast<int>(m_counterVec.size()) + 1);
                if (offset != m_graphYOffset)
                {
                    m_graphYOffset = offset;
                    const float rect[4] = { static_cast<float>(m_graphPosX),
                                            static_cast<float>(m_graphPosY + offset),
                                            static_cast<float>(m_graphWidth),
                                            static_cast<float>(m_graphHeight) };
                    vslot<VFn_rect>(m_graph, 0x10)(m_graph, rect);
                }
            }
        }
    }

     
     
    if (s_updateCount > s_drawResetLimit)
    {
        const int n = static_cast<int>(m_counterVec.size());
        for (int i = 0; i < n; ++i)
        {
            IDebugCounter* c = m_counterVec[i];
            if (c)
                vslot<VFn_v>(c, 0x04)(c);
        }
    }
}

 
 
void DebugCounterManager::setColor(const Vec3& color)
{
    m_color = (static_cast<unsigned int>(color.x) << 16)
            + (static_cast<unsigned int>(color.y) << 8)
            +  static_cast<unsigned int>(color.z);

    if (m_graph)
    {
        const int c = m_color - 0x1000000;
        static_cast<IDebugGraph*>(m_graph)->setColor(c, c, c);
    }
}

 
 
void DebugCounterManager::handleEvent(EventCategory category, unsigned int id,
                                      EventNode*  , void*  )
{
    if (category == ECCore && id == 5)
        draw();                                                  
}

 
 
void DebugCounterManager::graphEnable(const std::string& counterName)
/* RECON: different 33:57869 */ {
    m_graphCounterName = counterName;

    if (!m_graph)
    {
        IBase* renderer = classManager->getSingleton(std::string("DebugRenderer"));
        if (renderer)
            m_graph = vslot<VFn_make>(renderer, 0x20)(renderer);
    }

    if (!m_graph)
    {
        m_graphCounterName = "";                                 
        return;
    }

    const float rect[4] = { static_cast<float>(m_graphPosX),
                            static_cast<float>(m_graphPosY),
                            static_cast<float>(m_graphWidth),
                            static_cast<float>(m_graphHeight) };
    vslot<VFn_rect>(m_graph, 0x10)(m_graph, rect);

    vslot<VFn_int>(m_graph, 0x3C)(m_graph, m_graphWidth);        
    vslot<VFn_float>(m_graph, 0x40)(m_graph, 0.0f);              
    vslot<VFn_v>(m_graph, 0x50)(m_graph);

    vslot<VFn_range>(m_graph, 0x1C)(m_graph, static_cast<float>(m_graphMin),
                                             static_cast<float>(m_graphMax));

    const int c = m_color - 0x1000000;
    vslot<VFn_rgb>(m_graph, 0x44)(m_graph, c, c, c);
    vslot<VFn_int>(m_graph, 0x40)(m_graph, 0);

    if (!m_graphRenderer)
        m_graphRenderer = classManager->getSingleton(std::string("DebugLineGraphRenderer"));

    if (m_graphRenderer)
        vslot<VFn_ptr>(m_graphRenderer, 0x10)(m_graphRenderer, m_graph);
}


 
 
 
void DebugCounterManager::graphDisable()
{
    m_graphCounterName = "";

    if (m_graph)
        static_cast<IDebugGraphRenderer*>(m_graphRenderer)->removeGraph(m_graph);
}

 
void DebugCounterManager::graphPos(int x, int y)
/* RECON: different 33:33430 */ {
    m_graphPosX = x;
    m_graphPosY = y;

    if (m_graph)
    {
        float rect[4];
        rect[0] = static_cast<float>(x);
        rect[1] = static_cast<float>(y);
        rect[2] = static_cast<float>(m_graphWidth);
        rect[3] = static_cast<float>(m_graphHeight);
        vslot<VFn_rect>(m_graph, 0x10)(m_graph, rect);
    }
}

 
void DebugCounterManager::graphSize(int width, int height)
/* RECON: different 33:28638 */ {
    m_graphWidth  = width;
    m_graphHeight = height;

    if (m_graph)
    {
        float rect[4];
        rect[0] = static_cast<float>(m_graphPosX);
        rect[1] = static_cast<float>(m_graphPosY);
        rect[2] = static_cast<float>(width);
        rect[3] = static_cast<float>(height);
        vslot<VFn_rect>(m_graph, 0x10)(m_graph, rect);
    }
}


 
 
void DebugCounterManager::graphMinMax(int min, int max)
{
    m_graphMin = min;
    m_graphMax = max;

    if (m_graph)
        static_cast<IDebugGraph*>(m_graph)->setRange(static_cast<float>(m_graphMin),
                                                     static_cast<float>(max));
}


 
 
IDebugCounter* DebugCounterManager::getCounterByName(const char* name)
/* RECON: different 33:22836 */ {
    const int n = static_cast<int>(m_counterVec.size());

    for (int i = 0; i < n; ++i)
    {
        IDebugCounter* c = m_counterVec[i];
        if (c)
        {
            const char* counterName = counterCalls(c)->getName();
            if (compareIgnoreCase(name, counterName))            
                return m_counterVec[i];
        }
    }
    return 0;
}

 
 
 
float DebugCounterManager::getValueFromFunction()
{
    IDebugCounter* counter = getCounterByName(m_graphCounterName.c_str());
    if (!counter)
        return 0.0f;

    if (compareIgnoreCase(m_graphFunction.c_str(), "magnitude"))      
    {
        float sumOfSquares = 0.0f;
        const int count = counterCalls(counter)->getCount();
        for (int i = 0; i < count; ++i)
        {
            const float v = counterCalls(counter)->getValue(i);
            sumOfSquares = v * v + sumOfSquares;
        }
         
        return sqrtf(sumOfSquares);
    }

     
     
    float value = 0.0f;
    const char c = *m_graphFunction.c_str();
    if (c >= '0' && c <= '9')
    {
        const int index = c - '0';
        value += counterCalls(counter)->getValue(index);
    }
    return value;
}

 

 
void DebugCounterManager::addRef()
{
    ++m_refCount;
}


int DebugCounterManager::getRef()
{
    return m_refCount;
}


 
int DebugCounterManager::release()
{
    int count = m_refCount; --count; m_refCount = count;
    if (count == 0 && this)
        delete this;
    return count;
}

 
 
 
void* DebugCounterManager::queryInterface(unsigned int iid) const
{
    if (iid == IID_IBase)
        return const_cast<DebugCounterManager*>(this);
    if (iid == IID_IDebugCounterManager)
        return const_cast<DebugCounterManager*>(this);
    return 0;
}

 
void DebugCounterManager::update()
{
    ++m_physicsUpdates;
}

 
void DebugCounterManager::enable(bool on)
{
    m_enabled = on;
}


void DebugCounterManager::setPosition(int x, int y)
{
    m_posX = x;
    m_posY = y;
}


void DebugCounterManager::setYSpacing(int spacing)
{
    m_ySpacing = spacing;
}

 
void DebugCounterManager::setGraphFunction(const std::string& fn)
{
    m_graphFunction = fn;
}

 
 
const std::string& DebugCounterManager::getGraphFunction() const
{
    return m_graphFunction;
}

 
static int stub_28(int*) /* RECON: stub */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; a[3] = 0; a[4] = 0; stub_28(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_28(a); } return x+y+z; }  
IBase* DebugCounterManager::create(unsigned int iid, IBase* outer)
{
    if (outer)
        return 0;

    DebugCounterManager* instance = new DebugCounterManager();

     
     
    IBase* result = static_cast<IBase*>(instance->queryInterface(iid));
    if (!result)
        instance->release();

    return result;
}

}  
}  

 
 
