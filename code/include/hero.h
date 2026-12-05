#ifndef HERO_H
#define HERO_H

#include "stdint.h"

#include "moby.h"
#include "mobyutil.h"

enum { HERO_TYPE_RATCHET = 0, HERO_TYPE_CLANK = 1, HERO_TYPE_GIANT_CLANK = 2, HERO_TYPE_HOLOGUISE = 3 };

#define HERO_NO_HUD_HANDLE -1
#define HERO_SHIP_FLAG_RESET 0x1
#define HERO_RACE_LAP_COUNT 3
#define HERO_RACE_MOBY_LAP_OFFSET 0xBC

enum { HERO_SOUND_QUEUE_COUNT = 8 };

struct HeroQueuedSound {
    int16_t active;
    int16_t soundId;
    int16_t timer;
    int16_t flags;
};

// One key of a jump's vertical velocity curve, played between velocityKeysStartFrame and EndFrame.
// Entering a key sets the vertical acceleration to value * frameTimeSq (-999999 keeps the old one),
// each later frame adds delta * frameTimeSq. A key lasts FastScaleRoundInt(frames) frames.
struct HeroVelocityKey {
    float value;
    float delta;
    int32_t frames;
};

// Timer that fires after a random number of frames; a range of 0 holds it off.
struct HeroRandTimer {
    int32_t fired;
    int32_t deadline;
    int32_t range;
};

// One of the hero's item slots. Slot 0 is the equipped gadget.
// An item moby blending toward the hero joint it is held at.
struct HeroTweaker {
    Manipulator manip;
    Vec4 rot;
    Vec4 speed;
    Vec4 target;
    Vec4 trans;
    Vec4 transSpeed;
    Vec4 transTarget;
    union {
        int16_t joint;
        int16_t attachJoint;
    };
    int16_t whichMoby;
    float gain;
    float damp;
    float scale;
};

typedef HeroTweaker HeroEase;

// Cleared by Hero_ClearBlock; only the first two words are touched.
struct HeroBlockEntry {
    int32_t first;
    int32_t second;
    char unk8[0x8];
};

struct HeroItemSlot {
    MobyInstance *moby;         // 0x00: item moby
    MobyInstance *moby2;        // 0x04: second item moby
    char unk8[0x4];
    MobyInstance *moby3;        // 0x0C: third item moby
    int32_t buttonMask;             // 0x10: pad buttons that hold the gadget states
    int32_t respawnFrame;           // 0x14: set on release
    // Counts down; a slot change waits for 0.
    int16_t timer;                // 0x18
    uint8_t thrown;       // 0x1A: cleared on a slot change
    uint8_t releasedFrames; // 0x1B: counts releases
    uint8_t switchLock;   // 0x1C: 2 blocks a slot change, 1 reloads timer
    uint8_t timerReload;  // 0x1D: timer reload value
    char unk1E[0x2];
    int32_t readyFrames;            // 0x20
    // 0 empty, 2 ready, 3 released.
    int32_t state;                  // 0x24
    // The item in the slot.
    int32_t itemId;                 // 0x28
    float glowPhase;            // 0x2C: phase of the item moby's colour pulse
    float effectRandomBase;     // 0x30
    float effectRandomHalfRange; // 0x34
    int32_t effectUpdatesLeft;      // 0x38
    int16_t effectCountPerPoint;  // 0x3C
    uint16_t effectFlags; // 0x3E
    int32_t lockedOn;               // 0x40: on slot 6, nonzero makes the Ryno aim along lockYaw
    char unk44[0x4];
    MobyInstance *lockTarget;   // 0x48: on slot 6, the moby the weapons lock on to
    float lockYaw;              // 0x4C
};

// The hero. Field names from the PS3 project's hero globals (same layout), plus RC1-only fields.
extern int32_t WeaponAmmo[];

struct HeroJointSelection {
    int32_t joints[9];
};

