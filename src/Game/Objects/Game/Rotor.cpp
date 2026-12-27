/* RECON: partial 33:2755 */ #line 1 "Game/Objects/Game/Rotor.cpp"
 
#include <iostream>
#include "Rotor.h"
#include "../../../Physics/MomentArithmetic.h"
#include "../GeometryPartAccess.h"    

#include <string>

#include "EngineBase.h"                                       
#include "../../../Math/Mat4.h"                               
#include "../../../Math/Vec3.h"                               
#include "../../../Scene/Object/ObjectUtil.h"                 
#include "../ObjectLayoutAccess.h"                           
#include "../TemplateLeaves.h"                                

namespace dice {
namespace hfe {
namespace world {

namespace {
 
 
#if defined(_MSC_VER)
#define BF2_ROTOR_GEOM_CALL __thiscall
const unsigned int setGeomSlot = 0x6C, getGeomCountSlot = 0x74;
template<class F> F geometrySlot(void* geometry, unsigned int offset)
/* RECON: unverified */ {
    return reinterpret_cast<F>((*static_cast<void***>(geometry))[offset / 4]);
}
void setGeometryGeom(void* geometry, int geom)
/* RECON: unverified */ {
    typedef void (BF2_ROTOR_GEOM_CALL* F)(void*, int);
    geometrySlot<F>(geometry, setGeomSlot)(geometry, geom);
}
int getGeometryGeomCount(void* geometry)
/* RECON: unverified */ {
    typedef int (BF2_ROTOR_GEOM_CALL* F)(void*);
    return geometrySlot<F>(geometry, getGeomCountSlot)(geometry);
}
#undef BF2_ROTOR_GEOM_CALL
#else
 
void setGeometryGeom(void* geometry, int geom) /* RECON: unverified */ { geometry_part::setSubgeom(geometry, geom); }
int getGeometryGeomCount(void* geometry) /* RECON: unverified */ { return geometry_part::getSubgeomCount(geometry); }
#endif
}

 
 
Rotor::Rotor(const RotorTemplate* objectTemplate)
    : Bundle(objectTemplate)
/* RECON: different 33:48656 33:55022 */ {
    m_geomState = -1;                                                                 
    m_spinDownTimer = 3.0f;                                                           
    m_spinDownSpeed = 0.0f;                                                           
    m_rotation.x = 0.0f;                                                              
    m_needsEngine = true;                                                             
    m_engine = 0;                                                                     
    m_rotation.y = 0.0f;                                                              
    m_rotation.z = 0.0f;                                                              
    updateFlags(0x1802u, 0u);
}
static int stub_6(int*) /* RECON: stub 33:55022 */ { int a[40]; stub_6(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_6(a); } return x+y+z; }
Rotor::~Rotor() {}                                                                    

 
void Rotor::disableCachedObject()
{
    SimpleObject::disableCachedObject();
}

void Rotor::enableCachedObject()
/* RECON: different 33:32442 */ {
    Bundle::enableCachedObject();
    Vec3& rotation = m_rotation;
    rotation.x = 0.0f;
    rotation.y = 0.0f;
    rotation.z = 0.0f;
    m_geomState = -1;
    m_spinDownTimer = 3.0f;
    m_spinDownSpeed = 0.0f;
}

 
IObject* Rotor::getEngine()
{
    if (!m_engine)
    {
        const RotorTemplate* t = static_cast<const RotorTemplate*>(m_template);
        m_engine = findEngine(getRootParent(this), t->m_engineName);                  
    }
    return m_engine;
}

 
void Rotor::handleUpdate(float, unsigned int)
{
    if (m_needsEngine)
    {
        m_engine = getEngine();
        m_needsEngine = false;
    }
    updateFlags(0u, 0x800u);
}

 
 
void clipRotation(Vec3& rotation, int axis)
{
     
     
    float* const component = reinterpret_cast<float*>(&rotation) + axis;
    if (*component > 180.0f)
        *component -= 360.0f;
    if (*component < -180.0f)
        *component += 360.0f;
}

 
 
void Rotor::SetActiveLod(ObjectLodType lod)
/* RECON: different 33:44766 */ {
    void* geometry = m_geometry;                                                      
    if (!geometry)
        return;
    if (static_cast<int>(lod) == 1)
    {
        if (getGeometryGeomCount(geometry) <= 2)
        {
            updateFlags(1u, 0u);
            return;
        }
        setGeometryGeom(geometry, 2);
    }
    else
    {
        if (getGeometryGeomCount(geometry) <= 2)
        {
            updateFlags(0u, 1u);
            return;
        }
        setGeometryGeom(geometry, 0);
    }
}

 
 
 
void Rotor::handleVisualUpdate(float deltaTime, float distance)
/* RECON: different 33:15506 */ {
     
     
    EngineBase* const engine = static_cast<EngineBase*>(m_engine);                    
    if (engine)
    {
        const RotorTemplate* const t = static_cast<const RotorTemplate*>(m_template);

        if (deltaTime > 0.0f)
        {
            const float frameScale = deltaTime * 30.0f;                               

            Vec3 rate = engine->getCurrentRotation();                                 
            if (engine->m_engineRunning)                                              
            {
                m_spinDownTimer = 3.0f;
                m_spinDownSpeed = rate.z;
            }
#if DEDICATED && !defined(_MSC_VER)
            else if (!(m_spinDownTimer > 0.0f))
#else
            else if (m_spinDownTimer <= 0.0f)
#endif
            {
                rate = Vec3::getZero();
            }
            else
            {
#if DEDICATED && !defined(_MSC_VER)
                 
                
                rate.z=moment_arithmetic::rotorCoast(m_spinDownTimer,deltaTime,m_spinDownSpeed);
#else
                m_spinDownTimer -= deltaTime;
                rate.z = m_spinDownTimer / 3.0f * m_spinDownSpeed;
#endif
            }

            float speedMod;
            if (m_geomState == 0)
            {
#if DEDICATED && !defined(_MSC_VER)
                if ((((engine->m_input))>=((((t->m_changeLodAt))+((t->m_tolerance))))))
#else
                if (t->m_changeLodAt + t->m_tolerance <= engine->m_input)             
#endif
                {
                    void* geometry = m_geometry;                                      
                    m_geomState = 1;
                    if (geometry)
                        setGeometryGeom(geometry, 1);
                }
                speedMod = t->m_rotationSpeedMod;                                     
            }
            else if (m_geomState == 1)
            {
#if DEDICATED && !defined(_MSC_VER)
                if ((((((t->m_changeLodAt))-((t->m_tolerance))))>=((engine->m_input))))
#else
                if (t->m_changeLodAt - t->m_tolerance >= engine->m_input)
#endif
                {
                    void* geometry = m_geometry;
                    m_geomState = 0;
                    if (geometry)
                        setGeometryGeom(geometry, 0);
                }
                speedMod = t->m_rotationSpeedModBlur;                                 
            }
            else
            {
                void* geometry = m_geometry;
                m_geomState = 0;
                if (geometry)
                    setGeometryGeom(geometry, 0);
                speedMod = t->m_rotationSpeedMod;
            }

#if DEDICATED && !defined(_MSC_VER)
             
            
            float& angle=reinterpret_cast<float*>(&m_rotation)[t->m_rotationAxle];
            angle=moment_arithmetic::rotorStep(angle,speedMod,rate.z,frameScale);
#else
            reinterpret_cast<float*>(&m_rotation)[t->m_rotationAxle] +=
                speedMod * rate.z * frameScale;
#endif
            clipRotation(m_rotation, t->m_rotationAxle);
        }

         
         
         
         
         
         
        Mat4 spin = Mat4::getIdentity();
        setRotationZXY(spin, -m_rotation.z, -m_rotation.y, -m_rotation.x);
        Mat4 transform = Mat4::getIdentity();
         
         
         
        transform.mult(spin, *getBundleTransformation());                             
        setRelativeTransformation(transform);                                         
    }
    SimpleObject::handleVisualUpdate(deltaTime, distance);
}

}  
}  
}  
