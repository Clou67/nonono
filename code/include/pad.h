#ifndef PAD_H
#define PAD_H

#include "stdint.h"

#define PAD_L2 0x0001
#define PAD_R2 0x0002
#define PAD_L1 0x0004
#define PAD_R1 0x0008
#define PAD_TRIANGLE 0x0010
#define PAD_CIRCLE 0x0020
#define PAD_CROSS 0x0040
#define PAD_SQUARE 0x0080
#define PAD_SELECT 0x0100
#define PAD_L3 0x0200
#define PAD_R3 0x0400
#define PAD_START 0x0800
#define PAD_UP 0x1000
#define PAD_RIGHT 0x2000
#define PAD_DOWN 0x4000
#define PAD_LEFT 0x8000
#define PAD_UP_SHIFT 12
#define PAD_RIGHT_SHIFT 13
#define PAD_DOWN_SHIFT 14
#define PAD_LEFT_SHIFT 15
#define PAD_DPAD (PAD_UP | PAD_RIGHT | PAD_DOWN | PAD_LEFT)

// Set in bitsOn when the stick was flicked to full deflection.
#define PAD_STICK_FLICK 0x10000

// Reverses the left and right of the sticks and the d-pad.
#define CHEAT_MIRROR_MODE 4
// Big head mode (the manipulator scale is applied while set).
#define CHEAT_BIG_HEAD 7
#define CHEAT_COUNT 12

// Frames of button and stick history kept in the rings.
#define PAD_RING_LENGTH 30

#define PAD_ANALOG_COUNT 16
#define PAD_PROFILE_SIZE 4

// What the HUD does with the input it has taken over for itself.
#define PAD_HUD_DIVERT_NONE 0
#define PAD_HUD_DIVERT_ACTIONS 1
#define PAD_HUD_DIVERT_MENU_ONLY 2

// Progress of the controller's setup.
#define PAD_PHASE_PROFILE 0
#define PAD_PHASE_READY 1
#define PAD_PHASE_UNSUPPORTED 2

// DL struct PAD; the later build has more members after repeatCounter.
struct PAD {
    uint8_t unk_000[0x100] __attribute__((aligned(16)));
    float analog[PAD_ANALOG_COUNT];
    float hudAnalog[PAD_ANALOG_COUNT];
    uint8_t profile[PAD_PROFILE_SIZE];
    uint8_t vib_profile[PAD_PROFILE_SIZE];
    uint8_t act_direct[PAD_PROFILE_SIZE];
    int16_t invalidTimer;
    int16_t ringIndex;
    int32_t ringValidSize;
    int32_t socket;
    int32_t phase;
    int32_t state;
    int32_t bits;
    int32_t bitsOn;
    int32_t bitsOff;
    int32_t bitsPrev;
    int32_t digitalBits;
    int32_t digitalBitsOn;
    int32_t digitalBitsOff;
    int32_t digitalBitsPrev;
    int32_t hudBits;
    int32_t hudBitsOn;
    int32_t hudBitsOff;
    int32_t hudDivert;
    int32_t handsOff;
    int32_t handsOffStick;
    int32_t useAnalog;
    int32_t term_id;
    int32_t bitsOnRing[PAD_RING_LENGTH];
    float analogAngRing[PAD_RING_LENGTH];
    float analogMagRing[PAD_RING_LENGTH];
    int32_t unmaskedBits;
    uint8_t port;
    uint8_t repeatDelay;
    uint8_t repeatSpeed;
    uint8_t repeatCounter;
};

typedef char PadSizeCheck[sizeof(PAD) == 0x350 ? 1 : -1];
typedef char PadRepeatCheck[((int32_t)&((PAD *)0)->repeatCounter) == 0x34F ? 1 : -1];
typedef char PadAngCheck[((int32_t)&((PAD *)0)->analogMagRing) == 0x2D0 ? 1 : -1];

// Options for the socket the pad library opens on the PAD buffer.
struct Pad2SocketParam {
    int32_t mode;
    int32_t enabled;
    int32_t unk_08[6];
};

extern PAD padState;
extern Pad2SocketParam PadSocketParam;
// One flag per cheat; these are set by Hero_CheckCheatSequences.
extern uint8_t CheatsActivated[CHEAT_COUNT] __attribute__((section(".sdata")));

void InitPadRing(void);
int32_t PadRingBitsOn(int32_t bits, int32_t frames, int32_t *frame);
int32_t PadRingCoincidentBitsOn(int32_t firstBits, int32_t secondBits, int32_t frames, int32_t window);
float PadRingAng(int32_t frames);
void pad_Init(void);
void UpdatePadEx(PAD *pad);
void ClearPadInput(PAD *pad);
void ProcessPadInput(PAD *pad, uint8_t *data, int32_t length);
void UpdatePad(void);

extern uint8_t optMirrorAnim;

#endif