struct HeroState {
    Mtx4 mtx;
    Mtx4 gravityMtx;
    Vec4 position;
    // z is the yaw.
    Vec4 rotation;
    float tiltSpeedX;            // 0xA0: spring speeds of the rotation.x and .y
    float tiltSpeedY;
    char unkA8[8];
    Vec4 gravityPoint;           // 0xB0: the point gravity pulls toward in HERO_GRAVITY_TO_POINT
    // The point enemies aim at.
    Vec4 aimPos;
    Vec4 cgPos;
    Vec4 velocity;
    Vec4 platformDelta;
    Vec4 displacement;
    Vec4 resolvedVelocity;
    Vec4 resolvedVelocityZ;
    Vec4 resolvedVelocityXY;
    // How far the hero moved this frame.
    Vec4 frameMove;
    Vec4 externalMomentum;
    float speedXY;
    float flatSpeed;
    float forwardSpeed;
    float moveSlope;
    Vec4 moveDirection;
    float idealRotZ;
    float turnSpeed;
    float turnDelta;
    char unk18C[4];
    float idealSpeed;
    float storedNeutralSpeed;
    int32_t stateTimer;
    int32_t controlModeTimer;
    int32_t stepFrames;
    int32_t animSeqFrames;
    char unk1A8[0x8];
    int16_t noLedge;
    int16_t allowQuickSelect;
    int32_t wallJumpOk;
    int32_t longJumpLockout;
    int32_t weaponReadyTimer; // 0x1BC
    int32_t postHitInvinc;
    int32_t moveLockTimer;
    char unk1C8[0x4];
    int32_t ghostFrames;
    int32_t idleReturnDelay;
    int32_t jumpBufferLockout;
    int16_t noWaterJump;
    int16_t gadgetSwitchTimer; // 0x1DA
    int16_t faceExpressionTimer;
    int16_t noWaterDive;
    int16_t sinkingFloorHold;
    int16_t stillFrames;
    char unk1E4[0x2];
    int16_t swingshotReleasedTimer;
    int16_t fidgetCooldown;
    int16_t wallPushOutTimer; // 0x1EA
    char unk1EC[2];
    int16_t screenFlashRed;
    char unk1F0[0x2];
    int16_t noJumps;
    int16_t edgeStop;
    int16_t splineWallHitTimer;
    int16_t magnetWalkTimer;
    char unk1FA[0x6];
    Vec4 wallContactNormal;
    Vec4 wallContactPoint; // 0x210
    float collTop;
    float collBottom;
    float collTopTarget;
    float collBottomTarget;
    float collRadiusTarget; // 0x230
    float collRadius;
    float collRadiusSpeed;
    MobyInstance *collHitMoby;
    MobyInstance *wallMoby; // 0x240: wall object used by movement
    float wallPushOutSpeed; // 0x244
    float wallProbeDistance;
    char unk24C[4];
    float wallNormalPitch; // 0x250
    uint8_t wallProbeCrate; // 0x254
    uint8_t wallProbeHitMoby; // 0x255
    char unk256;
    uint8_t wallHit;
    float forwardDropDistance;
    float forwardDropClearance;
    int32_t forwardDropDetected;
    char unk264[0xC];
    Vec4 groundNormal;
    Vec4 waterNormal;
    Vec4 gravityDir;
    Vec4 groundPoint;
    Vec4 lastGroundPoint;        // 0x2B0: ground point of the last grounded frame
    // Side probes, left then right: height of the ground there above groundHeight and its slope.
    float sideDrop[2];
    float sidePitch[2];
    float sideRoll[2];
    float groundHeight;
    float groundDist;
    float groundSlope;
    float groundPitch;
    float groundRoll;
    float groundAngZ;
    float waterHeight;
    float sinkHeight;            // 0x2F4: surface height of sinking ground
    int32_t inWaterFrames;
    MobyInstance *standingOnMoby;
    int32_t framesGroundedCnt;
    float groundSpringVelocity;
    int16_t onMagnerail;
    int16_t onFlaggedGroundMoby;
    int16_t framesOffGround;
    int16_t framesNotGrounded;
    char unk310[0x50];
    int32_t unk360;
    int32_t unk364Flags;
    char unk368[0x50];
    int16_t moveAlongStick;
    char unk3BA[0x2];
    int16_t runStartBlending;
    int16_t sharpTurn;
    char unk3C0[0x10];
    int32_t velocityKeysStartFrame;
    int32_t velocityKeysEndFrame;
    float keyedMoveTargetFrame;
    float unk3DC;
    int32_t keyedAnimTargetFrame;
    HeroVelocityKey *velocityKeys;
    int32_t velocityKeyIndex;
    char unk3EC[0x8];
    float longJumpSpeed;
    float fallGravity;
    char unk3FC[0x4];
    Vec4 takeoffPos;
    float smoothedGroundZ;
    float airTurnRate;
    int32_t dustHoverState;
    int16_t velocityKeysActive;
    int16_t pastJumpApex;
    int32_t takeoffFrame;
    float airStickSpeed;
    float pendingJumpImpulse;
    float jumpImpulseTotal;
    float jumpHeight;
    float airCapsuleBottom;
    float highJumpDriftYaw;
    float takeoffYaw;
    float apexAnimFrame;
    float targetAnimFrame;
    float jumpLandAnimFrame;
    int32_t framesToLand;
    int32_t jumpStickDirection;
    float airTargetSpeed;
    float highJumpDriftSpeed;
    float ledgeJumpSpeed;
    Vec4 wallHitNormal;
    Vec4 wallJumpNormal;
    float airSpeedStepUp;
    float jumpDecel;
    float jumpHeightStart;
    float jumpHeightTarget;
    float fallStartDistance;
    float jumpAnimRetimeScale;
    int16_t jumpRampFrames;
    int16_t jumpMaxFrames;
    char unk49C[0x4];
    float jumpGravity;
    int16_t jumpBlockedAhead;
    int16_t packGlideDelay;
    int16_t tookOffFromIce;
    int16_t fallDelayFrames;
    int16_t canUseItemInJump;
    uint8_t canChainHighJump;
    uint8_t canDoubleJump;
    float riseFallGravity;
    char unk4B4[0x4];
    float pastApex;
    int32_t predictedLandFrames;
    float riseFallTargetFrame;
    int32_t riseFallLandFrames;
    char unk4C8[0x8];
    Vec4 ledgeGrabPos;
    char unk4E0[0x4];
    float ledgeWallAngZ;
    int32_t ledgeFound;
    float ledgeGravity;
    float smoothedAirZ;
    char unk4F4[0x4];
    MobyInstance *ledgeMoby;
    char unk4FC[0x64];
    // The data of the grind path the hero is on.
    int32_t grindPath;
    char unk564[0xC];
    int32_t railOffFrames;
    char unk574[0x38];
    int32_t grindSpeedBoost;
    float grindBaseSpeed;
    char unk5B4[0x18];
    float grindRecoverySpeed;
    char unk5D0[0xC0];
    float swimBobOffset;
    float swimBobVelocity;
    int32_t swimStrokeTimer;
    float swimWaterLevel;
    float swimWaterLevelVelocity;
    MobyInstance *sinkEffectMoby;
    float bobPhase;
    float bobOffset;
    float swingPhase;
    float swingSpeed;
    char unk6B8[0x1B4];
    MobyInstance *boardMoby;
    char unk870[0x10];
    int32_t trickHudHandle;
    char unk884[0xC];
    uint8_t *raceMoby;
    int32_t raceTime;
    int16_t racePathNode;
    int16_t raceLap;
    char unk89C[4];
    float alternateWaterHeight; // 0x8A0
    char unk8A4[4];
    int32_t raceScore;
    char unk8AC[0x2];
    // Counts up while going the wrong way.
    uint8_t wrongWayFrames;
    char unk8AF[0xD];
    int16_t boardAirborne; // 0x8BC
    char unk8BE[2];
    // Finishing place, 1 is first.
    int32_t racePlace;
    char unk8C4[0x1C];
    int32_t swimEntryFrames;
    float swimPitchSpeed;
    float swimBankSpeed;
    float swimYawSpeed;
    int32_t swimBubbleTimer;
    int32_t swimThrustTimer;
    int16_t packParticleTimer;
    char unk8FA[0x2];
    float drownSinkSpeed;
    int16_t cwTurnFrames;
    int16_t swimSquareHoldFrames;
    int16_t waterRingTimer; // 0x904: frames since the last water ring burst
    int16_t waterDropTimer; // 0x906: frames since the last burst of water drops
    int16_t waterWakeTimer; // 0x908: frames since the last bow wave
    int16_t splashEffectTimer;
    int16_t swimHardPressFrames;
    int16_t jumpButtonFrames;
    int32_t swimCrossTapCount;
    int32_t lastCrossPressFrame;
    char unk918[0x8];
    Vec4 moveImpulse;
    float pushLength;
    float pushElevation; // 0x934
    float pushAzimuth; // 0x938
    char unk93C[4];
    float fallStateGravity;
    float sticklessDecel;
    float fatalFallRollRate;
    float fixedPivotRotY;
    float pivotRotXTarget;
    float fatalFallTumbleTargetY;
    char unk958[0x46];
    int16_t nearSwingshot;
    char unk9A0[0x34];
    float railRidePitch;
    char unk9D8[0xC];
    float rollSpringVelocity;
    float railRidePitchVelocity;
    char unk9EC[0x64];
    MobyInstance *throwTarget;
    MobyInstance *meleeTarget;
    int32_t headingLocked;
    float attackTargetYaw;
    int32_t attackRecord;
    int32_t meleeHit;
    float pushbackYaw;
    float speedScale;
    float slamDescending;
    char unkA74[0x8];
    int32_t crouchSwingToggle;
    MobyInstance *lastLandedMoby; // 0xA80
    MobyInstance *hiddenMoby; // 0xA84
    MobyInstance *ratchetMoby;
    MobyInstance *transformMoby; // 0xA8C
    float animSpeed;
    float animFrameRate;
    int32_t animFlags;
    int32_t animChanging;
    int32_t animBlendCurve;
    int32_t animBlendStep;
    float animFrame;
    float animFrameWindow;
    int32_t nextAnimation;
    int32_t nextAnimationFrame;
    int32_t queuedFrameRequest;
    char unkABC[4];
    Mtx4 jointMatrices[9];
    AnimLayer *gadgetAnimLayers[2]; // 0xD00: arm layers that follow the held gadget
    AnimLayer *heldItemAnimLayer[2];
    AnimLayer *faceAnimLayer; // 0xD10: expression and status animation overlay
    int32_t armLayerFade;
    char unkD18[0x2D8];
    // Random-interval timer; range 0 holds it off.
    HeroRandTimer randTimer;
    char unkFFC[8];
    float idlePitchTarget;
    float idleYawTarget;
    char unk100C[4];
    int32_t headLookTimer;
    float idleLookEaseRate;
    float idleLookDamping;
    char unk101C[0x8];
    HeroBlockEntry blockEntries[4];
    char unk1064[0x2C];
    // Item slots; slot 0 is the equipped gadget.
    HeroItemSlot items[7];
    char unk12C0[0x20];
    int16_t groundType;
    uint8_t onIceGround;
    uint8_t selector4;
    // The hero is in water.
    uint8_t hotSpotWater;
    uint8_t hotSpotLava;
    uint8_t hotSpotQuickSand;
    uint8_t onMagnetGround;
    char unk12E8[0x2];
    uint8_t onSlipGround;
    uint8_t hotSpotDeathSand;
    uint8_t hotSpotIceWater;
    uint8_t groundSoundClass;
    char unk12EE[0x321];
    uint8_t shipFlags;
    char unk1610[0x4];
    MobyInstance *fidgetPropMoby;
    char unk1618[0xC];
    MobyInstance *clankGlowMoby; // 0x1624
    float bodyGlowPhase;         // 0x1628: phase of the hero moby's colour pulse
    char unk162C[4];
    int32_t giantClankHealth;
    char unk1634[2];
    int16_t unk1636; // nonzero shows the icon of the hud text box
    char unk1638[8];
    Vec4 targetPose;
    int32_t stateEntryOption;
    char unk1654[0x1C];
    // Translucent copies that follow the hero.
    MotionBlur trail;
    char unk17B0[0x140];
    HeroEase itemEases[3];       // 0x18F0: blends of the held items toward their joints
    Vec4 posHistory[32];
    float savedPosRot[8];
    float padStick[3];
    char unk1D2C[0x64];
    Manipulator item5Manipulator; // 0x1D90: rotation of the slot 5 gadget

