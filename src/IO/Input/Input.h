#ifndef IO_INPUT_H
#define IO_INPUT_H

namespace dice {
namespace hfe {
namespace io {

enum PlayerInputMap
{
    PIYaw = 0,                PIPitch = 1,              PIRoll = 2,               PIThrottle = 3,
    PIMouseLookX = 4,         PIMouseLookY = 5,         PICameraX = 6,            PICameraY = 7,
    PIFire = 8,               PIAction = 9,             PIUse = 10,               PIMouseLook = 11,
    PIAltSprint = 12,         PISprint = 13,            PIWeaponSelect1 = 14,     PIWeaponSelect2 = 15,
    PIWeaponSelect3 = 16,     PIWeaponSelect4 = 17,     PIWeaponSelect5 = 18,     PIWeaponSelect6 = 19,
    PIWeaponSelect7 = 20,     PIWeaponSelect8 = 21,     PIWeaponSelect9 = 22,     PIPositionSelect1 = 23,
    PIPositionSelect2 = 24,   PIPositionSelect3 = 25,   PIPositionSelect4 = 26,   PIPositionSelect5 = 27,
    PIPositionSelect6 = 28,   PIPositionSelect7 = 29,   PIPositionSelect8 = 30,   PIAltFire = 31,
    PIReload = 32,            PISelectFunc = 33,        PIDrop = 34,              PIToggleCameraMode = 35,
    PIToggleCamera = 36,      PILie = 37,               PICrouch = 38,            PICameraMode1 = 39,
    PICameraMode2 = 40,       PICameraMode3 = 41,       PICameraMode4 = 42,       PISelectPrimWeapon = 43,
    PISelectSecWeapon = 44,   PIToggleWeapon = 45,      PIToggleFireRate = 46,    PIFlareFire = 47,
    PIRadio1 = 48,            PIRadio2 = 49,            PIRadio3 = 50,            PIRadio4 = 51,
    PIRadio5 = 52,            PIRadio6 = 53,            PIRadio7 = 54,            PIRadio8 = 55,
    PIScreenShot = 56,        PIToolTip = 57,           PISayAll = 58,            PISayTeam = 59,
    PINextItem = 60,          PIPrevItem = 61,          PICommunication = 62,     PIShowScoreBoard = 63,
    PINone = 64,
};

template <class T, unsigned int N>
class Input
{
public:
    float inputs[N];
    unsigned long long mappingFlags;
    unsigned int dword0;
    unsigned int dword1;
    unsigned char flag;
    unsigned char byte1;
    unsigned char byte2;
    unsigned char byte3;
};

}
}
}

#endif
