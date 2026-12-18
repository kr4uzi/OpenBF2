#ifndef GAME_OBJECTS_ROTATIONALBUNDLETEMPLATE_H
#define GAME_OBJECTS_ROTATIONALBUNDLETEMPLATE_H

#include "Base/BundleTemplate.h"
#include "../../Math/Vec3.h"
#include "../../IO/Input/PlayerInput.h"

namespace dice {
namespace hfe {
namespace io { class NetworkManager; }
class RotationalBundleNetworkable;
namespace world {

class RotationalBundleTemplate : public BundleTemplate
{
public:

    RotationalBundleTemplate();

    virtual unsigned int getClassID() const;
    virtual ~RotationalBundleTemplate();
    virtual void templateInitialize();

    virtual void* queryImplementation(unsigned int);
    virtual IObject* createObject() const;
    virtual bool makeScript(io::IStream*);

    io::PlayerInputMap getInputToYaw() const   { return m_inputToYaw; }
    io::PlayerInputMap getInputToPitch() const { return m_inputToPitch; }
    io::PlayerInputMap getInputToRoll() const  { return m_inputToRoll; }
    void setInputToYaw(io::PlayerInputMap input);
    void setInputToPitch(io::PlayerInputMap input);
    void setInputToRoll(io::PlayerInputMap input);
    void setAcceleration(const Vec3& acceleration);
    bool getPotentiallyMouseControlled();

    bool getRememberExcessInput() const        { return m_rememberExcessInput; }

    void setRememberExcessInput(bool value)    { m_rememberExcessInput = value; }

    float getLesserYawAtSpeed() const          { return m_lesserYawAtSpeed; }

    void setLesserYawAtSpeed(float value)
    {
        if (value > 0.0f)
        {
            m_lesserYawAtSpeed = value;
            m_lesserYawAtSpeedSet = true;
        }
    }

    friend class ::dice::hfe::io::NetworkManager;
    friend class ::dice::hfe::RotationalBundleNetworkable;

    friend class FloatingBundle;
    friend class RotationalBundle;

public:

      Math::Vec3 m_minRotation;
      Math::Vec3 m_maxRotation;
      Math::Vec3 m_pivotPosition;

      Math::Vec3 m_maxSpeed;
      Math::Vec3 m_maxResetSpeed;
      Math::Vec3 m_acceleration;
      Math::Vec3 m_deAcceleration;
      Math::Vec3 m_continousRotationSpeed;

      io::PlayerInputMap m_inputToYaw;
      io::PlayerInputMap m_inputToPitch;
      io::PlayerInputMap m_inputToRoll;

      bool m_automaticReset;

      bool m_snapToZeroOnNoInput;
      bool m_useDeAcceleration;
      bool m_restoreRotationOnExit;

      bool m_automaticYawStabilization;
      bool m_automaticPitchStabilization;

      bool m_rememberExcessInput;

      bool  m_lesserYawAtSpeedSet;
      float m_lesserYawAtSpeed;

      bool m_startAutoRotateOnEnter;
      bool m_debugAutoRotate;
      char _pad1F6[2];

      Math::Vec2 m_regulateYaw;
      Math::Vec2 m_regulatePitch;
      Math::Vec2 m_regulateRoll;

      bool m_capMaxSpeed;

protected:
      bool _byte211;
      bool _byte212;
      bool _byte213;
};

}
}
}

#endif