    Vec4 glowPos[8];
    uint32_t glowRgba[8];
    float glowScale[8];
    float glowFade[8];
    int16_t glowCount;
    int16_t glowDrawRegistered;
    char unk1EB4[0x141];
    char launchDrones;
    uint8_t dronesLaunched;
    uint8_t droneCount;
    char unk1FF8[0x48];
    MobyInstance *metalDetectorTarget; // 0x2040
    float metalDetectorTargetDistance; // 0x2044
    int32_t metalDetectorSpotIsClose; // 0x2048
    char unk204C[0x34];
    MobyInstance *moby;
    // A HeroStateId value.
    int32_t state;
    int32_t subState;
    int32_t stateType;
    int32_t prevState;
    int32_t prevStateType;
    int32_t prevStateTimer;
    int32_t prev2State;
    int32_t prev2StateType;
    uint8_t type;
    uint8_t invisible;
    uint8_t forceFirstGadget; // 0x20A6: set while the type change rebuilds the gadget slots
    uint8_t itemSelectBlocked;
    uint8_t itemAnimActive;
    uint8_t wading;
    uint8_t weaponUp;
    uint8_t heldItemAnimations; // 0x20AB: animations of the held item
    uint8_t itemUseLocked;
    uint8_t tiltDisabled;
    uint8_t inSpecialMoveState; // 0x20AE: set while a special movement state is active
    uint8_t handItemHidden;
    char unk20B0[0x1];
    uint8_t outOfBounds;
    uint8_t onHoverboard;
    uint8_t gravityMode;
    char unk20B4[0x4];
    int32_t pendingItem[7];
    int32_t selectedItem[7];         // 0x20D4: item each slot switches to, 0 = the equipped one
    int32_t savedItem[7];
    int32_t restoreItem[7];
    float rotZHistory[32];
    int32_t rotZHistoryIdx;
    int32_t rotZHistoryCount;
    int32_t posHistoryIdx;
    int32_t posHistoryCount;
    char unk21B8[0x20];
    union {
        int16_t queuedSounds;
        HeroQueuedSound soundQueue[HERO_SOUND_QUEUE_COUNT];
    };
    int32_t loopSounds[8];
    MobyInstance *loopSoundMobys[8];
    char unk2258[0x18];
    int32_t fidgetIndex;
    MobyInstance *trackedTargetMoby;
    MobyInstance *animLinkMoby;
    int32_t animLinkTable;
    MobyInstance *lastDamager; // 0x2280: the moby that last hurt the hero
    int32_t requestedCamType;
    char unk2288[0x8];
    float skidDecel;
    int32_t itemHoldAnim;
    int32_t itemAnimItemId;
    float padMagnitude;
    int32_t oxygen;
    float waterDepth;
    int32_t health;
    int32_t clankMaxNanotech;
    int16_t vehicleSavedHealth; // 0x22B0: health to restore after the vehicle form
    int16_t fallVoiceSlot;
    int32_t wallJumped;
    char unk22B8[0x8];
    // The command picked on the Clank command ring.
    int32_t clankCommand;
    int32_t slot3AnimTimer;
    int16_t weaponLowered;
    uint8_t hoverLatch;
    uint8_t ventUpdraft;
    int16_t requestedState;
    int16_t faceExpression;
    char unk22D0[2];
    int16_t itemSelectorTimer;
    int16_t quickSwapTapTimer;
    int16_t quickSwapTapWindow;
    int16_t hasClank;
    int16_t splineWall;
    int16_t scalePulseStep;
    int16_t vehicleToggleTimer;
    int16_t glowPulseLevel;
    char unk22E2[6];
    float item4GlowPhase; // 0x22E8
    float item4AltGlowPhase; // 0x22EC
    float item5GlowPhase; // 0x22F0
    char unk22F4[0x1C];
};

