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

 
 
 
void Wing::handleMessage(TemplateMessage message, IPlayer* player, bool flag) // [CHOSEN, not recovered] stands before init for register state
{
    PhysicsWing* node = // [CHOSEN, not recovered] local variable not proven by listing
        static_cast<PhysicsWing*>(object_detail::LayoutAccess::physicsNode(this));
    if (!node)
    {
        Debug(DEBUGTYPE_6, "Game/Objects/Vehicle/Wing.cpp", 131) << "no physicsNodeComp!";
        return;
    }
    if (static_cast<int>(message) == 4)
        updateFlags(0x800u, 0u);
    RotationalBundle::handleMessage(message, player, flag);
}

void Wing::init() // [CHOSEN, not recovered] stands before handleUpdate for register state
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

 
 
 
static inline void clearWingMatrix(float* row) // [CHOSEN, not recovered] invented helper function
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

static inline void initWingMatrix(Mat4& matrix) // [CHOSEN, not recovered] invented helper function
/* RECON: unverified */ {
    clearWingMatrix(matrix.m); // [CHOSEN, not recovered] call of invented helper
    matrix.m[0] = matrix.m[5] = matrix.m[10] = matrix.m[15] = 1.0f;
}

static inline void setWingRow(float* row, float x, float y, float z, float w) // [CHOSEN, not recovered] invented helper function
/* RECON: unverified */ {
    row[0] = x;
    row[1] = y;
    row[2] = z;
    row[3] = w;
}

static inline void copyWingMatrix(Mat4& destination, const Mat4& source) // [CHOSEN, not recovered] invented helper function
/* RECON: unverified */ {
    clearWingMatrix(destination.m); // [CHOSEN, not recovered] call of invented helper
    setWingRow(&destination.m[0], source.m[0], source.m[1], source.m[2], source.m[3]); // [CHOSEN, not recovered] call of invented helper
    setWingRow(&destination.m[4], source.m[4], source.m[5], source.m[6], source.m[7]); // [CHOSEN, not recovered] call of invented helper
    setWingRow(&destination.m[8], source.m[8], source.m[9], source.m[10], source.m[11]); // [CHOSEN, not recovered] call of invented helper
    setWingRow(&destination.m[12], source.m[12], source.m[13], source.m[14], source.m[15]); // [CHOSEN, not recovered] call of invented helper
}

static inline float clampWingAngle(float value, float low, float high) // [CHOSEN, not recovered] invented helper function
/* RECON: unverified */ {
    if (value < low)
        return low;
    if (value > high)
        return high;
    return value;
}

static inline void copyWingPlacement(Mat4& destination, const Mat4& source) // [CHOSEN, not recovered] invented helper function
/* RECON: unverified */ {
    setWingRow(&destination.m[0], source.m[0], source.m[1], source.m[2], source.m[3]); // [CHOSEN, not recovered] call of invented helper
    setWingRow(&destination.m[4], source.m[4], source.m[5], source.m[6], source.m[7]); // [CHOSEN, not recovered] call of invented helper
    setWingRow(&destination.m[8], source.m[8], source.m[9], source.m[10], source.m[11]); // [CHOSEN, not recovered] call of invented helper
    float* const last = &destination.m[12]; // [CHOSEN, not recovered] local pointer name is guessed
    last[3] = source.m[15];
    last[0] = 0.0f;
    last[1] = 0.0f;
    last[2] = 0.0f;
}

