/* RECON: partial 33:2780 */ #line 1 "Game/Objects/Game/Wing.cpp"
 
#include <iostream>
#include "Wing.h"

#include "../../../Math/Mat4.h"                          
#include "../../../Physics/PhysicsWing.h"               
#include "../../../Physics/WingArithmetic.h"

#include "../../../Core/Debug.h"
#include "../../../Core/Ids.h"
#include "../ObjectLayoutAccess.h"                           
#include "../RotationalBundleLeaves.h"                         

namespace dice {
namespace hfe {
namespace world {

 
Wing::Wing(const WingTemplate* objectTemplate)
    : RotationalBundle(objectTemplate)
    , m_template(objectTemplate)                                                      
    , m_liftRegulator(0.0f)                                                                   
{
}

Wing::~Wing() /* RECON: unverified */ {}                                                                      

 
 
 
void Wing::init()
/* RECON: different 33:34804 */ {
    RotationalBundle::init();
    void* pco = 0;
    for (IObject* walk = getRootParent(this); walk; walk = walk->getParent())
    {
        pco = walk->queryInterface(IID_IPlayerControlObject);
        if (pco)
            break;
    }
    if (pco)
    {
        m_rotatesContinuously = true;                                                 
        updateFlags(0u, 0x800u);
    }
}

 
void Wing::handleMessage(TemplateMessage message, IPlayer* player, bool flag)
/* RECON: different 33:56637 */ {
    if (object_detail::LayoutAccess::physicsNode(this))                               
    {
        if (static_cast<int>(message) == 4)
            updateFlags(0x800u, 0u);
        RotationalBundle::handleMessage(message, player, flag);
        return;
    }
    Debug(DEBUGTYPE_6, "Game/Objects/Vehicle/Wing.cpp", 131) << "no physicsNodeComp!";
}


 
 
void Wing::handleUpdate(float deltaTime, unsigned int)
/* RECON: different 33:67638 */ {
    const WingTemplate* wingTemplate = m_template;

    PhysicsWing* node =
        static_cast<PhysicsWing*>(object_detail::LayoutAccess::physicsNode(this));    
    if (!node)
    {
        Debug(DEBUGTYPE_6, "Game/Objects/Vehicle/Wing.cpp", 73) << "No physicsNodeComp!";
        return;
    }

    getRootParent(this);                              

    if (wingTemplate->m_liftRegulated)                
        m_rotationInput.y = m_liftRegulator;                 

    calculateAndClipAngle(wingTemplate, 1, deltaTime);    

    Mat4 rotation;
    Mat4 combined;

     
#if DEDICATED && !defined(_MSC_VER)
     
    
    const float deflection=wing_arithmetic::flapDeflection(m_currentRotation.y,wingTemplate->m_flapLift,
        wingTemplate->m_wingLift,wingTemplate->m_pitchOffset);
#else
    float deflection = m_currentRotation.y * wingTemplate->m_flapLift
                     / (wingTemplate->m_flapLift + wingTemplate->m_wingLift)
                     - wingTemplate->m_pitchOffset;
    if (deflection < -360.0f)     deflection = -360.0f;
    else if (deflection > 360.0f) deflection =  360.0f;
#endif

    rotation = Mat4::getIdentity();
    {
        Mat4 pitch = Mat4::getIdentity();
        setRotateXDeg(pitch, deflection);
        const Mat4 previous = rotation;
        rotation.rotMult(previous, pitch);
    }
    combined.mult(rotation, *getBundleTransformation());
    setRelativeTransformation(combined);              

     
    const Mat4& absolute = getAbsoluteTransformation();    
    for (int i = 0; i < 12; ++i)
        node->m_matrix.m[i] = absolute.m[i];
    node->m_matrix.m[12] = 0.0f;                      
    node->m_matrix.m[13] = 0.0f;
    node->m_matrix.m[14] = 0.0f;
    node->m_matrix.m[15] = absolute.m[15];

     
    float angle = m_currentRotation.y;
    if (angle < -360.0f)     angle = -360.0f;
    else if (angle > 360.0f) angle =  360.0f;

    rotation = Mat4::getIdentity();
    {
        Mat4 pitch = Mat4::getIdentity();
        setRotateXDeg(pitch, angle);
        const Mat4 previous = rotation;
        rotation.rotMult(previous, pitch);
    }
    combined.mult(rotation, *getBundleTransformation());
    setRelativeTransformation(combined);
}

 
static inline void clearWingMatrix(float* row)
/* RECON: unverified */ {
    for (int i = 3; i != -1; --i)
    {
        row[0] = 0.0f;
        row[1] = 0.0f;
        row[2] = 0.0f;
        row[3] = 0.0f;
        row += 4;
    }
}

static inline void initWingMatrix(Mat4& matrix)
/* RECON: unverified */ {
    clearWingMatrix(matrix.m);
    matrix.m[0] = matrix.m[5] = matrix.m[10] = matrix.m[15] = 1.0f;
}

LiveScalar Wing::calculateNeutralLift(const Vec3& airflow, float pitchDegrees, float scale)
/* RECON: different 33:61533 */ {
    Mat4 frame;
    Mat4 bundled;
    clearWingMatrix(frame.m);
    frame.m[0] = frame.m[5] = frame.m[10] = frame.m[15] = 1.0f;
    clearWingMatrix(bundled.m);
    bundled.m[0] = bundled.m[5] = bundled.m[10] = bundled.m[15] = 1.0f;

    frame.m[0] = 1.0f;
    frame.m[1] = 0.0f;
    frame.m[2] = 0.0f;
    frame.m[3] = 0.0f;
    frame.m[4] = 0.0f;
    frame.m[5] = 1.0f;
    frame.m[6] = 0.0f;
    frame.m[7] = 0.0f;
    frame.m[8] = 0.0f;
    frame.m[9] = 0.0f;
    frame.m[10] = 1.0f;
    frame.m[11] = 0.0f;
    frame.m[12] = 0.0f;
    frame.m[13] = 0.0f;
    frame.m[14] = 0.0f;
    frame.m[15] = 1.0f;

    float angle = pitchDegrees;
#if DEDICATED && !defined(_MSC_VER)
     
    if (angle < -360.0f) angle=-360.0f;
    else if (angle > 360.0f) angle=360.0f;
#else
    if (!(angle >= -360.0f))    angle = -360.0f;
    else if (angle > 360.0f)    angle = 360.0f;
#endif

    Mat4 pitch;
    clearWingMatrix(pitch.m);
    pitch.m[0] = pitch.m[5] = pitch.m[10] = pitch.m[15] = 1.0f;
    setRotateXDeg(pitch, angle);

    Mat4 before;
    clearWingMatrix(before.m);
    Vec4* destination = reinterpret_cast<Vec4*>(before.m);
    const Vec4* source = reinterpret_cast<const Vec4*>(frame.m);
    destination[0] = source[0];
    destination[1] = source[1];
    destination[2] = source[2];
    destination[3] = source[3];
    frame.rotMult(before, pitch);

    bundled.mult(frame, *getBundleTransformation());
    frame.mult(bundled, getParent()->getAbsoluteTransformation());                

    return calculateLift(airflow,
                         *reinterpret_cast<const Vec3*>(&frame.m[8]),
                         *reinterpret_cast<const Vec3*>(&frame.m[4]), scale);
}

}  
}  
}  