// Hero control modes (Hero.stateType): what kind of movement a state belongs to.
// 9, 0xA, 0xB, 0x10, 0x13, 0x15, 0x16 and 0x18 are unnamed: what their states share is not clear.
enum HeroStateType {
    HERO_STATE_TYPE_IDLE = 0,
    HERO_STATE_TYPE_RUN = 1,
    HERO_STATE_TYPE_FALL = 2,
    HERO_STATE_TYPE_LEDGE = 3,
    HERO_STATE_TYPE_JUMP = 4,
    HERO_STATE_TYPE_LAND = 5,
    HERO_STATE_TYPE_ATTACK = 6,
    HERO_STATE_TYPE_HURT = 7,
    HERO_STATE_TYPE_ITEM_RELEASE_WAIT = 8,
    HERO_STATE_TYPE_BUSY = 9,
    HERO_STATE_TYPE_BOUNCE = 10,
    HERO_STATE_TYPE_STOMP = 11,
    HERO_STATE_TYPE_CROUCH = 12,
    HERO_STATE_TYPE_GRAPPLE = 13,
    HERO_STATE_TYPE_GRAPPLE_SWING = 14,
    HERO_STATE_TYPE_GRIND = 15,
    HERO_STATE_TYPE_SLIDE = 16,
    HERO_STATE_TYPE_SWIM = 17,
    HERO_STATE_TYPE_WATER_SURFACE = 18,
    HERO_STATE_TYPE_DYING = 20,
    HERO_STATE_TYPE_UNK_22 = 22,
    HERO_STATE_TYPE_NPC = 24,
    HERO_STATE_TYPE_RESPAWN_WAIT = 25,
    HERO_STATE_TYPE_FOLLOW_PATH = 26
};

// Hero states, named after Deadlocked where the behaviour lines up.
// Hero animation ids, named from what each clip shows. Unlabeled ids are still raw numbers.
enum HeroAnimId {
    HERO_ANIM_UNK_49 = 49,
    HERO_ANIM_UNK_50 = 50,
    HERO_ANIM_UNK_55 = 55,
    HERO_ANIM_UNK_74 = 74,
    HERO_ANIM_UNK_75 = 75,
    HERO_ANIM_UNK_80 = 80,
    HERO_ANIM_UNK_109 = 109,
    HERO_ANIM_UNK_110 = 110,

    HERO_ANIM_IDLE = 0,
    HERO_ANIM_LOOK_RIGHT = 1,
    HERO_ANIM_LOOK_LEFT = 2,
    HERO_ANIM_WALK = 3,
    HERO_ANIM_RUN = 4,
    HERO_ANIM_SKID_RIGHT = 5,
    HERO_ANIM_SKID_LEFT = 6,
    HERO_ANIM_JUMP = 7,
    HERO_ANIM_BUNNY_HOP_LEFT = 8,
    HERO_ANIM_BUNNY_HOP_RIGHT = 9,
    HERO_ANIM_FALL_STATIC = 10,
    HERO_ANIM_FALL = 11,
    HERO_ANIM_LAND = 12,
    HERO_ANIM_CROUCH = 13,
    HERO_ANIM_CROUCH_MOVE_RIGHT = 14,
    HERO_ANIM_CROUCH_MOVE_LEFT = 15,
    HERO_ANIM_HIT = 16,
    HERO_ANIM_GROUND_POUND = 17,
    HERO_ANIM_LONG_JUMP_HELI = 18,
    HERO_ANIM_GLIDE = 19,
    HERO_ANIM_SLIDE = 20,
    HERO_ANIM_HIGH_JUMP_HELI = 21,
    HERO_ANIM_DOUBLE_JUMP = 22,
    HERO_ANIM_WRENCH_SWING_RIGHT = 23,
    HERO_ANIM_WRENCH_SWING_LEFT = 24,
    HERO_ANIM_WRENCH_SWING_LAST = 25,
    HERO_ANIM_WRENCH_THROW = 26,
    HERO_ANIM_SHOOT_GUN = 27,
    HERO_ANIM_SIDEFLIP_RIGHT = 28,
    HERO_ANIM_SIDEFLIP_LEFT = 29,
    HERO_ANIM_DOUBLE_JUMP_ALT = 30,
    HERO_ANIM_BACKFLIP = 31,
    HERO_ANIM_LEDGE_GRAB = 32,
    HERO_ANIM_LEDGE_HANG = 33,
    HERO_ANIM_LEDGE_PULL_UP = 34,
    HERO_ANIM_WALL_JUMP = 35,
    HERO_ANIM_LEDGE_MOVE_RIGHT_HAND = 36,
    HERO_ANIM_LEDGE_MOVE_LEFT_HAND = 37,
    HERO_ANIM_THRUSTER_PACK_FORWARD = 38,
    HERO_ANIM_BONK_0 = 39,
    HERO_ANIM_BONK_1 = 40,
    HERO_ANIM_BONK_2 = 41,
    HERO_ANIM_GROUND_POUND_DOWN = 42,
    HERO_ANIM_HYPERSTRIKE = 43,
    HERO_ANIM_THROW = 44,
    HERO_ANIM_DRAG_ITEM = 45,
    HERO_ANIM_SHOOT_A = 46,
    HERO_ANIM_SHOOT_B = 51,
    HERO_ANIM_SHOOT_C = 54,
    HERO_ANIM_SHOOT_D = 56,
    HERO_ANIM_SHOOT_E = 57,
    HERO_ANIM_WATER_IDLE = 58,
    HERO_ANIM_SWIM_FORWARD = 59,
    HERO_ANIM_UNDERWATER_IDLE = 60,
    HERO_ANIM_HYDRO_PACK_SWIM = 61,
    HERO_ANIM_PUSH_WALK = 64,
    HERO_ANIM_PUSH_RUN = 65,
    HERO_ANIM_RUN_THROW = 66,
    HERO_ANIM_PUSH_SIDEWAYS = 68,
    HERO_ANIM_DEATH_FALL = 69,
    HERO_ANIM_SHOOT_F = 81,
    HERO_ANIM_LOW_HEALTH_IDLE = 84,
    HERO_ANIM_LOW_HEALTH_SWEATING = 90,
    HERO_ANIM_DROWNING = 95,
    HERO_ANIM_WADE_STRUGGLE = 96,
    HERO_ANIM_WATER_SLIDE = 100,
    HERO_ANIM_SWIM_SLIDE = 101,
    HERO_ANIM_WALLOPER_PUNCH = 103,
    HERO_ANIM_HOVERBOARD_TRICK_FEET_RIGHT = 105,
    HERO_ANIM_HOVERBOARD_TRICK_FEET_LEFT = 106,
    HERO_ANIM_HOVERBOARD_TRICK_RIGHT_HAND = 107,
    HERO_ANIM_HOVERBOARD_TRICK_LEFT_HAND = 108,
    HERO_ANIM_SWIM_HIT_A = 111,
    HERO_ANIM_SWIM_HIT_B = 112,
    HERO_ANIM_WATER_EXIT_JUMP = 114,
    HERO_ANIM_FACE_SHOCKED = 116,
    HERO_ANIM_FACE_EVIL = 117,
    HERO_ANIM_FACE_ANGRY = 118,
    HERO_ANIM_FACE_CONFUSED = 119,
    HERO_ANIM_FACE_CHEEKS_BLOWN = 120,
    HERO_ANIM_FACE_SCHEMING = 121,
    HERO_ANIM_FACE_SHOCKED_ALT = 122,
    HERO_ANIM_FACE_EARS_DOWN = 123,
    HERO_ANIM_COLLECT_GOLD_BOLT = 130,
};