void Wing::handleUpdate(float deltaTime, unsigned int)
/* RECON: different 33:67638 */ {
    Mat4 rotation;
    Mat4 combined;
    clearWingMatrix(rotation.m); // [CHOSEN, not recovered] call of invented helper
    rotation.m[0] = rotation.m[5] = rotation.m[10] = rotation.m[15] = 1.0f;
    clearWingMatrix(combined.m); // [CHOSEN, not recovered] call of invented helper
    combined.m[0] = combined.m[5] = combined.m[10] = combined.m[15] = 1.0f;

    const WingTemplate* wingTemplate = static_cast<const WingTemplate*>(getTemplate());
    PhysicsWing* node =
        static_cast<PhysicsWing*>(object_detail::LayoutAccess::physicsNode(this));
    if (!node)
    {
        Debug(DEBUGTYPE_6, "Game/Objects/Vehicle/Wing.cpp", 73).getStream() << "No physicsNodeComp!";
        return;
    }

    getRootParent(this);

    if (wingTemplate->m_liftRegulated)
        m_rotationInput.y = m_liftRegulator;

    calculateAndClipAngle(wingTemplate, 1, deltaTime);

    rotation.m[0] = 1.0f;
    rotation.m[1] = 0.0f;
    rotation.m[2] = 0.0f;
    rotation.m[3] = 0.0f;
    rotation.m[4] = 0.0f;
    rotation.m[5] = 1.0f;
    rotation.m[6] = 0.0f;
    rotation.m[7] = 0.0f;
    rotation.m[8] = 0.0f;
    rotation.m[9] = 0.0f;
    rotation.m[10] = 1.0f;
    rotation.m[11] = 0.0f;
    rotation.m[12] = 0.0f;
    rotation.m[13] = 0.0f;
    rotation.m[14] = 0.0f;
    rotation.m[15] = 1.0f;
    {
        float deflection = m_currentRotation.y * wingTemplate->m_flapLift
                         / (wingTemplate->m_flapLift + wingTemplate->m_wingLift)
                         - wingTemplate->m_pitchOffset;
        deflection = clampWingAngle(deflection, -360.0f, 360.0f); // [CHOSEN, not recovered] call of invented helper

        Mat4 pitch;
        clearWingMatrix(pitch.m); // [CHOSEN, not recovered] call of invented helper
        pitch.m[0] = pitch.m[5] = pitch.m[10] = pitch.m[15] = 1.0f;
        setRotateXDeg(pitch, deflection);

        Mat4 before;
        copyWingMatrix(before, rotation); // [CHOSEN, not recovered] call of invented helper
        rotation.rotMult(before, pitch);
    }
    combined.mult(rotation, *getBundleTransformation());
    setRelativeTransformation(combined);

    copyWingPlacement(node->m_matrix, getAbsoluteTransformation()); // [CHOSEN, not recovered] call of invented helper

    rotation.m[0] = 1.0f;
    rotation.m[1] = 0.0f;
    rotation.m[2] = 0.0f;
    rotation.m[3] = 0.0f;
    rotation.m[4] = 0.0f;
    rotation.m[5] = 1.0f;
    rotation.m[6] = 0.0f;
    rotation.m[7] = 0.0f;
    rotation.m[8] = 0.0f;
    rotation.m[9] = 0.0f;
    rotation.m[10] = 1.0f;
    rotation.m[11] = 0.0f;
    rotation.m[12] = 0.0f;
    rotation.m[13] = 0.0f;
    rotation.m[14] = 0.0f;
    rotation.m[15] = 1.0f;
    {
        float angle = clampWingAngle(m_currentRotation.y, -360.0f, 360.0f); // [CHOSEN, not recovered] call of invented helper

        Mat4 pitch;
        clearWingMatrix(pitch.m); // [CHOSEN, not recovered] call of invented helper
        pitch.m[0] = pitch.m[5] = pitch.m[10] = pitch.m[15] = 1.0f;
        setRotateXDeg(pitch, angle);

        Mat4 before;
        copyWingMatrix(before, rotation); // [CHOSEN, not recovered] call of invented helper
        rotation.rotMult(before, pitch);
    }
    combined.mult(rotation, *getBundleTransformation());
    setRelativeTransformation(combined);
}

LiveScalar Wing::calculateNeutralLift(const Vec3& airflow, float pitchDegrees, float scale)
{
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

    pitchDegrees = clampWingAngle(pitchDegrees, -360.0f, 360.0f);

    Mat4 pitch;
    clearWingMatrix(pitch.m);
    pitch.m[0] = pitch.m[5] = pitch.m[10] = pitch.m[15] = 1.0f;
    setRotateXDeg(pitch, pitchDegrees);

    Mat4 before;
    copyWingMatrix(before, frame);
    frame.rotMult(before, pitch);

    bundled.mult(frame, *getBundleTransformation());
    frame.mult(bundled, getParent()->getAbsoluteTransformation());                

    const Vec3& up = *reinterpret_cast<const Vec3*>(&frame.m[4]);
    const Vec3& forward = *reinterpret_cast<const Vec3*>(&frame.m[8]);
    return calculateLift(airflow, forward, up, scale);
}

}  
}  
}  
