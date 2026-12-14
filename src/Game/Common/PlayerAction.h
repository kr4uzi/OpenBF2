#ifndef GAME_COMMON_PLAYERACTION_H
#define GAME_COMMON_PLAYERACTION_H

namespace dice {
namespace hfe {

namespace io { class PlayerInput; class BitStream; }

class PlayerAction
{
public:
    PlayerAction(const PlayerAction&);
    PlayerAction() {}

    void set(const io::PlayerInput& input);

    void set(const PlayerAction& other);

    bool get(io::PlayerInput& out) const;
    void print() const;

    void setAxis(const io::PlayerInput& input, int axis);

    void getAxis(io::PlayerInput& out, int axis) const;

    bool readFromStream(io::BitStream* stream);
    bool writeToStream(io::BitStream* stream);

    int            m_inputIndex;
    short          m_axis[6];
    unsigned int   m_buttonMaskLow;
    unsigned int   m_buttonMaskHigh;
    unsigned char  m_flag;
};

}
}

#endif