enum HeroStateId {
    HERO_STATE_IDLE = 0,
    HERO_STATE_LOOK = 1,
    HERO_STATE_WALK = 2,
    HERO_STATE_SKID = 3,
    HERO_STATE_CROUCH = 4,
    HERO_STATE_QUICK_TURN = 5,
    HERO_STATE_FALL = 6,
    HERO_STATE_JUMP = 7,
    HERO_STATE_LAND = 8,
    HERO_STATE_RUN_JUMP = 9,
    HERO_STATE_HELI_PACK_FWD_JUMP = 10,
    HERO_STATE_FLIP_JUMP = 11,
    HERO_STATE_STORED_HEADING_JUMP = 12,
    HERO_STATE_ROCKET_JUMP = 13,
    HERO_STATE_DOUBLE_JUMP = 14,
    HERO_STATE_HELI_JUMP = 15,
    HERO_STATE_THRUSTER_PACK_FORWARD_JUMP = 16,
    HERO_STATE_WALL_JUMP = 17,
    HERO_STATE_WATER_JUMP = 18,
    HERO_STATE_COMBO_ATTACK = 19,
    HERO_STATE_JUMP_ATTACK = 20,
    HERO_STATE_THROW_ATTACK = 21,
    HERO_STATE_GET_HIT = 22,
    HERO_STATE_ITEM_BUTTON_RELEASE_WAIT = 23,
    HERO_STATE_LEDGE_GRAB = 24,
    HERO_STATE_LEDGE_IDLE = 25,
    HERO_STATE_LEDGE_TRAVERSE_LEFT = 26,
    HERO_STATE_LEDGE_TRAVERSE_RIGHT = 27,
    HERO_STATE_LEDGE_JUMP = 28,
    HERO_STATE_VISIBOMB = 29,
    HERO_STATE_WEAPON_FIRST_PERSON_VIEW = 30,
    HERO_STATE_ACTIVATE_SONIC_SUMMONER_MOUSE = 31,
    HERO_STATE_WALLOPER_ATTACK = 32,
    HERO_STATE_UNK_BONK = 33,
    HERO_STATE_ROCKET_STOMP = 34,
    HERO_STATE_THROWING_ITEM = 35,
    HERO_STATE_GRAPPLE_SHOOT = 36,
    HERO_STATE_GRAPPLE_PULL = 37,
    HERO_STATE_CONSTRAIN_TO_TARGET_RADIUS = 38,
    HERO_STATE_IDLE_ANIMATION_LONG_BLEND_ENTRY = 39,
    HERO_STATE_GRIND = 40,
    HERO_STATE_GRIND_JUMP = 41,
    HERO_STATE_GRIND_SWITCH_JUMP = 42,
    HERO_STATE_GRIND_ATTACK = 43,
    HERO_STATE_SWING = 44,
    HERO_STATE_SWING_FALL = 45,
    HERO_STATE_ITEM_BUTTON_HOLD_ANIMATION_WAIT = 46,
    HERO_STATE_ICE_SLIDING = 47,
    HERO_STATE_WAIT_FOR_ITEM_RELEASE_THEN_IDLE = 48,
    HERO_STATE_SLIDE = 49,
    HERO_STATE_TURRET_PLANE_UI = 50,
    HERO_STATE_SWIMUNDER = 51,
    HERO_STATE_IDLEUNDER = 52,
    HERO_STATE_CHARGEUNDER = 53,
    HERO_STATE_SWIMSURF = 54,
    HERO_STATE_IDLESURF = 55,
    HERO_STATE_HYDRODISPLACER_CONNECTING = 56,
    HERO_STATE_HYDRODISPLACER_WAITING = 57,
    HERO_STATE_HYDRODISPLACER_DISCONNECTING = 58,
    HERO_STATE_BOLT_CRANK = 59,
    HERO_STATE_TAKING_DAMAGE_LAVA = 60,
    HERO_STATE_DEATH = 61,
    HERO_STATE_BOARD = 62,
    HERO_STATE_MAGNE_WALK = 63,
    HERO_STATE_FIDGET = 64,
    HERO_STATE_FIDGET_ALT = 65,
    HERO_STATE_GRINDRAIL_DAMAGE = 66,
    HERO_STATE_CLANK_STANDING = 67,
    HERO_STATE_CLANK_WALKING = 68,
    HERO_STATE_CLANK_FALLING = 69,
    HERO_STATE_CLANK_DAMAGE = 70,
    HERO_STATE_CLANK_DYING = 71,
    HERO_STATE_UNK_48 = 72,
    HERO_STATE_CLANK_JUMP = 73,
    HERO_STATE_CLANK_EDGE_ENGAGING = 74,
    HERO_STATE_CLANK_EDGE_HANG = 75,
    HERO_STATE_CLANK_EDGE_JUMP = 76,
    HERO_STATE_CLANK_EDGE_MOVE_LEFT = 77,
    HERO_STATE_CLANK_EDGE_MOVE_RIGHT = 78,
    HERO_STATE_CLANK_GLIDING = 79,
    HERO_STATE_CLANK_SPEED_SCALED_RUN = 80,
    HERO_STATE_CLANK_ATTACK = 81,
    HERO_STATE_CLANK_SLIP = 82,
    HERO_STATE_HOLOGUISE_STANDING = 83,
    HERO_STATE_HOLOGUISE_WALKING = 84,
    HERO_STATE_HOLOGUISE_FALLING = 85,
    HERO_STATE_HOLOGUISE_DAMAGE = 86,
    HERO_STATE_HOLOGUISE_DYING = 87,
    HERO_STATE_HOLOGUISE_SLIP = 88,
    HERO_STATE_HOLOGUISE_WAVE = 89,
    HERO_STATE_GIANT_CLANK_STANDING = 90,
    HERO_STATE_GIANT_CLANK_WALKING = 91,
    HERO_STATE_GIANT_CLANK_FALLING = 92,
    HERO_STATE_GIANT_CLANK_DAMAGE = 93,
    HERO_STATE_GIANT_CLANK_JUMP = 94,
    HERO_STATE_GIANT_CLANK_FIRE_WEAPONS = 95,
    HERO_STATE_GIANT_CLANK_ATTACK = 96,
    HERO_STATE_GIANT_CLANK_CHARGE_ATTACK = 97,
    HERO_STATE_GIANT_CLANK_DYING = 98,
    HERO_STATE_NPC = 99,
    HERO_STATE_CUSTOM_UI = 100,
    HERO_STATE_WALK_TO_POS = 101,
    HERO_STATE_SKID_TO_POS = 102,
    HERO_STATE_IDLE_TO_POS = 103,
    HERO_STATE_QUICKSAND_SINK = 104,
    HERO_STATE_QUICKSAND_JUMP = 105,
    HERO_STATE_DROWN = 106,
    HERO_STATE_HOVERBOARD_RIDING = 107,
    HERO_STATE_HOVEDBOARD_JUMP = 108,
    HERO_STATE_HOVERBOARD_DYING = 109,
    HERO_STATE_HOVERBOARD_WATER_DYING = 110,
    HERO_STATE_HOVERBOARD_WALL_BONK = 111,
    HERO_STATE_MAGNE_ATTACK = 112,
    HERO_STATE_MAGNE_JUMP = 113,
    HERO_STATE_CUT_SCENE = 114,
    HERO_STATE_WADE = 115,
    HERO_STATE_ZIP = 116,
    HERO_STATE_GET_HIT_SURF = 117,
    HERO_STATE_GET_HIT_UNDER = 118,
    HERO_STATE_DEATH_FALL = 119,
    HERO_STATE_CLEAR_VELOCITY = 120,
    HERO_STATE_SLOPESLIDE = 121,
    HERO_STATE_JUMP_BOUNCE = 122,
    HERO_STATE_DEATHSAND_SINK = 123,
    HERO_STATE_LAVA_DEATH = 124,
    HERO_STATE_CLANK_DEATH_DESCENT = 125,
    HERO_STATE_UNK_7E = 126,
    HERO_STATE_ICEWATER_FREEZE = 127,
    HERO_STATE_ELECTRIC_DEATH = 128,
    HERO_STATE_ROCKET_HOVER = 129,
    HERO_STATE_ELECTRIC_DEATH_UNDER = 130
};

// One usage counter. Every user bumps count (saturating at 0xFFFF), raises latestTimeBucket
// to the play time in 10 second units, and sets bit 31 plus its level's bit in levelMask.
struct UsageStat {
    uint16_t count;
    uint16_t latestTimeBucket;
    int32_t levelMask;
};

#define USAGE_STAT_USED 0x80000000 // levelMask bit 31: the record has been used at least once

// Records of UsageStats that hero actions count into (ActionUsageStats starts at record 57).
enum UsageAction {
    USAGE_HYPER_STRIKE = 0,
    USAGE_WRENCH_THROW = 1,
    USAGE_DROWN = 12,
    USAGE_QUICK_SELECT = 20,
    USAGE_DROWN_FLAIL = 29
};

extern UsageStat UsageStats[];
extern UsageStat ActionUsageStats[];

// How HeroAttackRow::kind moves the hero while the swing animation plays.
enum HeroComboKind {
    HERO_COMBO_FORWARD_ADVANCE,
    HERO_COMBO_FORWARD_DECELERATION,
    HERO_COMBO_CONDITIONAL_FORWARD_ADVANCE
};

// HeroState::gravityMode; the other modes tilt the hero's gravity.
enum HeroGravityMode { HERO_GRAVITY_WORLD_DOWN = 0, HERO_GRAVITY_GROUND_NORMAL = 1, HERO_GRAVITY_TO_POINT = 2 };

// One row of HeroAttackTable, indexed by HeroState::attackRecord.
struct HeroAttackRow {
    int32_t comboEnds;          // 1: this is the finishing recovery animation
    int32_t kind;
    int32_t chainBeforeFrame;   // a wrench press before this animation frame chains to the next record
    int32_t baseFrame;          // subtracted from the animation frame to time the forward motion
    int32_t followUpFrame;      // frame from which a follow-up move may start
    int32_t interruptFrame;     // once past this frame the swing can be cut short
    int32_t endFrame;           // once past this frame the swing is over
    int32_t hitStartFrame;      // the wrench hits between hitStartFrame and hitEndFrame
    int32_t hitEndFrame;
    char pad24[0x8];
};

// One of the five idle fidget animations the hero picks between while standing still.
struct HeroIdleFidget {
    char pad00[0x44];
    int32_t useSpecialState; // nonzero: enter the fidget state instead of playing the animation directly
    int32_t animation;
    char pad4C[0x4];
    int32_t itemId;          // only picked while this item is held, -1 for any
    char pad54[0x4];
    float interval;      // seconds between picks, 0 means never picked
    float duration;      // seconds
    int32_t durationFrames;
    char pad64[0xC];
};

// One row of a backpack animation table, the table ends at a row whose animation is -1.
struct HeroBackpackAnim {
    int16_t animation;
    uint8_t key;
    uint8_t unk3;
};

// Speed thresholds the grounded jump transitions compare against.
struct HeroJumpSpeedTweaks {
    char pad00[0x8];
    float lowStepSpeed;
    float minRunSpeed;
    char pad10[0x8];
    float stepSpeed;
};

extern HeroAttackRow HeroAttackTable[];
extern HeroIdleFidget HeroIdleFidgets[5];
extern HeroBackpackAnim HeroBackpackAnimsHeli[];
extern HeroBackpackAnim HeroBackpackAnimsThruster[];
extern float HeroAnimBlendCurves[][25];
extern uint8_t HeroRunJumpAnims[];
extern HeroVelocityKey HeroTrailJumpKeys[];
extern HeroVelocityKey HeroWaterJumpKeys[];

extern HeroState Hero;
int32_t Hero_InitBodyState(int32_t state, int32_t animMode);
void Hero_MakeInvisible(void);

// Gadget ids (weapons, gadgets and upgrades), under the names the developers used.
enum gadget_id {
    GADGET_UNDEFINED = 0,
    GADGET_CORE_PACK = 1,
    GADGET_HELI_PACK = 2,
    GADGET_ROCKET_PACK,
    GADGET_HYDRO_PACK,
    GADGET_SONIC_SUMMONER,
    GADGET_O2_MASK,
    GADGET_PILOT_HELMET,
    GADGET_WRENCH,
    GADGET_SUCK_CANNON,
    GADGET_BOMB_GLOVE,
    GADGET_DEVASTATOR,
    GADGET_GRAPPLING_HOOK,
    GADGET_VISIBOMB_GUN,
    GADGET_TAUNTER,
    GADGET_BOLT_GUN,
    GADGET_PYROCITOR,
    GADGET_MINE_GLOVE,
    GADGET_WALLOPER,
    GADGET_TESLA_CLAW,
    GADGET_GLOVE_OF_DOOM,
    GADGET_MORPHA_RAY,
    GADGET_HYDRODISPLACER,
    GADGET_RYNO,
    GADGET_DEFENSE_DROIDS,
    GADGET_INFLATO_RATCHET,
    GADGET_TRESPASSER,
    GADGET_METAL_DETECTOR,
    GADGET_MAGNE_BOOTS,
    GADGET_GRIND_BOOTS,
    GADGET_HOVERBOARD,
    GADGET_HOLO_GUISE,
    GADGET_PDA,
    GADGET_MAPOMATIC,
    GADGET_BOLT_GRABBER,
    GADGET_PERSUADER,
    GADGET_HOVER_ROCKETS,

    // The early build asserted gadgetid < TOTAL_GADGETS with 32 here; PDA onwards came later.
    TOTAL_GADGETS = 37
};

// Items the hero has, and items picked up at least once (picking one up again shows a different message).
extern uint8_t UnlockableItems[TOTAL_GADGETS];

// Death statistics: per level, per level and damager's levelFlagIdx, per damager's levelFlagIdx.
extern int32_t LevelDeathCounts[];
extern int32_t TotalDeathCount;
extern int32_t DeathsByLevelAndDamager[][16];
extern int32_t LevelUnkVars[16];
extern int32_t KilledByLevel15BossFlag;
extern uint8_t ObtainedItems[TOTAL_GADGETS];

// The equipped item first, then the items equipped before it.
extern int32_t EquippedItems[];

#define QUICK_SELECT_SLOT_COUNT 8
extern int32_t QuickSelectItems[QUICK_SELECT_SLOT_COUNT];

void Hero_RevertToRatchet(void);
void Hero_Warp(float *position, float *rotation, int32_t flags, int32_t snap);

void Hero_SubGravity(float amount, float *out, float *in);

void Hero_ClearNextAnim(void);

void Hero_HideHeroMoby(void);

void Hero_ShowHeroMoby(void);

void Hero_ZeroThrustVars(void);

void Hero_ClearBoardMoby(void);

int32_t Hero_IsWeaponGroupA(int32_t slot);

int32_t Hero_IsWearingBoots(int32_t slot);

void Hero_UpdateAnimLayers(void);

int32_t Hero_isMobyWrench(MobyInstance *moby);

void Hero_SnapAnim(int32_t animation, int32_t frame);

int32_t Hero_GetSpecialStateKind(void);

void Hero_SetNextAnimBlend(int32_t frames);

int32_t Hero_IsInSpecialMovementState(void);

void Hero_TransitionToDefault(void);

void Hero_NormalizeThrust(Vec4 *direction, float horizontal, float vertical, int32_t scaleComponents);

void Hero_ResetIfTypeThree(void);

float Hero_GetPadMagnitude(void);

void Hero_ThrustModeAccel(float acceleration, float deceleration);

void Hero_SyncBoardAnimSpeed(void);

void Hero_GetHeroRelativePos(Vec4 *out, float x, float y, float z);

void Hero_GetPolarOffset(Vec4 *out, float x, float y, float z);

int32_t Hero_AnimFrameInWindow(float frame);

void Hero_ApplyRootMotion(float x, float y, float z);

int32_t Hero_GetJumpHoldTime(void);

int32_t Hero_GetAnim(int32_t animation);

int32_t Hero_GetWeaponAmmo(int32_t item);

int32_t Hero_GetOverlayAnimId(int32_t overlay);

int32_t Hero_IsWeaponGroupB(int32_t slot);

void Hero_RegisterGlowDraw(void);

void Hero_RotateByEuler(float xAngle, float yAngle, float zAngle);

int32_t Hero_DefaultByteIfFF(MobyInstance *moby, int32_t animation);

void Hero_Turn(float gain, float damping, float limit, int32_t direction);

float Hero_GetRotationHistory(int32_t framesAgo);

void Hero_AlignToVec(Vec4 *direction, Vec4 *out);

void Hero_CollideSplineWall(void);

void Hero_SetNextAnimFrame(int32_t animation, int32_t frame);

void Hero_PlayLoopSound(int32_t slot, MobyInstance *moby, int32_t soundId);

// One joint tweak: the manipulator eases rot toward target at speed, trans toward transTarget.


extern HeroTweaker HeroTweaks[31];
extern float HeroYawReference[];
extern Mtx4 HeroPadBasis;

void Hero_SetTweaker0(float gain, float damp);

void Hero_SetTweaker1(float gain, float damp);

void Hero_SetTweaker2(float gain, float damp);

void Hero_SetTweaker3(float gain, float damp);

void Hero_PlayFootStep(int32_t groundType, int32_t whichFoot, int32_t playSound);

void TakeDamage(int32_t damage);

void Hero_ResetHero(void);
void Hero_InitStuff(void);
void Hero_UpdateCollisionSize(void);
extern float HeroScalePulseValues[];

void Hero_UpdateScaleEffect(void);
void SetHeroType(int32_t type, int32_t state, MobyInstance *moby);
void Hero_MakeVisible(void);
void Hero_JumpOrSnapJumpCheck(MobyInstance *moby, int32_t hitCount);
void FUN_002bdb18(Vec4 *position, int32_t count);
void EquipItem(void);
void Hero_UpdateGadgetGlows(void);
void Hero_UpdateGadgetMobys(void);
void Hero_UpdateGadgetSlots(void);
void Hero_UpdateManipulatorSpin(void);

extern Vec4 HeroPosition __attribute__((section(".data")));

extern int32_t HeroBolts;

void Hero_SetBankTwistSway(void);

void Hero_MoveWithPlatform(MobyInstance *platform, Vec4 *delta, Vec4 *rotation);
float Hero_RelativeXYLength(float *vector);
float Hero_RelativeZComponent(Vec4 *vector);
void Hero_ToHeroRelative(Vec4 *out, Vec4 *vector, float z);
void Hero_ForwardComponent(Vec4 *out, Vec4 *vector);
void Hero_SetRelativeZ(Vec4 *out, Vec4 *vector, float z);
float Hero_SinCosDot(Vec4 *vector);
void Hero_ResolveCollisionWithHistory(void);
void Hero_GetGroundInfo(void);
void Hero_SnapToGround(void);
void Hero_ApplyMotion(void);

int32_t Hero_CheckLedgeAhead(Vec4 *ledgeProbeOrigin, float *facingYaw);

extern float HeroItemScale __attribute__((section(".sdata")));
extern float HeroHeadScale;
void Hero_UpdateCheatTweaks(void);

MobyInstance *Hero_GetTweakerMoby(int32_t which);

void Hero_ScaleMotion(float scale);

void Hero_CleanupAttachedMobys(void);


void Hero_SyncBackpackAnimSpeed(void);

int32_t Hero_CanSwitchGadget(void);

int32_t Hero_GetGadgetMoby(int32_t slot);
int32_t Hero_GetIdleAnim(int32_t allowFiring);

void Hero_RotEffects(void);

void Hero_SetGadgetColor(Vec4 *position, int32_t color, float scale, float fade);

int32_t Hero_RegisterHealthHud(void);

int32_t Hero_FindHudEntry(int32_t id);
void Hero_KillGadget(int32_t slot, int32_t instant);
void Hero_SetLightsFromMoby(MobyInstance *moby, MobyInstance *source);

void Hero_QueueSound(int32_t sound, int32_t delay, int32_t flags);

void Hero_StartHit(Vec4 *position, int32_t option, float rotation);

int32_t hero_GiveAmmo(int32_t item, int32_t count);

extern uint8_t GoldSuckCannon __attribute__((section(".data")));

extern uint8_t UnlockableItems[];

void Hero_SetTiltWobbleParams(float randomBase, float randomHalfRange, int16_t updates, uint8_t count, uint8_t setFlags, uint8_t clearFlags);

void Hero_InitStuff(void);
void Hero_MakeVisible(void);
extern int32_t HeroRespawnOverride __attribute__((section(".data")));

int32_t Hero_GetGadgetAnimBlend(int32_t animation, float *pitch);

void Hero_GetJoint9Mtx(MobyInstance *moby);
extern const HeroJointSelection HeroJoint9Selection;

enum { HERO_FACE_WEAPON_READY = 3 };
void Hero_SetGadgetSwitchTimerA(int32_t itemId);

int32_t Hero_PlaySound(int32_t sound, int32_t flags);
void Hero_UpdateQueuedSounds(void);

void Hero_GunTurnWalk(void);

void Hero_TransAnim(int32_t animation, int32_t frame, float blend);
void Hero_PlayBackpackIdle(void);

void hero_SetManipulator(HeroTweaker *tweaker);
void Hero_UpdateTweakers(void);

void Hero_ToHeroRelative(Vec4 *out, Vec4 *vector, float height);

void Hero_SetRelativeZ(Vec4 *out, Vec4 *vector, float height);

float Hero_RelativeZAngle(Vec4 *vector);

float Hero_RelativeXYLength(Vec4 *vector);

float Hero_RelativeZComponent(Vec4 *vector);

float Mtx3_AbsDiffSum(Mtx3 *reference, Mtx3 *matrix);
void Hero_SetGadgetSwitchTimerB(int32_t itemId);

void HandleHeroDeath(void);

void Hero_ThrustToMotion(float scale, float reduction);
void Hero_ToWorldPos(Vec4 *out, Vec4 *position, float height);
void Hero_ToWorldVector(Vec4 *out, Vec4 *position, float distance);
void Hero_ApplyFriction(float friction);
void Hero_SyncBoardAnimFrame(void);

int32_t Hero_GetBackpackAnim(int32_t animation, int32_t *first, int32_t *second);
void Hero_PlayBackpackIdleAnim(void);

float Hero_GetJumpPeak(Vec4 *position, Vec4 *velocity, int32_t *frames, float gravity);

extern int32_t WeaponAmmoConsumed[];
int32_t hero_ConsumeAmmo(int32_t item, int32_t count);

int32_t Hero_GetBoardAnim(int32_t animation, int32_t *boardAnimation);
void Hero_TransBoardAnim(int32_t animation, int32_t frame, float blend);

void SetPositionAfterMovie(void);

int32_t Hero_ProbeLineHit(float *distance, float height, float length);

void Hero_ResetTweakers(void);
void Hero_KillLoopingSounds(void);
void Hero_RevertToRatchet(void);

void Hero_UpdateScreenFadeInOut(void);

int32_t Hero_JumpCheckHeld(int32_t frames, int32_t requireFlip);

int32_t Hero_IdleCycleFiringTransition(void);

void Hero_ThrustToMotionFwd(float angle);

float Hero_GetLoopedAnimFrame(float *frames, int32_t count);

void Hero_ApplyRootMotionDelta(Vec4 *source, float pitch, float yaw, float roll);

void Hero_GetGroundRay(Vec4 *end, Vec4 *start, int32_t relative, float below, float above);

int32_t Hero_ResolveCollision(int32_t attempt);

void Hero_MakeVisible(void);

extern int32_t HeroGadgetLayerSlots[2];
void Hero_PlayFiringAnim(void);



float Hero_GetThrustRelativeToGravity(void);

void Hero_SurfBob(void);

void Hero_SpawnWaterSplash(int32_t puffCount, int32_t debrisCount, int32_t flash);

void MetalDetectorUpdate_Unused(void);

extern int32_t SummonerPoseJoints[];
extern int32_t AttachmentPoseJoints[];
extern MobySeqFrame AttachmentPoseBuffer[];
void Hero_BuildPoseFromJoints(int32_t *joints, MobySeqFrame *frame, MobyClass *mobyClass, int32_t extraJoints, MobyInstance *sourceMoby);

void Hero_SnapMobyToBonePose(MobyInstance *sourceMoby, MobyInstance *destinationMoby);

void Hero_Turn3D_XYZ(Vec4 *up, Mtx4 *matrix, float gain, float damping, float limit, Vec4 *rotation);
void Hero_AlignToGravityInAir(void);

void Hero_SubGravity(Vec4 *out, Vec4 *in, float amount);
void Hero_MapToMoby(void);

int32_t Hero_GetSpecialPadState(void);
void Hero_DoBehavior(void);
void Hero_UpdateGroundCollision(void);
void Hero_UpdateMovementState(void);
void Hero_UpdateMovement(void);

void Hero_UpdateIdleDetect(void);

enum { HERO_ITEM_SLOT_READY = 2, HERO_ITEM_SLOT_REMOVING = 3 };
enum { HERO_TWEAK_MOBY_ITEM = 5 };

// Item slot windows retain the hero field offsets while stepping through its slot records.
#define HERO_SLOT_VIEW(slot) ((HeroState *)((char *)&Hero + (slot) * sizeof(HeroItemSlot)))

void Hero_HandleGadgetSwitching(int32_t slot);
void Hero_UpdateGadgetSlots(void);

void Hero_UpdateOverlayAnimLayer(void);

void Hero_GetIdealThrustFromPad(float scale, int32_t mode);
void Hero_JumpLandTransitions(void);


void HeroUpdateNonRatchet(void);
void Hero_UpdateAnim(void);
void Hero_UpdateMovement(void);
void Hero_HandleGroundType(void);
void Hero_CheckLedgeGrab(void);
void Hero_Transitions(void);
void Hero_UpdateQueuedSounds(void);
void Hero_UpdateTiltWobbleFx(void);
void Hero_UpdateCrateTargeting(void);
void Hero_UpdateCheatTweaks(void);
void Hero_UpdateLookAtTarget(void);
void Hero_UpdateIdleLook(void);
void hero_SetEyeManipulator(void);
void Hero_UpdateGlowAndBlink(void);
void Hero_SetMagnebootsTweaks(void);
void Hero_UpdateTweakers(void);
void Hero_MapToMoby(void);
void Hero_UpdateGadgets(void);
void Hero_UpdateAnimLayers(void);
void Hero_UpdateScreenFadeInOut(void);
void Hero_UpdateScaleEffect(void);
void Hero_DisplayHelpMsgs(void);
void MetalDetectorUpdate_Unused(void);
void Hero_FeetSounds(void);
void Hero_CheckCheatSequences(void);
void Hero_UpdateColorEffects(void);
void Hero_UpdateShadow(void);
void HeroUpdate(void);

void Hero_JumpTranslation(float amount);
extern HeroJumpSpeedTweaks HeroJumpSpeeds;
void Hero_JumpTurnTrans(void);

#endif
