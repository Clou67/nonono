#include "stdint.h"
#include "common.h"
#include "subvars.h"
#include "mathfunc_inline.h"
#include "draw.h"
#include "npc.h"
#include "mobyclasses.h"
#include "mobyutil.h"
#include "fastfunc.h"
#include "hero.h"
#include "lights.h"
#include "initlevel.h"
#include "part.h"
#include "gameglobals.h"
#include "water.h"
#include "pad.h"
#include "sound.h"
#include "hud.h"
#include "memcard.h"
#include "loaders.h"
#include "vuchain.h"
#include "camera.h"
#include "help.h"
#include "helpstrings.h"
#include "debug.h"
#include "map.h"

float HeroSdata15F670 __attribute__((section(".sdata"))) = 270.0f;
int32_t HeroR1DoubleTapTimer __attribute__((section(".sdata"))) = 0;
int32_t R1RepeatTimer __attribute__((section(".sdata"))) = 0;
float HeroScreenFadeStep __attribute__((section(".sdata"))) = 0.1f;
int32_t HeroScreenFadeActive __attribute__((section(".sdata"))) = 0;
int32_t HeroScreenFadePhase __attribute__((section(".sdata"))) = 0;
int32_t HelpHintTimer __attribute__((section(".sdata"))) = 0;
int32_t HeroSdata15F68C __attribute__((section(".sdata"))) = 0;
int32_t HeroSdata15F690[4] __attribute__((section(".sdata"))) = {1, 11, 0, 0};
int32_t HeroGadgetLayerSlots[2] = {12, 13};
int32_t HeroSdata15F6A8[2] __attribute__((section(".sdata"))) = {7, 8};
int32_t HeroSdata15F6B0 __attribute__((section(".sdata"))) = 10;
int32_t HeroSdata15F6B4 __attribute__((section(".sdata"))) = -1;
HeroBackpackAnim HeroBackpackAnimsHydro[6] __attribute__((section(".sdata"))) = {
    {101, 3, 16}, {101, 4, 17}, {-1, 0, 0}, {0, 0, 0}, {0, 0, 0}, {1, 0, 0}
};
int32_t HeroSdata15F6D0[2] __attribute__((section(".sdata"))) = {5, 0};

int32_t HeroSlideAnimFrames[2] __attribute__((section(".sdata"))) = {8, 0};
int32_t HeroAnimBlendFrames[2] __attribute__((section(".sdata"))) = {11, 16};

HeroVelocityKey HeroPackJumpVelocityKeys[1] __attribute__((section(".sdata"))) = {
    {48.0f, 0.0f, 1000}
};



INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hero1", Hero_ResetHero);

void Hero_InitStuff(void)
{
    HeroState *hero = &Hero;
    hero->collTop = 0.8f;
    hero->collRadius = 0.45f;
    hero->collTopTarget = 0.8f;
    hero->collBottom = 0.7f;
    hero->collBottomTarget = 0.7f;
    hero->ventUpdraft = 0;
    hero->state = HERO_STATE_IDLE;
    HeroRespawnOverride = 0;
    hero->animFrameRate = 1.0f;
    Hero_ClearNextAnim();
    Hero_InitBodyState(HERO_STATE_IDLE, 1);
}

int32_t Hero_GetIdleAnim(int32_t allowFiring)
{
    if (Hero.type == HERO_TYPE_HOLOGUISE)
        return 0;
    if (Hero.health == 1)
        return HERO_ANIM_LOW_HEALTH_IDLE;
    if (allowFiring && Hero.itemAnimActive && Hero.weaponUp && !Hero.weaponLowered) {
        int32_t item = Hero_GetGadgetMoby(0);
        return Gadgets[item].animation;
    }
    return 0;
}

int32_t Hero_GetAnim(int32_t animation)
{
    return animation;
}


void TakeDamage(int32_t damage)
{
    if (damage) {
        if (damage > 1)
            damage = 1;

        Hero.health -= damage;
        if (Hero.health < 0)
            Hero.health = 0;

        Hero_RegisterHealthHud();
    }
}

MobyInstance *Hero_GetTweakerMoby(int32_t which)
{
    if (which == 0 || which == 2 || which == 3 || which == 4)
        return Hero.moby;
    if (which == 1)
        return Hero.items[3].moby2;
    if (which == 5)
        return Hero.items[0].moby;
    return 0;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hero1", hero_SetManipulator);

void Hero_UpdateTweakers(void)
{
    HeroTweaker *tweaker = HeroTweaks;
    do {
        hero_SetManipulator(tweaker);
        tweaker++;
    } while ((int32_t)tweaker < (int32_t)(HeroTweaks + 31));
}

void Hero_ResetTweakers(void)
{
    for (int32_t slot = 0; slot < 31; slot++) {
        if (HeroTweaks[slot].manip.state != 0) {
            MobyInstance *tweakerMoby = Hero_GetTweakerMoby(HeroTweaks[slot].whichMoby);

            if (tweakerMoby != 0)
                DetachManipulator(tweakerMoby, &HeroTweaks[slot].manip);
        }

        FastVecZero(&HeroTweaks[slot].rot);
        FastVecZero(&HeroTweaks[slot].target);
        FastVecZero(&HeroTweaks[slot].transTarget);
        HeroTweaks[slot].scale = 1.0f;
    }
}

void Hero_UpdateBlinkTimer(void)
{
    HeroState *hero = &Hero;

    if (hero->randTimer.fired == 0) {
        if (hero->randTimer.range == 0)
            hero->randTimer.deadline = worldUpdateTime + FastScaleRoundInt(30);

        else if (worldUpdateTime > hero->randTimer.deadline) {
            hero->randTimer.fired = 1;

            int32_t baseDelay = FastScaleRoundInt(20);
            int32_t firstDelay = MB_rand(hero->randTimer.range);
            int32_t secondDelay = MB_rand(hero->randTimer.range);
            hero->randTimer.deadline = worldUpdateTime + baseDelay + firstDelay + secondDelay;
        }
    }
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hero1", hero_SetEyeManipulator);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hero1", Hero_UpdateGlowAndBlink);

void MetalDetectorUpdate_Unused(void)
{
    if (UnlockableItems[GADGET_METAL_DETECTOR] == 0) {
        Hero.metalDetectorSpotIsClose = 0;
        return;
    }

    if (Hero.metalDetectorTargetDistance < 20.0f && Hero.metalDetectorTarget != 0)
        Hero.metalDetectorSpotIsClose = 1;

    else
        Hero.metalDetectorSpotIsClose = 0;

    Hero.metalDetectorTargetDistance = 100000.0f;
    Hero.metalDetectorTarget = 0;

    if (Hero.metalDetectorSpotIsClose != 0)
        RegisterHUDCallback(7, 0x753A, HudEntry_InitCounter32, Hud_UpdateMetalDetector, Draw_MetalDetectorHud, &Hero.metalDetectorSpotIsClose, 1);
}


enum { OCLASS_MAGNEBOOTS = 0xAD };

int32_t sound_FootstepPlay(int32_t groundType, int32_t whichFoot, int32_t magneboots, int32_t flags, MobyInstance *moby);

void Hero_PlayFootStep(int32_t groundType, int32_t whichFoot, int32_t playSound)
{
    if (playSound) {
        int32_t magneboots = 0;
        if (Hero.items[1].moby)
            magneboots = (int16_t)Hero.items[1].moby->oClass == OCLASS_MAGNEBOOTS;

        sound_FootstepPlay(groundType, whichFoot, magneboots, 0, Hero.moby);
    }
}

void Hero_FeetSounds(void)
{
    if (Hero.state == HERO_STATE_WALK && Hero.stateTimer < FastScaleRoundInt(15))
        return;

    int32_t groundType = Hero.groundSoundClass;
    if (Hero.state == HERO_STATE_WALK && Hero.stateTimer == FastScaleRoundInt(22))
        Hero_PlayFootStep(groundType, 0, 1);

    switch (Hero.moby->animationId) {
    case HERO_ANIM_WALK:
        if (Hero.animChanging)
            return;

        if (Hero_AnimFrameInWindow(49.5f))
            Hero_PlayFootStep(groundType, 0, 1);

        if (Hero_AnimFrameInWindow(17.0f))
            Hero_PlayFootStep(groundType, 1, 1);
        break;

    case HERO_ANIM_RUN:
        if (Hero.animChanging)
            return;

        if (Hero_AnimFrameInWindow(12.5f))
            Hero_PlayFootStep(groundType, 0, 1);

        if (Hero_AnimFrameInWindow(1.0f))
            Hero_PlayFootStep(groundType, 1, 1);
        break;
    }
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hero1", HeroUpdateNonRatchet);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hero1", Hero_KillLoopingSounds);

// Records of ActionUsageStats that are not named in UsageAction yet.
#define USAGE_ACTION_QUICK_SELECT_HINT 21

void Hero_DisplayHelpMsgs(void)
{
    if (HelpDataMessages[120].timesUsed == 0 && UnlockableItems[GADGET_HYDRO_PACK] != 0 && Hero_IsInSpecialMovementState())
        Help_QueueMessage(HELP_STR_NOW_THAT_YOU_HAVE_0x4E2E, 0x78);

    if (worldUpdateTime <= 0)
        return;

    if (worldUpdateTime & 0x7F)
        return;

    if (HelpDataMessages[80].timesUsed != 0)
        return;

    if (ActionUsageStats[USAGE_ACTION_QUICK_SELECT_HINT].count != 0)
        return;

    int32_t gadgetCount = 0;

    for (int32_t item = 0; item < TOTAL_GADGETS; item++) {
        if (Gadgets[item].slot == 0 && item != GADGET_WRENCH && item != GADGET_DEFENSE_DROIDS && UnlockableItems[item] != 0)
            gadgetCount++;
    }

    if (gadgetCount >= 9)
        Help_QueueMessage(HELP_STR_DID_YOU_KNOW_YOU_0x4E26, 0x50);
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hero1", Hero_CheckCheatSequences);

void HeroUpdate(void)
{
    HeroState *hero = &Hero;

    if (hero->position.x < 2.0f || hero->position.y < 2.0f || hero->position.x > 1022.0f || hero->position.y > 1022.0f) {
        FadeToBlack(FastScaleRoundInt(16));
        Hero.outOfBounds = 1;
        return;
    }

    hero->glowDrawRegistered = 0;
    hero->glowCount = 0;
    if (hero->type != HERO_TYPE_RATCHET) {
        HeroUpdateNonRatchet();
        return;
    }

    Hero_UpdateAnim();
    Hero_UpdateMovement();
    Hero_HandleGroundType();
    Hero_CheckLedgeGrab();
    Hero_Transitions();
    if (hero->type != HERO_TYPE_RATCHET)
        return;

    Hero_UpdateQueuedSounds();
    Hero_UpdateTiltWobbleFx();
    Hero_UpdateCrateTargeting();
    Hero_UpdateCheatTweaks();
    Hero_UpdateLookAtTarget();
    Hero_UpdateIdleLook();
    hero_SetEyeManipulator();
    Hero_UpdateGlowAndBlink();
    Hero_SetMagnebootsTweaks();
    Hero_UpdateTweakers();
    Hero_MapToMoby();
    Hero_GetJoint9Mtx(0);
    Hero_UpdateGadgets();
    Hero_UpdateAnimLayers();
    Hero_UpdateScreenFadeInOut();
    Hero_UpdateScaleEffect();
    Hero_DisplayHelpMsgs();
    MetalDetectorUpdate_Unused();
    Hero_FeetSounds();
    Hero_CheckCheatSequences();
    STUB_00218820(hero->moby);
    if (hero->stateType != HERO_STATE_TYPE_UNK_22 && hero->state != HERO_STATE_TURRET_PLANE_UI)
        DrawMapFrame_Part2(&hero->position);

    SetMobyLightFromBlender(Hero.moby);
    Hero_UpdateColorEffects();
    Hero_UpdateShadow();
}


void Hero_SyncGadgetColors(void)
{
    HeroState *hero = &Hero;
    int32_t slot;
    int32_t mobyIndex;

    for (slot = 0; slot < 7; slot++) {
        for (mobyIndex = 0; mobyIndex < 2; mobyIndex++) {
            // Steps the whole Hero by one item slot so items[0] lands on items[slot].
            HeroState *slotView = (HeroState *)((char *)hero + slot * sizeof(HeroItemSlot));
            MobyInstance *gadgetMoby = slotView->items[0].moby;

            if (mobyIndex == 1)
                gadgetMoby = slotView->items[0].moby2;

            if (gadgetMoby != 0)
                gadgetMoby->lights = hero->moby->lights;
        }
    }
}

void SetColorOfMoby_Part(MobyInstance *moby, int32_t red, int32_t green, int32_t blue);

void Hero_SetLightsFromMoby(MobyInstance *moby, MobyInstance *source)
{
    uint8_t *sourceRgb = (uint8_t *)&source->lights;
    int32_t brightness = sourceRgb[4] + sourceRgb[5] + sourceRgb[6];
    Vec4 lightColor;

    SetMobyLights(moby, brightness * 4 / 10 + ((brightness * 3 / 10) << 8), 12, 12, 0);
    MB_GetLightDirection(source, &DirectionalLights[12].direction1);
    MB_GetLightColor(source, &lightColor);

    float total = lightColor.x + lightColor.y + lightColor.z;
    DirectionalLights[12].color1.x = total * 0.5f;
    DirectionalLights[12].color1.y = total * 0.4f;
    DirectionalLights[12].color1.z = total * 0.0f;
    DirectionalLights[12].color1.w = -0.3f;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hero1", Hero_AddPulsingMobyGlow);

void Hero_UpdateColorEffects(void)
{
    int32_t red;
    int32_t green;
    int32_t blue;
    int32_t blink = 0;

    if (Hero.state == HERO_STATE_ELECTRIC_DEATH || Hero.state == HERO_STATE_ELECTRIC_DEATH_UNDER)
        blink = Hero.stateTimer < FastScaleRoundInt(30);

    if (Level == 15 || Level == 17) {
        if (Hero.state == HERO_STATE_GET_HIT_UNDER && Hero.stateTimer < FastScaleRoundInt(20))
            blink = 1;
    }

    if (blink) {
        GetColorOfMoby(Hero.moby, &red, &green, &blue);
        if (Hero.stateTimer % 4 < 3) {
            red = 0;
            green = 0;
            blue = 0;
        } else {
            red = 0x90;
            green = 0x90;
            blue = 0xF0;
        }

        SetColorOfMoby_Part(Hero.moby, red, green, blue);
        Hero_SyncGadgetColors();
    }

    if (Hero.items[0].itemId >= 0 && GoldWeaponFlags[Hero.items[0].itemId] != 0 && Hero.items[0].moby != 0)
        Hero_SetLightsFromMoby(Hero.items[0].moby, Hero.moby);
}

// Bobs the hero while frozen in ice water and while riding a grounded hoverboard, keeping the
// board moby under the hero.
void Hero_GetHeroRelativeVector(void)
{
    if (Hero.state == HERO_STATE_ICEWATER_FREEZE)
        MB_BobMotion(Hero.moby, &Hero.bobPhase, &Hero.bobOffset, 0.3f, frameTime * 6.981317f);

    if (Hero.state == HERO_STATE_HOVERBOARD_RIDING && Hero.boardAirborne == 0) {
        MB_BobMotion(Hero.moby, &Hero.bobPhase, &Hero.bobOffset, 1.1f, frameTime * 5.2359877f);

        if (Hero.boardMoby) {
            Vec4 offset;
            Mtx4 rotation;
            MobyInstance *heroMoby = Hero.moby;

            CopyVec4Inline(&Hero.boardMoby->pos, &heroMoby->pos);
            ClearVec4(&offset);
            offset.z = 0.21f;
            FastVecMtx3Mult(&offset, &offset, &heroMoby->transform);
            FastEulerToMtx1(&rotation, &HeroTweaks[0].rot);
            FastTransformVec4(&offset, &offset, &rotation);
            FastVec3Add(&Hero.boardMoby->pos, &Hero.boardMoby->pos, &offset);
        }
    }
}

void Hero_RotEffects(void)
{
    if (Hero.state == HERO_STATE_ICEWATER_FREEZE)
        MB_SwingMotion(Hero.moby, &Hero.swingPhase, &Hero.swingSpeed, 0.174532920122147f, frameTime * 1.57079637050629f, frameTime * 2.09439516067505f);
}

void Hero_UpdateScaleEffect(void)
{
    HeroState *hero = &Hero;
    Vec4 planarOffset;
    float sequenceScale;
    float itemScale;
    int32_t slot;
    int32_t mobyIndex;
    MobyInstance *itemMoby;

    if (hero->scalePulseStep) {
        sequenceScale = HeroScalePulseValues[++hero->scalePulseStep];
        if (sequenceScale == -1.0f) {
            hero->scalePulseStep = 0;
            return;
        }

        FastVec3Scale(&hero->moby->transform.v0, &hero->moby->transform.v0, sequenceScale);
        FastVec3Scale(&hero->moby->transform.v1, &hero->moby->transform.v1, sequenceScale);
        if (hero->type == HERO_TYPE_RATCHET) {
            for (slot = 0; slot < 7; slot++) {
                for (mobyIndex = 0; mobyIndex < 3; mobyIndex++) {
                    itemMoby = HERO_SLOT_VIEW(slot)->items[0].moby;
                    if (mobyIndex == 1)
                        itemMoby = HERO_SLOT_VIEW(slot)->items[0].moby2;

                    itemScale = sequenceScale;
                    if (slot == 0 && Hero.type == HERO_TYPE_RATCHET && 1.0f < sequenceScale)
                        itemScale = 1.0f;

                    if (itemMoby) {
                        FastVec3Scale(&itemMoby->transform.v0, &itemMoby->transform.v0, itemScale);
                        FastVec3Scale(&itemMoby->transform.v1, &itemMoby->transform.v1, itemScale);
                        FastSubVec3(&planarOffset, &itemMoby->pos, &Hero.cgPos);
                        Hero_ToHeroRelative(&planarOffset, &planarOffset, 0.0f);
                        FastSubVec3(&itemMoby->pos, &itemMoby->pos, &planarOffset);
                        FastVec3Scale(&planarOffset, &planarOffset, sequenceScale);
                        FastVec3Add(&itemMoby->pos, &itemMoby->pos, &planarOffset);
                    }
                }
            }
        }
    }
}


void Hero_UpdateScreenFadeInOut(void)
{
    if (HeroScreenFadeActive) {
        if (!HeroScreenFadePhase) {
            Delt(screenFade, 1.0f, HeroScreenFadeStep);
            if (screenFade == 1.0f)
                HeroScreenFadePhase = 1;
        } else if (HeroScreenFadePhase == 1)
            HeroScreenFadePhase = 2;
        else if (HeroScreenFadePhase == 2) {
            Delt(screenFade, 0.0f, HeroScreenFadeStep);
            if (screenFade == 0.0f)
                HeroScreenFadeActive = 0;
        }
    }
}

void Hero_DrawGlows(MobyInstance *moby);

void Hero_RegisterGlowDraw(void)
{
    if (!Hero.glowDrawRegistered) {
        Hero.glowDrawRegistered = 1;
        RegisterMobyDraw(Hero_DrawGlows, Hero.moby);
    }
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hero1", Hero_DrawGlows);

void Hero_SetGadgetColor(Vec4 *position, int32_t color, float scale, float fade)
{
    int32_t index = Hero.glowCount;
    CopyVec4Inline(&Hero.glowPos[index], position);
    Hero.glowRgba[index] = color;
    Hero.glowScale[Hero.glowCount] = scale;
    Hero.glowFade[Hero.glowCount] = fade;
    Hero_RegisterGlowDraw();
    Hero.glowCount++;
}

// Gadgets whose held moby glows.
enum {
    ITEM_GLOW_PULSE_RED_GREEN = 13,
    ITEM_GLOW_CHARGE = 16,
    ITEM_GLOW_PULSE_GRAY = 17,
    ITEM_GLOW_RED_BLUE = 19,
    ITEM_GLOW_PULSE_BRIGHT_GRAY = 20
};

// Pulses the colour of the hero and of the held gadget, and adds the gadget's glow sprites.
void Hero_UpdateGadgetGlows(void)
{
    union {
        Vec4 vector;
        u_long128 bits;
    } glowPos;
    MobyInstance *itemMoby;
    int32_t i;
    int32_t channel;
    int32_t green;

    if (Hero.items[2].itemId == 5) {
        MobyInstance *sourceMoby = Hero.items[2].moby;

        if (sourceMoby != 0 && ((sourceMoby->modeBits ^ DISABLED) & DISABLED)) {
            for (i = 0; i < 2; i++) {
                MB_GetBonePos(sourceMoby, i, &glowPos.vector);
                Hero_SetGadgetColor(&glowPos.vector, 0x301EAA1E, 0.057f, 0.15f);
            }
        }
    }

    Hero.bodyGlowPhase = FastAddRots(Hero.bodyGlowPhase, frameTime * 2.26892805f);
    Hero.moby->glowRgba = FastTweenColor(0x806E8C6E, 0x805A3232, FastAngleCosF(Hero.bodyGlowPhase) * 0.5f + 0.5f);
    itemMoby = Hero.items[0].moby;

    if (itemMoby != 0 && ((itemMoby->modeBits ^ DISABLED) & DISABLED)) {
        switch (Hero.items[0].itemId) {
        case ITEM_GLOW_PULSE_GRAY: {
            int32_t target;
            int32_t red;
            int32_t blue;
            int32_t color;
            float redFloat;
            float phase = FastAddRots(Hero.items[0].glowPhase, frameTime * 4.36332321f);

            target = 0x28C8C8C8;
            Hero.items[0].glowPhase = phase;

            if (0.0f < phase && phase < 2.26892805f)
                target = 0x280A0A0A;

            itemMoby->glowRgba = FastTweenColor(itemMoby->glowRgba, target, 0.07f);
            glowPos.bits = 0;
            glowPos.vector.x = 0.0173452497f;
            glowPos.vector.y = -0.0391772911f;
            glowPos.vector.z = 0.0962345004f;
            FastVecMtx3Mult(&glowPos.vector, &glowPos.vector, &itemMoby->transform);
            FastVec3Add(&glowPos.vector, &glowPos.vector, &itemMoby->pos);
            channel = ((uint8_t *)&itemMoby->glowRgba)[0];
            green = ((uint8_t *)&itemMoby->glowRgba)[1];
            redFloat = (float)channel;
            channel = ((uint8_t *)&itemMoby->glowRgba)[2];
            red = FastFloatToInt(redFloat * 0.2f);
            blue = FastFloatToInt((float)channel * 0.2f);
            color = ((green << 5) / 200) << 24;
            color |= blue << 16;
            green <<= 8;
            color |= green;
            color |= red;
            Hero_SetGadgetColor(&glowPos.vector, color, 0.15f, 0.1f);
            break;
        }

        case ITEM_GLOW_CHARGE:
            if (FastScaleRoundInt(50) < Hero.items[0].readyFrames) {
                float rate;
                float phase;
                int32_t red;
                int32_t blue;
                int32_t alpha;
                int32_t color;
                int32_t target;
                int32_t blueBits;
                int32_t greenBits;

                rate = frameTime * 3.14159274f;

                if (Hero.itemAnimActive != 0)
                    rate = frameTime * 4.71238899f;

                phase = FastAddRots(Hero.items[0].glowPhase, rate);
                Hero.items[0].glowPhase = phase;
                red = FastFloatToInt(FastAngleCosF(phase) * 20.0f) + 30;
                green = FastFloatToInt(FastAngleCosF(phase) * 90.0f) + 150;
                blue = FastFloatToInt(FastAngleCosF(phase) * 20.0f) + 30;

                if (Hero.itemAnimActive != 0) {
                    int32_t savedRed = red;

                    red = green;
                    green = savedRed;
                }

                blueBits = blue << 16;
                target = blueBits | 0x20000000;
                greenBits = green << 8;
                target |= greenBits;
                target |= red;
                itemMoby->glowRgba = FastTweenColor(itemMoby->glowRgba, target, 0.13f);
                alpha = Hero.items[0].readyFrames - FastScaleRoundInt(50);

                if (alpha > 32)
                    alpha = 32;

                color = (alpha << 24) | blueBits | greenBits | red;
                MB_GetBonePos(itemMoby, 1, &glowPos.vector);
                Hero_SetGadgetColor(&glowPos.vector, color, 0.15f, 0.04f);
            }
            break;

        case ITEM_GLOW_RED_BLUE: {
            float rate;
            float phase;
            int32_t red;
            int32_t green;
            int32_t blue;
            int32_t color;

            rate = frameTime * 2.26892805f;

            if (Hero.itemAnimActive != 0)
                rate = frameTime * 7.33038282f;

            phase = FastAddRots(Hero.items[0].glowPhase, rate);
            Hero.items[0].glowPhase = phase;

            if (Hero.itemAnimActive != 0) {
                red = FastFloatToInt(FastAngleCosF(phase) * 30.0f) + 50;
                green = FastFloatToInt(FastAngleCosF(phase) * 30.0f) + 50;
                blue = FastFloatToInt(FastAngleCosF(phase) * 90.0f) + 170;
            }

            else {
                red = FastFloatToInt(FastAngleCosF(phase) * 70.0f) + 100;
                green = FastFloatToInt(FastAngleCosF(phase) * 40.0f) + 70;
                blue = FastFloatToInt(FastAngleCosF(phase) * 40.0f) + 70;
            }

            color = blue << 16;
            color |= 0x80000000;
            color |= green << 8;
            color |= red;
            itemMoby->glowRgba = FastTweenColor(itemMoby->glowRgba, color, 0.15f);
            break;
        }

        case ITEM_GLOW_PULSE_BRIGHT_GRAY: {
            int32_t target;
            int32_t red;
            int32_t blue;
            int32_t color;
            float redFloat;
            float phase = FastAddRots(Hero.items[0].glowPhase, frameTime * 4.36332321f);

            target = 0xDCDCDC;
            Hero.items[0].glowPhase = phase;

            if (0.0f < phase && phase < 2.44346094f)
                target = 0xA0A0A;

            itemMoby->glowRgba = FastTweenColor(itemMoby->glowRgba, target, 0.07f);
            glowPos.bits = 0;
            glowPos.vector.x = 0.0171042103f;
            glowPos.vector.y = -0.0939194188f;
            glowPos.vector.z = 0.140954122f;
            FastVecMtx3Mult(&glowPos.vector, &glowPos.vector, &itemMoby->transform);
            FastVec3Add(&glowPos.vector, &glowPos.vector, &itemMoby->pos);
            channel = ((uint8_t *)&itemMoby->glowRgba)[0];
            green = ((uint8_t *)&itemMoby->glowRgba)[1];
            redFloat = (float)channel;
            channel = ((uint8_t *)&itemMoby->glowRgba)[2];
            red = FastFloatToInt(redFloat * 0.2f);
            blue = FastFloatToInt((float)channel * 0.2f);
            color = ((green << 5) / 200) << 24;
            color |= blue << 16;
            green <<= 8;
            color |= green;
            color |= red;
            Hero_SetGadgetColor(&glowPos.vector, color, 0.17f, 0.1f);
            break;
        }

        case ITEM_GLOW_PULSE_RED_GREEN: {
            int32_t target;
            float phase = FastAddRots(Hero.items[0].glowPhase, frameTime * 4.71238899f);

            target = 0x2814D214;
            Hero.items[0].glowPhase = phase;

            if (0.0f < phase && phase < 2.09439516f)
                target = 0x281414D2;

            itemMoby->glowRgba = FastTweenColor(itemMoby->glowRgba, target, transStepScale * 0.05f);
            MB_GetBonePos(itemMoby, 0, &glowPos.vector);
            Hero_SetGadgetColor(&glowPos.vector, itemMoby->glowRgba, 0.1f, 0.03f);
            break;
        }
        }
    }
}

void Hero_MapToMoby(void)
{
    Vec4 positionScratch;
    float minimumGap, secondOffset, gap;
    MobyInstance *heroMoby;

    Hero.moby->collDamage = 0xFF;
    if (Hero.invisible)
        Hero_MakeInvisible();

    else
        Hero_MakeVisible();

    CopyVec4Inline(&Hero.moby->pos, &Hero.position);
    Hero_GetHeroRelativeVector();
    CopyVec4Inline(&Hero.moby->rotation, &Hero.rotation);
    Hero_RotEffects();
    FastMemCopy32(&Hero.moby->transform, &Hero.mtx, sizeof(Mtx3));
    PostUpdateMoby(Hero.moby);
    if (Hero.ghostFrames == 0 && Hero.moby->pCollPrims != 0) {
        CopyVec4Inline(&positionScratch, &Hero.position);
        minimumGap = 0.05f;
        Hero_SubGravity(&positionScratch, &positionScratch, Hero.collBottom);
        gap = Hero.collTop - Hero.collBottom;
        if (gap < minimumGap)
            gap = minimumGap;
        MB_SetCollPrimFromWorld(Hero.moby, 0, &positionScratch, Hero.collRadius, gap);
        secondOffset = Hero.collRadius + minimumGap;
        if (Hero.stateType == HERO_STATE_TYPE_JUMP)
            secondOffset += 0.15f;
        if (Hero_IsInSpecialMovementState())
            secondOffset = Hero.collBottom;
        CopyVec4Inline(&positionScratch, &Hero.position);
        Hero_SubGravity(&positionScratch, &positionScratch, secondOffset);
        gap = Hero.collTop - secondOffset;
        if (gap < minimumGap)
            gap = minimumGap;
        MB_SetCollPrimFromWorld(Hero.moby, 1, &positionScratch, Hero.collRadius, gap);
    }
    heroMoby = Hero.moby;
    if ((int16_t)heroMoby->oClass == OCLASS_RATCHET) {
        if (optMirrorAnim)
            heroMoby->modeBits |= MIRROR;

        else
            heroMoby->modeBits &= ~MIRROR;
    }
}


// Moves the hero moby to the hero's position and orientation when the hero is not Ratchet, and
// refreshes its two collision capsules.
void Hero_MapToMobyNonRatchet(void)
{
    Vec4 position;

    if (Hero.invisible)
        Hero_HideHeroMoby();

    else
        Hero_ShowHeroMoby();

    Hero_MakeInvisible();
    Hero.moby->collDamage = 0xFF;

    MobyInstance *moby = Hero.moby;
    CopyVec4Inline(&moby->pos, &Hero.position);
    CopyVec4Inline(&moby->rotation, &Hero.rotation);
    FastMemCopy32(&moby->transform, &Hero, 0x30);
    PostUpdateMoby(Hero.moby);

    if (Hero.ghostFrames == 0 && Hero.moby->pCollPrims != 0) {
        CopyVec4Inline(&position, &Hero.position);
        Hero_SubGravity(Hero.collBottom, (float *)&position, (float *)&position);
        MB_SetCollPrimFromWorld(Hero.moby, 0, &position, Hero.collRadius, Hero.collTop - Hero.collBottom);

        float offset = Hero.collRadius + 0.05f;
        CopyVec4Inline(&position, &Hero.position);
        Hero_SubGravity(offset, (float *)&position, (float *)&position);
        MB_SetCollPrimFromWorld(Hero.moby, 1, &position, Hero.collRadius, Hero.collTop - offset);
    }
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hero1", Hero_UpdateShadow);

void Hero_GetAnimFrameBlend(float frame, float ratio, float gain, float smoothing)
{
    float framesLeft;

    if (Hero.animFrame < frame) {
        framesLeft = frame - Hero.animFrame;
    } else {
        float frameRate = 2.0f;

        if (Hero.animChanging == 0)
            frameRate = 0.5f / Hero.animFrameRate;

        float seqFrames = frameRate * (float)Hero.moby->pClass->animations[Hero.moby->animationId]->frameCount;
        framesLeft = frame + (seqFrames - Hero.animFrame);
    }

    if (ratio > 0.0f) {
        float rate = Hero.animFrameRate;

        if (Hero.animChanging != 0)
            rate = ((MobySeqFrame *)Hero.moby->pCurrentAnimationData)->length;

        float speed = (gain * framesLeft) / (ratio * rate);

        if (smoothing == -1.0f) {
            Hero.animSpeed = speed;
            return;
        }

        Delt(Hero.animSpeed, speed, smoothing);
    }
}

float Hero_GetLoopedAnimFrame(float *frames, int32_t count)
{
 int32_t frame = FastFloatToInt(Hero.animFrame);
 int32_t lastFrame = count - 1;
 int32_t previous = (frame + lastFrame) % count;
 if (Hero.animFlags & 2) previous = lastFrame;
 float whole;
 float fraction = FastFrac(&whole, Hero.animFrame);
 return fraction * frames[frame] + (Hero.animFrameWindow - fraction) * frames[previous];
}

void Hero_ApplyRootMotionDelta(Vec4 *source, float pitch, float yaw, float roll)
{
    Vec4 point;
    Vec4 before, after, delta;
    Mtx4 rotation, turn;
    Vec4 angles;
    CopyVec4(&point, source);
    FastEulerToMtx1(&rotation, &Hero.rotation);
    FastTransformVec4(&before, &point, &rotation);
    angles.x = pitch;
    angles.y = yaw;
    angles.z = roll;
    FastEulerToMtx1(&turn, &angles);
    FastMtxTransform(&rotation, &rotation, &turn);
    FastTransformVec4(&after, &point, &rotation);
    FastSubVec3(&delta, &before, &after);
    FastVec3Add(&Hero.position, &Hero.position, &delta);
    DecomposeMtx4ToAng(&rotation, &Hero.rotation);
}

void FastVecZero(Vec4 *vector);
void Hero_ApplyRootMotionDelta(Vec4 *out, float x, float y, float z);

void Hero_ApplyRootMotion(float x, float y, float z)
{
    Vec4 displacement;

    FastVecZero(&displacement);
    displacement.z = 0.6f;
    Hero_ApplyRootMotionDelta(&displacement, x, y, z);
}

void Hero_GetJoint9Mtx(MobyInstance *moby)
{
    HeroJointSelection selection;
    if (!moby)
        moby = Hero.moby;

    selection = HeroJoint9Selection;
    MB_GetJointsWorldMtx(moby, 9, selection.joints, Hero.jointMatrices);
}

void Hero_BuildPoseFromJoints(int32_t *joints, MobySeqFrame *pose, MobyClass *mobyClass, int32_t extraJoints, MobyInstance *sourceMoby)
{
    MobySeqPackedKey *key;
    int32_t rotationCount;
    int32_t scaleCount;
    int32_t translationCount;
    int32_t jointIndex;
    int32_t translationIndex;
    int32_t rotationBytes;
    uint64_t packedComponents;

    if (sourceMoby == 0)
        sourceMoby = Hero.moby;

    key = (MobySeqPackedKey *)&pose->joints[1];
    Moby_BuildJointMatrices(sourceMoby);
    pose->joints[0] = MOBY_SEQ_IDENTITY_ROTATION;

    rotationCount = 1;
    for (jointIndex = 1; joints[jointIndex] >= 0; jointIndex++) {
        (key++)->packed = FastVecMultAndPack(&SPAD_JOINT_POSES[joints[jointIndex]].rotation, 32768.0f);
        rotationCount++;
    }

    if (extraJoints > 0) {
        int32_t remaining = extraJoints;
        do {
            key->packed = MOBY_SEQ_IDENTITY_ROTATION;
            remaining--;
            key++;
            rotationCount++;
        } while (remaining != 0);
    }

    scaleCount = 0;
    jointIndex = 1;
    rotationBytes = rotationCount << 3;
    for (; joints[jointIndex] >= 0; jointIndex++) {
        packedComponents = FastVecMultAndPack(&SPAD_JOINT_POSES[joints[jointIndex]].scale, 4096.0f);
        if ((packedComponents & MOBY_SEQ_XYZ_MASK) != MOBY_SEQ_UNIT_SCALE) {
            key->packed = packedComponents & MOBY_SEQ_XYZ_MASK;
            scaleCount++;
            key->index = jointIndex | MOBY_SEQ_SCALE_KEY;
            key++;
        }
    }

    translationCount = 0;
    for (translationIndex = 1; joints[translationIndex] >= 0; translationIndex++) {
        packedComponents = FastVecMultAndPack(&SPAD_JOINT_POSES[joints[translationIndex]].translation, 1.0f);
        if ((packedComponents & MOBY_SEQ_XYZ_MASK) != (FastVecMultAndPack(&mobyClass->commonTranslations[translationIndex], 1.0f) & MOBY_SEQ_XYZ_MASK)) {
            key->packed = packedComponents & MOBY_SEQ_XYZ_MASK;
            translationCount++;
            key->index = translationIndex;
            key++;
        }
    }

    if ((uint32_t)key & 0xf)
        (key++)->packed = 0;

    pose->transKeys = translationCount;
    pose->jointBytes = rotationBytes;
    pose->qwords = ((uint8_t *)key - (uint8_t *)&pose->joints[0]) >> 4;
    pose->scaleKeys = scaleCount;
    pose->transOffset = (rotationCount + scaleCount) << 3;
    pose->rateHi = 0;
    pose->time = 0;
    pose->rateLo = 0;
}


void Hero_SpawnWaterRings(int32_t resetRange, int32_t interval)
{
    HeroState *hero = &Hero;

    if (interval < ++hero->waterRingTimer) {
        Vec4 ringPosition;
        float low = -0.05f;
        float high = 0.05f;

        ringPosition.x = hero->position.x + MB_randRange(low, high);
        ringPosition.y = hero->position.y + MB_randRange(low, high);
        ringPosition.z = hero->waterHeight;
        float scale = MB_randRange(0.4f, 0.6f);
        SpawnPart_045(&ringPosition, &hero->waterHeight, -1, scale, 5250.0f);
        hero->waterRingTimer = MB_rand(resetRange);
    }
}

void Hero_SpawnWaterWake(int32_t resetRange, int32_t interval)
{
    Vec4 velocity;
    Vec4 position;
    float angle;
    int32_t side;
    HeroState *hero;

    if (interval < ++Hero.waterWakeTimer) {
        for (side = 0; side < 2; side++) {
            if (side == 0)
                angle = FastAddRots(Hero.rotation.z, 0.785398f);

            else
                angle = FastSubRots(Hero.rotation.z, 0.785398f);

            hero = &Hero;
            velocity.x = FastAngleSinF(angle) * (frameTime * 0.6f);
            velocity.y = FastAngleCosF(angle) * (frameTime * 0.6f);
            velocity.z = 0.0f;
            position.x = hero->position.x + velocity.x * 18.0f;
            position.y = hero->position.y + velocity.y * 18.0f;
            position.z = hero->waterHeight;
            velocity.x -= FastAngleSinF(hero->rotation.z) * (frameTime * 1.5f);
            velocity.y -= FastAngleCosF(hero->rotation.z) * (frameTime * 1.5f);

            float scale = MB_randRange(0.4f, 0.5f);
            float speed = -2.0f;
            if (side == 0)
                speed = 2.0f;

            SpawnPart_046(&position, &velocity, (int32_t)&hero->waterHeight, scale, speed);

            if (resetRange)
                hero->waterWakeTimer = MB_rand(resetRange);

            else
                hero->waterWakeTimer = 0;
        }
    }
}

void Hero_SpawnWaterDrops(int32_t resetRange, int32_t interval)
{
    HeroState *hero = &Hero;

    if (interval < ++hero->waterDropTimer) {
        Vec4 position;
        Vec4 velocity;
        float angle;
        float speed;
        int32_t timer;

        position.x = hero->position.x + MB_randRange(-0.15f, 0.15f) + hero->displacement.x * 8.0f;
        position.y = hero->position.y + MB_randRange(-0.15f, 0.15f) + hero->displacement.y * 8.0f;
        position.z = hero->waterHeight + 0.1f;

        angle = MB_randRot();
        speed = MB_randRange(frameTime * 0.0f, frameTime * 3.0f);
        velocity.x = FastAngleSinF(angle) * speed + hero->displacement.x * 0.75f;
        velocity.y = FastAngleCosF(angle) * speed + hero->displacement.y * 0.75f;
        velocity.z = MB_randRange(frameTime * 3.0f, frameTime * 6.5f);

        timer = MB_randRangeInt(0x5A, 0x78);
        if (hero->waterDepth < 0.25f)
            SpawnPart_035(&position, &velocity, 3, timer);

        else
            SpawnPart_035(&position, &velocity, 1, timer);

        Hero.waterDropTimer = MB_rand(resetRange);
    }
}

void Hero_SpawnWaterBubbles(int32_t count, int32_t mode)
{
    Vec4 position;
    Vec4 velocity;
    int32_t index;
    HeroState *hero;

    for (index = 0; index < count; index++) {
        hero = &Hero;

        if (mode == 0) {
            position.x = hero->position.x + MB_randRange(-0.1f, 0.1f);
            position.y = hero->position.y + MB_randRange(-0.1f, 0.1f);
            position.z = hero->position.z + MB_randRange(-0.5f, 0.1f);
        }

        else if (mode == 1) {
            if ((index & 1) == 0)
                MB_GetBonePos(hero->moby, 0, &position);

            else
                MB_GetBonePos(hero->moby, 0xE, &position);
        }

        else if (mode == 2) {
            if ((index & 1) == 0)
                MB_GetBonePos(hero->moby, 0x17, &position);

            else
                MB_GetBonePos(hero->moby, 0x16, &position);
        }

        CopyVec4Inline(&velocity, &hero->displacement);

        if (hero->state == 0x34)
            FastVec3Scale(&velocity, &velocity, 1.15f);

        else
            FastVec3Scale(&velocity, &velocity, 0.7f);

        velocity.x += MB_randRange(frameTime * -0.4f, frameTime * 0.4f);
        velocity.y += MB_randRange(frameTime * -0.4f, frameTime * 0.4f);
        velocity.z += MB_randRange(-frameTime, frameTime * 0.0f);

        SpawnPart_034(&position, (Vec3 *)&velocity, MB_randRange(4200.0f, 7350.0f), -1.0f);
    }
}

void Hero_SpawnWaterSplash(int32_t puffCount, int32_t debrisCount, int32_t flash)
{
    Vec4 velocity;
    Vec4 position;
    float angle;
    float speed;
    int32_t color;
    int32_t lifetime;
    int32_t debrisIndex;
    int32_t puffIndex;

    if (flash) {
        CopyVec4Inline(&velocity, &Hero.position);
        velocity.z = Hero.waterHeight;
        M775_SpawnSplash(&velocity, 2.25f);
    }

    for (puffIndex = 0; puffIndex < puffCount; puffIndex++) {
        velocity.x = Hero.position.x + MB_randRange(-0.3f, 0.3f);
        velocity.y = Hero.position.y + MB_randRange(-0.3f, 0.3f);
        velocity.z = Hero.waterHeight;
        SpawnPart_045(&velocity, &Hero.waterHeight, -1, MB_randRange(0.3f, 0.6f), 5250.0f);
    }

    for (debrisIndex = 0; debrisIndex < debrisCount; debrisIndex++) {
        angle = MB_randRot();
        speed = MB_randRange(frameTime * 0.0f, frameTime * 3.0f);
        velocity.x = FastAngleSinF(angle) * speed;
        velocity.y = FastAngleCosF(angle) * speed;
        velocity.z = MB_randRange(frameTime * 3.0f, frameTime * 8.0f);
        position.x = Hero.position.x + velocity.x * 8.0f;
        position.y = Hero.position.y + velocity.x * 8.0f;
        position.z = Hero.waterHeight - MB_randRange(0.0f, 0.2f);
        color = MB_rand(2);
        lifetime = MB_randRangeInt(0x5A, 0x78);
        SpawnPart_035(&position, &velocity, color, lifetime);
    }
}


void Hero_SetTweaker0(float gain, float damp)
{
    HeroTweaks[0].gain = gain;
    HeroTweaks[0].damp = damp;
}

void Hero_SetTweaker1(float gain, float damp)
{
    HeroTweaks[1].gain = gain;
    HeroTweaks[1].damp = damp;
}

void Hero_SetTweaker2(float gain, float damp)
{
    HeroTweaks[2].gain = gain;
    HeroTweaks[2].damp = damp;
}

void Hero_SetTweaker3(float gain, float damp)
{
    HeroTweaks[3].gain = gain;
    HeroTweaks[3].damp = damp;
}

int32_t Hero_ProbeLineHit(float *distance, float height, float length)
{
    Vec4 start, end;
    Hero_GetPolarOffset(&start, Hero.collRadius - 0.02f, 0.0f, height);
    Hero_GetPolarOffset(&end, length, 0.0f, height);
    if (CollLine(&start, &end, 2, 0, 0)) {
        if (distance)
            *distance = FastVec3DistLen(&Hero.position, &MemSlots.collisionPoint);
        return 1;
    }
    return 0;
}

#include "stddef.h"

void Hero_UpdateCrateTargeting(void)
{
    HeroState *hero = &Hero;
    HeroTweaker *stateTweaks;
    HeroTweaker *hitTweaks;
    Vec4 *heroPosition;
    HeroState *hitHero;
    float probeHeight, probeLength, bend, stateScaleSq, scaleSq;
    hero->weaponLowered = 0;
    if (hero->heldItemAnimations == 0)
        return;
    if (Hero_GetGadgetMoby(0) == GADGET_TRESPASSER)
        return;
    if (hero->state == HERO_STATE_ROCKET_HOVER) {
        stateTweaks = HeroTweaks;
        stateScaleSq = transStepScaleSq;
        stateTweaks[9].target.y = -0.349065840f;
        stateTweaks[9].gain = stateScaleSq * 0.05f;
        stateTweaks[9].damp = stateScaleSq * 0.3f;
    }
    probeLength = 1.29999995f;
    if (hero->weaponLowered != 0)
        probeLength = 1.5999999f;
    probeHeight = 0.569999993f;
    if (hero->itemAnimActive != 0)
        probeHeight = 0.699999988f;
    if (Hero_ProbeLineHit(0, probeHeight, probeLength) == 0)
        return;
    if (hero->itemAnimActive != 0) {
        if (CollOutput.pMoby != 0) {
            if (MB_isCrate(CollOutput.pMoby) != 0)
                return;
        }
    }
    scaleSq = transStepScaleSq;
    hitTweaks = HeroTweaks;
    hitTweaks[9].gain = scaleSq * 0.05f;
    hitTweaks[9].damp = scaleSq * 0.3f;
    heroPosition = &HeroPosition;
    bend = FastVec3Dist(heroPosition, &CollOutput.ip);
    hitHero = (HeroState *)((char *)heroPosition - offsetof(HeroState, position));
    bend = bend - hitHero->collRadius;
    bend = (1.29999995f - bend) / 1.29999995f;
    bend = bend * 1.25f;
    bend = bend * -1.22173047f;
    if (bend > -0.523598790f)
        bend = -0.523598790f;
    if (bend < -1.22173047f)
        bend = -1.22173047f;
    hitTweaks[9].target.y = bend;
    hitHero->weaponLowered = 1;
}


void Hero_ClearBlock(void)
{
    HeroState *hero = &Hero;
    int32_t i;

    hero->idlePitchTarget = 0.0f;
    hero->idleYawTarget = 0.0f;

    for (i = 0; i < 4; i++) {
        // Steps the whole Hero by one entry so blockEntries[0] lands on blockEntries[i].
        HeroState *entryView = (HeroState *)((char *)hero + i * sizeof(HeroBlockEntry));

        entryView->blockEntries[0].first = 0;
        entryView->blockEntries[0].second = 0;
    }
}

void Hero_UpdateCheatTweaks(void)
{
    float pitchTargetRadians, randomBlendFactor;
    int32_t animSequence;
    int32_t minDelayFrames;

    if (CheatsActivated[3] != 0 && Hero.items[3].moby2 != 0) {
        HeroTweaks[18].scale = HeroItemScale;
    }
    HeroTweaks[17].scale = HeroHeadScale;
    if (CheatsActivated[1] != 0) {
        Delt(HeroHeadScale, 1.57f, 0.05f);
    } else {
        Delt(HeroHeadScale, 0.92f, 0.05f);
    }
    if (Hero.forwardDropDetected != 0 && 1.4f < Hero.forwardDropDistance && 1.0f < Hero.wallProbeDistance) {
        Hero_SetTweaker3(transStepScaleSq * 0.015f, transStepScaleSq * 0.3f);
        pitchTargetRadians = Hero.forwardDropDistance * 1.5f * 0.017453292f + 0.19198622f;
        if (0.47123888f < pitchTargetRadians)
            pitchTargetRadians = 0.47123888f;
        if ((1.0f - Hero.forwardDropClearance) * 35.0f * 0.017453292f < pitchTargetRadians)
            pitchTargetRadians = (1.0f - Hero.forwardDropClearance) * 35.0f * 0.017453292f;
        HeroTweaks[3].target.y = pitchTargetRadians;
        Hero_SetTweaker1(transStepScaleSq * 0.008f, transStepScaleSq * 0.3f);
        HeroTweaks[1].target.y = HeroTweaks[3].target.y * 0.7f;
        return;
    }
    if (Hero.state != HERO_STATE_IDLE)
        return;
    animSequence = Hero.moby->animationId;
    if ((uint8_t)animSequence >= 3 && (uint8_t)animSequence != 0x3A)
        return;
    if (Hero.trackedTargetMoby != 0)
        return;
    if ((uint32_t)(animSequence - 1) < 2) {
        minDelayFrames = FastScaleRoundInt(40);
        Hero.headLookTimer = MB_randRangeInt(minDelayFrames, FastScaleRoundInt(70));
    }
    if (FastDecTimer(Hero.headLookTimer) != 0) {
        Hero.idlePitchTarget = -MB_randRange(-0.15707964f, 0.43633232f);
        Hero.idleYawTarget = MB_randRange2(0.34906584f, 0.99483764f);
        randomBlendFactor = MB_randRange(0.0f, 1.0f);
        Hero.idleLookEaseRate = Lerp(0.015f, 0.007f, randomBlendFactor);
        Hero.idleLookDamping = Lerp(0.29f, 0.3f, randomBlendFactor);
        minDelayFrames = FastScaleRoundInt(90);
        Hero.headLookTimer = MB_randRangeInt(minDelayFrames, FastScaleRoundInt(200));
        Hero.headLookTimer += FastFloatToInt((float)FastScaleRoundInt(80) * randomBlendFactor);
    }
    if ((uint32_t) Hero.moby->animationId - 1 < 2) {
        if (0.34906584f < Hero.idleYawTarget)
            Hero.idleYawTarget = 0.34906584f;
        else if (Hero.idleYawTarget < -0.34906584f)
            Hero.idleYawTarget = -0.34906584f;
        if (0.2617994f < Hero.idlePitchTarget)
            Hero.idlePitchTarget = 0.2617994f;
        if (Hero.idlePitchTarget < 0.0f)
            Hero.idlePitchTarget = 0.0f;
    }
    Hero_SetTweaker3(Hero.idleLookEaseRate, Hero.idleLookDamping);
    HeroTweaks[3].target.z = Hero.idleYawTarget;
    HeroTweaks[3].target.y = Hero.idlePitchTarget;
    Hero_SetTweaker1(transStepScaleSq * 0.008f, transStepScaleSq * 0.3f);
    HeroTweaks[1].target.z = HeroTweaks[3].target.z * 0.52f;
    HeroTweaks[1].target.y = HeroTweaks[3].target.y * 0.55f;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hero1", Hero_UpdateIdleLook);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hero1", Hero_UpdateLookAtTarget);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hero1", Hero_UpdateTiltWobbleFx);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hero1", Hero_UpdateLedge);

void Hero_ResetIfTypeThree(void)
{
    if (Hero.type == HERO_TYPE_HOLOGUISE)
        Hero_RevertToRatchet();
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hero1", Hero_HandleGroundType);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hero1", Hero_CheckLedgeGrab);




int32_t Hero_CheckLedgeAhead(Vec4 *ledgeProbeOrigin, float *facingYaw)
{
    Vec4 probe, top, low, wall, edge;
    float drop, fwd, probeHeight, reach;
    float yawToLedge, wallYaw, wallNormalOffset, step, topMargin, maxSlope, one, five, half, inc, limit;
    int32_t found, hit, forwardProbeIndex, wallProbeIndex, material;

    if (Hero.onMagnerail == 2)
        return 0;

    drop = -0.7f;
    fwd = 0.3f;
    probeHeight = 1.5f;
    reach = 1.15f;
    wallYaw = 0.0f;
    found = 0;
    CopyVec4Inline(&probe, ledgeProbeOrigin);
    step = 0.25f;
    forwardProbeIndex = 0;
    topMargin = 0.15f;
    maxSlope = 0.34906584f; 
    probe.x += FastAngleSinF(Hero.rotation.z) * Hero.collRadius;
    probe.y += FastAngleCosF(Hero.rotation.z) * Hero.collRadius;
    do {
        probe.x += FastAngleSinF(Hero.rotation.z) * fwd * step;
        probe.y += FastAngleCosF(Hero.rotation.z) * fwd * step;
        CopyVec4Inline(&top, &probe);
        top.z += probeHeight + topMargin;
        CopyVec4Inline(&low, &probe);
        low.z += reach;
        if (CollLine(&top, &low, 4, Hero.moby, 0)) {
            material = CollHotspot();
            if (material != 9 && material != 12) {
                if (FastArcTan(CollOutput.normal.z, FastVec3Length(&CollOutput.normal.x)) < maxSlope)
                    found = 1;
            }
        }
        forwardProbeIndex++;
        if (found)
            break;
    } while (forwardProbeIndex < 4);
    if (!found)
        return 0;
    if (ledgeProbeOrigin->z + probeHeight < CollOutput.ip.z)
        return 0;

    CopyVec4Inline(&top, &CollOutput.ip);
    yawToLedge = FastArcTan(top.x - ledgeProbeOrigin->x, top.y - ledgeProbeOrigin->y);
    if (top.z - Hero.groundHeight < 1.8f)
        return 0;

    
    five = 5.0f;
    one = 1.0f;
    hit = 0;
    for (wallProbeIndex = 0; wallProbeIndex < 5; wallProbeIndex++) {
        CopyVec4Inline(&low, ledgeProbeOrigin);
        CopyVec4Inline(&wall, &top);
        OffsetCircleInline(&wall, yawToLedge, Hero.collRadius);
        wall.z += drop * (one - wallProbeIndex / five);
        low.z = wall.z;
        if (CollLine(&low, &wall, 2, 0, 0)) {
            hit = 1;
            wallYaw = FastArcTan(CollOutput.normal.x, CollOutput.normal.y);
            break;
        }
    }
    if (!hit)
        return 0;

    if (FastDiffRots(*facingYaw, FastAddRots(wallYaw, 3.14159274f)) < 1.13446403f) {
        
        limit = 2.4f;
        inc = 0.07f;
        wallNormalOffset = 0.0f;
        half = 0.5f;
        do {
            CopyVec4Inline(&wall, &top);
            wall.z = top.z;
            wall.x += FastAngleSinF(wallYaw) * wallNormalOffset;
            wall.y += FastAngleCosF(wallYaw) * wallNormalOffset;
            CopyVec4Inline(&low, &wall);
            wall.z += half;
            low.z -= half;
            if (CollLine(&wall, &low, 4, Hero.moby, 0)) {
                wallNormalOffset += inc;
                continue;
            }
            
            CopyVec4Inline(&edge, &wall);
            wallNormalOffset = inc * half;
            wallNormalOffset = -wallNormalOffset;
            edge.z = top.z;
            edge.x += FastAngleSinF(wallYaw) * wallNormalOffset;
            edge.y += FastAngleCosF(wallYaw) * wallNormalOffset;
            if (0.52359879f < FastDiffRots( FastAddRots(wallYaw, 3.14159274f), *facingYaw))
                return 0;
            return 1;
        } while (wallNormalOffset < limit);
    }
    return 0;
}

MobyInstance *Hero_HandGadgetID(int32_t slot)
{
    // Steps the whole Hero by one item slot so items[0] lands on items[slot].
    HeroState *slotView = (HeroState *)((char *)&Hero + slot * sizeof(HeroItemSlot));

    if (slotView->items[0].state == 2)
        return slotView->items[0].moby;

    return 0;
}

int32_t Hero_GetGadgetMoby(int32_t slot)
{
    // Steps the whole Hero by one item slot so items[0] lands on items[slot].
    HeroState *slotView = (HeroState *)((char *)&Hero + slot * sizeof(HeroItemSlot));

    if (slotView->items[0].state == 2)
        return slotView->items[0].itemId;

    return -1;
}

int32_t Hero_GetGadgetMoby(int32_t slot);

int32_t Hero_IsWeaponGroupB(int32_t slot)
{
    int32_t gadget = Hero_GetGadgetMoby(slot);
    if (gadget == GADGET_MINE_GLOVE || gadget == GADGET_BOMB_GLOVE || gadget == GADGET_GLOVE_OF_DOOM || gadget == GADGET_INFLATO_RATCHET)
        return 1;

    return 0;
}

int32_t Hero_GetGadgetMoby(int32_t slot);

int32_t Hero_IsWeaponGroupA(int32_t slot)
{
    return (uint32_t)(Hero_GetGadgetMoby(slot) - GADGET_SONIC_SUMMONER) < 3;
}

int32_t Hero_IsWearingBoots(int32_t slot)
{
    return (uint32_t)(Hero_GetGadgetMoby(slot) - GADGET_MAGNE_BOOTS) < 2;
}

int32_t Hero_IsInSpecialMovementState(void)
{
    if ((uint32_t)(Hero.stateType - HERO_STATE_TYPE_SWIM) < 2 || Hero.state == HERO_STATE_DROWN || Hero.state == HERO_STATE_ELECTRIC_DEATH_UNDER || Hero.state == HERO_STATE_GET_HIT_UNDER || Hero.state == HERO_STATE_GET_HIT_SURF)
        return 1;

    return 0;
}

int32_t Hero_DefaultByteIfFF(MobyInstance *moby, int32_t animation)
{
    if (animation == 0xFF)
        animation = moby->previousAnimationId;

    return animation;
}

extern const HeroJointSelection HeroJoint9Selection __attribute__((section(".rodata"), aligned(16))) = {
    {0, 1, 2, 3, 4, 5, 6, 29, 30}
};

int32_t Hero_GetGadgetAnimBlend(int32_t animation, float *pitch)
{
    *pitch = 0.0f;
    switch (animation) {
    case HERO_ANIM_UNK_55:
        *pitch = -0.9599311f;
        return 1;
    case HERO_ANIM_UNK_49:
    case HERO_ANIM_UNK_50:
    case HERO_ANIM_UNK_74:
    case HERO_ANIM_UNK_75:
    case HERO_ANIM_UNK_80:
    case HERO_ANIM_WADE_STRUGGLE:
    case HERO_ANIM_UNK_109:
    case HERO_ANIM_UNK_110:
        return 1;
    case HERO_ANIM_SIDEFLIP_RIGHT:
    case HERO_ANIM_SIDEFLIP_LEFT:
    case HERO_ANIM_BACKFLIP:
        if (25.0f < Hero.animFrame)
            *pitch = -1.3089969f;

        return 1;
    }
    return 0;
}

enum { HERO_HISTORY_COUNT = 32 };

float Hero_GetRotationHistory(int32_t framesAgo)
{
    if (framesAgo >= HERO_HISTORY_COUNT)
        framesAgo = HERO_HISTORY_COUNT - 1;
    if (framesAgo > Hero.rotZHistoryCount)
        framesAgo = Hero.rotZHistoryCount;

    return Hero.rotZHistory[(Hero.rotZHistoryIdx - framesAgo + HERO_HISTORY_COUNT - 1) % HERO_HISTORY_COUNT];
}

#include "stddef.h"

float Hero_ComputeTargetScore(MobyInstance *targetMoby, float yaw, float range, float yawLimit, float pitchLimit, int32_t *rejected)
{
    Vec4 origin;
    HeroState *hero;
    float distance, yawError, angularPenalty, pitchError, angleError, score;

    Vec4 *heroPosition = &HeroPosition;

    *rejected = 0;
    CopyVec4Inline(&origin, heroPosition);
    hero = (HeroState *)((char *)heroPosition - offsetof(HeroState, position));
    if (hero->state == HERO_STATE_JUMP_ATTACK)
        origin.z = hero->groundHeight;

    distance = FastVec3Dist(&origin, &targetMoby->pos);
    if (range < distance)
        *rejected = 1;

    yawError = FastDiffRots(FastArcTan(targetMoby->pos.x - origin.x, targetMoby->pos.y - origin.y), yaw);
    angularPenalty = yawError;
    angleError = yawError;
    pitchError = FastDiffRots(FastArcTan(FastVec3DistLen(&origin, &targetMoby->pos), targetMoby->pos.z - origin.z), 0.0f);
    if (hero->state == HERO_STATE_LOOK || hero->state == HERO_STATE_WEAPON_FIRST_PERSON_VIEW) {
        GAMECAMERA *camera = &GameCamera;
        float cameraYawError = FastDiffRots(FastArcTan(targetMoby->pos.x - camera->position.x, targetMoby->pos.y - camera->position.y), camera->rot.z);
        pitchError = FastDiffRots(FastArcTan(FastVec3DistLen(&camera->position, &targetMoby->pos), targetMoby->pos.z - camera->position.z), -camera->rot.y);
        angleError = pitchError;
        angularPenalty = cameraYawError + pitchError;
        if (pitchError < cameraYawError)
            angleError = cameraYawError;
    }

    if (0.0f < yawLimit && yawLimit < angleError)
        *rejected = 1;
    if (0.0f < pitchLimit && pitchLimit < pitchError)
        *rejected = 1;

    score = distance + angularPenalty * distance;
    if (MB_isCrate(targetMoby))
        score += 7.0f;

    return score;
}


float Hero_ComputeTargetScore(MobyInstance *moby, float heading, float range, float coneAngle, float elevationLimit, int32_t *rejected);

MobyInstance *Hero_GetAutoTargetMoby(float range, float heading, float coneAngle, float elevationLimit)
{
    MobyInstance *best = 0;
    float bestScore = 1.0e8f;
    int32_t index = 0;
    MobyInstance *candidate;

    while ((candidate = ActiveMobies[index]) != 0) {
        TargetVars *targetVars = MB_getTargetVars(candidate);

        if (targetVars != 0 && targetVars->hitPoints != 0.0f && (candidate->modeBits & CAN_BE_AUTO_TARGETED)) {
            int32_t rejected;
            float score = Hero_ComputeTargetScore(candidate, heading, range, coneAngle, elevationLimit, &rejected);

            if (rejected == 0 && score < bestScore) {
                bestScore = score;
                best = candidate;
            }
        }

        index++;
    }

    return best;
}

int32_t Hero_GetOverlayAnimId(int32_t overlay)
{
    switch (overlay) {
    case 1:
        return 121;
    case 2:
        return 119;
    case 3:
        return 117;
    default:
        return 0;
    }
}

void Hero_UpdateOverlayAnimLayer(void)
{
    int32_t enabled, animation, itemId, heroAnimation;
    float speed, blendBase;
    TargetVars *targetVars;
    AnimLayer *layer;
    AnimLayer *reloadedLayer;

    animation = 0;
    speed = 1.0f;
    enabled = 0;
    if (Hero.trackedTargetMoby) {
        enabled = 1;
        targetVars = MB_getTargetVars(Hero.trackedTargetMoby);
        animation = HERO_ANIM_FACE_SCHEMING;
        if (targetVars && targetVars->lookAtMeExpression) {
            animation = Hero_GetOverlayAnimId(targetVars->lookAtMeExpression);
            if (Hero.stateType == HERO_STATE_TYPE_RUN)
                speed = 0.7f;
        }
    }
    if (Hero.faceExpressionTimer) {
        enabled = 1;
        animation = Hero_GetOverlayAnimId(Hero.faceExpression);
    }
    if (Hero.health == 1) {
        enabled = 1;
        heroAnimation = Hero.moby->animationId;
        if (heroAnimation == HERO_ANIM_LOW_HEALTH_IDLE || heroAnimation == HERO_ANIM_COLLECT_GOLD_BOLT || heroAnimation == HERO_ANIM_LOW_HEALTH_SWEATING) {
            if (!Hero.animChanging)
                enabled = 0;
        }
        speed = 0.8f;
        animation = HERO_ANIM_FACE_EARS_DOWN;
    }
    if (Hero.stateType == HERO_STATE_TYPE_SWIM && !UnlockableItems[GADGET_O2_MASK]) {
        enabled = 1;
        animation = HERO_ANIM_FACE_CHEEKS_BLOWN;
        blendBase = FastIntToFloat(Hero.oxygen) / FastIntToFloat(10000);
        blendBase = 1.0f - blendBase;
        speed = blendBase + 0.25f;
        if (1.0f < speed)
            speed = 1.0f;
    }
    itemId = Hero_GetGadgetMoby(0);
    if ((uint32_t)(itemId - GADGET_BOLT_GUN) < 2 || itemId == GADGET_TESLA_CLAW) {
        if (Hero.itemAnimActive) {
            speed = 0.8f;
            enabled = 1;
            animation = HERO_ANIM_FACE_ANGRY;
        }
    }
    if (enabled) {
        if (!Hero.faceAnimLayer) {
            Hero.faceAnimLayer = MB_AllocAnimLayer(Hero.moby, 0x18);
            Hero.faceAnimLayer->weight = 0.0f;
        }
    }

    else {
        if (!Hero.faceAnimLayer)
            return;
        if (Delt(Hero.faceAnimLayer->weight, 0.0f, transStepScale * 0.05f) == 0.0f)
            MB_FreeAnimLayer(Hero.moby, &Hero.faceAnimLayer);
    }
    layer = Hero.faceAnimLayer;
    if (layer && enabled) {
        Delt(layer->weight, speed, transStepScale * 0.05f);
        reloadedLayer = Hero.faceAnimLayer;
        if (reloadedLayer->curSeq != animation) {
            MB_StartAnimLayer(Hero.moby, Hero.faceAnimLayer, animation, 0, FastScaleRoundInt(8), 1);
        }

    else {
            MB_UpdateAnimLayer(Hero.moby, reloadedLayer);
        }
    }
}


AnimLayer *MB_AllocAnimLayer(MobyInstance *moby, int32_t slot);
void MB_FreeAnimLayer(MobyInstance *moby, AnimLayer **layer);
void MB_StartAnimLayer(MobyInstance *moby, AnimLayer *layer, int32_t seq, int32_t frame, int32_t frames, int32_t update);

// Joint frame buffers of the gadget arm layers: two frames of 0x400 bytes per layer.
extern uint8_t HeroGadgetLayerFrames[0x1000];

// Blends the arm animation layers that follow the held gadget in and out, and keeps their frames in step with the hero's.
void Hero_UpdateGadgetAnimLayers(void)
{
    int32_t layerIndex;

    for (layerIndex = 0; layerIndex < 2; layerIndex++) {
        HeroState *hero = &Hero;
        AnimLayer *layer;
        int32_t sequenceChanged;
        struct {
            int16_t value;
        } changing;
        int32_t aiming;
        int32_t index;
        int32_t frame;
        float aimPitch;
        AnimLayer *current = Hero.gadgetAnimLayers[layerIndex];

        if (current != 0 && current->fadingOut != 0) {
            if (Delt(current->weight, 0.0f, transStepScale * 0.1f) == 0.0f)
                MB_FreeAnimLayer(hero->moby, &Hero.gadgetAnimLayers[layerIndex]);
        }

        else {
            int32_t animationCount = hero->heldItemAnimations;
            int32_t wanted = 0;

            if (animationCount != 0 && (layerIndex == 0 || animationCount == 2))
                wanted = 1;

            {
                HeroState *owner = &Hero;

                if (owner->handItemHidden != 0) {
                    AnimLayer *cancelled;

                    wanted = 0;
                    cancelled = Hero.gadgetAnimLayers[layerIndex];

                    if (cancelled != 0)
                        cancelled->fadingOut = 1;
                }
            }

            if (wanted) {
                HeroState *owner = &Hero;

                if (Hero.gadgetAnimLayers[layerIndex] == 0) {
                    AnimLayer *allocated = MB_AllocAnimLayer(owner->moby, HeroGadgetLayerSlots[layerIndex]);

                    Hero.gadgetAnimLayers[layerIndex] = allocated;
                    allocated->weight = 0.0f;
                    Hero.gadgetAnimLayers[layerIndex]->animClass = MobyClasses[(uint8_t)MobyClassLookup[layerIndex + 1]];
                }
            }

            else {
                HeroState *owner = &Hero;
                AnimLayer *fading = Hero.gadgetAnimLayers[layerIndex];

                if (fading == 0)
                    continue;

                if (Delt(fading->weight, 0.0f, transStepScale * 0.1f) == 0.0f)
                    MB_FreeAnimLayer(owner->moby, &Hero.gadgetAnimLayers[layerIndex]);
            }
        }

        {
            HeroState *owner = &Hero;
            MobyInstance *heroMoby;

            layer = Hero.gadgetAnimLayers[layerIndex];

            if (layer == 0)
                continue;

            heroMoby = owner->moby;
            sequenceChanged = heroMoby->updateId != heroMoby->animationId;

            if (owner->heldItemAnimLayer[0] != 0 && owner->armLayerFade == 0)
                Delt(layer->weight, 0.0f, transStepScale * 0.1f);

            else if (layer->fadingOut == 0)
                Delt(layer->weight, 1.0f, transStepScale * 0.1f);
        }

        changing.value = 0;

        if (sequenceChanged) {
            HeroState *owner = &Hero;

            if (owner->animChanging != 0) {
                int32_t target = Hero_GetAnim(layer->curSeq);

                if (target != Hero_GetAnim(owner->moby->animationId))
                    changing.value = layer->prevSeq != layer->curSeq;
            }
        }

        layer->sequenceChanging = changing.value;
        aiming = Hero_GetGadgetAnimBlend(hero->moby->animationId, &aimPitch);

        if (aiming != 0 || layer->aimBlending != 0) {
            if (aimPitch != 0.0f) {
                float stepScale = transStepScaleSq;
                HeroTweaker *tweaks = HeroTweaks;

                tweaks[9].target.y = aimPitch;
                tweaks[8].target.y = aimPitch;
                tweaks[9].gain = stepScale * 0.05f;
                tweaks[9].damp = stepScale * 0.3f;
                tweaks[8].gain = stepScale * 0.05f;
                tweaks[8].damp = stepScale * 0.3f;
            }

            if (aiming != 0 && (layer->aimBlending == 0 || layer->curSeq != 0)) {
                if (layer->prevSeq == layer->curSeq || 0.5f < layer->blend) {
                    layer->prevSeq = layer->curSeq;
                    layer->prevFrame = layer->curFrame;
                }

                layer->blend = 0.0f;
                layer->curSeq = 0;
                layer->curFrame = 0;
                layer->speed = 1.0f;
                layer->frameScale = 1.0f / (float)FastScaleRoundInt(15);
                layer->aimBlending = 1;
                layer->aimBlendStarted = 0;
            }

            if (aiming == 0) {
                if (layer->aimBlendStarted == 0) {
                    MobyInstance *heroMoby = hero->moby;

                    layer->curSeq = Hero_DefaultByteIfFF(heroMoby, heroMoby->animationId);
                    layer->curFrame = 0;
                    layer->aimBlendStarted = 1;
                    layer->blend = 0.0f;
                    layer->speed = 0.0f;
                }

                else {
                    float blend = layer->blend + transStepScale * 0.1f;

                    layer->blend = blend;

                    if (1.0f < blend)
                        layer->blend = 1.0f;

                    if (layer->blend == 1.0f)
                        layer->aimBlending = 0;
                }
            }

            else
                layer->speed = 1.0f;

            for (frame = 0; frame < 2; frame++) {
                uint8_t *sequences = &layer->prevSeq;
                uint8_t *fromBuffer = &layer->prevFromBuffer;

                if (sequences[frame] < 0x17) {
                    fromBuffer[frame] = 1;
                    (&layer->prevFrameData)[frame] = HeroGadgetLayerFrames + (layerIndex * 0x800 + frame * 0x400);
                }

                else
                    fromBuffer[frame] = 0;
            }

            MB_UpdateAnimLayer(hero->moby, layer);
        }

        else {
            if (layer->sequenceChanging == 0) {
                HeroState *owner = &Hero;

                for (index = 0; index < 2; index++) {
                    if (!sequenceChanged || index == 1) {
                        MobyInstance *heroMoby = owner->moby;
                        uint8_t *sequences = &layer->prevSeq;

                        // The moby is offset by the index first, so index 0 reads updateId and 1 animationId.
                        sequences[index] = Hero_DefaultByteIfFF(heroMoby, ((MobyInstance *)((uint8_t *)heroMoby + index))->updateId);
                    }
                }
            }

            if (layer->sequenceChanging != 0) {
                float blend = layer->blend + transStepScale * 0.15f;

                layer->blend = blend;

                if (1.0f <= blend) {
                    layer->prevSeq = layer->curSeq;
                    layer->prevFrame = layer->curFrame;
                    layer->sequenceChanging = 0;
                }
            }

            else {
                if (!sequenceChanged)
                    layer->prevFrame = hero->moby->previousAnimationFrame;

                // Both arms are the same; the test on a layer that is never null keeps retail's registers.
                if (layer) {
                    layer->curFrame = hero->moby->animationFrame;
                    layer->blend = hero->moby->animationBlend;
                }

                else {
                    layer->curFrame = hero->moby->animationFrame;
                    layer->blend = hero->moby->animationBlend;
                }
            }

            for (frame = 0; frame < 2; frame++) {
                uint8_t *sequences = &layer->prevSeq;
                uint8_t *fromBuffer = &layer->prevFromBuffer;

                if (sequences[frame] < 0x17) {
                    fromBuffer[frame] = 1;
                    (&layer->prevFrameData)[frame] = HeroGadgetLayerFrames + (layerIndex * 0x800 + frame * 0x400);
                }

                else
                    fromBuffer[frame] = 0;
            }

            MB_UpdateAnimLayer(hero->moby, layer);
        }
    }
}

void Hero_UpdateWeaponReadyAnim(int32_t previous, int32_t current)
{
    if (Hero.type != 0)
        return;

    if (!Hero.itemAnimActive)
        return;

    if (!Hero.weaponUp)
        return;

    if (previous != 0)
        return;

    if (current == 0)
        return;

    int32_t item = Hero_GetGadgetMoby(0);
    int32_t animation = Gadgets[item].readyAnimation;
    if (animation == -1)
        return;

    for (int32_t i = 0; i < 2; i++) {
        if (Hero.heldItemAnimLayer[i] != 0)
            continue;

        if (i == 1 && Hero.heldItemAnimations != 2)
            break;

        AnimLayer *layer = MB_AllocAnimLayer(Hero.moby, HeroGadgetLayerSlots[i]);
        Hero.heldItemAnimLayer[i] = layer;
        if (layer) {
            Hero.armLayerFade = 0;
            layer->weight = 0.0f;
            MB_StartAnimLayer(Hero.moby, layer, animation, 0, FastScaleRoundInt(15), 1);
            layer->speed = 1.0f;
        }
    }
}

void Hero_PlayFiringAnim()
{
    enum { FIRING_ITEM_INVALID = -1, FIRING_ITEM_NONE = 0 };
    int32_t item = Hero_GetGadgetMoby(0);
    if (item == FIRING_ITEM_INVALID || item == FIRING_ITEM_NONE)
        return;

    HeroState *hero = &Hero;
    hero->itemAnimItemId = item;
    int32_t bodyAnimation = Gadgets[item].animation;
    int32_t layerAnimation = Gadgets[item].readyAnimation;
    if (hero->stateType == HERO_STATE_TYPE_CROUCH)
        layerAnimation = Gadgets[item].crouchReadyAnimation;

    hero->itemAnimActive = 1;
    {
        int32_t weaponUp = Gadgets[item].weaponUp;
        hero->weaponUp = weaponUp;
    }
    int32_t blendFrames = FastScaleRoundInt(10);
    if (Gadgets[item].animationCount == 0)
        blendFrames = FastScaleRoundInt(11);

    if (hero->stateType == HERO_STATE_TYPE_IDLE && hero->weaponLowered == 0) {
        hero->itemHoldAnim = bodyAnimation;
        Hero_TransAnim(bodyAnimation, 0, (float)blendFrames);
        return;
    }
    if (layerAnimation == -1)
        return;

    for (int32_t layerIndex = 0; layerIndex < 2 && (layerIndex != 1 || Hero.heldItemAnimations == 2); layerIndex++) {
        if (Hero.heldItemAnimLayer[layerIndex] != 0)
            MB_FreeAnimLayer(Hero.moby, &Hero.heldItemAnimLayer[layerIndex]);

        AnimLayer *layer = MB_AllocAnimLayer(Hero.moby, HeroGadgetLayerSlots[layerIndex]);
        Hero.heldItemAnimLayer[layerIndex] = layer;
        if (layer != 0) {
            Hero.itemHoldAnim = layerAnimation;
            Hero.armLayerFade = 0;
            layer->weight = 1.0f;
            MB_StartAnimLayer(Hero.moby, layer, Hero.itemHoldAnim, 0, blendFrames, 1);
        }
    }
}


void Hero_PlayBackpackIdle(void)
{
    HeroState *hero = &Hero;
    if (hero->itemAnimActive) {
        if (hero->heldItemAnimLayer[0])
            hero->armLayerFade = 1;

        else if (hero->state == HERO_STATE_IDLE) {
            if (hero->moby->animationId == hero->itemHoldAnim) {
                int32_t animation = Hero_GetIdleAnim(0);
                Hero_TransAnim(animation, 0, -2.0f);
            }
        }

        Hero.itemAnimActive = 0;
        Hero.weaponUp = 0;
    }
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hero1", Hero_UpdateFiringAnimLayer);

void Hero_UpdateGadgetAnimLayers(void);
void Hero_UpdateFiringAnimLayer(void);
void Hero_UpdateOverlayAnimLayer(void);

void Hero_UpdateAnimLayers(void)
{
    Hero_UpdateGadgetAnimLayers();
    Hero_UpdateFiringAnimLayer();
    Hero_UpdateOverlayAnimLayer();
}

// Equipped-item globals saved with the game: the wrench and thruster pack were the last items chosen for slots 0 and 3.
extern int32_t SavedWrenchSelected;
extern int32_t SavedThrusterPackSelected;
void ThrusterPack_SpawnFlame(int32_t side);

// Spawns the mobys of the hero's held items that are missing.
void EquipItem(void)
{
    MobyInstance *moby;
    int32_t handItem;
    int32_t slot;
    HeroState *slotOwner;
    int32_t ease;
    MobyInstance *secondaryMoby;
    MobyInstance *mapperMoby;
    MobyInstance *magnetizerMoby;
    MobyInstance *persuaderMoby;
    int32_t backItem;
    int32_t equipped;

    if (Hero.items[0].moby == 0 && gsFrame > Hero.items[0].respawnFrame && (Hero.pendingItem[0] == 0 || Hero.pendingItem[0] == 0x24)) {
        handItem = Hero.selectedItem[0];

        if (handItem == 0) {
            if (SavedWrenchSelected != 0 || (equipped = EquippedItems[0]) == 0)
                handItem = GADGET_WRENCH;

            else
                handItem = equipped;
        }

        LoadMobyModel(Gadgets[handItem].oClass, -1);

        for (ease = 0; ease < 3; ease++) {
            FastMemSet(&Hero.itemEases[ease], 0, sizeof(HeroEase));
            Hero.itemEases[ease].attachJoint = -1;
        }

        Hero.items[0].itemId = handItem;
        slot = Gadgets[handItem].slot;
        // The item slot is reached by offsetting Hero itself, so slotOwner->items[0] is items[slot].
        slotOwner = (HeroState *)((char *)&Hero + slot * sizeof(HeroItemSlot));
        moby = CreateMoby(Gadgets[slotOwner->items[0].itemId].oClass);

        if (moby != 0) {
            moby->drawDistance = 0x20;
            moby->drawn = 1;
            moby->lights = Hero.moby->lights;

            if (moby->pClass->metalCount != 0)
                moby->metal = 0x18;

            slotOwner->items[0].moby = moby;
            slotOwner->items[0].state = 2;

            if (handItem == GADGET_WRENCH) {
                slotOwner->items[0].buttonMask = PAD_SQUARE;
                MB_transAnim(moby, 1, 0, 1);
            }

            else
                slotOwner->items[0].buttonMask = PAD_CIRCLE;

            // The slot address is rebuilt here instead of reusing slotOwner, as retail allocates it.
            Hero.heldItemAnimations = Gadgets[((HeroState *)((char *)&Hero + slot * sizeof(HeroItemSlot)))->items[0].itemId].animationCount;
        }
    }

    if (Hero.items[3].moby == 0) {
        backItem = Hero.selectedItem[3];

        if (backItem == 0) {
            backItem = EquippedItems[3];

            if (backItem == 0)
                backItem = SavedThrusterPackSelected != 0 ? GADGET_ROCKET_PACK : GADGET_HELI_PACK;
        }

        Hero.items[3].itemId = backItem;
        moby = CreateMoby(Gadgets[backItem].oClass);

        if (moby != 0) {
            moby->drawDistance = 0x20;
            moby->drawn = 1;
            moby->lights = Hero.moby->lights;

            if (moby->pClass->metalCount != 0)
                moby->metal = 0x18;

            Hero.items[3].state = 2;
            Hero.items[3].moby = moby;

            if (Hero.hasClank != 0)
                moby->modeBits |= DISABLED | 0x40;

            if (Hero.hasClank == 0 && Hero.items[3].itemId == GADGET_ROCKET_PACK) {
                ThrusterPack_SpawnFlame(0);
                ThrusterPack_SpawnFlame(1);
            }
        }
    }

    if (Hero.items[3].moby2 == 0) {
        moby = CreateMoby(Gadgets[1].oClass);

        if (moby != 0) {
            moby->drawDistance = 0x20;
            moby->drawn = 1;
            moby->lights = Hero.moby->lights;

            if (moby->pClass->metalCount != 0)
                moby->metal = 0x18;

            Hero.items[3].state = 2;
            Hero.items[3].moby2 = moby;

            if (Hero.hasClank != 0)
                moby->modeBits |= DISABLED | 0x40;
        }
    }

    if (Hero.items[2].moby == 0 && (EquippedItems[2] != 0 || Hero.selectedItem[2] != 0)) {
        if (Hero.selectedItem[2] != 0)
            Hero.items[2].itemId = Hero.selectedItem[2];

        else
            Hero.items[2].itemId = EquippedItems[2];

        secondaryMoby = CreateMoby(Gadgets[Hero.items[2].itemId].oClass);

        if (secondaryMoby != 0) {
            secondaryMoby->drawDistance = 0x20;
            secondaryMoby->drawn = 1;
            secondaryMoby->lights = Hero.moby->lights;
            secondaryMoby->modeBits |= NO_UPDATE;
            secondaryMoby->pUpdate = 0;

            if (secondaryMoby->pClass->metalCount != 0)
                secondaryMoby->metal = 0x18;

            secondaryMoby->modeBits |= 0x800;
            Hero.items[2].moby = secondaryMoby;
            Hero.items[2].state = 2;
        }
    }

    if (Hero.items[1].moby == 0 && EquippedItems[1] != 0) {
        Hero.items[1].itemId = EquippedItems[1];
        moby = CreateMoby(Gadgets[EquippedItems[1]].oClass);

        if (moby != 0) {
            moby->drawDistance = 0x20;
            moby->drawn = 1;
            moby->lights = Hero.moby->lights;

            if (moby->pClass->metalCount != 0)
                moby->metal = 0x18;

            Hero.items[1].moby = moby;
            Hero.items[1].state = 2;
        }

        moby = CreateMoby(Gadgets[EquippedItems[1]].secondOClass);

        if (moby != 0) {
            moby->drawDistance = 0x20;
            moby->drawn = 1;
            moby->lights = Hero.moby->lights;

            if (moby->pClass->metalCount != 0)
                moby->metal = 0x18;

            Hero.items[1].moby2 = moby;
            Hero.items[1].state = 2;
        }
    }

    if (Hero.items[4].moby == 0 && UnlockableItems[GADGET_MAPOMATIC] != 0) {
        mapperMoby = CreateMoby(Gadgets[GADGET_MAPOMATIC].oClass);
        Hero.items[4].itemId = GADGET_MAPOMATIC;

        if (mapperMoby != 0) {
            mapperMoby->drawDistance = 0x20;
            mapperMoby->drawn = 1;
            mapperMoby->lights = Hero.moby->lights;

            if (mapperMoby->pClass->metalCount != 0)
                mapperMoby->metal = 0x18;

            Hero.items[4].moby = mapperMoby;
            Hero.items[4].state = 2;
        }
    }

    if (Hero.items[4].moby2 == 0 && UnlockableItems[GADGET_BOLT_GRABBER] != 0) {
        magnetizerMoby = CreateMoby(Gadgets[GADGET_BOLT_GRABBER].oClass);
        Hero.items[4].itemId = GADGET_BOLT_GRABBER;

        if (magnetizerMoby != 0) {
            magnetizerMoby->drawDistance = 0x20;
            magnetizerMoby->drawn = 1;
            magnetizerMoby->lights = Hero.moby->lights;
            Hero.items[4].moby2 = magnetizerMoby;
            Hero.items[4].state = 2;
        }
    }

    if (Hero.items[5].moby == 0 && UnlockableItems[GADGET_PERSUADER] != 0) {
        persuaderMoby = CreateMoby(Gadgets[GADGET_PERSUADER].oClass);
        Hero.items[5].itemId = GADGET_PERSUADER;

        if (persuaderMoby != 0) {
            persuaderMoby->drawDistance = 0x20;
            persuaderMoby->drawn = 1;
            persuaderMoby->lights = Hero.moby->lights;
            Hero.items[5].moby = persuaderMoby;
            Hero.items[5].state = 2;
        }
    }
}

float Mtx3_AbsDiffSum(Mtx3 *reference, Mtx3 *matrix)
{
    float sum = 0.0f;
    for (int32_t row = 0; row < 3; row++) {
        float *matrixElement = (float *)(row * sizeof(Vec4) + (int32_t)matrix);
        float *referenceElement = (float *)(row * sizeof(Vec4) + (int32_t)reference);
        for (int32_t element = 2; element >= 0; element--)
            sum += FastAbsF(*referenceElement++ - *matrixElement++);
    }

    return sum;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hero1", Hero_PushGadgetMtxHistory);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hero1", Hero_UpdateGadgetMobys);

void Hero_KillGadget(int32_t slot, int32_t instant)
{
    {
        // Steps the whole Hero by one item slot so items[0] lands on items[slot].
        HeroState *releaseView = (HeroState *)((char *)&Hero + slot * sizeof(HeroItemSlot));
        releaseView->items[0].respawnFrame = instant;

        if (releaseView->items[0].state != 3) {
            MobyInstance *gadgetMoby = releaseView->items[0].moby;
            releaseView->items[0].state = 3;

            if (gadgetMoby && gadgetMoby->state != 0xFE && gadgetMoby->state != 0xFD && gadgetMoby->pUpdate)
                gadgetMoby->pUpdate(gadgetMoby);
        }
    }

    HeroState *slotView = (HeroState *)((char *)&Hero + slot * sizeof(HeroItemSlot));
    slotView->items[0].state = 0;
    slotView->items[0].itemId = 0;

    if (slotView->items[0].moby) {
        DeleteMoby(slotView->items[0].moby);
        slotView->items[0].moby = 0;
    }

    if (slotView->items[0].moby2 && slot != 3) {
        DeleteMoby(slotView->items[0].moby2);
        slotView->items[0].moby2 = 0;
    }
}

void Hero_SetGadgetSwitchTimerA(int32_t itemId)
{
    switch (itemId) {
    case GADGET_SUCK_CANNON:
    case GADGET_DEVASTATOR:
    case GADGET_VISIBOMB_GUN:
    case GADGET_PYROCITOR:
    case GADGET_RYNO:
        HeroState *hero = &Hero;
        hero->faceExpression = HERO_FACE_WEAPON_READY;
        hero->faceExpressionTimer = FastScaleRoundInt(70);
        break;
    }
}

void Hero_SetGadgetSwitchTimerB(int32_t itemId)
{
    switch (itemId) {
    case GADGET_SUCK_CANNON:
    case GADGET_DEVASTATOR:
    case GADGET_VISIBOMB_GUN:
    case GADGET_TAUNTER:
    case GADGET_BOLT_GUN:
    case GADGET_PYROCITOR:
    case GADGET_WALLOPER:
    case GADGET_TESLA_CLAW:
    case GADGET_HYDRODISPLACER:
    case GADGET_RYNO:
    case GADGET_TRESPASSER:
        Hero.gadgetSwitchTimer = FastScaleRoundInt(70);
        break;
    }
}

int32_t Hero_CanSwitchGadget(void)
{
    if (Hero_GetSpecialStateKind())
        return 0;
    if (gameMode)
        return 0;
    HeroState *hero = &Hero;
    if (hero->type == HERO_TYPE_RATCHET && ((uint32_t)hero->stateType < HERO_STATE_TYPE_LEDGE || hero->stateType == HERO_STATE_TYPE_JUMP))
        return !hero->hotSpotWater;
    return 0;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hero1", Hero_HandleGadgetSwitching);

void Hero_UpdateGadgetSlots(void)
{
    int32_t slot;
    int32_t easeIndex;
    MobyInstance *moby;

    for (slot = 0; slot < 7; slot++) {
        moby = HERO_SLOT_VIEW(slot)->items[0].moby;
        if (moby != 0) {
            switch (HERO_SLOT_VIEW(slot)->items[0].state) {
            case HERO_ITEM_SLOT_READY:
                HERO_SLOT_VIEW(slot)->items[0].readyFrames++;
                Hero_HandleGadgetSwitching(slot);
                if (slot == 0) {
                    for (easeIndex = 0; easeIndex < 3; easeIndex++) {
                        if (Hero.itemEases[easeIndex].joint != -1) {
                            Hero.itemEases[easeIndex].whichMoby = HERO_TWEAK_MOBY_ITEM;
                            hero_SetManipulator(&Hero.itemEases[easeIndex]);
                        }
                    }
                }
                if ((moby->animationFlags & MOBY_ANIMATION_ENDED) && moby->animationId == 0)
                    MB_transAnim(moby, 1, 0, 2);
                break;

            case HERO_ITEM_SLOT_REMOVING:
                HERO_SLOT_VIEW(slot)->items[0].releasedFrames++;
                if ((moby->animationFlags & MOBY_ANIMATION_ENDED) || slot == 1 || slot == 0)
                    Hero_KillGadget(slot, gsFrame + 2);
                break;
            }

            if (moby != 0 && moby->state != MOBY_STATE_DELETED_DYNAMIC && moby->state != MOBY_STATE_DELETED_PERMANENT) {
                if (slot != 6 && moby->pUpdate != 0)
                    moby->pUpdate(moby);
            }
        }

        else
            Hero_HandleGadgetSwitching(slot);
    }
}


void Hero_UpdateGadgets(void)
{
    if (Hero.onMagnerail == 1 || (uint32_t)(Hero.stateType - 0x15) < 2 || Hero_IsInSpecialMovementState()) {
        Hero.itemSelectBlocked = 1;
        Hero.itemUseLocked = 1;
    }

    if (Hero_IsInSpecialMovementState() || Hero.stateType == 0x15 || Hero.stateType == 0x16 || Hero.stateType == 3 || Hero.state == 0x12)
        Hero.inSpecialMoveState = 1;

    else
        Hero.inSpecialMoveState = 0;

    EquipItem();
    Hero_UpdateGadgetMobys();
    Hero_UpdateManipulatorSpin();
    Hero_UpdateGadgetGlows();
    Hero_UpdateGadgetSlots();
}

void SetHeroType(int32_t type, int32_t state, MobyInstance *moby)
{
    Hero_PlayBackpackIdle();
    Hero.forceFirstGadget = 1;
    Hero_UpdateGadgetSlots();
    Hero.moby = Hero.ratchetMoby;
    DeleteMotionBlur(&Hero.trail);
    Hero.moby->collisionDisable = -1;
    Hero_MakeInvisible();
    Hero_KillLoopingSounds();
    Hero_ResetTweakers();
    Hero.type = type;
    Hero.hiddenMoby = moby;
    Hero.moby = moby;
    Hero_UpdateCollisionSize();
    Hero.collTop = Hero.collTopTarget;
    Hero.collBottom = Hero.collBottomTarget;
    Hero.moby->modeBits |= 6;
    Hero.animSpeed = 1.0f;
    Hero.animFrameRate = 1.0f;
    Hero_ClearNextAnim();
    SetMobyLightFromBlender(Hero.moby);
    Hero_UpdateScaleEffect();
    Hero.requestedState = state;

    if (type == HERO_TYPE_CLANK) {
        Hero.vehicleSavedHealth = (uint16_t)Hero.health;
        Hero.health = Hero.clankMaxNanotech;
    }

    Hero_InitBodyState(state, 1);
}

void Hero_RevertToRatchet(void)
{
    Hero_ResetTweakers();
    Hero.type = HERO_TYPE_RATCHET;
    if (Hero.hiddenMoby)
        Hero.hiddenMoby->modeBits &= ~(NO_UPDATE | NO_POST_UPDATE);
    Hero.hiddenMoby = 0;
    if (Hero.transformMoby) {
        DeleteMoby(Hero.transformMoby);
        Hero.transformMoby = 0;
    }
    Hero_KillLoopingSounds();
    MobyInstance *moby = Hero.ratchetMoby;
    Hero.moby = moby;
    CopyVec4Inline(&moby->pos, &Hero.position);
    moby->collisionDisable = 0;
    Hero.animFrameRate = 1.0f;
    Hero_ClearNextAnim();
    if (Hero.state != HERO_STATE_CUSTOM_UI || (gameMode != GAME_MODE_SCENE && gameMode != GAME_MODE_SPACE))
        Hero_InitBodyState(HERO_STATE_IDLE, 1);
}

void FastVec3RSqrtScale(Vec4 *out, Vec4 *direction, float scale);

void Hero_NormalizeThrust(Vec4 *direction, float horizontal, float vertical, int32_t scaleComponents)
{
    if (scaleComponents) {
        direction->x *= horizontal;
        direction->y *= horizontal;
        direction->z *= vertical;
    }

    else {
        FastVec3RSqrtScale(direction, direction, horizontal);
        direction->z = vertical;
    }
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hero1", Hero_HandleDamage);

void HandleHeroDeath(void)
{
    int32_t level = Level;

    LevelDeathCounts[level]++;
    TotalDeathCount++;

    if (Hero.lastDamager != 0 && (int16_t)Hero.lastDamager->oClass == 0x4D && level == 15)
        KilledByLevel15BossFlag = 1;

    Help_ClearUsedSinceDeath();

    MobyInstance *damager = Hero.lastDamager;

    if (damager != 0 && damager->levelFlagIdx != 0xFF) {
        DeathsByLevelAndDamager[Level][damager->levelFlagIdx]++;
        LevelUnkVars[damager->levelFlagIdx]++;
    }

    FadeToBlack(FastScaleRoundInt(16));
    Hero.outOfBounds = 1;
}

enum { WRENCH_CLASS = 0x47 };

int32_t Hero_isMobyWrench(MobyInstance *moby)
{
    if (!moby)
        return 0;

    return (int16_t)moby->oClass == WRENCH_CLASS;
}

#include "stddef.h"

void Hero_UpdateCollisionSize(void)
{
    switch (Hero.type) {
    case HERO_TYPE_RATCHET:
        Hero.collTopTarget = 0.8f;
        Hero.collBottomTarget = 0.7f;
        Hero.collRadiusTarget = 0.45f;
        break;
    case HERO_TYPE_HOLOGUISE:
        Hero.collTopTarget = 0.8f;
        Hero.collBottomTarget = 0.6f;
        Hero.collRadiusTarget = 0.45f;
        break;
    }
    if (Hero.stateType == HERO_STATE_TYPE_JUMP) {
        if (Hero.stateTimer > Hero.takeoffFrame && Hero.pastJumpApex == 0)
            Hero.collBottomTarget = Hero.airCapsuleBottom;
    }

    else if (Hero.state == HERO_STATE_FALL)
        Hero.collBottomTarget = 0.5f;

    else if (Hero.state == HERO_STATE_CROUCH)
        Hero.collTopTarget = 0.35000002f;

    else if ((uint32_t)(Hero.stateType - HERO_STATE_TYPE_SWIM) < 2) {
        Hero.collTopTarget = 0.0f;
        Hero.collBottomTarget = 0.0f;
    }

    else if (Hero.state == HERO_STATE_ICEWATER_FREEZE)
        Hero.collRadiusTarget = 0.8f;
    if (!Hero.wallHit || Hero.prevStateType == HERO_STATE_TYPE_WATER_SURFACE || Hero.stateType == HERO_STATE_TYPE_SWIM || Hero.hotSpotWater || FastVec3DistLen(&Hero.wallContactPoint, &Hero.position) > Hero.collRadius * 0.5f) {
        float *smoothedValues = &Hero.collTop;
        HeroState *hero = (HeroState *)((char *)smoothedValues - offsetof(HeroState, collTop));
        Delt(*smoothedValues, hero->collTopTarget, transStepScale * 0.02f);
        Delt(smoothedValues[1], hero->collBottomTarget, transStepScale * 0.02f);
        AccelDelt(smoothedValues[5], hero->collRadiusTarget, smoothedValues[6], transStepScaleSq * 0.02f, transStepScaleSq * 0.3f, frameTime * 4.0f);
    }
}


void Hero_UpdateMovement(void)
{
    int32_t historyIndex;
    int32_t buttons;
    uint8_t gravityMode;
    HeroState *hero;
    PAD *pad;
    Vec4 *positions;

    gravityMode = Hero_GetSpecialPadState();
    hero = &Hero;
    hero->gravityMode = gravityMode;
    hero->padMagnitude = Hero_GetPadMagnitude();
    hero->wallMoby = 0;
    pad = &padState;
    hero->padStick[0] = pad->analog[2];
    hero->padStick[1] = pad->analog[3];
    if (FastVec3Length(&hero->padStick[0]) < 0.25f) {
        int32_t upButton, rightButton, downButton, leftButton;

        buttons = pad->digitalBits;
        rightButton = (buttons >> PAD_RIGHT_SHIFT) & 1;
        leftButton = (buttons >> PAD_LEFT_SHIFT) & 1;
        downButton = (buttons >> PAD_DOWN_SHIFT) & 1;
        upButton = (buttons >> PAD_UP_SHIFT) & 1;
        leftButton = rightButton - leftButton;
        upButton = downButton - upButton;
        hero->padStick[0] = (float)leftButton;
        hero->padStick[1] = (float)upButton;
    }
    Hero_DoBehavior();

    hero->rotZHistory[hero->rotZHistoryIdx] = hero->rotation.z;
    hero->rotZHistoryIdx = (hero->rotZHistoryIdx + 1) % 32;
    ++hero->rotZHistoryCount;
    if (hero->rotZHistoryCount > 32)
        hero->rotZHistoryCount = 32;

    positions = hero->posHistory;
    historyIndex = hero->posHistoryIdx;
    CopyVec4Inline(&positions[historyIndex], &hero->position);
    hero->posHistoryIdx = (historyIndex + 1) % 32;
    ++hero->posHistoryCount;
    if (hero->posHistoryCount > 32)
        hero->posHistoryCount = 32;

    FastEulerToMtx1(&hero->mtx, &hero->rotation);
    FastMtx4Identity(&hero->gravityMtx.v0.x);
    FastMtx3Transpose(&hero->gravityMtx, &hero->mtx);
    Hero_UpdateCollisionSize();
    Hero_UpdateGroundCollision();
    Hero_UpdateMovementState();
}


float Hero_GetPadMagnitude(void)
{
    float magnitude = FastVec3Length(Hero.padStick);

    if (magnitude > 1.0f)
        magnitude = 1.0f;

    return magnitude;
}

int32_t Hero_AnimFrameInWindow(float frame)
{
    if (frame < Hero.animFrame)
        return Hero.animFrame - frame <= Hero.animFrameWindow;

    return 0;
}

void Hero_ZeroThrustVars(void)
{
    Hero.idealSpeed = 0.0f;
    Hero.storedNeutralSpeed = 0.0f;
}

void Hero_GetIdealThrustFromPad(float scale, int32_t mode)
{
    Vec4 stick;
    float magnitude;
    float horizontal;
    float vertical;
    HeroState *padHero = &Hero;

    stick.y = padHero->padStick[1];
    stick.x = padHero->padStick[0];
    if (mode == 1) {
        if (FastAbsF(stick.y) > 0.7f && FastAbsF(stick.x) < 0.12f)
            stick.x = 0.0f;

        if (FastAbsF(stick.x) > 0.7f && FastAbsF(stick.y) < 0.12f)
            stick.y = 0.0f;
    }
    magnitude = FastVec3Length(&stick.x);
    if (magnitude > 1.0f)
        FastVecDivScalar(&stick, &stick, magnitude);

    if (stick.x == 0.0f && stick.y == 0.0f) {
        Vec4 forward;
        HeroState *idleHero = &Hero;
        idleHero->idealSpeed = 0.0f;
        if (idleHero->gravityMode)
            idleHero->idealRotZ = Hero_GetThrustRelativeToGravity();

        else
            idleHero->idealRotZ = idleHero->rotation.z;

        ClearVec4(&forward);
        forward.x = 1.0f;
        FastVecMtx3Mult(&Hero.moveDirection, &forward, &Hero.moby->transform);
        return;
    }
    HeroState *hero = &Hero;
    hero->idealRotZ = FastArcTan(-stick.y, -stick.x);
    if (mode == 2)
        hero->idealRotZ = FastIntToFloat(FastFloatToInt((hero->idealRotZ + 3.1415927f) * 0.63662f + 0.5f) & 3) * 1.5707964f - 3.1415927f;

    if (mode == 3)
        hero->idealRotZ = FastIntToFloat(FastFloatToInt((hero->idealRotZ + 3.1415927f) * 1.27324f + 0.5f) & 7) * 0.785398f - 3.1415927f;

    if (mode == 4)
        hero->idealRotZ = FastAddRots(hero->idealRotZ, hero->rotation.z);

    else
        hero->idealRotZ = FastAddRots(hero->idealRotZ, HeroYawReference[0]);

    horizontal = stick.x;
    vertical = stick.y;
    stick.y = -horizontal;
    stick.x = -vertical;
    stick.z = stick.w = 0.0f;
    if (MapMirrored)
        stick.y = horizontal;

    FastVecMtx3Mult(&Hero.moveDirection, &stick, &HeroPadBasis);
    Hero.idealSpeed = scale * FastVec3Length(&stick.x);
}


extern HeroJumpSpeedTweaks HeroJumpSpeeds;
void Hero_GetIdealThrustFromPad(float scale, int32_t mode);

void Hero_GetIdealThrustForWalk(void)
{
    Hero_GetIdealThrustFromPad(1.0f, 0);

    if (0.0f < Hero.idealSpeed) {
        if (Hero.idealSpeed < HeroJumpSpeeds.minRunSpeed)
            Hero.idealSpeed = HeroJumpSpeeds.lowStepSpeed * frameTime;

        else
            Hero.idealSpeed = HeroJumpSpeeds.stepSpeed * frameTime;
    }

    if (Hero.state == HERO_STATE_WADE) {
        float scaledSpeed = Hero.idealSpeed * 0.8f;
        float minimumSpeed = frameTime * 2.5f;
        Hero.idealSpeed = scaledSpeed;

        if (scaledSpeed < minimumSpeed)
            Hero.idealSpeed = minimumSpeed;
    }
}

void FastEulerToMtx1(Mtx4 *out, Vec4 *angles);
void DecomposeMtx4ToAng(Mtx4 *matrix, Vec4 *out);

void Hero_RotateByEuler(float xAngle, float yAngle, float zAngle)
{
    Vec4 angles;
    Mtx4 rotationDelta;
    Mtx4 orientation;

    angles.x = xAngle;
    angles.y = yAngle;
    angles.z = zAngle;
    FastEulerToMtx1(&rotationDelta, &angles);
    FastEulerToMtx1(&orientation, &Hero.rotation);
    FastMtxTransform(&orientation, &orientation, &rotationDelta);
    DecomposeMtx4ToAng(&orientation, &Hero.rotation);
}

float AccelDeltAng(float &val, float target, float &speed, float gain, float damp, float limit, int32_t turnDir);

void Hero_Turn3D(float gain, float damping, float limit, int32_t direction)
{
    Vec4 localDirection;
    float zero = 0.0f;

    FastTransformVec4(&localDirection, &Hero.moveDirection, &Hero.gravityMtx);

    float targetAngle = FastArcTan(localDirection.x, localDirection.y);
    float turnAngle = zero;

    Hero.turnDelta = AccelDeltAng(turnAngle, targetAngle, Hero.turnSpeed, gain, damping, limit, direction);
    Hero_RotateByEuler(zero, zero, turnAngle);
}

void Hero_Turn(float gain, float damping, float limit, int32_t direction)
{
    if (Hero.gravityMode)
        Hero_Turn3D(gain, damping, limit, direction);
    else
        Hero.turnDelta = AccelDeltAng(Hero.rotation.z, Hero.idealRotZ, Hero.turnSpeed, gain, damping, limit, direction);
}

void Hero_GunTurnWalk(void)
{
    float gain;
    float damping;
    float limit;
    if (Hero_GetGadgetMoby(0) == GADGET_PYROCITOR) {
        gain = transStepScaleSq * 0.006f;
        damping = transStepScaleSq * 0.07f;
        limit = frameTime * 13.962634086608887f;
    }

    else {
        gain = transStepScaleSq * 0.002f;
        damping = transStepScaleSq * 0.07f;
        limit = frameTime * 6.981317043304443f;
    }

    Hero_Turn(gain, damping, limit, 0);
}

// Turns the hero toward the stick direction; the stick magnitude scales the turn and the blaster,
// pyrocitor and morph-o-ray slow it while they are in use.
void Hero_TurnWalk(void)
{
    float stickScale = (Hero.padMagnitude + 1.0f) * 0.5f;
    float gain = transStepScaleSq * 0.019f * stickScale;
    float damping = transStepScaleSq * 0.1f;
    float limit = frameTime * 9.948377f * stickScale;

    if (Hero.sharpTurn) {
        gain *= 1.1f;
        limit *= 1.2f;
    }

    switch (Hero_GetGadgetMoby(0)) {
        case GADGET_BOLT_GUN:
        case GADGET_PYROCITOR:
        case GADGET_MORPHA_RAY:
            if (Hero.itemAnimActive) {
                gain = transStepScaleSq * 0.003f;
                damping = transStepScaleSq * 0.04f;
                limit = frameTime * 4.3633232f;
            }

            break;
    }

    Hero_Turn(gain, damping, limit, 0);
}

void Hero_ThrustModeAccel(float acceleration, float deceleration)
{
    if (Hero.storedNeutralSpeed < Hero.idealSpeed)
        Delt(Hero.storedNeutralSpeed, Hero.idealSpeed, acceleration);

    else
        Delt(Hero.storedNeutralSpeed, Hero.idealSpeed, deceleration);
}

void Hero_ThrustToMotionFwd(float angle)
{
    Vec4 velocity;
    float direction = Hero.rotation.z;
    if (angle <= 3.1415927410125732f) direction = angle;
    float speed = Hero.storedNeutralSpeed;
    if (Hero.gravityMode) {
        Mtx4 rotation;
        Vec4 forward;
        forward.x = FastAngleSinF(0.0f) * speed;
        forward.y = FastAngleCosF(0.0f) * speed;
        forward.z = 0.0f;
        FastEulerToMtx1(&rotation, &Hero.moby->rotation);
        FastTransformVec4(&forward, &forward, &rotation);
        CopyVec4Inline(&velocity, &forward);
    } else {
        MB_SphericalToVector(&velocity, speed, direction, Hero.groundPitch);
    }
    CopyVec4Inline(&Hero.velocity, &velocity);
}

void Hero_WallSloopMotion(void)
{
    if (Hero.framesNotGrounded == 0)
        return;

    if (!(Hero.groundDist < 0.15f))
        return;

    if (!(0.0f < Hero.displacement.z))
        return;

    if (Hero.wallHit == 0)
        return;

    if (!(0.0f < Hero.wallContactNormal.z))
        return;

    if (!(0.87266463f <= FastArcTan(Hero.wallContactNormal.z, FastVec3Length((float *)&Hero.wallContactNormal))))
        return;

    Vec4 inward;
    CopyVec4Inline(&inward, &Hero.wallContactNormal);
    inward.z = 0.0f;
    sceVu0Normalize((float *)&inward, (float *)&inward);
    float pushIn = -Hero.velocity.x * inward.x - Hero.velocity.y * inward.y;
    if (0.0f < pushIn) {
        FastVec3Scale(&inward, &inward, pushIn);
        FastVec3Add(&Hero.velocity, &Hero.velocity, &inward);
        float drag = frameTimeSq * 54.0f;
        Hero.velocity.z -= drag + drag;
    }
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hero1", Hero_KneeBumpMotion);

void Hero_GetGroundRay(Vec4 *end, Vec4 *start, int32_t relative, float below, float above)
{
    Vec4 offset;
    if (relative) {
        FastVec3Normalize(&offset, &Hero.gravityDir, -above);
        FastVec3Add(start, &Hero.position, &offset);
        FastVec3Normalize(&offset, &Hero.gravityDir, -below);
        FastVec3Add(end, &Hero.position, &offset);
        Vec4 clipped;
        CopyVec4(&clipped, end);
        MB_ClampVecToPlanes(clipped, start);
    } else {
        CopyVec4Inline(&offset, &HeroPosition);
        CopyVec4Inline(start, &offset);
        start->z += above;
        if (start->z < 0.0f) start->z = 0.0f;
        CopyVec4Inline(end, &offset);
        end->z += below;
    }
}

void Hero_GetGroundRay(Vec4 *start, Vec4 *end, int32_t alongGravity, float startOffset, float length);

// Kinds of ground under the hero (CollHotspot).
enum { GROUND_TYPE_WATER = 0, GROUND_TYPE_SINK = 11, GROUND_TYPE_SINK_TRIGGER = 13 };

// Probes the ground under the hero: its point, normal, slope and type, the water surface, gravity's direction and the tilt of the ground under and beside the hero.
void Hero_GetGroundInfo(void)
{
    Vec4 rayEnd;
    Vec4 rayStart;
    Vec4 angles;
    Vec4 sideStart;
    Vec4 sideEnd;
    Vec4 sideAngles;
    Vec4 sideNormal;
    float drop;
    int32_t soundClass;
    int32_t side;
    float sideAngle;
    TargetVars *target;
    int32_t alongGravity;
    float startOffset;

    Hero.groundNormal.z = 1.0f;
    Hero.framesNotGrounded++;
    Hero.framesOffGround++;
    Hero.groundNormal.x = 0.0f;
    Hero.groundNormal.y = 0.0f;
    Hero.groundSlope = 0.0f;
    Hero.groundHeight = 0.0f;
    FastVecZero(&Hero.groundPoint);
    Hero.onFlaggedGroundMoby = 0;
    Hero.groundDist = 32.0f;
    Hero.standingOnMoby = 0;

    if (Hero.inWaterFrames != 0)
        Hero.inWaterFrames++;

    alongGravity = 0;

    if (Hero.gravityMode)
        alongGravity = 1;

    startOffset = Hero.collRadius * 2.2f;

    if (Hero.stateType == HERO_STATE_TYPE_FALL)
        startOffset = Hero.collRadius * 2.9f;

    Hero_GetGroundRay(&rayStart, &rayEnd, alongGravity, startOffset, -48.0f);

    if (CollLine(&rayStart, &rayEnd, 2, Hero.moby, 0) == 0)
        goto grounded;

    soundClass = CollSoundSurface();

    if (soundClass == -1)
        soundClass = 3;

    Hero.groundSoundClass = soundClass;
    Hero.groundType = CollHotspot();

    if (Hero.groundType == GROUND_TYPE_WATER) {
        Hero.waterHeight = CollWaterHeight(&CollOutput.ip, &Hero.waterNormal);

        if (Hero.position.z < Hero.waterHeight && Hero.inWaterFrames <= 0)
            Hero.inWaterFrames = 1;

        if (CollLine(&rayStart, &rayEnd, 0x24, Hero.moby, 0) == 0)
            goto gravity;

        soundClass = CollSoundSurface();

        if (Level == LEVEL_NOVALIS || Level == LEVEL_VELDIN_2)
            soundClass = 3;

        Hero.groundSoundClass = soundClass;
    }

    if (Hero.groundType == GROUND_TYPE_SINK_TRIGGER) {
        Hero.waterHeight = CollOutput.ip.z;
        rayStart.z = CollOutput.ip.z - 0.01f;

        if (CollLine(&rayStart, &rayEnd, 4, Hero.moby, 0) == 0)
            goto gravity;
    }

    if (Hero.groundType == GROUND_TYPE_SINK) {
        Hero.sinkHeight = CollOutput.ip.z;
        goto gravity;
    }

    if (CollOutput.pMoby != 0) {
        if (MB_isCrate(CollOutput.pMoby))
            Hero.onFlaggedGroundMoby = 1;

        target = MB_getTargetVars(CollOutput.pMoby);

        if (target != 0 && (target->flags & 8))
            Hero.onFlaggedGroundMoby = 1;
    }

    if (CollOutput.poly > 0) {
        CopyVec4Inline(&Hero.groundPoint, &CollOutput.ip);
        Hero.groundHeight = CollOutput.ip.z;
        Hero.groundDist = FastVec3Dist(&Hero.position, &Hero.groundPoint);
        Hero.standingOnMoby = CollOutput.pMoby;
        sceVu0Normalize(&Hero.groundNormal.x, &CollOutput.normal.x);
        Hero.groundSlope = Hero_RelativeZAngle(&CollOutput.normal);
        Hero.groundAngZ = FastArcTan(CollOutput.normal.x, CollOutput.normal.y);
        FastSubVec3(&angles, &Hero.groundPoint, &Hero.position);

        if (0.0f < FastVec3Dot(&angles, &Hero.groundNormal))
            Hero.groundDist = -Hero.groundDist;

        if (Hero.groundDist < 0.02f) {
            Hero.framesOffGround = 0;

            if (Hero.groundSlope <= 0.87266463f || Hero.gravityMode == HERO_GRAVITY_GROUND_NORMAL || Hero.stateType == 0x16) {
                Hero.framesNotGrounded = 0;
                Hero.lastLandedMoby = CollOutput.pMoby;
            }
        }
    }

grounded:
    if (Hero.framesNotGrounded != 0)
        Hero.framesGroundedCnt = 0;

    else {
        Hero.framesGroundedCnt++;
        CopyVec4Inline(&Hero.lastGroundPoint, &Hero.groundPoint);
    }

    if (Hero.position.z > Hero.waterHeight)
        Hero.inWaterFrames = 0;

gravity:
    FastVecZero(&Hero.gravityDir);

    switch (Hero.gravityMode) {
    case HERO_GRAVITY_WORLD_DOWN:
        Hero.gravityDir.z = -1.0f;
        break;

    case HERO_GRAVITY_GROUND_NORMAL:
        CopyVec4Inline(&Hero.gravityDir, &Hero.groundNormal);
        FastVec3Scale(&Hero.gravityDir, &Hero.gravityDir, -1.0f);
        break;

    case HERO_GRAVITY_TO_POINT:
        FastSubVec3(&Hero.gravityDir, &Hero.gravityPoint, &Hero.position);
        FastVec3Normalize(&Hero.gravityDir, &Hero.gravityDir, 1.0f);
        break;
    }

    Hero.groundPitch = 0.0f;
    Hero.groundRoll = 0.0f;
    Hero.sideRoll[0] = 0.0f;
    Hero.sideRoll[1] = 0.0f;
    Hero.sidePitch[0] = 0.0f;
    Hero.sidePitch[1] = 0.0f;
    Hero.sideDrop[0] = 0.0f;
    Hero.sideDrop[1] = 0.0f;

    if (Hero.stateType == HERO_STATE_TYPE_GRIND || Hero.stateType == 0x15 || Hero.stateType == HERO_STATE_TYPE_ATTACK || Hero.stateType == HERO_STATE_TYPE_JUMP || Hero.stateType == HERO_STATE_TYPE_LAND || Hero.stateType == HERO_STATE_TYPE_LEDGE)
        return;

    if (!(Hero.groundDist < 0.25f))
        return;

    Hero_AlignToVec(&Hero.groundNormal, &angles);

    if (-0.78539819f < angles.y && angles.y < 0.78539819f)
        Hero.groundPitch = angles.y;

    if (-0.78539819f < angles.x && angles.x < 0.78539819f)
        Hero.groundRoll = angles.x;

    for (side = 0; side < 2; side++) {
        sideAngle = 1.5707964f;

        if (side == 1)
            sideAngle = -sideAngle;

        Hero_GetPolarOffset(&sideStart, 0.2f, sideAngle, 0.45f);
        Hero_GetPolarOffset(&sideEnd, 0.2f, sideAngle, -0.45f);

        if (CollLine(&sideStart, &rayEnd, 0x22, Hero.moby, 0)) {
            drop = CollOutput.ip.z - Hero.groundHeight;
            Hero.sideDrop[side] = drop;

            if (0.4f < FastAbsF(drop))
                Hero.sideDrop[side] = 0.0f;

            sceVu0Normalize(&sideNormal.x, &CollOutput.normal.x);
            Hero_AlignToVec(&sideNormal, &sideAngles);

            if (-0.78539819f < sideAngles.y && sideAngles.y < 0.78539819f)
                Hero.sidePitch[side] = sideAngles.y;

            if (-0.78539819f < sideAngles.x && sideAngles.x < 0.78539819f)
                Hero.sideRoll[side] = sideAngles.x;
        }

        else {
            Hero.sideDrop[side] = 0.0f;
            Hero.sidePitch[side] = Hero.groundPitch;
            Hero.sideRoll[side] = Hero.groundRoll;
        }
    }
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hero1", Hero_SnapToGround);

void Hero_ThrustToMotion(float scale, float reduction)
{
    Vec4 *impulse = &Hero.moveImpulse;
    MB_SphericalToVector(impulse, Hero.pushLength, Hero.pushAzimuth, Hero.pushElevation);
    FastVec3Scale(impulse, impulse, scale);
    float length = FastVec3Length2(impulse);
    if (length <= reduction)
        FastVecZero(impulse);

    else
        FastVec3Normalize(impulse, impulse, length - reduction);
}

float Hero_SinCosDot(Vec4 *vector)
{
    Vec4 value;
    Vec4 direction;
    CopyVec4(&value, vector);
    direction.x = FastAngleSinF(Hero.rotation.z);
    direction.y = FastAngleCosF(Hero.rotation.z);
    direction.z = 0.0f;
    return FastVec3Dot(&value, &direction);
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hero1", Hero_ResolveCollision);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hero1", func_00233D04);

void Hero_ResolveCollisionWithHistory(void)
{
    enum { HERO_COLLISION_ATTEMPTS = 16, HERO_POSITION_HISTORY_COUNT = 32, HERO_COLLISION_RESOLVED = 1 };

    int32_t attempt = 0;

    do {
        if (Hero_ResolveCollision(attempt) == HERO_COLLISION_RESOLVED)
            return;

        if (Hero.posHistoryCount >= 2) {
            Hero.posHistoryCount--;
            Hero.posHistoryIdx = (Hero.posHistoryIdx + HERO_POSITION_HISTORY_COUNT - 1) % HERO_POSITION_HISTORY_COUNT;
        }

        CopyVec4Inline(&Hero.position, &Hero.posHistory[Hero.posHistoryIdx]);
        attempt++;
    } while (attempt < HERO_COLLISION_ATTEMPTS);
}

void Hero_ApplyMotion(void)
{
    Vec4 oldPos;
    Vec4 movementVectorScratch;
    Vec4 projectionVelocity;
    float limit;
    float velocityScalar;
    float savedPlatformDeltaW;

    CopyVec4Inline(&oldPos, &Hero.position);
    Hero_MoveWithPlatform(Hero.ledgeMoby, &Hero.platformDelta, &Hero.rotation);

    
    if (Hero.state == HERO_STATE_ROCKET_STOMP || Hero.state == HERO_STATE_JUMP_ATTACK) {
        if (Hero.ghostFrames == 0) {
            velocityScalar = Hero_RelativeXYLength((float *)&Hero.velocity);
            limit = Hero.collRadius - 0.02f;
            if (limit < velocityScalar) {
                FastVec3Normalize(&Hero.velocity, &Hero.velocity, limit);
            }
        }
        velocityScalar = Hero_RelativeZComponent(&Hero.velocity);
        limit = -Hero.groundDist;
        if (velocityScalar < limit) {
            if (0.0f < limit) {
                limit = 0.0f;
            }
            Hero_ToHeroRelative(&Hero.velocity, &Hero.velocity, limit);
        }
    } else if (Hero.ghostFrames == 0) {
        velocityScalar = FastVec3Length2(&Hero.velocity);
        limit = Hero.collRadius - 0.02f;
        if (limit < velocityScalar) {
            FastVec3Normalize(&Hero.velocity, &Hero.velocity, limit);
        }
    }

    FastVec3Add(&Hero.position, &Hero.position, &Hero.velocity);
    FastVec3Add(&Hero.position, &Hero.position, &Hero.moveImpulse);
    FastVecZero(&Hero.moveImpulse);
    Hero.wallHit = 0;
    Hero.collHitMoby = 0;

    if (FastVec3Length2(&Hero.platformDelta) <= 0.0001f) {
        Hero_ResolveCollisionWithHistory();
        Hero_GetGroundInfo();
        FastSubVec3(&Hero.displacement, &Hero.position, &oldPos);
        Hero_SnapToGround();
    } else {
        Hero_GetGroundInfo();
    }

    
    FastSubVec3(&Hero.resolvedVelocity, &Hero.position, &oldPos);
    CopyVec4Inline(&Hero.resolvedVelocityXY, &Hero.resolvedVelocity);
    CopyVec4Inline(&Hero.resolvedVelocityZ, &Hero.resolvedVelocity);
    FastVec3Normalize(&Hero.resolvedVelocity, &Hero.resolvedVelocity, 1.0f);
    velocityScalar = FastVec3Dot(&Hero.resolvedVelocity, &Hero.velocity);
    if (velocityScalar < 0.0f) {
        velocityScalar = 0.0f;
    }
    FastVec3Normalize(&Hero.resolvedVelocity, &Hero.velocity, velocityScalar);

    CopyVec4Inline(&movementVectorScratch, &Hero.velocity);
    Hero_ForwardComponent(&movementVectorScratch, &movementVectorScratch);
    Hero_ForwardComponent(&Hero.resolvedVelocityXY, &Hero.resolvedVelocityXY);
    FastVec3Normalize(&Hero.resolvedVelocityXY, &Hero.resolvedVelocityXY, 1.0f);
    velocityScalar = FastVec3Dot(&Hero.resolvedVelocityXY, &movementVectorScratch);
    if (velocityScalar < 0.0f) {
        velocityScalar = 0.0f;
    }
    FastVec3Normalize( &Hero.resolvedVelocityXY, &movementVectorScratch, velocityScalar);

    CopyVec4Inline(&projectionVelocity, &Hero.velocity);
    Hero_SetRelativeZ( &projectionVelocity, &projectionVelocity, 0.0f);
    Hero_SetRelativeZ( &Hero.resolvedVelocityZ, &Hero.resolvedVelocityZ, 0.0f);
    FastVec3Normalize(&Hero.resolvedVelocityZ, &Hero.resolvedVelocityZ, 1.0f);
    velocityScalar = FastVec3Dot(&Hero.resolvedVelocityZ, &projectionVelocity);
    if (velocityScalar < 0.0f) {
        velocityScalar = 0.0f;
    }
    FastVec3Normalize(&Hero.resolvedVelocityZ, &projectionVelocity, velocityScalar);

    Hero.speedXY = FastVec3Length2(&Hero.resolvedVelocity);
    Hero.flatSpeed = FastVec3Length((float *)&Hero.resolvedVelocity);
    
    CopyVec4(&movementVectorScratch, &Hero.resolvedVelocity);
    Hero.forwardSpeed = Hero_SinCosDot(&movementVectorScratch);
    if (Hero.forwardSpeed < 0.0f) {
        Hero.forwardSpeed = 0.0f;
    }

    
    CopyVec4Inline(&movementVectorScratch, &Hero.position);
    if (FastVec3Length2(&Hero.platformDelta) > 0.0001f) {
        FastVec3Add(&Hero.position, &Hero.position, &Hero.platformDelta);
        savedPlatformDeltaW = Hero.platformDelta.w;
        FastVecZero(&Hero.platformDelta);
        Hero.platformDelta.w = savedPlatformDeltaW;
        Hero_ResolveCollisionWithHistory();
        Hero_GetGroundInfo();
        FastSubVec3(&Hero.displacement, &Hero.position, &oldPos);
        Hero_SnapToGround();
    }
    FastSubVec3(&Hero.frameMove, &Hero.position, &movementVectorScratch);
    {
        
        float pushW = Hero.platformDelta.w;

        Hero.platformDelta.w = 0.0f;
        Hero.frameMove.w = pushW;
    }

    FastSubVec3(&Hero.displacement, &Hero.position, &oldPos);
    Hero.moveSlope = 0.0f;
    if (Hero.flatSpeed > 0.004f) {
        Hero.moveSlope = Hero.displacement.z / Hero.flatSpeed;
        if (Hero.moveSlope > 0.5f) {
            Hero.moveSlope = 0.5f;
        } else if (Hero.moveSlope < -0.5f) {
            Hero.moveSlope = -0.5f;
        }
    }

    
    if (Hero.speedXY > frameTime * 52.0f) {
        FastVec3Scale(&Hero.displacement, &Hero.displacement, frameTime * 52.0f / Hero.speedXY);
        Hero.speedXY = frameTime * 52.0f;
    }
}

void Hero_ScaleMotion(float scale)
{
    FastVec3Scale(&Hero.displacement, &Hero.displacement, scale);
    FastVec3Scale(&Hero.resolvedVelocity, &Hero.resolvedVelocity, scale);
    FastVec3Scale(&Hero.velocity, &Hero.velocity, scale);
    FastVec3Scale(&Hero.externalMomentum, &Hero.externalMomentum, scale);
    Hero.storedNeutralSpeed *= scale;
}

void Hero_JumpTranslation(float step)
{
    HeroState *player = &Hero;
    Vec4 delta;
    Vec4 impulse;
    float planarSpeed;
    float yaw, speed, ratio, deltaLength, velocityLength;
    Vec4 *velocity;

    switch (player->gravityMode) {
    case HERO_GRAVITY_WORLD_DOWN:
        yaw = player->idealRotZ;
        speed = player->idealSpeed;
        if (player->stateType == HERO_STATE_TYPE_JUMP) {
            if ((&Hero)->onFlaggedGroundMoby == 0 && (&Hero)->jumpBlockedAhead != 0 && (&Hero)->wallHit != 0)
                speed = frameTime * 2.1f;
        }
        if ((&Hero)->onFlaggedGroundMoby != 0) {
            HeroState *capOwner = &Hero;

            if (capOwner->state == HERO_STATE_DOUBLE_JUMP && frameTime < speed)
                speed = frameTime;
        }
        {
            HeroState *ratioOwner = &Hero;

            delta.x = FastAngleSinF(yaw) * speed;
            delta.y = FastAngleCosF(yaw) * speed;
            delta.z = ratioOwner->velocity.z;
            ratio = -(ratioOwner->velocity.x * delta.x + ratioOwner->velocity.y * delta.y);
            deltaLength = FastVec3Length(&delta.x);
            velocityLength = FastVec3Length(&ratioOwner->velocity.x);
            if (deltaLength == 0.0f)
                ratio = 0.0f;

            else if (velocityLength == 0.0f)
                ratio = 0.0f;

            else {
                ratio /= deltaLength;
                ratio /= velocityLength;
            }
        }
        {
            HeroState *clampOwner = &Hero;

            ratio = ratio + 1.0f;
            ratio *= 1.5f;
            if (clampOwner->state == HERO_STATE_ROCKET_HOVER) {
                if (1.7f < ratio)
                    ratio = 1.7f;
                if (ratio < 1.0f)
                    ratio = 1.0f;
            }

            else {
                if (3.0f < ratio)
                    ratio = 3.0f;
                if (ratio < 1.0f)
                    ratio = 1.0f;
            }
        }
        velocity = &Hero.velocity;
        step *= ratio;
        FastSubVec3(&delta, &delta, velocity);
        if (step < FastVec3Length(&delta.x))
            FastVec3RSqrtScale(&delta, &delta, step);
        FastVec3Add(velocity, velocity, &delta);
        CopyVec4(&impulse, &Hero.moveImpulse);
        ratio = Hero_SinCosDot(&impulse);
        {
            HeroState *groundSpeedOwner = (&Hero);

            groundSpeedOwner->storedNeutralSpeed = groundSpeedOwner->forwardSpeed - ratio;
        }
        break;
    case HERO_GRAVITY_GROUND_NORMAL:
    case HERO_GRAVITY_TO_POINT: {
        Vec4 *currentVelocity = &Hero.velocity;

        planarSpeed = Hero_RelativeXYLength(currentVelocity);
        Delt(planarSpeed, (&Hero)->idealSpeed, step);
        Hero_SetRelativeZ(currentVelocity, currentVelocity, 0.0f);
        Hero_ToWorldVector(currentVelocity, currentVelocity, planarSpeed);
        break;
    }
    }
}


INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hero1", Hero_JumpThrustGrav);

void Hero_JumpTurnTrans(void)
{
    if (Hero.state == HERO_STATE_HELI_PACK_FWD_JUMP) {
        Hero_ThrustToMotion(0.7f, frameTime * 0.0f);
        CopyVec4Inline(&Hero.externalMomentum, &Hero.moveImpulse);
        Hero.storedNeutralSpeed = Hero.flatSpeed;
    }

    else if (Hero.state == HERO_STATE_THRUSTER_PACK_FORWARD_JUMP) {
        if (FastScaleRoundInt(54) < Hero.stateTimer) {
            float stepSq = frameTimeSq;

            Delt(Hero.jumpGravity, stepSq * 25.0f, stepSq * 7.0f);
        }

        if (Hero.stateTimer < FastScaleRoundInt(55))
            Hero.idealSpeed = Hero.longJumpSpeed;

        else
            Hero.idealSpeed = frameTime * 3.5f;
        Hero_ThrustModeAccel(frameTimeSq * 44.0f, frameTimeSq * 45.0f);
        Hero_SetRelativeZ(&Hero.velocity, &Hero.velocity, 0.0f);
        Hero_ToWorldVector(&Hero.velocity, &Hero.velocity, Hero.storedNeutralSpeed);
    }

    else if (Hero.state == HERO_STATE_LEDGE_JUMP) {
        if (FastScaleRoundInt(40) < Hero.stateTimer) {
            float turnStep = transStepScaleSq;

            Hero_Turn(turnStep * 0.04f, turnStep * 0.2f, frameTime * 15.009831f, 0);
            Hero_JumpTranslation(frameTimeSq * 20.0f);
        }

        if (Hero.animFrame >= 13.0f && Hero.animFrame <= 30.0f) {
            if (Hero.animFrame > 27.0f)
                Delt(Hero.ledgeJumpSpeed, 0.0f, frameTimeSq * 8.0f);

            else
                Delt(Hero.ledgeJumpSpeed, 2.0f * frameTime, frameTimeSq * 8.0f);
        }

        Hero.velocity.x = FastAngleSinF(Hero.rotation.z) * Hero.ledgeJumpSpeed;
        Hero.velocity.y = FastAngleCosF(Hero.rotation.z) * Hero.ledgeJumpSpeed;
    }

    else if ((uint32_t)(Hero.state - HERO_STATE_FLIP_JUMP) < 2) {
        float turnStep = transStepScaleSq;
        float driftAlong;

        Hero.idealRotZ = Hero.takeoffYaw;
        Hero_Turn(turnStep * 0.04f, turnStep * 0.2f, frameTime * 6.981317f, 0);

        if (Hero.jumpStickDirection != 3)
            Hero.storedNeutralSpeed = Hero.airTargetSpeed;

        else
            Hero.storedNeutralSpeed = 0.0f;

        if (Hero.state == HERO_STATE_FLIP_JUMP) {

            if (Hero.pastJumpApex != 0) {
                if (Hero.framesToLand < FastScaleRoundInt(12)) {
                    Delt(Hero.highJumpDriftSpeed, 0.0f, frameTimeSq * 8.0f);
                    goto drifted;
                }

            }

            Delt(Hero.highJumpDriftSpeed, frameTime * 4.2f, frameTimeSq * 8.0f);
        drifted:;
        }

        Hero.velocity.x = FastAngleSinF(Hero.highJumpDriftYaw) * Hero.highJumpDriftSpeed;
        Hero.velocity.y = FastAngleCosF(Hero.highJumpDriftYaw) * Hero.highJumpDriftSpeed;
        driftAlong = Hero.airTargetSpeed * FastAngleCosF(FastDiffRots(Hero.takeoffYaw, Hero.highJumpDriftYaw));
        Hero.velocity.x = Hero.velocity.x + FastAngleSinF(Hero.takeoffYaw) * driftAlong;
        Hero.velocity.y = Hero.velocity.y + FastAngleCosF(Hero.takeoffYaw) * driftAlong;
        Hero_ThrustToMotion(0.7f, frameTime * 0.0f);
        CopyVec4Inline(&Hero.externalMomentum, &Hero.moveImpulse);
    }

    else if (Hero.state == HERO_STATE_WALL_JUMP) {
        // The wall jump keeps its heading in the w of its normal.
        Hero.idealRotZ = Hero.wallJumpNormal.w;
        CopyVec4Inline(&Hero.moveDirection, &Hero.wallJumpNormal);

        if (FastScaleRoundInt(9) < Hero.stateTimer) {
            float turnStep = transStepScaleSq;

            Hero_Turn(turnStep * 0.042f, turnStep * 0.2f, frameTime * 11.868238f, -1);
        }

        if (Hero.stateTimer >= FastScaleRoundInt(9)) {
            if (Hero.onMagnerail == 0) {
                Hero.velocity.x = FastAngleSinF(Hero.idealRotZ) * (frameTime * 4.9f);
                Hero.velocity.y = FastAngleCosF(Hero.idealRotZ) * (frameTime * 4.9f);
            }

            else {
                Vec4 push;

                Hero_SetRelativeZ(&Hero.velocity, &Hero.velocity, 0.0f);
                FastVec3Normalize(&push, &Hero.moveDirection, frameTime * 4.9f);
                FastVec3Add(&Hero.velocity, &Hero.velocity, &push);
            }
        }

        Hero.storedNeutralSpeed = Hero.flatSpeed;
    }

    else {
        float turnStep = transStepScaleSq;
        float translation;
        float stepSq;

        Hero_Turn(turnStep * 0.04f, turnStep * 0.2f, Hero.airTurnRate, 0);
        Hero_ThrustToMotion(0.7f, frameTime * 0.0f);
        CopyVec4Inline(&Hero.externalMomentum, &Hero.moveImpulse);
        stepSq = frameTimeSq;
        translation = stepSq * 20.0f;

        if (Hero.idealSpeed < HeroJumpSpeeds.stepSpeed * frameTime * 0.2f) {
            if (Hero.stateType == 2) {
                float decel = Hero.sticklessDecel;
                float speed = FastVec3Length(&Hero.velocity.x);

                Delt(speed, 0.0f, decel);
                FastVec3RSqrtScale(&Hero.velocity, &Hero.velocity, speed);
                return;
            }

            if (Hero.onFlaggedGroundMoby != 0)
                translation = stepSq * 6.0f;

            else
                translation = 2.0f * stepSq;
        }

        Hero_JumpTranslation(translation);
    }
}


MobyInstance *Hero_GetAutoTargetMoby(float range, float heading, float coneAngle, float elevationLimit);
void Hero_GetIdealThrustFromPad(float scale, int32_t mode);

void Hero_UpdateAutoTargetAim(float range, float coneAngle, float elevationLimit)
{
    HeroState *hero = &Hero;

    if (hero->headingLocked != 0)
        return;

    float heading = hero->rotation.z;

    if (0.5f < hero->padMagnitude) {
        Hero_GetIdealThrustFromPad(1.0f, 0);
        heading = hero->idealRotZ;
        hero->headingLocked = 1;
        hero->meleeTarget = 0;
    }

    MobyInstance *target = Hero_GetAutoTargetMoby(range, heading, coneAngle, elevationLimit);

    if (target != 0 && (hero->meleeTarget == 0 || hero->headingLocked != 0)) {
        hero->attackTargetYaw = FastArcTan(target->pos.x - hero->position.x, target->pos.y - hero->position.y);
        hero->meleeTarget = target;
    }

    else
        Hero.attackTargetYaw = heading;
}

void Hero_SetMagnebootsTweaks(void) {
    Vec4       transformedDown;
    float         *components = (&transformedDown.x);
    float          angleLimit, pitchAngle, rollAngle, targetPitch, targetRoll, leanAngle;
    HeroState *state = &Hero;
    if (state->onMagnerail == 0)
        return;
    ClearVec4(&transformedDown);
    components[2] = -1.0f;
    FastTransformVec4(&transformedDown, &transformedDown, &state->gravityMtx);
    Hero_SetTweaker1(transStepScaleSq * 0.013f, transStepScaleSq * 0.3f);
    angleLimit = 0.43633232f;
    if (state->state == HERO_STATE_MAGNE_WALK)
        angleLimit = 0.29670596f;
    else if (state->state == HERO_STATE_MAGNE_ATTACK)
        angleLimit = 0.08726646f;
    else if (state->state == HERO_STATE_MAGNE_JUMP || state->state == HERO_STATE_CROUCH)
        angleLimit = 0.19198622f;
    if (Hero.standingOnMoby != 0 && 0.15707964f < angleLimit)
        angleLimit = 0.15707964f;
    pitchAngle = transformedDown.x * 0.6981317f;
    if (angleLimit < pitchAngle)
        pitchAngle = angleLimit;
    else if (pitchAngle < -angleLimit)
        pitchAngle = -angleLimit;
    HeroTweaks[1].target.y = pitchAngle;
    HeroTweaks[3].target.y = -pitchAngle * 0.5f;
    /* Keep the independent scalar reloads used by retail. */
    rollAngle = -((float *)(&transformedDown.x))[1] * 0.6981317f;
    if (angleLimit < rollAngle)
        rollAngle = angleLimit;
    else if (rollAngle < -angleLimit)
        rollAngle = -angleLimit;
    HeroTweaks[1].target.x = rollAngle;
    HeroTweaks[3].target.x = -rollAngle * 0.25f;
    pitchAngle = -((float *)(&transformedDown.x))[0] * 1.2217305f;
    if (0.99483764f < pitchAngle)
        pitchAngle = 0.99483764f;
    if (pitchAngle < -0.12217305f)
        pitchAngle = -0.12217305f;
    if (0.85f < transformedDown.z) {
        if (pitchAngle < 1.3962634f)
            pitchAngle = 1.3962634f;
    } else if (0.5f < transformedDown.z) {
        if (pitchAngle < 1.2217305f)
            pitchAngle = 1.2217305f;
    }
    targetPitch = pitchAngle;
    rollAngle = transformedDown.y * 1.2217305f;
    HeroTweaks[13].target.y = targetPitch * 0.57f;
    HeroTweaks[14].target.y = targetPitch * 0.5f;
    HeroTweaks[16].target.y = targetPitch * 0.35f;
    HeroTweaks[15].target.y = targetPitch * 0.5f;
    if (1.2217305f < rollAngle)
        rollAngle = 1.2217305f;
    else if (rollAngle < -1.2217305f)
        rollAngle = -1.2217305f;
    targetRoll = rollAngle;
    HeroTweaks[16].target.x = targetRoll;
    leanAngle = targetRoll * 0.7f;
    HeroTweaks[13].target.x = leanAngle;
    HeroTweaks[14].target.x = leanAngle;
    HeroTweaks[15].target.x = leanAngle;
}


void Hero_SetBankTwistSway(void)
{
    float runStepPoseInput, opposingRunInput, speedWeight, runPoseMagnitude, motionCorrectionScale, relativeDisplacementAngle;
    float runPoseWeight, opposingPoseWeight;
    float scaledPoseInput, rawOpposingPose, rawAmplifiedPose, unclampedPoseMagnitude;
    float turnInput;

    if (Hero.state == HERO_STATE_WALK) {
        Hero_SetTweaker0(0.04f, 0.2f);
        Hero_SetTweaker1(0.04f, 0.2f);
        Hero_SetTweaker2(0.04f, 0.2f);
        Hero_SetTweaker3(0.02f, 0.2f);
        if (Hero.subState == 1) {
            runStepPoseInput = Hero.turnDelta;
            if (1.4f < runStepPoseInput)
                runStepPoseInput = 1.4f;
            else if (runStepPoseInput < -1.4f)
                runStepPoseInput = -1.4f;
            opposingRunInput = -runStepPoseInput;
            HeroTweaks[0].target.x = opposingRunInput * 0.14f;
            speedWeight = Hero.flatSpeed / (frameTime * 5.7f);
            if (1.0f < speedWeight)
                speedWeight = 1.0f;
            if (speedWeight < 0.0f)
                speedWeight = 0.0f;
            HeroTweaks[0].target.x = opposingRunInput * 0.14f * speedWeight;
            HeroTweaks[1].target.z = runStepPoseInput * 0.16f;
            HeroTweaks[2].target.x = runStepPoseInput * -0.12f;
            HeroTweaks[3].target.z = runStepPoseInput * 0.65f;
            HeroTweaks[3].target.y = FastAbsF(runStepPoseInput) * -0.15f;
            HeroTweaks[3].target.x = FastAbsF(runStepPoseInput) * 0.16f;
            HeroTweaks[13].target.z = opposingRunInput * 0.35f;
            HeroTweaks[14].target.z = opposingRunInput * 0.3f;
            HeroTweaks[15].target.z = opposingRunInput * 0.3f;
            HeroTweaks[16].target.z = opposingRunInput * 0.3f;
            HeroTweaks[13].target.y = FastAbsF(runStepPoseInput) * 0.35f;
            HeroTweaks[14].target.y = FastAbsF(runStepPoseInput) * 0.2f;
        } else {
            runPoseWeight = Hero.turnDelta * 0.5f;
            if (0.8f < runPoseWeight)
                runPoseWeight = 0.8f;
            else if (runPoseWeight < -0.8f)
                runPoseWeight = -0.8f;
            runPoseWeight = runPoseWeight * FastAbsF(runPoseWeight) * 1.25f;
            HeroTweaks[1].target.z = runPoseWeight;
            HeroTweaks[3].target.z = runPoseWeight;
            runPoseMagnitude = FastAbsF(runPoseWeight);
            opposingPoseWeight = -runPoseWeight;
            HeroTweaks[3].target.y = runPoseMagnitude * 0.25f;
            HeroTweaks[13].target.z = opposingPoseWeight * 0.35f;
            HeroTweaks[14].target.z = opposingPoseWeight * 0.3f;
            HeroTweaks[15].target.z = opposingPoseWeight * 0.3f;
            HeroTweaks[16].target.z = opposingPoseWeight * 0.3f;
        }
    } else if (Hero.state == HERO_STATE_LAND || Hero.state == HERO_STATE_ROCKET_HOVER) {
        Hero_SetTweaker0(0.008f, 0.08f);
        Hero_SetTweaker1(0.015f, 0.08f);
        Hero_SetTweaker2(0.015f, 0.08f);
        Hero_SetTweaker3(0.008f, 0.1f);
        scaledPoseInput = Hero.turnDelta * 1.6f;
        if (1.25f < scaledPoseInput)
            scaledPoseInput = 1.25f;
        else if (scaledPoseInput < -1.25f)
            scaledPoseInput = -1.25f;
        if (Hero.state == HERO_STATE_ROCKET_HOVER) {
            scaledPoseInput = Hero.turnDelta * 0.8f;
            if (1.1f < scaledPoseInput)
                scaledPoseInput = 1.1f;
            else if (scaledPoseInput < -1.1f)
                scaledPoseInput = -1.1f;
        }
        rawOpposingPose = -scaledPoseInput * 0.52f;
        HeroTweaks[0].target.x = rawOpposingPose;
        if (0.28f < rawOpposingPose)
            HeroTweaks[0].target.x = 0.28f;
        else if (rawOpposingPose < -0.28f)
            HeroTweaks[0].target.x = -0.28f;
        rawAmplifiedPose = scaledPoseInput * 1.2f;
        HeroTweaks[3].target.z = rawAmplifiedPose;
        HeroTweaks[1].target.z = scaledPoseInput * 0.58f;
        HeroTweaks[2].target.x = scaledPoseInput * -0.28f;
        if (0.6f < rawAmplifiedPose)
            HeroTweaks[3].target.z = 0.6f;
        else if (rawAmplifiedPose < -0.6f)
            HeroTweaks[3].target.z = -0.6f;
        unclampedPoseMagnitude = FastAbsF(scaledPoseInput) * 0.2f;
        HeroTweaks[3].target.y = unclampedPoseMagnitude;
        if (0.2f < unclampedPoseMagnitude)
            HeroTweaks[3].target.y = 0.2f;
        else if (unclampedPoseMagnitude < -0.2f)
            HeroTweaks[3].target.y = -0.2f;
        HeroTweaks[3].target.x = FastAbsF(scaledPoseInput) * 0.16f;
        if (Hero.state == HERO_STATE_ROCKET_HOVER) {
            if (frameTime * 0.5f < Hero.flatSpeed) {
                relativeDisplacementAngle = FastSubRots( FastArcTan(Hero.displacement.x, Hero.displacement.y), Hero.rotation.z);
                motionCorrectionScale = Hero.flatSpeed * 3.0f;
                HeroTweaks[0].target.x = -FastAngleCosF(relativeDisplacementAngle) * motionCorrectionScale;
                HeroTweaks[0].target.y = FastAngleSinF(relativeDisplacementAngle) * motionCorrectionScale;
                if (0.43633232f < HeroTweaks[0].target.x)
                    HeroTweaks[0].target.x = 0.43633232f;
                else if (HeroTweaks[0].target.x < -0.43633232f)
                    HeroTweaks[0].target.x = -0.43633232f;
                if (0.43633232f < HeroTweaks[0].target.y)
                    HeroTweaks[0].target.y = 0.43633232f;
                else if (HeroTweaks[0].target.y < -0.43633232f)
                    HeroTweaks[0].target.y = -0.43633232f;
            }
            HeroTweaks[0].target.y = FastAddRots(HeroTweaks[0].target.y, -0.12217305f);
        }
        HeroTweaks[13].target.z = -scaledPoseInput * 0.35f;
        HeroTweaks[14].target.z = -scaledPoseInput * 0.3f;
        HeroTweaks[15].target.z = -scaledPoseInput * 0.3f;
        HeroTweaks[16].target.z = -scaledPoseInput * 0.3f;
    } else if (Hero.stateType == HERO_STATE_TYPE_FALL || Hero.stateType == HERO_STATE_TYPE_JUMP) {
        Hero_SetTweaker0(0.04f, 0.2f);
        Hero_SetTweaker1(0.04f, 0.2f);
        Hero_SetTweaker2(0.04f, 0.2f);
        Hero_SetTweaker3(0.02f, 0.2f);
        turnInput = Hero.turnDelta;
        if (1.4f < turnInput)
            turnInput = 1.4f;
        else if (turnInput < -1.4f)
            turnInput = -1.4f;
        HeroTweaks[1].target.z = turnInput * 0.29f;
        HeroTweaks[2].target.x = turnInput * -0.27f;
        HeroTweaks[3].target.z = turnInput * 0.87f;
        HeroTweaks[13].target.z = -turnInput * 0.35f;
        HeroTweaks[14].target.z = -turnInput * 0.3f;
        HeroTweaks[15].target.z = -turnInput * 0.3f;
        HeroTweaks[16].target.z = -turnInput * 0.3f;
    }
}

void Hero_SetBackpackSway(void)
{
    if (Hero.items[3].moby2 == 0)
        return;

    if (CheatsActivated[3] != 0)
        HeroTweaks[18].scale = HeroItemScale;

    float scale = 1024.0f / Hero.items[3].moby2->scale;
    if (Hero.state == HERO_STATE_WALK) {
        float turn = Hero.turnDelta;
        HeroTweaks[18].gain = 0.02f;
        HeroTweaks[18].damp = 0.35f;
        if (turn > 1.4f)
            turn = 1.4f;

        else if (turn < -1.4f)
            turn = -1.4f;

        float lean = -turn * 1.2f;
        if (lean > 1.3089969f)
            lean = 1.3089969f;

        else if (lean < -1.3089969f)
            lean = -1.3089969f;

        HeroTweaks[18].target.z = lean;
        float sway = 0.1f;
        sway = FastAbsF(turn) * sway + sway;
        if (sway > 0.07f)
            sway = 0.07f;

        HeroTweaks[18].transTarget.z = sway * scale;
    }
}

void FastMtx3Transpose(Mtx4 *out, Mtx4 *matrix);
void FastTransformVec4(Vec4 *out, Vec4 *vector, Mtx4 *matrix);
float FastFSqrt(float value);

void Hero_AlignToVec(Vec4 *direction, Vec4 *out)
{
    Mtx4 orientation;
    Mtx4 inverse;
    Vec4 local;

    CopyVec4Inline(&local, direction);
    FastEulerToMtx1(&orientation, &Hero.moby->rotation);
    FastMtx3Transpose(&inverse, &orientation);
    FastTransformVec4(&local, &local, &inverse);

    out->x = FastArcTan(FastFSqrt(local.x * local.x + local.z * local.z), local.y);
    out->y = -FastArcTan(local.z, local.x);
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hero1", func_00236090);

void Hero_Turn3D_XYZ(Vec4 *referenceVector, Mtx4 *matrix, float gain, float damping, float limit, Vec4 *rotation)
{
    Mtx4 pitchMatrix;
    Mtx4 rollMatrix;
    Vec4 rotationAngles;
    Vec4 axis;
    float smoothedPitch;
    float dot, pitch, yaw, roll;
    smoothedPitch = 0.0f;
    CopyVec4(&matrix->v0, &Hero.mtx.v0);
    CopyVec4(&matrix->v1, &Hero.mtx.v1);
    CopyVec4(&matrix->v2, &Hero.mtx.v2);
    CopyVec4(&matrix->v3, &Hero.mtx.v3);
    dot = FastVec3Dot(referenceVector, &matrix->v2);
    pitch = FastArcTan(dot, FastFSqrt(1.0f - dot * dot));
    FastVec3Cross(&axis, referenceVector, &matrix->v2);
    if (axis.z < 0.99f) {
        roll = FastArcTan(axis.x, axis.y);
        rotationAngles.x = 0.0f;
        rotationAngles.y = 0.0f;
        rotationAngles.z = -roll;
        FastEulerToMtx2(&rollMatrix, &rotationAngles);
        FastMtxTransform(matrix, &rollMatrix, matrix);
        FastTransformVec4(&axis, &axis, &rollMatrix);
        yaw = FastArcTan(axis.z, axis.x);
        rotationAngles.x = 0.0f;
        rotationAngles.z = 0.0f;
        rotationAngles.y = -yaw;
        FastEulerToMtx2(&pitchMatrix, &rotationAngles);
        FastMtxTransform(matrix, &pitchMatrix, matrix);
        FastTransformVec4(&axis, &axis, &pitchMatrix);
    }

    else {
        roll = 0.0f;
        yaw = roll;
    }
    if (rotation) {
        rotationAngles.z = pitch;
        rotationAngles.x = 0.0f;
    }

    else {
        AccelDeltAng(smoothedPitch, pitch, Hero.tiltSpeedY, gain, damping, limit, 0);
        rotationAngles.x = 0.0f;
        rotationAngles.z = smoothedPitch;
    }
    rotationAngles.y = 0.0f;
    FastEulerToMtx2(&rollMatrix, &rotationAngles);
    FastMtxTransform(matrix, &rollMatrix, matrix);
    rotationAngles.y = yaw;
    rotationAngles.z = 0.0f;
    FastEulerToMtx2(&pitchMatrix, &rotationAngles);
    FastMtxTransform(matrix, &pitchMatrix, matrix);
    rotationAngles.z = roll;
    rotationAngles.y = 0.0f;
    FastEulerToMtx2(&rollMatrix, &rotationAngles);
    FastMtxTransform(matrix, &rollMatrix, matrix);
    if (rotation)
        DecomposeMtx4ToAng(matrix, rotation);
    else
        DecomposeMtx4ToAng(matrix, &Hero.rotation);
}


void Hero_AlignToGravityInAir(void)
{
    Mtx4 workingMatrix;
    Vec4 referenceVector;
    Vec4 originalOffset;
    Vec4 transformedOffset;
    float smoothing;

    ClearVec4(&referenceVector);
    ClearVec4(&originalOffset);
    ClearVec4(&transformedOffset);
    referenceVector.z = 1.0f;
    originalOffset.z = 0.8f;
    transformedOffset.z = 0.8f;
    smoothing = transStepScaleSq * 0.3f;
    FastTransformVec4(&originalOffset, &originalOffset, &Hero.mtx);
    CopyVec4(&referenceVector, &Hero.groundNormal);
    if (Hero.gravityMode == HERO_GRAVITY_TO_POINT)
        FastVec3Scale(&referenceVector, &Hero.gravityDir, -1.0f);

    if (Hero.gravityMode == HERO_GRAVITY_GROUND_NORMAL) {
        if (Hero.framesNotGrounded < FastScaleRoundInt(10) || Hero.groundDist < 1.0f)
            CopyVec4(&referenceVector, &Hero.groundNormal);
    }

    if (Hero.framesNotGrounded != 0 && Hero.magnetWalkTimer != 0)
        smoothing = transStepScaleSq * 0.001f;

    Hero_Turn3D_XYZ(&referenceVector, &workingMatrix, smoothing, smoothing, 0.0f, 0);
    if (Hero.gravityMode == HERO_GRAVITY_GROUND_NORMAL && Hero.framesNotGrounded != 0) {
        FastTransformVec4(&transformedOffset, &transformedOffset, &workingMatrix);
        FastSubVec3(&Hero.position, &Hero.position, &transformedOffset);
        FastVec3Add(&Hero.position, &Hero.position, &originalOffset);
    }
}


void Hero_AlignToGravityInAir(void);

// Tilts the hero back to upright when gravity is normal; with gravity changes or magnet walking, tilts
// to the gravity direction.
void Hero_AlignToGravity(void)
{
    int32_t mode = Hero.gravityMode;
    if (Hero.magnetWalkTimer)
        mode = 1;

    switch (mode) {
        case 0: {
            float tiltTargets[2];
            int32_t state = Hero.state;

            if ((uint32_t)(state - HERO_STATE_GRAPPLE_PULL) < 2)
                return;

            int32_t type = Hero.stateType;
            if (type == 0x11 || type == 0x15 || type == 0x16)
                return;

            if (state == HERO_STATE_DEATH_FALL || state == HERO_STATE_SLIDE || state == HERO_STATE_SWING_FALL || state == HERO_STATE_SWING)
                return;

            tiltTargets[0] = 0.0f;
            tiltTargets[1] = 0.0f;
            AccelDeltAng(Hero.rotation.x, -tiltTargets[0], Hero.tiltSpeedX, transStepScaleSq * 0.015f, transStepScaleSq * 0.3f, frameTime * 5.2359877f, 0);
            AccelDeltAng(Hero.rotation.y, -tiltTargets[1], Hero.tiltSpeedY, transStepScaleSq * 0.015f, transStepScaleSq * 0.3f, frameTime * 5.2359877f, 0);
            break;
        }

        case 1:
        case 2:
            Hero_AlignToGravityInAir();
            break;
    }
}

void Hero_ApplyFriction(float friction)
{
    Vec4 *momentum = &Hero.externalMomentum;
    float speed = Hero_RelativeXYLength(momentum);
    if (speed > 0.001f) {
        Hero_ToHeroRelative(momentum, momentum, 0.0f);
        float remaining = speed - friction;
        if (remaining < 0.0f)
            remaining = 0.0f;

        Hero_SetRelativeZ(momentum, momentum, remaining);
        FastVec3Add(&Hero.velocity, &Hero.velocity, momentum);
    }

    else
        FastVecZero(momentum);
}

int32_t Hero_PlaySound(int32_t soundId, int32_t flags)
{
    if (Hero.type == HERO_TYPE_HOLOGUISE) {
        MobyInstance *soundMoby = Hero.ratchetMoby;

        if (soundMoby != 0) {
            CopyVec4Inline(&soundMoby->pos, &Hero.position);

            return sound_PlayMobySound(soundId, flags, soundMoby);
        }
    }

    else
        return sound_PlayMobySound(soundId, flags, Hero.moby);

    return -1;
}

enum { HERO_LOOP_SOUND_FLAGS = 4 };
int32_t sound_PlayMobySound(int32_t soundId, int32_t flags, MobyInstance *moby);

void Hero_PlayLoopSound(int32_t slot, MobyInstance *moby, int32_t soundId)
{
    if (Hero.loopSounds[slot] == -1)
        Hero.loopSounds[slot] = sound_PlayMobySound(soundId, HERO_LOOP_SOUND_FLAGS, moby);

    Hero.loopSoundMobys[slot] = moby;
}

void Hero_QueueSound(int32_t sound, int32_t delay, int32_t flags)
{
    HeroState *hero = &Hero;
    HeroQueuedSound *entry = hero->soundQueue;

    for (int32_t slot = 0; slot < HERO_SOUND_QUEUE_COUNT; slot++, entry++) {
        if (!entry->active) {
            entry->active = 1;
            entry->flags = flags;
            entry->timer = delay;
            entry->soundId = sound;

            return;
        }
    }
}

void Hero_UpdateQueuedSounds(void)
{
    for (int32_t slot = 0; slot < HERO_SOUND_QUEUE_COUNT; slot++) {
        if (FastDecTimer(Hero.soundQueue[slot].timer) == 2) {
            Hero.soundQueue[slot].active = 0;
            Hero_PlaySound(Hero.soundQueue[slot].soundId, Hero.soundQueue[slot].flags);
        }
    }
}

void Hero_Warp(float *position, float *rotation, int32_t requestedState, int32_t resetCamera)
{
    Vec4 *heroPosition = &HeroPosition;
    Vec4 *heroRotation;

    CopyVec4Inline(heroPosition, (Vec4 *)position);
    HeroState *hero = (HeroState *)((Mtx4 *)heroPosition - 2);
    CopyVec4Inline(&hero->moby->pos, (Vec4 *)position);
    heroRotation = heroPosition + 1;
    CopyVec4Inline(heroRotation, (Vec4 *)rotation);
    FastEulerToMtx1(&hero->mtx, heroRotation);
    FastEulerToMtx(&hero->moby->transform, heroRotation);
    Hero_ZeroThrustVars();
    DeleteMotionBlur(&hero->trail);
    hero->framesNotGrounded = 1;
    hero->unk364Flags &= ~1;
    hero->unk364Flags &= ~2;
    hero->unk360 = 0;
    FastVecZero(&hero->platformDelta);
    FastVecZero(&hero->velocity);
    FastVecZero(&hero->displacement);
    FastVecZero(&hero->resolvedVelocity);
    FastVecZero(&hero->resolvedVelocityZ);
    FastVecZero(&hero->externalMomentum);
    FastVecZero((Vec4 *)&hero->tiltSpeedX);
    hero->turnSpeed = 0.0f;
    hero->hoverLatch = 0;
    InitPadRing();
    Hero_PlayBackpackIdle();
    Hero_ResetTweakers();

    if (requestedState != -1)
        Hero_InitBodyState(requestedState, 1);

    Hero_SnapAnim(hero->moby->animationId, hero->moby->animationFrame);

    if (hero->stateType == HERO_STATE_TYPE_SWIM)
        GameCamera.camUnderWater = 1;
    else
        GameCamera.camUnderWater = 0;

    Hero_GetGroundInfo();

    if (resetCamera)
        Camera_resetToFollow();

    MB_SetVarsFromEnvSample(Hero.moby);
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hero1", Hero_EdgeStop);

void Hero_JumpOrSnapJumpCheck(MobyInstance *moby, int32_t hitCount)
{
    if (hitCount != 0) {
        if (Hero.meleeHit == 0) {
            sound_PlayMobySound(1, 0, moby);
            Hero.meleeHit = 1;
        }

        for (int32_t hitIndex = 0; hitIndex < hitCount; hitIndex++) {
            MobyInstance *hit = HeroSphereQueryResults[hitIndex];
            int32_t classType = hit && hit->pClass ? hit->pClass->type : 0;

            if (classType == 5 || classType == 9) {
                Vec4 sparkPosition;
                CopyVec4Inline(&sparkPosition, &HeroSphereQueryResults[hitIndex]->pos);
                Hero_SubGravity(0.5f, (float *)&sparkPosition, (float *)&sparkPosition);
                FUN_002bdb18(&sparkPosition, 4);
            }
        }
    }
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hero1", Hero_ThrowWrench);

// Jump tables and data of the gadget helpers that are not decompiled yet. They sit in the same .rodata
// piece as the jump table of Hero_DoBehavior.





extern WaterTile *WaterTiles;
void WaterTile_PutDrop(WaterTile *tile, int32_t tiles, int32_t mode, float x, float y, float radius, float height);

int32_t Hero_GetAnim(int32_t animation);
void Hero_TransAnim(int32_t animation, int32_t frame, float blend);
int32_t Hero_GetIdleAnim(int32_t index);
void Hero_PlayBackpackIdle(void);
int32_t Hero_PlaySound(int32_t soundId, int32_t flags);
void Hero_QueueSound(int32_t soundId, int32_t flags, int32_t delay);
void Hero_SpawnWaterSplash(int32_t puffs, int32_t debris, int32_t flash);
void Hero_KillLoopingSounds(void);
int32_t Hero_CheckGadgetReady(void);
void Hero_ClearBlock(void);
void Hero_ResetIfTypeThree(void);
void Hero_UpdateWeaponReadyAnim(int32_t previous, int32_t current);
void Hero_ScaleMotion(float scale);
void Hero_UpdateAutoTargetAim(float range, float coneAngle, float elevationLimit);
void Hero_SetNextAnimFrame(int32_t animation, int32_t frame);
void AddMotionBlurElem(MotionBlur *blur, int32_t alpha, int32_t stepsBehindTarget);
void Hero_ToHeroRelative(Vec4 *out, Vec4 *in, float z);
float Hero_RelativeXYLength(float *vector);
MobyInstance *Hero_HandGadgetID(int32_t slot);
float Hero_GetRotationHistory(int32_t back);
int32_t Hero_IsInSpecialMovementState(void);
void Hero_GetIdealThrustFromPad(float scale, int32_t mode);
void MB_transAnim(MobyInstance *pMoby, int32_t seq, int32_t frm, int32_t steps);
COLL_DAM_OUT *_MB_damage(MobyInstance *pMoby, int32_t damageMask, int32_t noClearDamage);
float MB_randRange2(float low, float high);
extern float frameTime;
extern float frameTimeSq;
extern uint8_t optMirrorAnim;
extern int32_t Level;
extern int32_t videoModePal;
extern float transStepScale;

// Small data of the hero code. Only the timers are named so far, the rest belongs to hero functions
// that are not decompiled yet.
// Callees of Hero_DoBehavior.
void Hero_SpawnWaterRings(int32_t first, int32_t second);
void Hero_SpawnWaterWake(int32_t first, int32_t second);
void Hero_SpawnWaterDrops(int32_t first, int32_t second);
void Hero_SpawnWaterBubbles(int32_t first, int32_t second);
void Hero_ThrustToMotion(float scale, float step);
void Hero_EdgeStop(float first, float second);
void Hero_GunTurnWalk(void);
void Hero_TurnWalk(void);
void Hero_GetAnimFrameBlend(float a, float b, float c, float d);
void Hero_ApplyFriction(float amount);
void Hero_AddGravity(Vec4 *out, Vec4 *vector, float scale);
void Hero_SubGravity(float scale, Vec4 *out, Vec4 *vector);
void Hero_KneeBumpMotion(int32_t mode);
void Hero_WallSloopMotion(void);
void Hero_ThrustToMotionFwd(float speed);
void Hero_SurfBob(void);
void Hero_SetBankTwistSway(void);
void Hero_SetBackpackSway(void);
void Hero_JumpTranslation(float amount);
void Hero_JumpThrustGrav(void);
void Hero_JumpTurnTrans(void);
void Hero_UpdateLedge(void);
void Hero_CheckLedgeGrab(void);
void Hero_ThrowWrench(void);
void Hero_ToWorldVector(Vec4 *out, Vec4 *vector, float scale);
void Hero_ToWorldPos(Vec4 *out, Vec4 *vector, float scale);
float Hero_SinCosDot(Vec4 *vector);
void Hero_SetRelativeZ(Vec4 *out, Vec4 *vector, float z);
void Hero_ForwardComponent(Vec4 *out, Vec4 *vector);
float Hero_RelativeZComponent(Vec4 *vector);
float Hero_GetLoopedAnimFrame(float *table, int32_t frames);
void Hero_GetIdealThrustForWalk(void);
float FastVec3DistLen(Vec4 *from, Vec4 *to);
void FastSubVec3(Vec4 *out, Vec4 *minuend, Vec4 *subtrahend);
float FastVec3Dot(Vec4 *first, Vec4 *second);
void FastVec3Normalize(Vec4 *out, Vec4 *vector, float length);
int32_t FastVecNormalizeScaled(float scale, Vec4 *out, Vec4 *vector);
float FastSubRots(float first, float second);
float FastDiffRots(float first, float second);
float FastVec3Length(Vec4 *vector);
int32_t CollMobySphere(float radius, Vec4 *center, int32_t flags, MobyInstance *ignore, COLL_DAM_IN *damage);

void CollDamageMobyDirect(MobyInstance *pMoby, MobyInstance *pDamager, int32_t damageFlags, Vec4 *ip, Vec4 *momentum, float damageHp);
int32_t SpawnPart_034(Vec4 *position, Vec4 *velocity, float first, float second);
void *SpawnPart_047(Vec4 *position, Vec4 *velocity, float scale);
void UpdateMotionBlur(MotionBlur *blur, int32_t fadeout);




extern float transStepScaleSq;
extern float HeroYawReference[];
extern HeroJumpSpeedTweaks HeroJumpSpeeds;
extern MobyInstance *HeroSphereQueryResults[];
extern float HeroSwimSpeedWeights[];
extern float HeroLedgeShimmySpeeds[];

// Stack scratch space shared by the states of Hero_DoBehavior; each state views it as its own set
// of vectors.
union HeroDoBehaviorScratch {
    Vec4 vectors[6];
    struct {
        Vec4 cameraAxis;
    } look;
    struct {
        Vec4 bonePos;
        Vec4 velocity;
        Vec4 offset;
    } particle;
    struct {
        Vec4 hitPos;
        Vec4 hitDirection;
        Vec4 unused;
        COLL_DAM_IN hit;
    } rocketStomp;
    struct {
        Vec4 hitPos;
        COLL_DAM_IN hit;
        Vec4 hitDirection;
    } jumpAttack;
    struct {
        COLL_DAM_IN hit;
        Vec4 hitDirection;
        Vec4 hitPos;
    } walloper;
    struct {
        Vec4 impulse;
    } wade;
    struct {
        Vec4 bubblePos;
        Vec4 bubbleVelocity;
    } slide;
    struct {
        Vec4 grabA;
        Vec4 grabB;
        Vec4 position;
        Vec4 offsetPosition;
        Vec4 sideStep;
        Vec4 midpoint;
    } ledge;
    struct {
        Vec4 start;
        Vec4 end;
    } jumpProbe;
    struct {
        Vec4 center;
        Vec4 shove;
    } crateSmash;
    struct {
        Vec4 toTarget;
    } walk;
    struct {
        Vec4 toTarget;
    } skid;
};

void Hero_DoBehavior(void)
{
    HeroDoBehaviorScratch scratch;
    MobyInstance *moby;
    int32_t prevState;
    int32_t prevAnim;
    int32_t fast;
    Vec4 *heroVelocity;

    moby = Hero.moby;
    prevState = Hero.subState;
    prevAnim = moby->animationId;

    switch (Hero.state) {
    case HERO_STATE_IDLE:
    case HERO_STATE_LOOK:
    case HERO_STATE_SKID:
    case HERO_STATE_CROUCH:
    case HERO_STATE_ITEM_BUTTON_RELEASE_WAIT:
    case HERO_STATE_VISIBOMB:
    case HERO_STATE_WEAPON_FIRST_PERSON_VIEW:
    case HERO_STATE_ACTIVATE_SONIC_SUMMONER_MOUSE:
    case HERO_STATE_DEATH:
    case HERO_STATE_MAGNE_ATTACK:
    case HERO_STATE_MAGNE_JUMP:
    case HERO_STATE_CUT_SCENE:
    case HERO_STATE_ELECTRIC_DEATH: {
        float speed;

        if (Hero.wading != 0)
            Hero_SpawnWaterRings(0xF, 0x1E);

        Hero_ThrustToMotion(0.5f, frameTime * 2.0f);
        Hero_EdgeStop(3.7f, 0.0f);
        Hero_GetIdealThrustFromPad(1.0f, 0);

        if (Hero.state == HERO_STATE_LOOK || Hero.state == HERO_STATE_WEAPON_FIRST_PERSON_VIEW) {
            if (Hero.invisible != 0) {
                ClearVec4(&scratch.look.cameraAxis);
                scratch.look.cameraAxis.x = 1.0f;
                FastVecMtx3Mult(&Hero.moveDirection, &scratch.look.cameraAxis, (Mtx4 *)&GameCamera.orientMtx);
                Hero.idealRotZ = GameCamera.rot.z;
                Hero_Turn(transStepScaleSq, transStepScaleSq * 0.0f, frameTime * 174.53293f, 0);

                if (HelpHintTimer > 0) {
                    if (FastDecTimer(HelpHintTimer)) {
                        if (ActionUsageStats[18].count < 0xFFFF)
                            ActionUsageStats[18].count++;

                        if (FastScaleRoundInt(TotalPlayTime) / 600 > ActionUsageStats[18].latestTimeBucket)
                            ActionUsageStats[18].latestTimeBucket = FastScaleRoundInt(TotalPlayTime) / 600;

                        ActionUsageStats[18].levelMask = ActionUsageStats[18].levelMask | (1 << Level) | 0x80000000;
                        HelpHintTimer = -1;
                        HeroSdata15F68C++;
                    }
                }
            }
        }

        if (Hero.state == HERO_STATE_SKID) {
            if (Hero_CheckGadgetReady() != 0)
                break;
        }

        if (Hero.state == HERO_STATE_CROUCH || Hero.state == HERO_STATE_ITEM_BUTTON_RELEASE_WAIT) {
            if (Hero.padMagnitude > 0.2f || Hero.moby->animationId == HERO_ANIM_CROUCH_MOVE_RIGHT || Hero.moby->animationId == HERO_ANIM_CROUCH_MOVE_LEFT) {
                if (Hero.state == HERO_STATE_CROUCH)
                    Hero_Turn(transStepScaleSq * 0.002f, transStepScaleSq * 0.07f, frameTime * 6.981317f, 0);

                else if (Hero.state == HERO_STATE_ITEM_BUTTON_RELEASE_WAIT)
                    Hero_GunTurnWalk();

                if (FastAbsF(Hero.turnSpeed) > frameTime * 0.34906584f) {
                    int32_t neg;
                    int32_t anim;

                    neg = 1;

                    if (!(Hero.turnSpeed < 0.0f))
                        neg = 0;

                    anim = neg + HERO_ANIM_CROUCH_MOVE_RIGHT;

                    if (Hero.moby->animationId != anim)
                        Hero_TransAnim(anim, 0, FastScaleRoundInt(5));

                    Hero.animSpeed = FastAbsF(Hero.turnSpeed) / (frameTime * 3.3161256f);

                    if (Hero.animSpeed < 0.55f)
                        Hero.animSpeed = 0.55f;

                    if (Hero.animSpeed > 2.5f)
                        Hero.animSpeed = 2.5f;
                }

                else if (Hero.turnSpeed == 0.0f) {
                    int32_t anim;

                    anim = HERO_ANIM_CROUCH;

                    if (Hero.state == HERO_STATE_ITEM_BUTTON_RELEASE_WAIT)
                        anim = Hero_GetIdleAnim(0);

                    if (Hero.moby->animationId != anim)
                        Hero_TransAnim(anim, 0, FastScaleRoundInt(7));
                }
            }
        }

        Hero.idealSpeed = 0.0f;

        if (Hero.state == HERO_STATE_SKID) {
            float slopeScale;

            slopeScale = Hero.moveSlope + 1.0f;

            if (slopeScale > 1.0f)
                slopeScale = 1.0f;

            speed = frameTimeSq * 12.0f * slopeScale;
            Hero.skidDecel = speed;

            if (Hero.moby->updateId == Hero.moby->animationId && Hero.moby->updateId != HERO_ANIM_SLIDE) {
                float animRatio;

                animRatio = Hero.flatSpeed / speed;

                if (FastScaleRoundInt(5) < animRatio && Hero.moby->animationFrame < 5.5f) {
                    Hero_GetAnimFrameBlend(13.0f, animRatio, 0.5f, -1.0f);

                    if (Hero.animSpeed > 1.1f)
                        Hero.animSpeed = 1.1f;
                }

                else if (Hero.moby->animationFrame > 6.5f)
                    Hero.animSpeed = 1.0f;
            }
        }

        else {
            if (Hero.state == HERO_STATE_CROUCH)
                speed = frameTimeSq * 6.48f;

            else
                speed = frameTimeSq * 12.6f;
        }

        Hero_ThrustModeAccel(0.0f, speed);
        FastVecZero(&Hero.velocity);
        Hero_ApplyFriction(speed);

        if (Hero.onMagnetGround != 0 && UnlockableItems[GADGET_MAGNE_BOOTS] != 0) {
            if (Hero.groundDist > 0.2f)
                Hero_AddGravity(&Hero.velocity, &Hero.resolvedVelocity, frameTimeSq * 24.0f);

            else {
                Hero_AddGravity(&Hero.velocity, &Hero.velocity, frameTimeSq * 54.0f);

                if (Hero.standingOnMoby != 0) {
                    CopyVec4Inline(&Hero.position, &Hero.groundPoint);
                    Hero.groundDist = 0.0f;
                    Hero.framesNotGrounded = 0;
                }
            }
        }

        else {
            Hero_KneeBumpMotion(0);

            if (Hero.framesNotGrounded != 0) {
                Hero_AddGravity(&Hero.velocity, &Hero.resolvedVelocityZ, frameTimeSq * 25.0f);
                Hero_WallSloopMotion();
            }

            else
                Hero_AddGravity(&Hero.velocity, &Hero.velocity, frameTimeSq * 54.0f);
        }
    } break;
    case HERO_STATE_ICEWATER_FREEZE:
        if (Hero.sinkEffectMoby == 0) {
            MobyInstance *itemMoby;

            itemMoby = CreateMoby(OCLASS_ICE_CUBE);
            Hero.sinkEffectMoby = itemMoby;

            if (Hero.sinkEffectMoby != 0) {
                CopyVec4Inline(&itemMoby->pos, &Hero.position);
                CopyVec4Inline(&itemMoby->rotation, &Hero.rotation);
                itemMoby->drawDistance = 0x40;
                Hero.sinkEffectMoby->drawn = 1;
                Hero.sinkEffectMoby->updateDistance = 0;
                Hero.sinkEffectMoby->alpha = 0;
                Hero.sinkEffectMoby->modeBits |= 0x800;
                PostUpdateMoby(Hero.sinkEffectMoby);
                sound_PlayMobySound(0, 0, Hero.sinkEffectMoby);
            }
        }

        if (Hero.sinkEffectMoby != 0) {
            Hero.sinkEffectMoby->alpha += FastFloatToInt(transStepScale * 5.0f);

            if (Hero.sinkEffectMoby->alpha > 0x80)
                Hero.sinkEffectMoby->alpha = 0x80;

            {
                MobyInstance *sinkFollowerMoby = Hero.sinkEffectMoby;
                MobyInstance *heroMoby = Hero.moby;

                CopyVec4Inline(&sinkFollowerMoby->pos, &heroMoby->pos);
                CopyVec4Inline(&sinkFollowerMoby->rotation, &heroMoby->rotation);
                PostUpdateMoby(sinkFollowerMoby);
            }
        }

        Hero.velocity.z = 0.0f;
        {
            float len;

            len = FastVec3Length(&Hero.velocity);
            FastVecNormalizeScaled(transStepScale * -0.07999998f * len + len, &Hero.velocity, &Hero.velocity);
        }

        Hero_SurfBob();
        break;
    case HERO_STATE_SWIMUNDER:
    case HERO_STATE_IDLEUNDER:
    case HERO_STATE_CHARGEUNDER: {
        float lim;
        float turn;
        float trig;
        float bankDamping;
        float bankSpring;
        float old;
        float roll;
        float swimVelocityPitch;
        float lean;

        if (Hero.state == HERO_STATE_CHARGEUNDER)
            Hero_PlayLoopSound(5, Hero.moby, 0x13);

        else {
            if (Hero.loopSounds[5] != -1) {
                SoundVoiceWindow *voice = (SoundVoiceWindow *)((char *)&audioState + Hero.loopSounds[5] * sizeof(SoundVoice));

                if (voice->voice.pMoby == Hero.moby) {
                    if (voice->voice.status != 0)
                        sound_KillChannel(Hero.loopSounds[5]);
                }
            }

            Hero.loopSounds[5] = -1;
        }

        if (Hero.splashEffectTimer != 0) {
            int32_t bubbleCount;

            FastDecTimer(Hero.splashEffectTimer);
            bubbleCount = Hero.splashEffectTimer >> 2;

            if (bubbleCount > 8)
                bubbleCount = 8;

            Hero_SpawnWaterBubbles(bubbleCount, 0);
        }

        if (Hero.state == HERO_STATE_SWIMUNDER && Hero.animChanging == 0) {
            if (Hero.animFrame > 0.0f && Hero.animFrame < 10.0f)
                Hero_SpawnWaterBubbles(4, 1);
        }

        if (Hero.state == HERO_STATE_IDLEUNDER && Hero.prevState == HERO_STATE_CHARGEUNDER && Hero.stateTimer < FastScaleRoundInt(0xF))
            Hero_SpawnWaterBubbles((FastScaleRoundInt(0x14) - Hero.stateTimer) / 3 + 1, 1);

        if (Hero.subState == 1) {
            if (Hero.stateTimer == 1) {
                Hero_SpawnWaterSplash(3, 0x10, 0);

                if (WaterTiles != 0)
                    WaterTile_PutDrop(WaterTiles, WaterTileCnt, 0, Hero.position.x, Hero.position.y, 0.4f, -0.3f);

                Hero.splashEffectTimer = FastScaleRoundInt(0x46);
            }

            if (++Hero.swimEntryFrames > FastScaleRoundInt(0x28))
                Hero.subState = 0;
        }

        lim = frameTime * 0.6981317f;
        turn = 0.0f;
        trig = padState.analog[10] < padState.analog[11] ? padState.analog[11] : padState.analog[10];
        bankDamping = transStepScaleSq * 0.2f;
        bankSpring = transStepScaleSq * 0.015f;
        lim = lim + (frameTime * 1.2217305f - lim) * trig;

        if (((padState.bits & PAD_SQUARE) && !(padState.bits & PAD_CROSS)) || Hero.subState == 1) {
            float turnStrength;

            turnStrength = padState.analog[11] * 1.5f;

            if (turnStrength > 1.0f)
                turnStrength = 1.0f;

            if (turnStrength < 0.2f)
                turnStrength = 0.2f;

            if (padState.term_id != 0x79) {
                Hero.cwTurnFrames = 0;
                Hero.swimSquareHoldFrames++;
                turnStrength = Hero.swimSquareHoldFrames * 0.5f / FastScaleRoundInt(0x14) + 0.5f;

                if (turnStrength > 1.0f)
                    turnStrength = 1.0f;
            }

            if (Hero.subState == 1 && turnStrength < 0.35f)
                turnStrength = 0.35f;

            turn = turnStrength * 1.3613569f;
        }

        else if (padState.bits & PAD_CROSS) {
            float turnStrength;

            turnStrength = padState.analog[10] * 1.5f;

            if (turnStrength > 1.0f)
                turnStrength = 1.0f;

            if (turnStrength < 0.2f)
                turnStrength = 0.2f;

            if (padState.term_id != 0x79) {
                Hero.swimSquareHoldFrames = 0;
                Hero.cwTurnFrames++;
                turnStrength = Hero.cwTurnFrames * 0.5f / FastScaleRoundInt(0x14) + 0.5f;

                if (turnStrength > 1.0f)
                    turnStrength = 1.0f;
            }

            if (Hero.oxygen < 1500.0f)
                turnStrength = 1.0f;

            turn = turnStrength * -1.3613569f;
        }

        else {
            Hero.cwTurnFrames = 0;
            Hero.swimSquareHoldFrames = 0;
        }

        if (padState.bits & PAD_CROSS) {
            Hero.jumpButtonFrames++;

            if (padState.analog[10] > 0.75f) {
                if (++Hero.swimHardPressFrames > FastScaleRoundInt(0x5A)) {
                    if (ActionUsageStats[11].count < 0xFFFF)
                        ActionUsageStats[11].count++;
                }

                if (FastScaleRoundInt(TotalPlayTime) / 600 > ActionUsageStats[11].latestTimeBucket)
                    ActionUsageStats[11].latestTimeBucket = FastScaleRoundInt(TotalPlayTime) / 600;

                ActionUsageStats[11].levelMask = ActionUsageStats[11].levelMask | (1 << Level) | 0x80000000;
            }

            else
                Hero.swimHardPressFrames = 0;
        }

        else {
            Hero.jumpButtonFrames = 0;
            Hero.swimHardPressFrames = 0;
        }

        if (padState.bitsOn & PAD_CROSS) {
            if (worldUpdateTime - Hero.lastCrossPressFrame < FastScaleRoundInt(0x46))
                Hero.swimCrossTapCount++;

            Hero.lastCrossPressFrame = worldUpdateTime;
        }

        if (Hero.jumpButtonFrames > FastScaleRoundInt(0x46))
            Hero.swimCrossTapCount = 0;

        if (padState.bits & PAD_SQUARE)
            Hero.swimCrossTapCount = 0;

        if (Hero.state == HERO_STATE_IDLEUNDER)
            turn = 0.0f;

        old = Hero.rotation.y;
        AccelDeltAng(Hero.rotation.y, turn, Hero.swimBankSpeed, bankSpring, bankDamping, lim, 0);
        roll = FastSubRots(Hero.rotation.y, old);
        Hero_GetIdealThrustFromPad(1.0f, 0);
        Hero_Turn(transStepScaleSq * 0.007f, transStepScaleSq * 0.08f, frameTime * 5.2359877f, 0);
        Hero.swimYawSpeed = Hero.turnSpeed;
        FastDecTimer(Hero.swimThrustTimer);

        if (Hero.subState == 1)
            Hero.idealSpeed = frameTime * 6.0f;

        else if (Hero.state == HERO_STATE_CHARGEUNDER) {
            if (padState.bits & (PAD_R2 | PAD_R1))
                Hero.idealSpeed = frameTime * 7.0f;

            else
                Hero.idealSpeed = frameTime * 7.0f * 0.4f;
        }

        else
            Hero.idealSpeed = frameTime * 3.0f;

        {
            float speedScale;

            speedScale = Hero.padMagnitude;

            if ((padState.bits & (PAD_CROSS | PAD_SQUARE)) || Hero.subState == 1) {
                if (speedScale < 1.0f)
                    speedScale = 1.0f;
            }

            if (Hero.padMagnitude > 0.15f) {
                float minScale;

                minScale = 0.35f;

                if (Hero.state == HERO_STATE_CHARGEUNDER)
                    minScale = 0.4f;

                if (speedScale < minScale)
                    speedScale = minScale;
            }

            if (Hero.state != HERO_STATE_CHARGEUNDER || !(padState.bits & (PAD_R2 | PAD_R1)))
                Hero.idealSpeed *= speedScale;
        }

        if (FastDecTimer(Hero.swimBubbleTimer)) {
            MB_GetBonePos(Hero.moby, 4, &scratch.particle.bonePos);
            ClearVec4(&scratch.particle.offset);
            scratch.particle.offset.x = 0.4f;
            FastVecMtx3Mult(&scratch.particle.offset, &scratch.particle.offset, &Hero.moby->transform);
            FastVec3Add(&scratch.particle.bonePos, &scratch.particle.bonePos, &scratch.particle.offset);
            CopyVec4Inline(&scratch.particle.velocity, &Hero.displacement);
            FastVec3Normalize(&scratch.particle.offset, &scratch.particle.offset, frameTime * 1.5f);
            FastVec3Add(&scratch.particle.velocity, &scratch.particle.velocity, &scratch.particle.offset);
            scratch.particle.velocity.z += frameTime * 2.0f;
            SpawnPart_034(&scratch.particle.bonePos, &scratch.particle.velocity, 25200.0f, -1.0f);

            if (MB_rand(0x64) < 40.0f)
                Hero.swimBubbleTimer = MB_randRangeInt(FastScaleRoundInt(4), FastScaleRoundInt(0xB));

            else
                Hero.swimBubbleTimer = MB_randRangeInt(FastScaleRoundInt(0x28), FastScaleRoundInt(0x5A));
        }

        if (Hero.state == HERO_STATE_CHARGEUNDER) {
            if (FastDecTimer(Hero.packParticleTimer)) {
                MobyInstance *itemMoby;

                itemMoby = Hero.items[3].moby;

                if (itemMoby != 0 && (int16_t)itemMoby->oClass == 0x261) {
                    int32_t partIndex;

                    for (partIndex = 0; partIndex < 4; partIndex++) {
                        MB_GetBonePos(itemMoby, partIndex % 2, &scratch.particle.bonePos);
                        ClearVec4(&scratch.particle.offset);
                        scratch.particle.offset.x = -0.15f;
                        FastVecMtx3Mult(&scratch.particle.offset, &scratch.particle.offset, &Hero.moby->transform);
                        FastVec3Add(&scratch.particle.bonePos, &scratch.particle.bonePos, &scratch.particle.offset);
                        scratch.particle.bonePos.x += MB_randRange(0.0f, 0.03f);
                        scratch.particle.bonePos.y += MB_randRange(0.0f, 0.03f);
                        scratch.particle.bonePos.z += MB_randRange(0.0f, 0.03f);
                        CopyVec4Inline(&scratch.particle.velocity, &Hero.displacement);
                        MB_AddVectorSphere(&scratch.particle.velocity, &scratch.particle.velocity, frameTime * -0.75f, Hero.rotation.z, Hero.rotation.y);
                        Hero.packParticleTimer = FastFloatToInt((frameTime * 7.0f - Hero.storedNeutralSpeed) / (frameTime * 7.0f) * FastScaleRoundInt(5));
                        SpawnPart_034(&scratch.particle.bonePos, &scratch.particle.velocity, MB_randRange(6300.0f, 9450.0f), -1.0f);
                    }
                }
            }
        }

        if (Hero.state == HERO_STATE_CHARGEUNDER)
            Hero_ThrustModeAccel(frameTimeSq * 13.0f, frameTimeSq * 8.0f);

        else
            Hero_ThrustModeAccel(frameTimeSq * 7.0f, frameTimeSq * 4.0f);

        swimVelocityPitch = FastAddRots(-Hero.rotation.y, 0.0f);

        if (Hero.state == HERO_STATE_CHARGEUNDER)
            MB_SphericalToVector(&Hero.velocity, Hero.storedNeutralSpeed, Hero.rotation.z, swimVelocityPitch);

        else if (Hero.state == HERO_STATE_SWIMUNDER) {
            float swimSpeed;

            swimSpeed = Hero.storedNeutralSpeed * Hero_GetLoopedAnimFrame(HeroSwimSpeedWeights, 0x1E) * 5.0f;

            if (Hero.prevState == HERO_STATE_CHARGEUNDER && Hero.stateTimer < FastScaleRoundInt(0xF)) {
                if (swimSpeed < frameTime * 4.5f)
                    swimSpeed = frameTime * 4.5f;
            }

            MB_SphericalToVector(&Hero.velocity, swimSpeed, Hero.rotation.z, swimVelocityPitch);
        }

        else if (Hero.state == HERO_STATE_IDLEUNDER) {
            float len;

            len = FastVec3Length2(&Hero.externalMomentum);

            if (Hero.prevState == HERO_STATE_CHARGEUNDER)
                Delt(len, 0.0f, frameTimeSq * 8.0f);

            else
                Delt(len, 0.0f, frameTimeSq * 4.0f);

            FastVec3Normalize(&Hero.externalMomentum, &Hero.externalMomentum, len);
            CopyVec4Inline(&Hero.velocity, &Hero.externalMomentum);
        }

        Hero_KneeBumpMotion(0);
        lean = Hero.swimYawSpeed * FastAngleSinF(swimVelocityPitch) * -7.0f;
        AccelDeltAng(Hero.rotation.x, lean, Hero.swimPitchSpeed, 0.007f, 0.17f, frameTime * 1.2217305f, 0);
        Hero_SetTweaker1(0.009f, 0.22f);
        Hero_SetTweaker2(0.04f, 0.2f);
        Hero_SetTweaker3(0.02f, 0.2f);
        HeroTweaks[1].target.y = roll * 47.0f;
        HeroTweaks[1].target.z = lean * 1.5f;
        HeroTweaks[1].target.x = lean * 1.4f;

        if (HeroTweaks[1].target.y > 0.87266463f)
            HeroTweaks[1].target.y = 0.87266463f;

        else if (HeroTweaks[1].target.y < -0.87266463f)
            HeroTweaks[1].target.y = -0.87266463f;

        {
            float tweakRotY;
            float tweakRotZ;

            tweakRotY = roll * 40.0f;
            tweakRotZ = lean * 1.1f;
            HeroTweaks[4].gain = 0.03f;
            HeroTweaks[4].damp = 0.22f;
            HeroTweaks[4].target.y = tweakRotY;
            HeroTweaks[4].target.z = tweakRotZ;
            HeroTweaks[5].gain = 0.03f;
            HeroTweaks[5].damp = 0.22f;
            HeroTweaks[5].target.y = tweakRotY;
            HeroTweaks[5].target.z = tweakRotZ;
        }
    } break;
    case HERO_STATE_GET_HIT_UNDER: {
        int32_t bubbleCount;

        bubbleCount = 0xA - Hero.stateTimer / 3;

        if (bubbleCount > 8)
            bubbleCount = 8;

        Hero_SpawnWaterBubbles(bubbleCount, 0);
        Hero.velocity.z = 0.0f;
        {
            float len;

            len = FastVec3Length(&Hero.velocity);
            FastVecNormalizeScaled(transStepScale * -0.07999998f * len + len, &Hero.velocity, &Hero.velocity);
        }

        Hero_KneeBumpMotion(0);
    } break;
    case HERO_STATE_GET_HIT_SURF:
        Hero_SpawnWaterRings(0xF, 0x1E);
        Hero.velocity.z = 0.0f;
        {
            float len;

            len = FastVec3Length(&Hero.velocity);
            FastVecNormalizeScaled(transStepScale * -0.07999998f * len + len, &Hero.velocity, &Hero.velocity);
        }

        Hero_KneeBumpMotion(0);
        Hero_SurfBob();
        break;
    case HERO_STATE_DROWN:
    case HERO_STATE_ELECTRIC_DEATH_UNDER: {
        float len;

        len = FastVec3Length2(&Hero.externalMomentum);
        Delt(len, 0.0f, frameTimeSq * 4.0f);
        FastVec3Normalize(&Hero.externalMomentum, &Hero.externalMomentum, len);
        CopyVec4Inline(&Hero.velocity, &Hero.externalMomentum);

        if (FastDecTimer(Hero.swimBubbleTimer) == 2) {
            MB_GetBonePos(Hero.moby, 4, &scratch.particle.bonePos);
            ClearVec4(&scratch.particle.offset);
            scratch.particle.offset.x = 0.4f;
            FastVecMtx3Mult(&scratch.particle.offset, &scratch.particle.offset, &Hero.moby->transform);
            FastVec3Add(&scratch.particle.bonePos, &scratch.particle.bonePos, &scratch.particle.offset);
            CopyVec4Inline(&scratch.particle.velocity, &Hero.displacement);
            FastVec3Normalize(&scratch.particle.offset, &scratch.particle.offset, frameTime * 1.5f);
            FastVec3Add(&scratch.particle.velocity, &scratch.particle.velocity, &scratch.particle.offset);
            scratch.particle.velocity.z += frameTime * 2.0f;
            SpawnPart_034(&scratch.particle.bonePos, &scratch.particle.velocity, 25200.0f, -1.0f);

            if (Hero.stateTimer < FastScaleRoundInt(0x28))
                Hero.swimBubbleTimer = MB_randRangeInt(FastScaleRoundInt(2), FastScaleRoundInt(5)) + Hero.stateTimer / 5;

            else if (Hero.stateTimer > FastScaleRoundInt(0x46))
                Hero.swimBubbleTimer = MB_randRangeInt(FastScaleRoundInt(0xA), FastScaleRoundInt(0x14));
        }

        if (Hero.drownSinkSpeed > 0.0f)
            Hero.drownSinkSpeed = 0.0f;

        Delt(Hero.drownSinkSpeed, -(frameTime * 1.5f), frameTimeSq * 1.5f);
        Hero.velocity.z = Hero.drownSinkSpeed;
    } break;
    case HERO_STATE_SWIMSURF:
    case HERO_STATE_IDLESURF:
        if (Hero.state == HERO_STATE_IDLESURF)
            Hero_SpawnWaterRings(0xF, 0x1E);

        if (Hero.flatSpeed > frameTime * 1.5f)
            Hero_SpawnWaterDrops(4, 0xC);

        if (Hero.state == HERO_STATE_SWIMSURF && Hero.flatSpeed > frameTime)
            Hero_SpawnWaterWake(0, 1);

        if (Hero.splashEffectTimer != 0) {
            int32_t bubbleCount;

            Hero.splashEffectTimer--;
            bubbleCount = Hero.splashEffectTimer >> 3;

            if (bubbleCount > 6)
                bubbleCount = 6;

            Hero_SpawnWaterBubbles(bubbleCount, 0);
        }

        Hero.animSpeed = 0.6f;
        Hero_GetIdealThrustFromPad(frameTime * 3.0f, 0);

        if (padState.handsOffStick == 0) {
            if (Hero.idealSpeed < frameTime * 3.0f * 0.5f)
                Hero.idealSpeed = frameTime * 3.0f * 0.5f;
        }

        Hero_Turn(transStepScaleSq * 0.007f, transStepScaleSq * 0.08f, frameTime * 5.2359877f, 0);
        FastDecTimer(Hero.swimStrokeTimer);

        if (Hero.state == HERO_STATE_SWIMSURF) {
            float swimSpeed;

            if (padState.handsOffStick != 0 && Hero.swimStrokeTimer != 0)
                Hero.idealSpeed = frameTime * 3.0f;

            if (FastAbsF(Hero.turnDelta) > 0.7853982f)
                Hero.idealSpeed = 0.0f;

            Hero_ThrustModeAccel(frameTimeSq * 4.0f, frameTimeSq * 5.0f);
            swimSpeed = Hero.storedNeutralSpeed * Hero_GetLoopedAnimFrame(HeroSwimSpeedWeights, 0x1E) * 5.5f;
            Hero.velocity.x = FastAngleSinF(Hero.rotation.z) * swimSpeed;
            Hero.velocity.y = FastAngleCosF(Hero.rotation.z) * swimSpeed;
            Hero.velocity.z = 0.0f;
        }

        else {
            Hero.storedNeutralSpeed = 0.0f;
            FastVecZero(&Hero.velocity);
        }

        if (Hero.state == HERO_STATE_SWIMSURF && Hero.animChanging == 0 && Hero.animFrame > 0.0f && Hero.animFrame < 10.0f)
            Hero_SpawnWaterBubbles(4, 1);

        Hero_ApplyFriction(frameTimeSq * 4.2f);
        Hero_KneeBumpMotion(0);
        Hero_SurfBob();
        break;
    case HERO_STATE_WAIT_FOR_ITEM_RELEASE_THEN_IDLE: {
        int32_t anim;
        int32_t frames;

        anim = -1;
        frames = 0;

        if (Hero.onIceGround != 0)
            Hero_ThrustToMotion(0.7f, frameTime * 0.0f);

        else
            Hero_ThrustToMotion(0.5f, frameTime * 2.0f);

        Hero_EdgeStop(3.7f, 0.0f);
        Hero_GetIdealThrustFromPad(1.0f, 0);
        Hero_ThrustModeAccel(frameTimeSq * 12.6f, frameTimeSq * 12.6f);
        FastVecZero(&Hero.velocity);
        Hero_ApplyFriction(frameTimeSq * 12.6f);

        if (Hero.framesNotGrounded != 0) {
            Hero_AddGravity(&Hero.velocity, &Hero.displacement, frameTimeSq * 25.0f);
            Hero_WallSloopMotion();
        }

        else
            Hero_AddGravity(&Hero.velocity, &Hero.velocity, frameTimeSq * 54.0f);

        if (anim != -1 && Hero.moby->updateId != HERO_ANIM_SHOOT_C)
            Hero_TransAnim(anim, 0, frames);

        else if ((Hero.moby->animationFlags & 2) && Hero.moby->updateId == HERO_ANIM_SHOOT_C)
            Hero_TransAnim(Hero_GetIdleAnim(0), 0, FastScaleRoundInt(5));
    } break;
    case HERO_STATE_ROCKET_STOMP: {
        int32_t windowStart;
        int32_t windowEnd;
        float targetVelocityZ;
        float stepSize;

        Hero.idealSpeed = 0.0f;
        Hero_ThrustModeAccel(frameTimeSq * 30.0f, frameTimeSq * 30.0f);
        Hero_SetRelativeZ(&Hero.velocity, &Hero.velocity, Hero.storedNeutralSpeed);
        windowStart = FastScaleRoundInt(0xC);
        targetVelocityZ = frameTime * 5.7f;
        stepSize = frameTimeSq * 70.0f;
        windowEnd = FastScaleRoundInt(0x21);

        if (Hero.stateTimer < windowStart) {
            float velocityZ;

            velocityZ = Hero_RelativeZComponent(&Hero.velocity);
            Delt(velocityZ, targetVelocityZ, stepSize);
            Hero_ToHeroRelative(&Hero.velocity, &Hero.velocity, velocityZ);
        }

        else if (Hero.stateTimer > windowEnd) {
            Hero_AddGravity(&Hero.velocity, &Hero.velocity, Hero.riseFallGravity);

            if (Hero_RelativeZComponent(&Hero.velocity) < 0.0f)
                Hero.pastApex = 1.0f;
        }

        if (Hero.pastApex != 0.0f) {
            if (Hero.framesNotGrounded != 0) {
                CopyVec4Inline(&scratch.rocketStomp.hitPos, &Hero.position);
                scratch.rocketStomp.hitPos.z -= 0.5f;
                scratch.rocketStomp.hitDirection.x = FastAngleSinF(Hero.rotation.z);
                scratch.rocketStomp.hitDirection.y = FastAngleCosF(Hero.rotation.z);
                scratch.rocketStomp.hitDirection.z = 0.0f;
                SetCollDamIn(scratch.rocketStomp.hit, Hero.moby, 0x30000, 1.0f, &scratch.rocketStomp.hitDirection);
                CollMobySphere(0.8f, &scratch.rocketStomp.hitPos, 0x10, Hero.moby, &scratch.rocketStomp.hit);
            }
        }

        if (Hero.pastApex != 0.0f) {
            if (Hero.framesNotGrounded == 0) {
                if (Hero.riseFallLandFrames == 0) {
                    GameCamera.shake.strength = 0.2f;
                    GameCamera.shake.time = FastScaleRoundInt(0x28);
                }

                Hero.riseFallLandFrames++;
            }
        }
    } break;
    case HERO_STATE_JUMP_ATTACK: {
        int32_t windowStart;
        int32_t windowEnd;
        float targetVelocityZ;
        float acc;

        if (Hero.animChanging != 0 || Hero.animFrame < HeroAttackTable[Hero.attackRecord].endFrame)
            Hero.items[0].timer = 2;

        Hero.idealSpeed = 0.0f;

        if (Hero.meleeTarget != 0) {
            float targetDistance;

            targetDistance = FastVec3DistLen(&Hero.position, &Hero.meleeTarget->pos);

            if (targetDistance > 2.0f && targetDistance < 5.0f)
                Hero.idealSpeed = frameTime * 4.5f;

            Hero_ThrustModeAccel(frameTimeSq * 25.0f, frameTimeSq * 25.0f);
            Hero.velocity.x = FastAngleSinF(Hero.rotation.z) * Hero.storedNeutralSpeed;
            Hero.velocity.y = FastAngleCosF(Hero.rotation.z) * Hero.storedNeutralSpeed;
        }

        else {
            Hero_ThrustModeAccel(frameTimeSq * 15.0f, frameTimeSq * 15.0f);
            Hero_SetRelativeZ(&Hero.velocity, &Hero.velocity, Hero.storedNeutralSpeed);
        }

        if (Hero.headingLocked != 0 || Hero.meleeTarget != 0) {
            Hero.idealRotZ = Hero.attackTargetYaw;
            Hero_Turn(transStepScaleSq * 0.05f, transStepScaleSq * 0.2f, frameTime * 15.009831f, 0);
        }

        else if (Hero.animFrame < 25.0f)
            Hero_UpdateAutoTargetAim(8.0f, 1.0471976f, 1.0471976f);

        windowStart = FastScaleRoundInt(9);
        targetVelocityZ = frameTime * 7.7f;

        if (Hero.groundDist > 2.25f)
            targetVelocityZ *= 0.5f;

        else if (Hero.groundDist > 1.8f)
            targetVelocityZ *= 0.7f;

        acc = frameTimeSq * 150.0f;
        windowEnd = FastScaleRoundInt(0xE);

        if (Hero.animChanging == 0 && Hero.animFrame > 23.5f && Hero.displacement.z < 0.0f && Hero.framesNotGrounded != 0) {
            CopyVec4Inline(&scratch.jumpAttack.hitPos, &Hero.position);
            Hero_SubGravity(-0.5f, &scratch.jumpAttack.hitPos, &scratch.jumpAttack.hitPos);
            scratch.jumpAttack.hitDirection.x = FastAngleSinF(Hero.rotation.z) * 2.0f;
            scratch.jumpAttack.hitDirection.y = FastAngleCosF(Hero.rotation.z) * 2.0f;
            scratch.jumpAttack.hitDirection.z = 0.0f;
            SetCollDamIn(scratch.jumpAttack.hit, Hero.moby, 0x10000, 2.0f, &scratch.jumpAttack.hitDirection);
            scratch.jumpAttack.hit.momentum.w = 5627.925f;
            scratch.jumpAttack.hit.damageStrength = 1;
            scratch.jumpAttack.hit.damageIndex = 0x47;
            scratch.jumpAttack.hit.damageClass = 0;
            CollMobySphere(0.4f, &scratch.jumpAttack.hitPos, 0x10, Hero.moby, &scratch.jumpAttack.hit);
        }

        Hero_AnimFrameInWindow(27.0f);

        if (Hero.stateTimer < windowStart) {
            float velocityZ;

            velocityZ = Hero_RelativeZComponent(&Hero.velocity);
            Delt(velocityZ, targetVelocityZ, acc);
            Hero_ToHeroRelative(&Hero.velocity, &Hero.velocity, velocityZ);
        }

        else if (Hero.stateTimer > windowEnd) {
            Hero_AddGravity(&Hero.velocity, &Hero.velocity, frameTimeSq * 130.0f);

            if (Hero_RelativeZComponent(&Hero.velocity) < 0.0f)
                Hero.slamDescending = 1.0f;

            if (Hero_RelativeZComponent(&Hero.velocity) < frameTime * -37.0f)
                Hero_ToHeroRelative(&Hero.velocity, &Hero.velocity, frameTime * -37.0f);
        }
    } break;
    case HERO_STATE_THROW_ATTACK: {
        int32_t skip;

        Hero.idealSpeed = 0.0f;

        if (Hero.animChanging != 0 || Hero.animFrame < HeroAttackTable[Hero.attackRecord].endFrame)
            Hero.items[0].timer = 2;

        skip = 0;

        if (Hero.prevState == 1 && FastScaleRoundInt(0x14) < Hero.prevStateTimer)
            skip = 1;

        if (!skip) {
            if (Hero.headingLocked != 0 || Hero.meleeTarget != 0) {
                int32_t near;

                near = 1;

                if (Hero.onMagnerail == 0) {
                    float yawDelta;
                    float turnAngle;

                    yawDelta = FastSubRots(Hero.attackTargetYaw, Hero.rotation.z);
                    turnAngle = SubRots(Hero.attackTargetYaw, Hero.rotation.z, 1);

                    if (turnAngle > 4.363323f)
                        near = 0;

                    if (yawDelta > 0.0f)
                        Hero.animSpeed = 1.0f / (turnAngle + 1.0f);
                }

                else
                    near = 0;

                Hero.idealRotZ = Hero.attackTargetYaw;

                if (near)
                    Hero_Turn(transStepScaleSq * 0.05f, transStepScaleSq * 0.2f, frameTime * 15.009831f, 1);

                else
                    Hero_Turn(transStepScaleSq * 0.05f, transStepScaleSq * 0.2f, frameTime * 15.009831f, 0);
            }

            else {
                int32_t canAutoAim;

                canAutoAim = 1;

                if (Hero.animChanging == 0 && Hero.animFrame > 6.0f)
                    canAutoAim = 0;

                if (canAutoAim) {
                    if (Hero.gravityMode == HERO_GRAVITY_WORLD_DOWN)
                        Hero_UpdateAutoTargetAim(14.0f, 0.5235988f, 0.7853982f);
                }
            }
        }

        if (Hero.animChanging == 0 && Hero_AnimFrameInWindow(33.0f))
            Hero_ThrowWrench();

        Hero_ThrustModeAccel(frameTimeSq * 37.0f, frameTimeSq * 28.0f);
        Hero_ThrustToMotionFwd(99999.0f);

        if (Hero.framesNotGrounded != 0)
            Hero_AddGravity(&Hero.velocity, &Hero.resolvedVelocityZ, frameTimeSq * 25.0f);

        else
            Hero_AddGravity(&Hero.velocity, &Hero.velocity, frameTimeSq * 54.0f);
    } break;
    case HERO_STATE_COMBO_ATTACK: {
        HeroAttackRow *attackRow;

        if (Hero.animChanging != 0 || Hero.animFrame < HeroAttackTable[Hero.attackRecord].hitEndFrame)
            Hero.items[0].timer = 2;

        Hero.idealSpeed = 0.0f;
        attackRow = &HeroAttackTable[Hero.attackRecord];

        if (Hero.meleeTarget != 0 && Hero.stateTimer < FastScaleRoundInt(4)) {
            float targetDistance;
            float attackDistanceOffset;
            float range;
            float cap;
            float distanceError;

            targetDistance = FastVec3DistLen(&Hero.meleeTarget->pos, &Hero.position) - 0.5f;

            if (targetDistance < 0.0f)
                targetDistance = 0.0f;

            if (attackRow->kind == HERO_COMBO_FORWARD_ADVANCE) {
                attackDistanceOffset = 0.75f;
                range = 0.8f;
                cap = 4.0f;
            }

            else if (attackRow->kind == HERO_COMBO_FORWARD_DECELERATION) {
                attackDistanceOffset = 0.6f;
                range = 1.7f;
                cap = 4.0f;
            }

            else {
                attackDistanceOffset = 1.3f;
                range = 1.7f;
                cap = 1.9f;
            }

            distanceError = targetDistance - attackDistanceOffset;

            if (FastAbsF(distanceError) < range + 3.0f) {
                float approachSpeedScale;

                approachSpeedScale = distanceError / 0.9f;

                if (approachSpeedScale > cap)
                    approachSpeedScale = cap;

                if (approachSpeedScale > 1.0f)
                    Hero.speedScale = approachSpeedScale;
            }
        }

        switch (attackRow->kind) {
        case HERO_COMBO_FORWARD_ADVANCE:
            if (Hero.animFrame < 18.0f)
                Hero.idealSpeed = frameTime * 4.4f * Hero.speedScale;

            break;
        case HERO_COMBO_FORWARD_DECELERATION:
            if (Hero.animChanging != 0 || Hero.animFrame < 9.0f) {
                if (Hero.animFrame > 8.0f)
                    Hero.idealSpeed = frameTime * 3.0f * Hero.speedScale;

                else if (Hero.animFrame > 7.0f)
                    Hero.idealSpeed = frameTime * 4.5f * Hero.speedScale;

                else
                    Hero.idealSpeed = frameTime * 5.7f * Hero.speedScale;
            }

            break;
        case HERO_COMBO_CONDITIONAL_FORWARD_ADVANCE:
            if (Hero.animChanging != 0 || Hero.animFrame < 12.0f)
                Hero.idealSpeed = frameTime * 3.7f * Hero.speedScale;

            break;
        }

        Delt(Hero.animSpeed, 1.0f, 0.2f);

        if (Hero.headingLocked != 0 || Hero.meleeTarget != 0) {
            if (attackRow->kind == HERO_COMBO_FORWARD_DECELERATION && FastSubRots(Hero.attackTargetYaw, Hero.rotation.z) > 0.0f)
                Hero.animSpeed = 1.0f / (FastDiffRots(Hero.attackTargetYaw, Hero.rotation.z) + 1.0f);

            Hero.idealRotZ = Hero.attackTargetYaw;
            Hero_Turn(transStepScaleSq * 0.05f, transStepScaleSq * 0.2f, frameTime * 15.009831f, 0);
        }

        else {
            int32_t canAutoAim;

            canAutoAim = 1;

            if (attackRow->kind == HERO_COMBO_FORWARD_DECELERATION && Hero.animChanging == 0 && Hero.animFrame > 7.0f)
                canAutoAim = 0;

            if (canAutoAim)
                Hero_UpdateAutoTargetAim(5.0f, 0.7853982f, 0.7853982f);
        }

        Hero_ThrustModeAccel(frameTimeSq * 37.0f, frameTimeSq * 28.0f);

        if (Hero.headingLocked != 0)
            Hero_ThrustToMotionFwd(Hero.attackTargetYaw);

        else
            Hero_ThrustToMotionFwd(99999.0f);

        if (Hero.framesNotGrounded != 0)
            Hero_AddGravity(&Hero.velocity, &Hero.resolvedVelocityZ, frameTimeSq * 25.0f);

        else
            Hero_AddGravity(&Hero.velocity, &Hero.velocity, frameTimeSq * 54.0f);

        Hero_EdgeStop(3.7f, 0.0f);
    } break;
    case HERO_STATE_UNK_BONK:
    case HERO_STATE_JUMP_BOUNCE:
        Delt(Hero.storedNeutralSpeed, 0.0f, frameTimeSq * 24.0f);
        Hero.velocity.x = FastAngleSinF(Hero.pushbackYaw) * Hero.storedNeutralSpeed;
        Hero.velocity.y = FastAngleCosF(Hero.pushbackYaw) * Hero.storedNeutralSpeed;

        if (Hero.groundDist > 0.0f)
            Hero.velocity.z = Hero.resolvedVelocity.z - frameTimeSq * 25.0f;

        else
            Hero.velocity.z = 0.0f;

        Hero.idealRotZ = FastAddRots(Hero.pushbackYaw, 3.1415927f);
        Hero_Turn(transStepScaleSq * 0.05f, transStepScaleSq * 0.2f, frameTime * 15.009831f, 0);
        break;
    case HERO_STATE_WALLOPER_ATTACK: {
        int32_t windowStart;
        int32_t windowEnd;
        int32_t trailMode;

        if (Hero.headingLocked != 0 || Hero.meleeTarget != 0) {
            Hero.idealRotZ = Hero.attackTargetYaw;
            Hero_Turn(transStepScaleSq * 0.05f, transStepScaleSq * 0.2f, frameTime * 15.009831f, 0);
        }

        else if (Hero.stateTimer < FastScaleRoundInt(4))
            Hero_UpdateAutoTargetAim(11.0f, 0.87266463f, -1.0f);

        windowStart = FastScaleRoundInt(0xA);
        Hero.idealSpeed = 0.0f;
        windowEnd = windowStart + FastScaleRoundInt(8);

        if (Hero.stateTimer > windowStart && Hero.stateTimer < windowEnd)
            Hero.idealSpeed = frameTime * 18.0f;

        if (Hero.stateTimer == FastScaleRoundInt(8)) {
            CreateMotionBlur(Hero.moby, &Hero.trail);
            AddMotionBlurElem(&Hero.trail, 0x30, 2);
            AddMotionBlurElem(&Hero.trail, 0x17, 4);
            AddMotionBlurElem(&Hero.trail, 0xC, 6);
        }

        trailMode = 5;

        if (!(Hero.stateTimer > windowEnd))
            trailMode = 0;

        UpdateMotionBlur(&Hero.trail, trailMode);

        if (Hero.stateTimer > windowStart)
            Hero_ThrustModeAccel(frameTimeSq * 190.0f, frameTimeSq * 90.0f);

        if (Hero.headingLocked != 0)
            Hero_ThrustToMotionFwd(Hero.attackTargetYaw);

        else
            Hero_ThrustToMotionFwd(99999.0f);

        if (Hero.state == HERO_STATE_WALLOPER_ATTACK && Hero.stateTimer > windowStart) {
            if (Hero.stateTimer < windowEnd + FastScaleRoundInt(4)) {
                MobyInstance *attackItemMoby;

                attackItemMoby = Hero.items[0].moby;

                if (attackItemMoby != 0) {
                    float yaw;

                    scratch.walloper.hitDirection.x = FastAngleSinF(Hero.rotation.z) * 2.0f;
                    scratch.walloper.hitDirection.y = FastAngleCosF(Hero.rotation.z) * 2.0f;
                    scratch.walloper.hitDirection.z = 1.3f;
                    SetCollDamIn(scratch.walloper.hit, Hero.moby, 0x30000, 3.0f, &scratch.walloper.hitDirection);
                    scratch.walloper.hit.damageStrength = 3;
                    scratch.walloper.hit.momentum.w = 5627.925f;
                    scratch.walloper.hit.damageClass = 0;
                    yaw = Hero.rotation.z;
                    scratch.walloper.hit.damageIndex = attackItemMoby->oClass;
                    scratch.walloper.hitPos.x = FastAngleSinF(yaw) * 0.8f;
                    scratch.walloper.hitPos.y = FastAngleCosF(yaw) * 0.8f;
                    scratch.walloper.hitPos.z = 0.55f;
                    FastVec3Add(&scratch.walloper.hitPos, &scratch.walloper.hitPos, &Hero.position);
                    Hero_JumpOrSnapJumpCheck(attackItemMoby, CollMobySphere(0.8f, &scratch.walloper.hitPos, 0, attackItemMoby, &scratch.walloper.hit));
                    yaw = FastAddRots(Hero.rotation.z, -0.87266463f);
                    scratch.walloper.hitPos.x = FastAngleSinF(yaw) * 0.8f;
                    scratch.walloper.hitPos.y = FastAngleCosF(yaw) * 0.8f;
                    scratch.walloper.hitPos.z = 0.55f;
                    FastVec3Add(&scratch.walloper.hitPos, &scratch.walloper.hitPos, &Hero.position);
                    Hero_JumpOrSnapJumpCheck(attackItemMoby, CollMobySphere(0.8f, &scratch.walloper.hitPos, 0, Hero.moby, &scratch.walloper.hit));
                    yaw = FastAddRots(Hero.rotation.z, 0.87266463f);
                    scratch.walloper.hitPos.x = FastAngleSinF(yaw) * 0.8f;
                    scratch.walloper.hitPos.y = FastAngleCosF(yaw) * 0.8f;
                    scratch.walloper.hitPos.z = 0.55f;
                    FastVec3Add(&scratch.walloper.hitPos, &scratch.walloper.hitPos, &Hero.position);
                    Hero_JumpOrSnapJumpCheck(attackItemMoby, CollMobySphere(0.8f, &scratch.walloper.hitPos, 0, attackItemMoby, &scratch.walloper.hit));
                }
            }
        }

        if (Hero.stateTimer > FastScaleRoundInt(0xA))
            Hero_EdgeStop(3.7f, 0.0f);

        Hero_KneeBumpMotion(1);

        if (Hero.framesNotGrounded != 0) {
            Hero_AddGravity(&Hero.velocity, &Hero.resolvedVelocity, frameTimeSq * 24.0f);
            Hero_WallSloopMotion();
        }

        else
            Hero_AddGravity(&Hero.velocity, &Hero.velocity, frameTimeSq * 54.0f);
    } break;
    case HERO_STATE_THROWING_ITEM:
        Hero.idealSpeed = 0.0f;

        if (Hero.headingLocked != 0) {
            Hero.idealRotZ = Hero.attackTargetYaw;
            Hero_Turn(transStepScaleSq * 0.04f, transStepScaleSq * 0.2f, frameTime * 15.009831f, 0);
        }

        else
            Hero_UpdateAutoTargetAim(11.0f, 0.87266463f, -1.0f);

        Hero_ThrustModeAccel(frameTimeSq * 30.0f, frameTimeSq * 35.0f);
        Hero_ThrustToMotionFwd(99999.0f);

        if (Hero.framesNotGrounded != 0) {
            Hero.velocity.z = Hero.displacement.z - frameTimeSq * 25.0f;
            Hero_WallSloopMotion();
        }

        else
            Hero.velocity.z -= frameTimeSq * 54.0f;

        break;
    case HERO_STATE_WALK:
    case HERO_STATE_WADE: {
        int32_t quiet;
        float thrustScale;
        float upThrust;
        float down;

        quiet = 0;

        if (Hero.hotSpotWater != 0 && Hero.waterDepth < 0.25f)
            quiet = 1;

        if (Hero.wading != 0 || quiet) {
            if (Hero.flatSpeed > frameTime)
                Hero_SpawnWaterWake(0, 2);

            if (Hero.flatSpeed > frameTime * 0.5f)
                Hero_SpawnWaterDrops(2, 4);

            Hero_SpawnWaterBubbles(5, 2);
        }

        if (Hero.flatSpeed < frameTime * 0.3f && Hero.padMagnitude > 0.85f)
            Hero.moveAlongStick = 1;

        if (FastAbsF(Hero.turnDelta) < 0.05235988f || Hero.itemAnimActive != 0 || Hero.subState == 1)
            Hero.moveAlongStick = 0;

        if (Hero.sharpTurn != 0) {
            if (FastAbsF(Hero.turnDelta) < 0.06981317f || Hero.itemAnimActive != 0)
                Hero.sharpTurn = 0;
        }

        Hero_GetIdealThrustForWalk();

        if (Hero.pushLength > 0.0f) {
            Hero_ThrustToMotion(0.7f, 0.0f);
            CopyVec4(&scratch.wade.impulse, &Hero.moveImpulse);
            Hero.idealSpeed = Hero.idealSpeed + Hero_SinCosDot(&scratch.wade.impulse);

            if (Hero.idealSpeed < frameTime * 0.7f)
                Hero.idealSpeed = frameTime * 0.7f;

            FastVecZero(&Hero.moveImpulse);
        }

        thrustScale = 1.0f;

        if (Hero.subState == 1 && Hero.sharpTurn == 0)
            Hero_Turn(transStepScaleSq * 0.008f, transStepScaleSq * 0.15f, frameTime * 9.948377f, 0);

        else {
            float stickMagnitude;
            float remainingTurnAngle;

            stickMagnitude = Hero.padMagnitude;
            remainingTurnAngle = Hero.turnDelta;

            if (Hero.itemAnimActive != 0) {
                thrustScale = 1.0f - remainingTurnAngle * 0.55f;

                if (thrustScale < 0.0f)
                    thrustScale = 0.0f;
            }

            else if (stickMagnitude < 0.8f) {
                if (remainingTurnAngle > 0.5235988f)
                    thrustScale = 0.0f;
            }

            if (stickMagnitude > HeroJumpSpeeds.minRunSpeed)
                Hero_TurnWalk();

            else {
                float turnScale;

                turnScale = Hero.padMagnitude + 0.35f;
                Hero_Turn(transStepScaleSq * 0.005f * turnScale, transStepScaleSq * 0.1f, frameTime * 4.712389f * turnScale, 0);
            }
        }

        Hero_SetBankTwistSway();
        Hero_SetBackpackSway();
        upThrust = frameTimeSq * 7.5f * thrustScale;
        down = frameTimeSq * 8.5f;

        if (Hero.sharpTurn != 0) {
            float speedScale;

            speedScale = 2.6179938f - Hero.turnDelta;

            if (speedScale > 1.0f)
                speedScale = 1.0f;

            if (speedScale < 0.2f)
                speedScale = 0.2f;

            Hero.idealSpeed *= speedScale;
            down = frameTimeSq * 17.0f;
        }

        Hero_ThrustModeAccel(upThrust, down);

        if (Hero.moveAlongStick != 0 && Hero.onMagnerail == 0)
            Hero_ThrustToMotionFwd(Hero.idealRotZ);

        else
            Hero_ThrustToMotionFwd(99999.0f);

        Hero_KneeBumpMotion(1);

        if (Hero.edgeStop != 0)
            Hero_EdgeStop(5.0f, 0.2f);

        if (Hero.framesNotGrounded != 0) {
            Hero_AddGravity(&Hero.velocity, &Hero.resolvedVelocityZ, frameTimeSq * 25.0f);
            Hero_WallSloopMotion();
        }

        else
            Hero_AddGravity(&Hero.velocity, &Hero.velocity, frameTimeSq * 54.0f);
    } break;
    case HERO_STATE_SLIDE:
        if (Level == LEVEL_QUARTU)
            Hero_PlayLoopSound(2, Hero.moby, 0x1D);

        else
            Hero_PlayLoopSound(2, Hero.moby, 6);

        if (Level != LEVEL_QUARTU) {
            Hero_SpawnWaterBubbles(4, 2);
            scratch.slide.bubblePos.x = Hero.position.x + MB_randRange(-0.25f, 0.25f);
            scratch.slide.bubblePos.y = Hero.position.y + MB_randRange(-0.25f, 0.25f);
            scratch.slide.bubblePos.z = Hero.position.z + MB_randRange(-0.1f, 0.4f);
            FastVec3Scale(&scratch.slide.bubbleVelocity, &Hero.displacement, 0.9f);
            scratch.slide.bubbleVelocity.x += MB_randRange(frameTime * -0.7f, frameTime * 0.7f);
            scratch.slide.bubbleVelocity.y += MB_randRange(frameTime * -0.7f, frameTime * 0.7f);
            scratch.slide.bubbleVelocity.z += MB_randRange(frameTime, frameTime * 2.0f);
            SpawnPart_047(&scratch.slide.bubblePos, &scratch.slide.bubbleVelocity, MB_randRange(37800.0f, 75600.0f));
        }

        {
            float platformSpeed;
            float old;
            float yawChange;
            float lean;

            platformSpeed = FastVec3Length2(&Hero.platformDelta);

            if (platformSpeed > frameTime * 0.5f)
                Hero.idealRotZ = FastArcTan(Hero.platformDelta.x, Hero.platformDelta.y);

            else
                Hero.idealRotZ = Hero.rotation.z;

            old = Hero.rotation.z;
            Hero_Turn(platformSpeed * 0.125f * transStepScaleSq, transStepScaleSq * 0.2f, frameTime * 4.1887903f, 0);
            yawChange = FastDiffRots(Hero.rotation.z, old);
            FastVecZero(&Hero.velocity);
            Hero_ApplyFriction(frameTimeSq * 5.0f);
            Hero.velocity.z = Hero.displacement.z - frameTimeSq * 50.0f;

            if (Hero.velocity.z > frameTimeSq * -40.0f)
                Hero.velocity.z = frameTimeSq * -40.0f;

            if (yawChange > frameTime * 1.3962634f)
                yawChange = frameTime * 1.3962634f;

            lean = yawChange * 9.0f;
            AccelDeltAng(Hero.rotation.x, lean * 0.5f, Hero.rollSpringVelocity, 0.007f, 0.17f, frameTime * 1.2217305f, 0);

            if (Hero.stateTimer > FastScaleRoundInt(0x64))
                AccelDeltAng(Hero.rotation.y, -Hero.railRidePitch, Hero.railRidePitchVelocity, transStepScaleSq * 0.035f, transStepScaleSq * 0.3f, frameTime * 1.9198622f, 0);

            Hero_SetTweaker1(0.009f, 0.22f);
            Hero_SetTweaker2(0.04f, 0.2f);
            Hero_SetTweaker3(0.02f, 0.2f);
            HeroTweaks[1].target.z = lean * 2.1f;
            HeroTweaks[1].target.x = lean * 3.5f;
        }

        break;
    case HERO_STATE_LEDGE_GRAB:
    case HERO_STATE_LEDGE_IDLE:
        Hero.idealRotZ = FastAddRots(Hero.ledgeWallAngZ, 3.1415927f);
        Hero_Turn(transStepScaleSq * 0.04f, transStepScaleSq * 0.2f, frameTime * 6.2831855f, 0);
        DeltAng(Hero.rotation.y, 0.0f, frameTime * 4.712389f, 0);
        FastSubVec3(&Hero.velocity, &Hero.ledgeGrabPos, &Hero.position);
        ClampVec3Magnitude(&Hero.velocity, frameTime * 4.0f);
        Delt(Hero.smoothedAirZ, Hero.position.z, frameTime * 3.0f);
        break;
    case HERO_STATE_LEDGE_TRAVERSE_LEFT:
    case HERO_STATE_LEDGE_TRAVERSE_RIGHT: {
        float originalProbeYaw;
        float offsetProbeYaw;

        Hero.velocity.x = 0.0f;
        Hero.velocity.y = 0.0f;
        Hero.velocity.z = 0.0f;
        CopyVec4Inline(&scratch.ledge.position, &Hero.position);

        if (Hero.state == HERO_STATE_LEDGE_TRAVERSE_LEFT) {
            scratch.ledge.sideStep.x = FastAngleSinF(FastAddRots(Hero.rotation.z, 1.5707964f)) * 0.3f;
            scratch.ledge.sideStep.y = FastAngleCosF(FastAddRots(Hero.rotation.z, 1.5707964f)) * 0.3f;
            scratch.ledge.sideStep.z = 0.0f;
        }

        else {
            scratch.ledge.sideStep.x = FastAngleSinF(FastAddRots(Hero.rotation.z, -1.5707964f)) * 0.3f;
            scratch.ledge.sideStep.y = FastAngleCosF(FastAddRots(Hero.rotation.z, -1.5707964f)) * 0.3f;
            scratch.ledge.sideStep.z = 0.0f;
        }

        FastVec3Add(&scratch.ledge.offsetPosition, &scratch.ledge.position, &scratch.ledge.sideStep);
        Hero_CheckLedgeGrab();

        if (Hero.ledgeFound != 0) {
            CopyVec4Inline(&scratch.ledge.grabA, &Hero.ledgeGrabPos);
            originalProbeYaw = FastAddRots(Hero.ledgeWallAngZ, 3.1415927f);
            CopyVec4Inline(&Hero.position, &scratch.ledge.offsetPosition);
            Hero_CheckLedgeGrab();
            CopyVec4Inline(&Hero.position, &scratch.ledge.position);

            if (Hero.ledgeFound != 0) {
                CopyVec4Inline(&scratch.ledge.grabB, &Hero.ledgeGrabPos);
                offsetProbeYaw = FastAddRots(Hero.ledgeWallAngZ, 3.1415927f);

                if (!(FastDiffRots(originalProbeYaw, offsetProbeYaw) > 0.5235988f)) {
                    float mid;
                    float spd;

                    mid = FastAddRots(FastSubRots(originalProbeYaw, offsetProbeYaw) * 0.5f, originalProbeYaw);
                    FastVec3Add(&scratch.ledge.midpoint, &scratch.ledge.grabA, &scratch.ledge.grabB);
                    FastVec3Scale(&scratch.ledge.midpoint, &scratch.ledge.midpoint, 0.5f);
                    Hero.idealRotZ = mid;
                    Hero_Turn(transStepScaleSq * 0.04f, transStepScaleSq * 0.2f, frameTime * 6.2831855f, 0);
                    spd = Hero.flatSpeed;
                    Delt(spd, Hero.idealSpeed * frameTime, frameTimeSq * 5.0f);
                    FastSubVec3(&Hero.velocity, &scratch.ledge.midpoint, &Hero.position);
                    FastVec3RSqrtScale(&Hero.velocity, &Hero.velocity, HeroLedgeShimmySpeeds[FastFloatToInt(Hero.animFrame)] * 0.5f);
                }
            }
        }
    } break;
    case HERO_STATE_SLOPESLIDE:
        Hero.idealRotZ = Hero.groundAngZ;
        Hero.idealSpeed = frameTime * 5.5f;
        Hero_JumpTranslation(frameTimeSq * 25.0f);
        Hero_AddGravity(&Hero.velocity, &Hero.resolvedVelocityZ, frameTimeSq * 18.0f);
        break;
    case HERO_STATE_FALL:
    case HERO_STATE_SWING_FALL:
        Hero_GetIdealThrustForWalk();

        if (Hero.moveLockTimer == 0)
            Hero_JumpTurnTrans();

        Hero_SetBankTwistSway();
        Hero_ThrustToMotion(0.7f, frameTime * 0.0f);
        Hero_AddGravity(&Hero.velocity, &Hero.velocity, Hero.fallStateGravity);

        if (Hero_RelativeZComponent(&Hero.velocity) < -(frameTime * 50.0f))
            Hero_ToHeroRelative(&Hero.velocity, &Hero.velocity, -(frameTime * 50.0f));

        break;
    case HERO_STATE_DEATH_FALL:
        Hero.itemUseLocked = 1;
        Delt(Hero.fatalFallRollRate, Hero.pivotRotXTarget, frameTimeSq * 8.726646f);
        Delt(Hero.fixedPivotRotY, Hero.fatalFallTumbleTargetY, frameTimeSq * 8.726646f);
        Hero_ApplyRootMotion(Hero.fatalFallRollRate, Hero.fixedPivotRotY, 0.0f);
        {
            float len;

            len = FastVec3Length(&Hero.velocity);
            FastVecNormalizeScaled(transStepScale * -0.100000024f * len + len, &Hero.velocity, &Hero.velocity);
        }

        Hero_AddGravity(&Hero.velocity, &Hero.velocity, Hero.fallStateGravity);

        if (Hero_RelativeZComponent(&Hero.velocity) < -(frameTime * 50.0f))
            Hero_ToHeroRelative(&Hero.velocity, &Hero.velocity, -(frameTime * 50.0f));

        break;
    case HERO_STATE_ROCKET_HOVER: {
        float airAccel;
        float airStickSpeed;
        float jumpAccel;

        fast = 1;
        Hero_PlayLoopSound(4, Hero.moby, 0x12);

        if (!(Hero.groundDist > 0.7f))
            fast = 0;

        airAccel = frameTime * 4.0f;
        airStickSpeed = frameTime * 5.75f;

        if (fast)
            airStickSpeed = airAccel;

        Hero_GetIdealThrustFromPad(Hero.padMagnitude * airStickSpeed, 0);

        if (Hero.padMagnitude > 0.2f && !(padState.bits & (PAD_L2 | PAD_R2)))
            Hero_Turn(transStepScaleSq * 0.027f, transStepScaleSq * 0.3f, frameTime * 5.934119f * Hero.padMagnitude, 0);

        if (padState.bits & (PAD_L2 | PAD_R2)) {
            float keep;

            keep = Hero.idealRotZ;
            Hero.idealRotZ = HeroYawReference[0];
            Hero_Turn(transStepScaleSq * 0.017f, transStepScaleSq * 0.3f, frameTime * 4.712389f, 0);
            Hero.idealRotZ = keep;
        }

        jumpAccel = frameTimeSq * 7.0f;

        if (Hero.padMagnitude < 0.2f)
            jumpAccel = frameTimeSq * 3.5f;

        Hero_JumpTranslation(jumpAccel);
        Hero_SetBankTwistSway();
        Hero_KneeBumpMotion(1);

        if (fast) {
            Hero_ForwardComponent(&Hero.velocity, &Hero.velocity);
            Hero_AddGravity(&Hero.velocity, &Hero.velocity, airAccel * 0.72f);
            Hero.groundSpringVelocity = Hero.velocity.z;
        }

        else
            AccelDelt(Hero.position.z, Hero.groundHeight + 0.17f, Hero.groundSpringVelocity, transStepScaleSq * 0.02f, transStepScaleSq * 0.35f, frameTime * 2.5f);
    } break;
    case HERO_STATE_LAND: {
        float airSpeed;

        if (Hero_GetGadgetMoby(3) == GADGET_HELI_PACK) {
            if (Hero.loopSounds[4] != -1) {
                SoundVoiceWindow *voice = (SoundVoiceWindow *)((char *)&audioState + Hero.loopSounds[4] * sizeof(SoundVoice));

                if (voice->voice.pMoby == Hero.moby && voice->voice.status != 0)
                    sound_KillChannel(Hero.loopSounds[4]);
            }

            Hero.loopSounds[4] = -1;
            Hero_PlayLoopSound(3, Hero.moby, 2);
        }

        else {
            if (Hero.loopSounds[3] != -1) {
                SoundVoiceWindow *voice = (SoundVoiceWindow *)((char *)&audioState + Hero.loopSounds[3] * sizeof(SoundVoice));

                if (voice->voice.pMoby == Hero.moby && voice->voice.status != 0)
                    sound_KillChannel(Hero.loopSounds[3]);
            }

            Hero.loopSounds[3] = -1;
            Hero_PlayLoopSound(4, Hero.moby, 0x12);
        }

        airSpeed = frameTime * 3.0f;

        if (Hero.items[3].itemId == GADGET_ROCKET_PACK)
            airSpeed = frameTime * 5.0f;

        Hero_GetIdealThrustFromPad(airSpeed, 0);
        Hero_Turn(transStepScaleSq * 0.025f, transStepScaleSq * 0.3f, frameTime * 12.566371f, 0);
        Hero_ThrustModeAccel(frameTimeSq * 15.0f, frameTimeSq * 7.0f);
        Hero_ThrustToMotionFwd(99999.0f);
        Hero_SetBankTwistSway();
        Hero_ForwardComponent(&Hero.velocity, &Hero.velocity);
        Hero_AddGravity(&Hero.velocity, &Hero.velocity, airSpeed * 0.72f);

        if (Hero.position.z < Hero.smoothedGroundZ)
            Delt(Hero.smoothedGroundZ, Hero.position.z, frameTime * 4.0f);

        Hero_UpdateLedge();
    } break;
    case HERO_STATE_JUMP:
    case HERO_STATE_RUN_JUMP:
    case HERO_STATE_HELI_PACK_FWD_JUMP:
    case HERO_STATE_FLIP_JUMP:
    case HERO_STATE_STORED_HEADING_JUMP:
    case HERO_STATE_ROCKET_JUMP:
    case HERO_STATE_DOUBLE_JUMP:
    case HERO_STATE_HELI_JUMP:
    case HERO_STATE_THRUSTER_PACK_FORWARD_JUMP:
    case HERO_STATE_WALL_JUMP:
    case HERO_STATE_WATER_JUMP:
    case HERO_STATE_LEDGE_JUMP:
    case HERO_STATE_TAKING_DAMAGE_LAVA:
    case HERO_STATE_CLANK_JUMP:
    case HERO_STATE_CLANK_EDGE_JUMP:
    case HERO_STATE_GIANT_CLANK_JUMP:
    case HERO_STATE_QUICKSAND_JUMP:
        if (Hero.state == HERO_STATE_LEDGE_JUMP && Hero.hasClank == 0 && Hero.items[3].itemId == GADGET_ROCKET_PACK) {
            if (Hero_AnimFrameInWindow(10.0f))
                Hero_PlaySound(4, 0);
        }

        if (Hero.tookOffFromIce != 0 && Hero.onIceGround != 0)
            Hero.idealSpeed = Hero.storedNeutralSpeed;

        else {
            if (Hero.dustHoverState != 0)
                Hero_GetIdealThrustFromPad(frameTime * 5.7f, 0);

            Hero_GetIdealThrustFromPad(Hero.airStickSpeed, 0);
        }

        if (Hero.state == HERO_STATE_WATER_JUMP) {
            if (Hero.stateTimer == FastScaleRoundInt(0x14)) {
                Hero_SpawnWaterSplash(3, 0x10, 1);

                if (WaterTiles != 0)
                    WaterTile_PutDrop(WaterTiles, WaterTileCnt, 0, Hero.position.x, Hero.position.y, 0.4f, 0.35f);
            }

            if (Hero.animFrame >= 4.0f && Hero.animFrame <= 7.0f)
                Hero_SpawnWaterBubbles(7, 0);
        }

        {
            int32_t timer;
            int32_t lim;

            timer = Hero.stateTimer;
            lim = Hero.takeoffFrame;

            if (timer == lim)
                CopyVec4Inline(&Hero.takeoffPos, &Hero.position);

            if (Hero.dustHoverState != 0 || (timer < lim && Hero.state != HERO_STATE_FLIP_JUMP && Hero.state != HERO_STATE_THRUSTER_PACK_FORWARD_JUMP && Hero.state != HERO_STATE_STORED_HEADING_JUMP && Hero.state != HERO_STATE_WALL_JUMP && Hero.state != HERO_STATE_LEDGE_JUMP && Hero.state != HERO_STATE_CLANK_EDGE_JUMP)) {
                float keep;

                Hero_Turn(transStepScaleSq * 0.015f, transStepScaleSq * 0.2f, frameTime * 15.009831f, 0);
                keep = Hero.storedNeutralSpeed;

                if (Hero.dustHoverState > 1)
                    Hero.storedNeutralSpeed = keep * 0.4f;

                Hero_ThrustToMotionFwd(99999.0f);
                Hero.storedNeutralSpeed = keep;

                if (Hero.dustHoverState != 1)
                    Hero_ThrustModeAccel(Hero.airSpeedStepUp, Hero.jumpDecel);

                if (Hero.onMagnerail != 0)
                    Hero.storedNeutralSpeed = 0.0f;

                if (Hero.dustHoverState != 0) {
                    if (padState.handsOffStick != 0) {
                        if (Hero.onFlaggedGroundMoby != 0)
                            Hero.storedNeutralSpeed = 0.0f;
                    }
                }

                if (Hero.dustHoverState != 0)
                    Hero_ApplyFriction(Hero.jumpDecel);

                Hero_ThrustToMotion(0.5f, frameTime * 2.0f);

                if (Hero.state == HERO_STATE_RUN_JUMP && Hero.stateTimer < Hero.takeoffFrame + FastScaleRoundInt(4))
                    Hero_ToWorldVector(&Hero.velocity, &Hero.velocity, frameTimeSq * 16.0f * Hero.stateTimer);

                if (Hero.state == HERO_STATE_HELI_PACK_FWD_JUMP) {
                    if (Hero.stateTimer < FastScaleRoundInt(0x22))
                        Hero_ToWorldVector(&Hero.velocity, &Hero.velocity, frameTimeSq * 53.0f * Hero.stateTimer);
                }

                if (Hero.stateTimer < FastScaleRoundInt(0xA) && Hero.padMagnitude > 0.2f) {
                    CopyVec4Inline(&scratch.jumpProbe.start, &Hero.position);
                    Hero_ToWorldPos(&scratch.jumpProbe.start, &scratch.jumpProbe.start, 0.5f);
                    CopyVec4Inline(&scratch.jumpProbe.end, &scratch.jumpProbe.start);
                    scratch.jumpProbe.end.x += FastAngleSinF(Hero.rotation.z) * 0.85f;
                    scratch.jumpProbe.end.y += FastAngleCosF(Hero.rotation.z) * 0.85f;

                    if (CollLine(&scratch.jumpProbe.start, &scratch.jumpProbe.end, 4, Hero.moby, 0))
                        Hero.jumpBlockedAhead = 1;
                }
            }

            else {
                Hero_JumpTurnTrans();

                if (Hero.state == HERO_STATE_WATER_JUMP) {
                    float len;

                    len = FastVec3Length(&Hero.velocity);

                    if (len > frameTime * 3.7f)
                        len = frameTime * 3.7f;

                    FastVec3RSqrtScale(&Hero.velocity, &Hero.velocity, len);
                }
            }
        }

        if (Hero.groundHeight > Hero.smoothedGroundZ) {
            Hero.smoothedGroundZ = Hero.smoothedGroundZ + frameTime * 6.0f;

            if (Hero.smoothedGroundZ > Hero.groundHeight)
                Hero.smoothedGroundZ = Hero.groundHeight;
        }

        if (Hero.position.z < Hero.smoothedGroundZ)
            Hero.smoothedGroundZ = Hero.position.z;

        if (Hero.stateTimer > Hero.takeoffFrame && Hero_RelativeZComponent(&Hero.velocity) < 0.001f && (Hero.velocityKeysActive == 0 || Hero.stateTimer > Hero.velocityKeysEndFrame)) {
            Hero.pastJumpApex = 1;

            if (Hero.fallGravity != 0.0f)
                Hero.jumpGravity = Hero.fallGravity;
        }

        if (Hero.type == HERO_TYPE_RATCHET)
            Hero_SetBankTwistSway();

        if (Hero.state == HERO_STATE_THRUSTER_PACK_FORWARD_JUMP || Hero.state == HERO_STATE_ROCKET_JUMP) {
            int32_t late;

            late = Hero.stateTimer > FastScaleRoundInt(0xC);
            UpdateMotionBlur(&Hero.trail, late * 2);
        }

        if (Hero.state == HERO_STATE_THRUSTER_PACK_FORWARD_JUMP && Hero.stateTimer > FastScaleRoundInt(8)) {
            if (Hero.animFrame < 28.0f) {
                int32_t hitCount;

                Hero_GetHeroRelativePos(&scratch.crateSmash.center, 0.8f, 0.0f, 0.3f);
                hitCount = CollMobySphere(0.9f, &scratch.crateSmash.center, 0, Hero.moby, 0);

                if (hitCount != 0) {
                    int32_t crateIndex;

                    FastVec3Scale(&scratch.crateSmash.shove, &Hero.displacement, 7.0f);

                    for (crateIndex = 0; crateIndex < hitCount; crateIndex++) {
                        if (MB_isCrate(HeroSphereQueryResults[crateIndex]))
                            CollDamageMobyDirect(HeroSphereQueryResults[crateIndex], Hero.moby, 0x10000, &Hero.position, &scratch.crateSmash.shove, 1.0f);
                    }
                }
            }
        }

        Hero_JumpThrustGrav();
        Hero_UpdateLedge();
        break;
    case HERO_STATE_GET_HIT: {
        float len;
        float dec;

        len = FastVec3Length(&Hero.velocity);
        dec = frameTimeSq * 4.0f;

        if (Hero.framesNotGrounded == 0 && Hero.stateTimer > FastScaleRoundInt(0xA))
            dec = frameTimeSq * 10.0f;

        len -= dec;

        if (len < 0.0f)
            len = 0.0f;

        if (Hero.onMagnetGround != 0)
            Hero_EdgeStop(3.7f, 0.0f);

        FastVec3RSqrtScale(&Hero.velocity, &Hero.velocity, len);
        Hero_AddGravity(&Hero.velocity, &Hero.velocity, 0.004f);
    } break;
    case HERO_STATE_WALK_TO_POS: {
        float len;
        float thrustScale;

        FastSubVec3(&scratch.walk.toTarget, &Hero.targetPose, &Hero.position);
        Hero.idealRotZ = FastArcTan(scratch.walk.toTarget.x, scratch.walk.toTarget.y);
        len = FastVec3Length(&scratch.walk.toTarget);

        if (len > 0.2f) {
            Hero.padMagnitude = 1.0f;
            Hero.idealRotZ = FastArcTan(scratch.walk.toTarget.x, scratch.walk.toTarget.y);
            Hero.idealSpeed = len;

            if (len < HeroJumpSpeeds.minRunSpeed)
                Hero.idealSpeed = HeroJumpSpeeds.lowStepSpeed * frameTime;

            else
                Hero.idealSpeed = HeroJumpSpeeds.stepSpeed * frameTime;

            if (Hero.type == HERO_TYPE_HOLOGUISE)
                Hero.idealSpeed = frameTime * 1.5f;

            else if (Hero.type == HERO_TYPE_CLANK)
                Hero.idealSpeed = frameTime * 0.9f;
        }

        else {
            Hero.padMagnitude = 0.5f;
            Hero.idealRotZ = Hero.targetPose.w;
            Hero.idealSpeed = 0.0f;
        }

        thrustScale = 1.0f;

        if (Hero.type == HERO_TYPE_HOLOGUISE)
            Hero_Turn(transStepScaleSq * 0.03f, transStepScaleSq * 0.3f, frameTime * 5.5850534f, 0);

        else if (Hero.type == HERO_TYPE_CLANK)
            Hero_Turn(transStepScaleSq * 0.03f, transStepScaleSq * 0.3f, frameTime * 7.8539815f, 0);

        else if (Hero.type == HERO_TYPE_RATCHET) {
            if (Hero.subState == 1)
                Hero_Turn(transStepScaleSq * 0.016f, transStepScaleSq * 0.15f, frameTime * 9.948377f, 0);

            else
                Hero_TurnWalk();
        }

        if (Hero.type == HERO_TYPE_RATCHET)
            Hero_SetBankTwistSway();

        Hero_ThrustModeAccel(frameTimeSq * 7.5f * thrustScale, frameTimeSq * 8.5f);
        Hero_ThrustToMotionFwd(99999.0f);

        if (Hero.type == HERO_TYPE_RATCHET)
            Hero_KneeBumpMotion(1);

        if (Hero.framesNotGrounded != 0) {
            Hero_AddGravity(&Hero.velocity, &Hero.displacement, frameTimeSq * 25.0f);
            Hero_WallSloopMotion();
        }

        else
            Hero_AddGravity(&Hero.velocity, &Hero.velocity, frameTimeSq * 54.0f);
    } break;
    case HERO_STATE_SKID_TO_POS: {
        FastSubVec3(&scratch.skid.toTarget, &Hero.targetPose, &Hero.position);

        if (FastVec3Dot(&scratch.skid.toTarget, &Hero.externalMomentum) < 0.0f)
            FastVecZero(&Hero.externalMomentum);

        FastVecZero(&Hero.velocity);
        Hero_ApplyFriction(frameTimeSq * 12.0f);
        Hero_KneeBumpMotion(0);

        if (Hero.framesNotGrounded != 0) {
            Hero_AddGravity(&Hero.velocity, &Hero.displacement, frameTimeSq * 25.0f);
            Hero_WallSloopMotion();
        }

        else
            Hero_AddGravity(&Hero.velocity, &Hero.velocity, frameTimeSq * 54.0f);
    } break;
    case HERO_STATE_FIDGET:
    case HERO_STATE_IDLE_TO_POS:
        FastVecZero(&Hero.velocity);
        break;
    case HERO_STATE_HOLOGUISE_STANDING:
    case HERO_STATE_HOLOGUISE_DYING:
    case HERO_STATE_HOLOGUISE_WAVE:
        Hero_EdgeStop(3.7f, 0.0f);
        Hero_GetIdealThrustFromPad(1.0f, 0);
        Hero.idealSpeed = 0.0f;
        Hero_ThrustModeAccel(0.0f, frameTimeSq * 12.6f);
        FastVecZero(&Hero.velocity);
        Hero_ApplyFriction(frameTimeSq * 12.6f);
        Hero_KneeBumpMotion(0);

        if (Hero.framesNotGrounded != 0) {
            Hero_AddGravity(&Hero.velocity, &Hero.resolvedVelocityZ, frameTimeSq * 25.0f);
            Hero_WallSloopMotion();
        }

        else
            Hero_AddGravity(&Hero.velocity, &Hero.velocity, frameTimeSq * 54.0f);

        break;
    case HERO_STATE_HOLOGUISE_SLIP:
        Hero.idealRotZ = Hero.groundAngZ;
        Hero.idealSpeed = frameTime * 5.5f;
        Hero_JumpTranslation(frameTimeSq * 25.0f);
        Hero_AddGravity(&Hero.velocity, &Hero.resolvedVelocityZ, frameTimeSq * 18.0f);
        break;
    case HERO_STATE_HOLOGUISE_FALLING:
        Hero_GetIdealThrustFromPad(frameTime * 1.5f, 0);

        if (Hero.moveLockTimer == 0)
            Hero_JumpTurnTrans();

        Hero_AddGravity(&Hero.velocity, &Hero.velocity, frameTimeSq * 21.0f);

        if (Hero.velocity.z < frameTime * -15.0f)
            Hero.velocity.z = frameTime * -15.0f;

        break;
    case HERO_STATE_HOLOGUISE_WALKING: {
        float yawDifference;
        float thrustScale;
        float turnScale;

        yawDifference = FastDiffRots(Hero.rotation.z, Hero.idealRotZ);
        Hero_GetIdealThrustFromPad(frameTime * 1.5f, 0);

        if (Hero.idealSpeed < frameTime * 1.5f * 0.55f)
            Hero.idealSpeed = frameTime * 1.5f * 0.55f;

        thrustScale = 1.0f;
        thrustScale -= yawDifference * 0.3f;
        turnScale = Hero.padMagnitude + 0.35f;

        if (thrustScale < 0.0f)
            thrustScale = 0.0f;

        Hero_Turn(transStepScaleSq * 0.035f * turnScale, transStepScaleSq * 0.1f, frameTime * 2.268928f * turnScale, 0);
        Hero_ThrustModeAccel(frameTimeSq * 7.5f * thrustScale, frameTimeSq * 8.5f);

        if (Hero.moveAlongStick != 0 && Hero.onMagnerail == 0)
            Hero_ThrustToMotionFwd(Hero.idealRotZ);

        else
            Hero_ThrustToMotionFwd(99999.0f);

        Hero_KneeBumpMotion(1);

        if (Hero.framesNotGrounded != 0) {
            Hero_AddGravity(&Hero.velocity, &Hero.resolvedVelocityZ, frameTimeSq * 25.0f);
            Hero_WallSloopMotion();
        }

        else
            Hero_AddGravity(&Hero.velocity, &Hero.velocity, frameTimeSq * 54.0f);
    } break;
    case HERO_STATE_HOLOGUISE_DAMAGE: {
        float len;

        heroVelocity = &Hero.velocity;
        len = FastVec3Length(heroVelocity);
        FastVecNormalizeScaled((Hero.framesNotGrounded != 0 ? transStepScale * -0.00999999f : transStepScale * -0.07999998f) * len + len, &Hero.velocity, &Hero.velocity);
        Hero.velocity.z = 0.0f;

        if (Hero.framesNotGrounded != 0)
            Hero_AddGravity(&Hero.velocity, &Hero.resolvedVelocity, frameTimeSq * 24.0f);

        else
            Hero_AddGravity(&Hero.velocity, &Hero.velocity, 0.004f);
    } break;
    case HERO_STATE_NPC:
    case HERO_STATE_CUSTOM_UI:
        FastVecZero(&Hero.velocity);
        break;
    }

    if (prevState != Hero.subState)
        Hero.stepFrames = 0;

    if (prevAnim != moby->animationId)
        Hero.animSeqFrames = 0;
}

void Hero_UpdateGroundCollision(void)
{
    Vec4 probeStart;
    Vec4 probeEnd;
    Vec4 probe;
    float localYOffset;
    float hitDistance;
    float localXOffset;
    int32_t hit;

    if (Hero.tiltDisabled == 0)
        Hero_ApplyMotion();

    if (worldUpdateTime % 3 == 0) {
        Hero.wallProbeDistance = 4.0f;
        Hero.wallProbeCrate = 0;
        Hero.wallProbeHitMoby = 0;
        if (Hero_ProbeLineHit(&Hero.wallProbeDistance, 0.7f, 4.0f)) {
            Hero.wallNormalPitch = FastArcTan(CollOutput.normal.z, FastVec3Length(&CollOutput.normal.x));
            if (CollOutput.pMoby != 0) {
                Hero.wallProbeHitMoby = 1;
                if (MB_isCrate(CollOutput.pMoby))
                    Hero.wallProbeCrate = 1;
            }
        }
    }

    if (worldUpdateTime % 5 == 0) {
        Hero.forwardDropDetected = 0;
        Hero.forwardDropDistance = 0.0f;
        if (Hero.framesGroundedCnt != 0) {
            localYOffset = Hero.forwardDropDistance;
            Hero_GetHeroRelativePos(&probeStart, 1.1f, localYOffset, 1.0f);
            Hero_GetHeroRelativePos(&probeEnd, 1.1f, localYOffset, -20.0f);
            if (probeEnd.z < 0.5f)
                probeEnd.z = 0.5f;

            hitDistance = 20.0f;
            hit = CollLine(&probeStart, &probeEnd, 2, Hero.moby, 0);
            if (hit != 0) {
                hitDistance = FastVec3Dist(&probeStart, &CollOutput.ip);
                if (!(3.0f < hitDistance))
                    return;
            }

            for (localXOffset = -0.4f; localXOffset < 0.5f; localXOffset += 0.1f) {
                Hero_GetHeroRelativePos(&probe, localXOffset + 1.1f, 0.0f, 0.0f);
                if (!CollSphere(&probe, Hero.collRadius, 2, 0)) {
                    Hero.forwardDropDetected = 1;
                    if (hit == 0)
                        Hero.forwardDropDistance = 20.0f;

                    else
                        Hero.forwardDropDistance = hitDistance;

                    Hero.forwardDropClearance = Hero.collRadius + localXOffset;
                    if (Hero.forwardDropClearance < 0.0f)
                        Hero.forwardDropClearance = 0.0f;

                    return;
                }
            }
        }
    }
}


INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hero1", Hero_UpdateMovementState);

void Hero_UpdateIdleDetect(void)
{
    HeroState *checkHero = &Hero;
    HeroState *hero;
    HeroState *timerHero;
    float distanceError;
    float distanceXY;
    float thresholdXY;
    float projectionYaw;
    int32_t stateType;

    if (checkHero->wallHit != 0 && checkHero->groundDist > 0.0f && checkHero->speedXY < frameTime * 3.0f && FastVec3Length2(&checkHero->velocity) < frameTime * 3.0f && checkHero->padMagnitude < 0.2f) {
        stateType = checkHero->stateType;
        if (stateType == HERO_STATE_TYPE_IDLE || stateType == HERO_STATE_TYPE_FALL || stateType == HERO_STATE_TYPE_JUMP || stateType == HERO_STATE_TYPE_BOUNCE || stateType == HERO_STATE_TYPE_RUN) {
            int32_t pushOutFrames = FastScaleRoundInt(5);
            timerHero = &Hero;
            timerHero->wallPushOutTimer = pushOutFrames;
        }
    }

    hero = &Hero;
    if (hero->wallPushOutTimer != 0) {
        distanceXY = FastVec3DistLen(&hero->position, &hero->wallContactPoint);
        thresholdXY = hero->collRadius * 0.9f;
        if (distanceXY < thresholdXY) {
            projectionYaw = FastArcTan(hero->position.x - hero->wallContactPoint.x, hero->position.y - hero->wallContactPoint.y);
            if (distanceXY < hero->collRadius * 0.05f)
                projectionYaw = hero->rotation.z;

            distanceError = distanceXY - thresholdXY;
            AccelDelt(distanceError, 0.0f, hero->wallPushOutSpeed, transStepScaleSq * 0.03f, transStepScaleSq * 0.3f, frameTime * 2.8f);
            hero->platformDelta.x = FastAngleSinF(projectionYaw) * hero->wallPushOutSpeed;
            hero->platformDelta.y = FastAngleCosF(projectionYaw) * hero->wallPushOutSpeed;
            hero->platformDelta.z = 0.0f;
        }
    }

    else
        hero->wallPushOutSpeed = 0.0f;
}


int32_t Hero_GetSnapJumpDir(void);
enum { SNAP_JUMP_SIDE_POS = 0, SNAP_JUMP_SIDE_NEG = 1, SNAP_JUMP_NO_HOLD = 2, SNAP_JUMP_STANDARD_HOLD = 3 };

int32_t Hero_GetJumpHoldTime(void)
{
    int32_t frames = FastScaleRoundInt(12);
    int32_t direction = Hero_GetSnapJumpDir();

    if (direction == SNAP_JUMP_NO_HOLD)
        frames = 0;
    else if (direction == SNAP_JUMP_STANDARD_HOLD)
        frames = FastScaleRoundInt(12);

    return frames;
}

int32_t Hero_GetSnapJumpDir(void)
{
    int32_t direction = SNAP_JUMP_NO_HOLD;
    float stickYaw;

    Hero_GetIdealThrustFromPad(1.0f, 0);
    stickYaw = FastSubRots(Hero.idealRotZ, Hero.rotation.z);

    if (FastDiffRots(stickYaw, 3.14159274f) < 0.7853982f)
        direction = SNAP_JUMP_STANDARD_HOLD;
    else if (FastDiffRots(stickYaw, -1.57079637f) < 0.7853982f)
        direction = SNAP_JUMP_SIDE_NEG;
    else if (FastDiffRots(stickYaw, 1.57079637f) < 0.7853982f)
        direction = SNAP_JUMP_SIDE_POS;

    return direction;
}

int32_t Hero_InitBodyState(int32_t state, int32_t animMode)
{
    int32_t savedSubState;
    MobyInstance *moby;
    int32_t hadItemSelectBlocked;

    {
        HeroState *hero = &Hero;

        if (hero->stateType == HERO_STATE_TYPE_DYING && (state != HERO_STATE_CUSTOM_UI || animMode != 2))
            return 0;
    }

    if ((gameMode == GAME_MODE_SCENE || gameMode == GAME_MODE_SPACE) && animMode != 2)
        return 0;

    {
        HeroState *hero = &Hero;

        if (hero->health == 0 && (hero->stateType == HERO_STATE_TYPE_FALL || hero->stateType == HERO_STATE_TYPE_HURT) && state != HERO_STATE_FALL && state != HERO_STATE_DEATH && state != HERO_STATE_CLANK_DYING && state != HERO_STATE_HOLOGUISE_DYING && state != HERO_STATE_GIANT_CLANK_DYING && state != HERO_STATE_DEATH_FALL && state != HERO_STATE_DEATHSAND_SINK && state != HERO_STATE_LAVA_DEATH && state != HERO_STATE_ICEWATER_FREEZE && state != HERO_STATE_DROWN && state != HERO_STATE_ELECTRIC_DEATH && state != HERO_STATE_ELECTRIC_DEATH_UNDER)
            return 0;
    }

    {
        HeroState *hero = &Hero;

        savedSubState = hero->subState;
        moby = hero->moby;
        hadItemSelectBlocked = hero->itemSelectBlocked;
        hero->prev2State = hero->prevState;
        hero->prev2StateType = hero->prevStateType;
        hero->prevStateTimer = hero->stateTimer;
        hero->prevState = hero->state;
        hero->prevStateType = hero->stateType;
        hero->state = state;
        hero->subState = 0;
        hero->invisible = 0;
        hero->itemUseLocked = 0;

        if (hero->type == HERO_TYPE_RATCHET) {
            moby->collisionDisable = 0;
            hero->tiltDisabled = 0;
            hero->itemSelectBlocked = 0;
            hero->onHoverboard = 0;
            hero->handItemHidden = 0;
            hero->glowPulseLevel = 0;
            DeleteMotionBlur(&hero->trail);
        }

        if (hero->type == HERO_TYPE_HOLOGUISE) {
            int32_t currentState = hero->state;

            if (!(currentState >= HERO_STATE_HOLOGUISE_STANDING && currentState <= HERO_STATE_HOLOGUISE_WAVE) && !(currentState >= HERO_STATE_WALK_TO_POS && currentState <= HERO_STATE_IDLE_TO_POS) && currentState != HERO_STATE_IDLE && currentState != HERO_STATE_LOOK)
                Hero_ResetIfTypeThree();
        }
    }

    {
        HeroState *hero = &Hero;

        Hero_UpdateWeaponReadyAnim(hero->prevState, hero->state);
        hero->randTimer.range = 0;
    }

    switch (state) {
    case HERO_STATE_IDLE: {
        HeroState *hero = &Hero;

        hero->stateType = HERO_STATE_TYPE_IDLE;
        hero->requestedCamType = 0;
        hero->headLookTimer = MB_randRangeInt(FastScaleRoundInt(0x32), FastScaleRoundInt(0x64));
        Hero_ClearBlock();

        if (hero->type != HERO_TYPE_RATCHET) {
            Hero_TransitionToDefault();
            return 1;
        }

        CopyVec4Inline(&hero->externalMomentum, &hero->resolvedVelocity);

        if (hero->onSlipGround != 0 && hero->framesOffGround == 0) {
            Hero_InitBodyState(HERO_STATE_SLOPESLIDE, 1);
            return 0;
        }

        {
            HeroState *hero = &Hero;

            hero->randTimer.range = 0x68;
        }

        if (animMode) {
            if (Hero_GetIdleAnim(0) == 0x54)
                Hero_TransAnim( Hero_GetIdleAnim(0), 0, (float)FastScaleRoundInt(0x12));

            else
                Hero_TransAnim(Hero_GetIdleAnim(0), 0, -1.0f);
        }

        break;
    }

    case HERO_STATE_IDLE_TO_POS: {
        HeroState *hero = &Hero;

        hero->stateType = HERO_STATE_TYPE_IDLE;
        hero->requestedCamType = 0;
        FastVecZero(&hero->externalMomentum);
        hero->randTimer.range = 0x68;

        if (animMode) {
            if (Hero_GetIdleAnim(0) == 0x54)
                Hero_TransAnim( Hero_GetIdleAnim(0), 0, (float)FastScaleRoundInt(0x12));

            else
                Hero_TransAnim(Hero_GetIdleAnim(0), 0, -1.0f);
        }

        break;
    }

    case HERO_STATE_FIDGET_ALT: {
        int32_t blendFrames = FastScaleRoundInt(9);

        Hero_TransAnim(Hero_GetIdleAnim(0), 0, (float)blendFrames);

        {
            HeroState *hero = &Hero;

            if (hero->fidgetPropMoby != 0)
                MB_transAnim(hero->fidgetPropMoby, 0, 0, blendFrames);
        }

        break;
    }

    case HERO_STATE_DEATH: {
        HeroState *hero = &Hero;

        hero->stateType = HERO_STATE_TYPE_DYING;
        hero->requestedCamType = 0;
        CopyVec4Inline(&hero->externalMomentum, &hero->resolvedVelocity);

        if (animMode)
            Hero_TransAnim(HERO_ANIM_DEATH_FALL, 0, (float)FastScaleRoundInt(0xC));

        break;
    }

    case HERO_STATE_ELECTRIC_DEATH: {
        HeroState *hero = &Hero;

        hero->stateType = HERO_STATE_TYPE_DYING;
        hero->requestedCamType = 0;
        hero->health = 0;
        CopyVec4Inline(&hero->externalMomentum, &hero->resolvedVelocity);
        ClampVec3Magnitude(&hero->externalMomentum, frameTime * 3.5f);

        if (animMode)
            Hero_TransAnim(0x7C, 0, (float)FastScaleRoundInt(0xC));

        break;
    }

    case HERO_STATE_ICEWATER_FREEZE: {
        HeroState *hero = &Hero;

        hero->stateType = HERO_STATE_TYPE_DYING;
        hero->requestedCamType = 0;
        hero->health = 0;
        hero->swimBobVelocity = hero->displacement.z * 0.2f;
        hero->swimWaterLevel = hero->waterHeight - 0.37f;

        if (hero->swimBobVelocity < frameTime * -7.0f)
            hero->swimBobVelocity = frameTime * -7.0f;

        hero->itemSelectBlocked = 1;
        hero->swimWaterLevelVelocity = 0;
        hero->swimBobOffset = hero->position.z - hero->swimWaterLevel;

        if (animMode)
            Hero_TransAnim(HERO_ANIM_FACE_SHOCKED, 0, (float)FastScaleRoundInt(0xB));

        break;
    }

    case HERO_STATE_SWIMUNDER: {
        HeroState *hero = &Hero;

        hero->stateType = HERO_STATE_TYPE_SWIM;
        hero->requestedCamType = 0xB;
        hero->itemSelectBlocked = 1;
        hero->drownSinkSpeed = 0.0f;

        if (hero->prevStateType == HERO_STATE_TYPE_WATER_SURFACE) {
            Hero_PlaySound(3, 0);
            hero->subState = 1;
        }

        else
            hero->swimThrustTimer = FastScaleRoundInt(0x2D);

        {
            HeroState *hero = &Hero;
            int32_t blendFrames;

            hero->randTimer.range = 0x68;
            hero->swimEntryFrames = 0;
            blendFrames = FastScaleRoundInt(0xC);

            if (animMode)
                Hero_TransAnim(HERO_ANIM_SWIM_FORWARD, 0, (float)blendFrames);
        }

        break;
    }

    case HERO_STATE_CHARGEUNDER: {
        HeroState *hero = &Hero;
        int32_t blendFrames;

        hero->stateType = HERO_STATE_TYPE_SWIM;
        hero->requestedCamType = 0xB;
        hero->itemSelectBlocked = 1;
        hero->swimThrustTimer = FastScaleRoundInt(0x3C);

        if (hero->prevStateType == HERO_STATE_TYPE_WATER_SURFACE) {
            Hero_PlaySound(3, 0);
            hero->subState = 1;
        }

        hero->swimEntryFrames = 0;
        hero->randTimer.range = 0x68;
        blendFrames = FastScaleRoundInt(0xB);

        if (hero->prevState == HERO_STATE_SWIMUNDER)
            blendFrames = FastScaleRoundInt(0xF);

        if (animMode)
            Hero_TransAnim(HERO_ANIM_HYDRO_PACK_SWIM, 0, (float)blendFrames);

        break;
    }

    case HERO_STATE_IDLEUNDER: {
        HeroState *hero = &Hero;
        int32_t blendFrames;

        hero->stateType = HERO_STATE_TYPE_SWIM;
        hero->requestedCamType = 0xB;
        hero->itemSelectBlocked = 1;
        CopyVec4Inline(&hero->externalMomentum, &hero->resolvedVelocity);
        hero->randTimer.range = 0x68;
        blendFrames = FastScaleRoundInt(0x23);

        if (hero->prevState == HERO_STATE_CHARGEUNDER)
            blendFrames = -2;

        if (animMode)
            Hero_TransAnim(HERO_ANIM_UNDERWATER_IDLE, 0, (float)blendFrames);

        break;
    }

    case HERO_STATE_IDLESURF: {
        HeroState *hero = &Hero;

        hero->stateType = HERO_STATE_TYPE_WATER_SURFACE;
        hero->itemSelectBlocked = 1;
        hero->requestedCamType = 0;
        hero->splashEffectTimer = 0;

        if (hero->prevStateType == HERO_STATE_TYPE_SWIM) {
            Hero_SpawnWaterSplash(3, 0xA, 0);

            if (WaterTiles != 0)
                WaterTile_PutDrop(WaterTiles, WaterTileCnt, 0, hero->position.x, hero->position.y, 0.4f, 0.3f);
        }

        else if (hero->displacement.z < frameTime * -0.5f) {
            int32_t splashCount = FastFloatToInt(FastAbsF(hero->displacement.z) * 300.0f);

            Hero_SpawnWaterSplash(3, splashCount < 0x28 ? splashCount : 0x28, 1);

            if (WaterTiles != 0)
                WaterTile_PutDrop(WaterTiles, WaterTileCnt, 0, hero->position.x, hero->position.y, 0.5f, -0.4f);

            hero->splashEffectTimer = FastScaleRoundInt(0x4B);
        }

        {
            HeroState *hero = &Hero;

            hero->swimStrokeTimer = 0;

            if (hero->prevStateType == HERO_STATE_TYPE_SWIM) {
                if ((float)hero->oxygen < 2500.0f)
                    Hero_QueueSound(8, FastScaleRoundInt(0x1E), 0);

                else if ((float)hero->oxygen < 7500.0f)
                    Hero_QueueSound(7, FastScaleRoundInt(0x1B), 0);

                {
                    HeroState *hero = &Hero;

                    if (hero->prevStateType == HERO_STATE_TYPE_SWIM) {
                        if ((float)hero->oxygen < 2500.0f)
                            Hero_QueueSound(8, FastScaleRoundInt(0x1E), 0);

                        else if ((float)hero->oxygen < 7500.0f)
                            Hero_QueueSound(7, FastScaleRoundInt(0x28), 0);
                    }
                }
            }
        }

        {
            HeroState *hero = &Hero;

            hero->swimBobVelocity = hero->displacement.z * 0.37f;

            if (hero->swimBobVelocity < frameTime * -7.0f)
                hero->swimBobVelocity = frameTime * -7.0f;

            hero->swimWaterLevel = hero->waterHeight;
            hero->swimWaterLevelVelocity = 0;
            hero->swimBobOffset = hero->position.z - hero->swimWaterLevel - -0.12f;
            CopyVec4Inline(&hero->externalMomentum, &hero->resolvedVelocity);
            hero->externalMomentum.z = 0.0f;
            ClampVec3Magnitude(&hero->externalMomentum, frameTime * 5.5f);
            hero->randTimer.range = 0x68;

            if (animMode)
                Hero_TransAnim(HERO_ANIM_WATER_IDLE, 0, (float)FastScaleRoundInt(0x16));
        }

        break;
    }

    case HERO_STATE_GET_HIT_SURF:

    case HERO_STATE_GET_HIT_UNDER: {
        HeroState *hero = &Hero;

        COLL_DAM_OUT *damage;

        hero->stateType = HERO_STATE_TYPE_HURT;
        hero->requestedCamType = 0;
        Hero_ScaleMotion(0.5f);
        hero->itemSelectBlocked = 1;
        CopyVec4Inline(&hero->velocity, &hero->displacement);
        damage = _MB_damage(hero->moby, 1, 0);

        if (damage != 0)
            TakeDamage(FastFloatToInt(damage->damageHp));

        else
            TakeDamage(1);

        {
            int32_t postHitInvinc = FastScaleRoundInt(0x4D);
            HeroState *hero = &Hero;

            hero->postHitInvinc = postHitInvinc;

            if (animMode) {
                if (hero->state == HERO_STATE_GET_HIT_SURF)
                    Hero_TransAnim(HERO_ANIM_SWIM_HIT_B, 3, -3.0f);

                else
                    Hero_TransAnim(HERO_ANIM_SWIM_HIT_A, 3, -3.0f);

                {
                    HeroState *hero = &Hero;

                    hero->moby->animationBlend = HeroAnimBlendCurves[hero->animBlendCurve][(hero->animBlendStep)++];
                }
            }
        }

        break;
    }

    case HERO_STATE_SWIMSURF: {
        HeroState *hero = &Hero;

        hero->stateType = HERO_STATE_TYPE_WATER_SURFACE;
        hero->itemSelectBlocked = 1;
        hero->requestedCamType = 0;
        hero->drownSinkSpeed = 0.0f;
        hero->swimStrokeTimer = FastScaleRoundInt(0x2D);
        hero->randTimer.range = 0x68;

        if (animMode)
            Hero_TransAnim(HERO_ANIM_SWIM_SLIDE, 0, (float)FastScaleRoundInt(0x11));

        break;
    }

    case HERO_STATE_DROWN: {
        HeroState *hero = &Hero;

        hero->stateType = HERO_STATE_TYPE_DYING;
        hero->itemSelectBlocked = 1;
        hero->requestedCamType = 0;
        hero->health = 0;

        if (hero->jumpButtonFrames > FastScaleRoundInt(0x32)) {
            UsageStat *stats = ActionUsageStats;

            if (stats[USAGE_DROWN].count <= 0xFFFE)
                stats[USAGE_DROWN].count = stats[USAGE_DROWN].count + 1;
        }

        {
            UsageStat *stats = ActionUsageStats;

            if (FastScaleRoundInt(TotalPlayTime) / 600 > stats[USAGE_DROWN].latestTimeBucket)
                stats[USAGE_DROWN].latestTimeBucket = FastScaleRoundInt(TotalPlayTime) / 600;

            {
                HeroState *hero = &Hero;

                stats[USAGE_DROWN].levelMask = stats[USAGE_DROWN].levelMask | (1 << Level) | USAGE_STAT_USED;

                if (hero->swimCrossTapCount >= 3) {
                    if (stats[USAGE_DROWN_FLAIL].count <= 0xFFFE)
                        stats[USAGE_DROWN_FLAIL].count = stats[USAGE_DROWN_FLAIL].count + 1;
                }
            }
        }

        {
            UsageStat *stats = ActionUsageStats;

            if (FastScaleRoundInt(TotalPlayTime) / 600 > stats[USAGE_DROWN_FLAIL].latestTimeBucket)
                stats[USAGE_DROWN_FLAIL].latestTimeBucket = FastScaleRoundInt(TotalPlayTime) / 600;

            stats[USAGE_DROWN_FLAIL].levelMask = stats[USAGE_DROWN_FLAIL].levelMask | (1 << Level) | USAGE_STAT_USED;
        }

        CopyVec4Inline(&Hero.externalMomentum, &Hero.resolvedVelocity);

        if (animMode)
            Hero_TransAnim(HERO_ANIM_DROWNING, 0, (float)FastScaleRoundInt(0xA));

        break;
    }

    case HERO_STATE_ELECTRIC_DEATH_UNDER: {
        HeroState *hero = &Hero;

        hero->stateType = HERO_STATE_TYPE_DYING;
        hero->itemSelectBlocked = 1;
        hero->requestedCamType = 0;
        hero->health = 0;
        CopyVec4Inline(&hero->externalMomentum, &hero->resolvedVelocity);

        if (animMode)
            Hero_TransAnim(0x80, 0, (float)FastScaleRoundInt(0xA));

        break;
    }

    case HERO_STATE_LOOK: {
        HeroState *hero = &Hero;
        int32_t idleAnimation;

        hero->stateType = HERO_STATE_TYPE_IDLE;
        hero->requestedCamType = 4;
        HelpHintTimer = FastScaleRoundInt(0x3C);

        if (hero->weaponUp == 0) {
            idleAnimation = Hero_GetIdleAnim(1);

            if (hero->moby->animationId != idleAnimation && animMode)
                Hero_TransAnim(idleAnimation, 0, (float)FastScaleRoundInt(0x12));
        }

        break;
    }

    case HERO_STATE_ITEM_BUTTON_RELEASE_WAIT: {
        HeroState *hero = &Hero;

        hero->stateType = HERO_STATE_TYPE_ITEM_RELEASE_WAIT;
        hero->requestedCamType = 0;
        CopyVec4Inline(&hero->externalMomentum, &hero->displacement);
        Hero_TransAnim(Hero_GetIdleAnim(0), 0, (float)FastScaleRoundInt(0xA));
        hero->idleReturnDelay = FastScaleRoundInt(7);
        break;
    }

    case HERO_STATE_WAIT_FOR_ITEM_RELEASE_THEN_IDLE: {
        HeroState *hero = &Hero;

        hero->stateType = HERO_STATE_TYPE_ITEM_RELEASE_WAIT;
        hero->requestedCamType = 0;
        CopyVec4Inline(&hero->externalMomentum, &hero->displacement);
        Hero_TransAnim(Hero_GetIdleAnim(0), 0, (float)FastScaleRoundInt(5));
        hero->idleReturnDelay = FastScaleRoundInt(7);
        break;
    }

    case HERO_STATE_ITEM_BUTTON_HOLD_ANIMATION_WAIT: {
        HeroState *hero = &Hero;

        hero->stateType = HERO_STATE_TYPE_RUN;
        hero->requestedCamType = 0;
        hero->storedNeutralSpeed = FastVec3Length(&hero->displacement.x);
        hero->subState = 0;
        hero->moveAlongStick = 0;
        hero->runStartBlending = 0;
        Hero_TransAnim(HERO_ANIM_SHOOT_A, 0, (float)FastScaleRoundInt(5));
        break;
    }

    case HERO_STATE_WALK:
    case HERO_STATE_MAGNE_WALK:

    case HERO_STATE_WADE: {
        HeroState *hero = &Hero;

        hero->stateType = HERO_STATE_TYPE_RUN;
        hero->requestedCamType = 0;

        if (hero->prevStateType != HERO_STATE_TYPE_JUMP && hero->prev2StateType != HERO_STATE_TYPE_JUMP)
            hero->storedNeutralSpeed = FastVec3Length(&hero->resolvedVelocity.x);

        {
            HeroState *hero = &Hero;

            if (frameTime * 7.0f < hero->storedNeutralSpeed)
                hero->storedNeutralSpeed = frameTime * 7.0f;

            hero->sharpTurn = 0;
            Hero_GetIdealThrustFromPad(1.0f, 0);

            if (1.5707964f < FastDiffRots(hero->rotation.z, hero->idealRotZ)) {
                if (hero->prevStateType == HERO_STATE_TYPE_HURT || hero->prevState == HERO_STATE_SKID || hero->prev2State == HERO_STATE_SKID) {
                    HeroState *hero = &Hero;

                    hero->storedNeutralSpeed = 0.0f;
                }
            }
        }

        {
            HeroState *hero = &Hero;

            hero->randTimer.range = 0x68;

            if (hero->onSlipGround != 0 && hero->framesOffGround == 0) {
                Hero_InitBodyState(HERO_STATE_SLOPESLIDE, 1);
                return 0;
            }
        }

        {
            HeroState *hero = &Hero;

            if (hero->wading != 0 || hero->state == HERO_STATE_WADE) {
                hero->state = HERO_STATE_WADE;
                Hero_TransAnim(HERO_ANIM_WADE_STRUGGLE, 0, (float)FastScaleRoundInt(8));
            }

            else {
                int32_t blendFrames;

                hero->subState = 0;
                hero->moveAlongStick = 0;
                hero->runStartBlending = 0;
                blendFrames = FastScaleRoundInt(8);

                if (hero->health == 1)
                    blendFrames = FastScaleRoundInt(0xC);

                if (hero->prev2State == HERO_STATE_THROWING_ITEM)
                    blendFrames = FastScaleRoundInt(0xF);

                if (hero->prev2State == HERO_STATE_FALL || hero->prev2State == HERO_STATE_SWING_FALL)
                    blendFrames = FastScaleRoundInt(0x12);

                {
                    HeroState *hero = &Hero;

                    if (hero->prev2StateType == HERO_STATE_TYPE_JUMP && FastScaleRoundInt(5) < hero->dustHoverState)
                        blendFrames = FastScaleRoundInt(0xD);
                }

                if (animMode) {
                    HeroState *hero = &Hero;

                    Hero_TransAnim(hero->subState + 3, HeroSlideAnimFrames[hero->subState], (float)blendFrames);
                }
            }
        }

        break;
    }

    case HERO_STATE_WALK_TO_POS: {
        HeroState *hero = &Hero;

        hero->stateType = HERO_STATE_TYPE_RUN;
        hero->requestedCamType = 0;
        hero->storedNeutralSpeed = FastVec3Length(&hero->resolvedVelocity.x);
        hero->itemUseLocked = 1;

        if (hero->type == HERO_TYPE_RATCHET)
            Hero_PlayBackpackIdle();

        if (animMode) {
            if (hero->type == HERO_TYPE_HOLOGUISE)
                Hero_TransAnim(HERO_ANIM_LOOK_RIGHT, 0, (float)FastScaleRoundInt(8));

            else if (hero->type == HERO_TYPE_CLANK)
                Hero_TransAnim(HERO_ANIM_LOOK_LEFT, 0, (float)FastScaleRoundInt(8));

            else if (hero->type == HERO_TYPE_RATCHET)
                Hero_TransAnim( hero->subState + 3, HeroSlideAnimFrames[hero->subState], (float)FastScaleRoundInt(8));
        }

        break;
    }

    case HERO_STATE_SLIDE: {
        HeroState *hero = &Hero;

        hero->stateType = HERO_STATE_TYPE_SLIDE;
        hero->requestedCamType = 3;
        hero->itemSelectBlocked = 1;
        FastMemSet((char *)hero + 0x9D0, 0, 0x20);
        CopyVec4Inline(&hero->externalMomentum, &hero->displacement);

        if (animMode)
            Hero_TransAnim(HERO_ANIM_WATER_SLIDE, 0, (float)FastScaleRoundInt(0xF));

        break;
    }

    case HERO_STATE_SKID: {
        HeroState *hero = &Hero;

        hero->stateType = HERO_STATE_TYPE_RUN;
        hero->requestedCamType = 0;
        CopyVec4Inline(&hero->externalMomentum, &hero->resolvedVelocity);

        if (hero->onSlipGround != 0 && hero->framesOffGround == 0) {
            Hero_InitBodyState(HERO_STATE_SLOPESLIDE, 1);
            return 0;
        }

        if (Hero_CheckGadgetReady())
            return 0;

        if (Hero_GetIdleAnim(0) == 0x54) {
            if (Hero_InitBodyState(HERO_STATE_IDLE, 0))
                Hero_TransAnim( Hero_GetIdleAnim(0), 0, (float)FastScaleRoundInt(0x12));

            return 0;
        }

        if (animMode) {
            HeroState *hero = &Hero;
            float frame = hero->animFrame;
            int32_t animation = 6;

            if (Hero_GetAnim(moby->updateId) == HERO_ANIM_RUN && 3.0f < frame && frame < 16.0f)
                animation = 5;

            Hero_TransAnim(animation, 4, (float)FastScaleRoundInt(9));
        }

        break;
    }

    case HERO_STATE_SKID_TO_POS: {
        HeroState *hero = &Hero;

        hero->stateType = HERO_STATE_TYPE_RUN;
        hero->requestedCamType = 0;
        hero->storedNeutralSpeed = Hero_RelativeXYLength(&hero->resolvedVelocity.x);
        CopyVec4Inline(&hero->externalMomentum, &hero->resolvedVelocity);

        if (animMode) {
            int32_t animation = 6;
            float frame = hero->animFrame;

            if (Hero_GetAnim(moby->updateId) == HERO_ANIM_RUN && 3.0f < frame && frame < 16.0f)
                animation = 5;

            Hero_TransAnim(animation, 4, (float)FastScaleRoundInt(9));
        }

        break;
    }

    case HERO_STATE_CROUCH: {
        HeroState *hero = &Hero;

        hero->stateType = HERO_STATE_TYPE_CROUCH;
        hero->requestedCamType = 0;
        hero->storedNeutralSpeed = FastVec3Length(&hero->resolvedVelocity.x);

        if (frameTime * 7.0f < hero->storedNeutralSpeed)
            hero->storedNeutralSpeed = frameTime * 7.0f;

        if (hero->onSlipGround != 0 && hero->framesOffGround == 0) {
            Hero_InitBodyState(HERO_STATE_SLOPESLIDE, 1);
            return 0;
        }

        {
            HeroState *hero = &Hero;

            hero->randTimer.range = 0x68;
            CopyVec4Inline(&hero->externalMomentum, &hero->resolvedVelocity);
            ClampVec3Magnitude(&hero->externalMomentum, frameTime * 7.0f);

            if (frameTime * 3.5f < hero->forwardSpeed)
                Hero_PlaySound(0xC, 0);

            if (animMode) {
                if (hero->moby->updateId == Hero_GetIdleAnim(0))
                    Hero_TransAnim(HERO_ANIM_CROUCH, 2, (float)FastScaleRoundInt(9));

                else
                    Hero_TransAnim(HERO_ANIM_CROUCH, 2, (float)FastScaleRoundInt(0xE));

                Hero_SetNextAnimFrame(3, 0x12);
            }
        }

        break;
    }

    case HERO_STATE_ROCKET_STOMP: {
        HeroState *hero = &Hero;

        hero->stateType = HERO_STATE_TYPE_STOMP;
        hero->riseFallTargetFrame = 39.0f;
        hero->requestedCamType = 0x50;
        hero->pastApex = 0.0f;
        hero->riseFallLandFrames = 0;
        hero->riseFallGravity = frameTimeSq * 100.0f;

        if (animMode)
            Hero_TransAnim(HERO_ANIM_GROUND_POUND_DOWN, 0, (float)FastScaleRoundInt(6));

        break;
    }

    case HERO_STATE_LEDGE_GRAB: {
        HeroState *hero = &Hero;

        hero->stateType = HERO_STATE_TYPE_LEDGE;
        hero->requestedCamType = 0xD;
        hero->ledgeGravity = frameTimeSq * 24.0f;
        hero->smoothedAirZ = hero->position.z;

        if (hero->prevStateType == HERO_STATE_TYPE_JUMP) {
            hero->ledgeGravity = hero->jumpGravity;
            hero->smoothedAirZ = hero->smoothedGroundZ;
        }

        hero->itemSelectBlocked = 1;

        if (animMode) {
            if (frameTime * 3.5f < hero->flatSpeed)
                Hero_TransAnim(HERO_ANIM_LEDGE_GRAB, 0, (float)FastScaleRoundInt(9));

            else
                Hero_TransAnim(HERO_ANIM_LEDGE_GRAB, 1, (float)(FastScaleRoundInt(9) + 2));
        }

        break;
    }

    case HERO_STATE_LEDGE_IDLE: {
        HeroState *hero = &Hero;

        hero->stateType = HERO_STATE_TYPE_LEDGE;
        hero->requestedCamType = 0xD;
        hero->itemSelectBlocked = 1;
        hero->randTimer.range = 0x68;

        if (animMode)
            Hero_TransAnim(HERO_ANIM_LEDGE_HANG, 0, (float)FastScaleRoundInt(6));

        break;
    }

    case HERO_STATE_LEDGE_TRAVERSE_LEFT: {
        HeroState *hero = &Hero;

        hero->stateType = HERO_STATE_TYPE_LEDGE;
        hero->requestedCamType = 0xD;
        hero->itemSelectBlocked = 1;

        if (animMode)
            Hero_TransAnim(HERO_ANIM_LEDGE_MOVE_RIGHT_HAND, 0, (float)FastScaleRoundInt(6));

        break;
    }

    case HERO_STATE_LEDGE_TRAVERSE_RIGHT: {
        HeroState *hero = &Hero;

        hero->stateType = HERO_STATE_TYPE_LEDGE;
        hero->requestedCamType = 0xD;
        hero->itemSelectBlocked = 1;

        if (animMode)
            Hero_TransAnim(HERO_ANIM_LEDGE_MOVE_LEFT_HAND, 0, (float)FastScaleRoundInt(6));

        break;
    }

    case HERO_STATE_SLOPESLIDE: {
        HeroState *hero = &Hero;

        hero->stateType = HERO_STATE_TYPE_FALL;
        hero->requestedCamType = 0;
        CopyVec4Inline(&hero->velocity, &hero->resolvedVelocity);

        if (animMode)
            Hero_TransAnim(HERO_ANIM_FALL, 0, (float)FastScaleRoundInt(0xC));

        break;
    }

    case HERO_STATE_FALL:

    case HERO_STATE_DEATH_FALL: {
        HeroState *hero = &Hero;

        hero->stateType = HERO_STATE_TYPE_FALL;
        hero->requestedCamType = 0;
        hero->fallStateGravity = frameTimeSq * 24.0f;
        hero->sticklessDecel = frameTimeSq * 7.0f;

        if (hero->state == HERO_STATE_DEATH_FALL) {
            if (hero->type == HERO_TYPE_RATCHET)
                hero->fallVoiceSlot = Hero_PlaySound(0x17, 0x20);

            hero->pivotRotXTarget = MB_randRange2(frameTime * 3.1415927f, frameTime * 4.3633232f);
            hero->fatalFallTumbleTargetY = MB_randRange2(frameTime * 3.1415927f, frameTime * 4.3633232f);
        }

        {
            HeroState *hero = &Hero;

            hero->randTimer.range = 0x68;
            hero->subState = 0;
            CopyVec4Inline(&hero->velocity, &hero->resolvedVelocity);

            if (animMode) {
                if (hero->type == HERO_TYPE_HOLOGUISE) {
                    Hero_TransAnim(HERO_ANIM_SKID_LEFT, 0, (float)FastScaleRoundInt(8));
                    return 1;
                }

                if (1.75f < hero->groundDist) {
                    Hero_TransAnim(HERO_ANIM_FALL, 0, (float)FastScaleRoundInt(0xC));
                    hero->subState = 1;
                }

                else
                    Hero_TransAnim(HERO_ANIM_FALL_STATIC, 0, (float)FastScaleRoundInt(0xA));
            }
        }

        break;
    }

    case HERO_STATE_ROCKET_HOVER: {
        HeroState *hero = &Hero;
        int32_t timingOverride = -2;

        hero->stateType = HERO_STATE_TYPE_RUN;
        hero->hoverLatch = 1;
        hero->randTimer.range = 0x68;
        hero->requestedCamType = 0;

        if (frameTime * 4.5f < hero->speedXY)
            Hero_ScaleMotion(frameTime * 4.5f / hero->speedXY);

        CopyVec4Inline(&hero->velocity, &hero->resolvedVelocity);

        if (animMode)
            Hero_TransAnim(HERO_ANIM_GLIDE, 0, (float)timingOverride);

        break;
    }

    case HERO_STATE_LAND: {
        HeroState *hero = &Hero;
        int32_t timingOverride = -2;

        hero->stateType = HERO_STATE_TYPE_LAND;
        hero->randTimer.range = 0x68;
        hero->requestedCamType = 0;

        if (frameTime * 4.5f < hero->speedXY)
            Hero_ScaleMotion(frameTime * 4.5f / hero->speedXY);

        CopyVec4Inline(&hero->velocity, &hero->displacement);

        if (animMode)
            Hero_TransAnim(HERO_ANIM_GLIDE, 0, (float)timingOverride);

        break;
    }

    case HERO_STATE_JUMP:
    case HERO_STATE_RUN_JUMP:
    case HERO_STATE_HELI_PACK_FWD_JUMP:
    case HERO_STATE_FLIP_JUMP:
    case HERO_STATE_STORED_HEADING_JUMP:
    case HERO_STATE_ROCKET_JUMP:
    case HERO_STATE_DOUBLE_JUMP:
    case HERO_STATE_HELI_JUMP:
    case HERO_STATE_THRUSTER_PACK_FORWARD_JUMP:
    case HERO_STATE_WALL_JUMP:
    case HERO_STATE_WATER_JUMP:
    case HERO_STATE_LEDGE_JUMP:
    case HERO_STATE_GRIND_JUMP:
    case HERO_STATE_GRIND_SWITCH_JUMP:
    case HERO_STATE_TAKING_DAMAGE_LAVA:
    case HERO_STATE_CLANK_JUMP:
    case HERO_STATE_CLANK_EDGE_JUMP:
    case HERO_STATE_GIANT_CLANK_JUMP:

    case HERO_STATE_QUICKSAND_JUMP: {
        HeroState *hero = &Hero;

        if (hero->noJumps != 0) {
            hero->state = hero->prevState;
            hero->subState = savedSubState;
            hero->stateTimer = hero->prevStateTimer;
            return 0;
        }

        hero->stateType = HERO_STATE_TYPE_JUMP;

        if (state >= HERO_STATE_GRIND_JUMP && state <= HERO_STATE_GRIND_SWITCH_JUMP)
            hero->requestedCamType = 3;

        else
            hero->requestedCamType = 0x50;
        CopyVec4Inline(&Hero.velocity, &Hero.resolvedVelocity);

        if (Hero.state != HERO_STATE_WATER_JUMP) {
            if (Hero.hotSpotWater != 0 && Hero.position.z < Hero.waterHeight + 0.5f)
                Hero_SpawnWaterSplash(3, 0x10, 0);
        }

        {
            HeroState *hero = &Hero;

            hero->smoothedGroundZ = hero->position.z;
            hero->jumpGravity = frameTimeSq * 29.7f;
            hero->velocityKeyIndex = -1;
            hero->airSpeedStepUp = frameTimeSq * 20.0f;
            hero->jumpDecel = frameTimeSq * 11.0f;
            hero->tookOffFromIce = hero->onIceGround;
            hero->pastJumpApex = 0;
            hero->dustHoverState = 0;
            hero->pendingJumpImpulse = 0.0f;
            hero->jumpImpulseTotal = 0.0f;
            hero->velocityKeysActive = 0;
            hero->fallStartDistance = 2.5f;
            hero->jumpBlockedAhead = 0;
            hero->canUseItemInJump = 0;
            hero->canChainHighJump = 0;
            hero->canDoubleJump = 0;
            hero->jumpMaxFrames = FastScaleRoundInt(0x50);
            hero->fallDelayFrames = FastScaleRoundInt(0x46);
            hero->packGlideDelay = 0;
            hero->jumpAnimRetimeScale = 0.5f;
            hero->airStickSpeed = frameTime * 5.7f;
            hero->airTurnRate = frameTime * 15.0098314f;
            hero->fallGravity = 0.0f;
            hero->wallJumped = 0;

            if (hero->state == HERO_STATE_JUMP) {
                hero->jumpHeight = 1.47f;
                hero->takeoffFrame = FastScaleRoundInt(5);
                hero->airCapsuleBottom = 0.6f;
                hero->apexAnimFrame = 18.0f;
                hero->targetAnimFrame = 30.0f;
                hero->jumpLandAnimFrame = 12.0f;
                hero->jumpHeightTarget = 2.62f;
                hero->jumpHeightStart = 1.47f;
                hero->jumpRampFrames = FastScaleRoundInt(0xF);
                hero->canUseItemInJump = 1;
                hero->canChainHighJump = 1;
                hero->canDoubleJump = 1;
                hero->fallGravity = hero->jumpGravity * 1.17f;
            }

            else if (hero->state == HERO_STATE_WATER_JUMP) {
                hero->jumpHeight = 0.1f;
                hero->takeoffFrame = FastScaleRoundInt(2);
                hero->airCapsuleBottom = 0.6f;
                hero->apexAnimFrame = 18.0f;
                hero->targetAnimFrame = 28.0f;
                hero->jumpLandAnimFrame = 14.0f;
                hero->jumpHeightTarget = 0.2f;
                hero->jumpHeightStart = 0.1f;
                hero->jumpRampFrames = FastScaleRoundInt(0xA);

                if (hero->waterDepth < 1.25f) {
                    hero->takeoffFrame = FastScaleRoundInt(0xF);
                    hero->jumpHeightStart = 1.95f;
                    hero->jumpHeightTarget = 1.98f;
                    hero->jumpHeight = 1.95f;
                }

                else {
                    Hero_ToHeroRelative(&hero->velocity, &hero->velocity, 0.0f);
                    hero->velocityKeysActive = 1;
                    hero->velocityKeysStartFrame = FastScaleRoundInt(2);
                    hero->velocityKeysEndFrame = FastScaleRoundInt(0x23) + hero->velocityKeysStartFrame;
                    hero->keyedMoveTargetFrame = 0.0f;
                    hero->unk3DC = 18.0f;
                    hero->keyedAnimTargetFrame = FastScaleRoundInt(0x28);
                    hero->velocityKeys = HeroWaterJumpKeys;
                }

                {
                    HeroState *hero = &Hero;

                    hero->itemSelectBlocked = 1;
                }
            }

            else if (hero->state == HERO_STATE_RUN_JUMP) {
                hero->jumpHeight = 1.0f;
                hero->takeoffFrame = FastScaleRoundInt(5);
                hero->airCapsuleBottom = 0.6f;
                hero->apexAnimFrame = 18.0f;
                hero->targetAnimFrame = 29.0f;
                hero->jumpLandAnimFrame = 11.0f;
                hero->jumpHeightTarget = 2.7f;
                hero->jumpHeightStart = 1.0f;
                hero->jumpRampFrames = FastScaleRoundInt(0xF);
                hero->airStickSpeed = frameTime * 5.7f;
                hero->canUseItemInJump = 1;
                hero->canChainHighJump = 1;
                hero->canDoubleJump = 1;
            }

            else if (hero->state == HERO_STATE_HELI_PACK_FWD_JUMP) {
                hero->jumpHeight = 1.9f;
                hero->takeoffFrame = FastScaleRoundInt(5);
                hero->airCapsuleBottom = 0.6f;
                hero->apexAnimFrame = 18.0f;
                hero->targetAnimFrame = 29.0f;
                hero->jumpLandAnimFrame = 10.0f;
                hero->jumpHeightTarget = 1.95f;
                hero->jumpHeightStart = 1.9f;
                hero->jumpRampFrames = FastScaleRoundInt(0xE);
                hero->canChainHighJump = 1;
                hero->jumpGravity = frameTimeSq * 11.0f;
                hero->jumpMaxFrames = FastScaleRoundInt(0x78);
                hero->fallDelayFrames = FastScaleRoundInt(0x5A);
                hero->packGlideDelay = FastScaleRoundInt(0x46);
            }

            else if (hero->state == HERO_STATE_THRUSTER_PACK_FORWARD_JUMP) {
                MotionBlur *trail = &hero->trail;

                hero->jumpHeight = 1.5f;
                hero->takeoffFrame = FastScaleRoundInt(5);
                hero->airCapsuleBottom = 0.8f;
                hero->apexAnimFrame = 18.0f;
                hero->targetAnimFrame = 30.0f;
                hero->jumpLandAnimFrame = 11.0f;
                hero->jumpHeightTarget = 1.55f;
                hero->jumpHeightStart = 1.5f;
                hero->jumpRampFrames = FastScaleRoundInt(1);
                hero->jumpHeight = 0.4f;
                hero->jumpHeightStart = 0.4f;
                hero->jumpHeightTarget = 0.9f;
                CreateMotionBlur(hero->moby, trail);
                AddMotionBlurElem(trail, 0x28, 2);
                AddMotionBlurElem(trail, 0x14, 4);
                AddMotionBlurElem(trail, 0xA, 6);
                hero->canChainHighJump = 1;
                hero->longJumpSpeed = frameTime * 11.5f;

                if (1.4f < hero->groundDist)
                    hero->longJumpSpeed = frameTime * 5.7f;

                hero->jumpGravity = frameTimeSq * 8.5f;
                hero->airSpeedStepUp = frameTimeSq * 44.0f;
                hero->jumpDecel = frameTimeSq * 50.0f;
            }

            else if (hero->state == HERO_STATE_LEDGE_JUMP) {
                hero->jumpHeight = 2.0f;
                hero->takeoffFrame = FastScaleRoundInt(0xA);
                hero->airCapsuleBottom = 0.85f;
                hero->apexAnimFrame = 20.0f;
                hero->targetAnimFrame = 29.0f;
                hero->jumpLandAnimFrame = 19.0f;
                hero->jumpHeightTarget = 2.05f;
                hero->jumpHeightStart = 2.0f;
                hero->jumpRampFrames = FastScaleRoundInt(1);
                hero->jumpAnimRetimeScale = 1.0f;
                hero->jumpGravity = frameTimeSq * 25.0f;
                hero->ledgeJumpSpeed = 0.0f;
                hero->itemSelectBlocked = 1;
                hero->canChainHighJump = 1;
            }

            else if (hero->state == HERO_STATE_WALL_JUMP) {
                hero->jumpHeight = 3.3f;
                hero->takeoffFrame = FastScaleRoundInt(9);
                hero->airCapsuleBottom = 0.6f;
                hero->apexAnimFrame = 12.0f;
                hero->targetAnimFrame = 20.0f;
                hero->jumpLandAnimFrame = 10.0f;
                hero->jumpHeightTarget = 3.35f;
                hero->jumpHeightStart = 3.3f;
                hero->jumpRampFrames = FastScaleRoundInt(0xC);
                hero->fallDelayFrames = FastScaleRoundInt(0x50);
                hero->jumpGravity = frameTimeSq * 29.0f;
                CopyVec4Inline(&hero->wallJumpNormal, &hero->wallHitNormal);
                hero->wallJumped = 1;
                hero->itemSelectBlocked = 1;
                hero->canUseItemInJump = 1;
            }

            else if (hero->state == HERO_STATE_ROCKET_JUMP) {
                MotionBlur *trail = &hero->trail;

                hero->jumpHeight = 0.1f;
                hero->takeoffFrame = FastScaleRoundInt(9);
                hero->airCapsuleBottom = 0.6f;
                hero->apexAnimFrame = 26.0f;
                hero->targetAnimFrame = 38.0f;
                hero->jumpLandAnimFrame = 18.0f;
                hero->jumpHeightTarget = 0.2f;
                hero->jumpHeightStart = 0.1f;
                hero->jumpRampFrames = FastScaleRoundInt(0xE);
                hero->fallStartDistance = 4.5f;
                hero->jumpMaxFrames = FastScaleRoundInt(0x78);
                hero->airStickSpeed = frameTime * 1.9f;
                CreateMotionBlur(hero->moby, trail);
                AddMotionBlurElem(trail, 0x28, 3);
                AddMotionBlurElem(trail, 0x14, 5);
                hero->velocityKeysActive = 1;
                hero->velocityKeysStartFrame = FastScaleRoundInt(9);
                hero->velocityKeysEndFrame = FastScaleRoundInt(0x23) + hero->velocityKeysStartFrame;
                hero->unk3DC = 26.0f;
                hero->keyedMoveTargetFrame = 0.0f;
                hero->keyedAnimTargetFrame = FastScaleRoundInt(0x2D);
                hero->velocityKeys = HeroTrailJumpKeys;
                hero->canChainHighJump = 1;
            }

            else if (hero->state == HERO_STATE_HELI_JUMP) {
                hero->jumpHeight = 1.9f;
                hero->takeoffFrame = FastScaleRoundInt(9);
                hero->airCapsuleBottom = 0.6f;
                hero->apexAnimFrame = 50.0f;
                hero->targetAnimFrame = 64.0f;
                hero->jumpLandAnimFrame = 28.0f;
                hero->jumpHeightTarget = 1.95f;
                hero->jumpHeightStart = 1.9f;
                hero->jumpRampFrames = FastScaleRoundInt(5);
                hero->fallStartDistance = 4.5f;
                hero->jumpMaxFrames = FastScaleRoundInt(0x82);
                hero->airStickSpeed = frameTime * 3.3f;
                hero->packGlideDelay = FastScaleRoundInt(0x55);
                hero->noLedge = FastScaleRoundInt(0x46);
                hero->velocityKeysActive = 1;

                if (videoModePal != 0)
                    hero->velocityKeysStartFrame = FastScaleRoundInt(0x22);

                else
                    hero->velocityKeysStartFrame = FastScaleRoundInt(0x23);

                {
                    HeroState *hero = &Hero;

                    hero->velocityKeysEndFrame = FastScaleRoundInt(0x24) + hero->velocityKeysStartFrame;
                    hero->keyedMoveTargetFrame = 29.0f;
                    hero->unk3DC = 50.0f;
                    hero->keyedAnimTargetFrame = FastScaleRoundInt(0x56);
                    hero->velocityKeys = HeroPackJumpVelocityKeys;
                    hero->canChainHighJump = 1;
                }
            }

            else if (hero->state == HERO_STATE_DOUBLE_JUMP) {
                float jumpHeightBase = 0.7f;

                if (hero->groundDist < 2.0f)
                    jumpHeightBase = (2.5f - hero->groundDist) * 0.5f + 0.7f;

                hero->airCapsuleBottom = 0.6f;
                hero->apexAnimFrame = 32.0f;
                hero->targetAnimFrame = 43.0f;
                hero->jumpLandAnimFrame = 19.0f;
                hero->jumpHeightTarget = jumpHeightBase + 0.05f;
                hero->jumpHeight = jumpHeightBase;
                hero->jumpHeightStart = jumpHeightBase;
                hero->takeoffFrame = -1;
                hero->jumpRampFrames = FastScaleRoundInt(0xE);
                hero->jumpAnimRetimeScale = 1.0f;
                hero->airStickSpeed = frameTime * 3.5f;
                hero->packGlideDelay = FastScaleRoundInt(0x1E);
            }

            else if (hero->state == HERO_STATE_FLIP_JUMP) {
                hero->jumpHeight = 3.2f;
                hero->takeoffFrame = FastScaleRoundInt(5);
                hero->airCapsuleBottom = 0.6f;
                hero->apexAnimFrame = 18.0f;
                hero->targetAnimFrame = 31.0f;
                hero->jumpLandAnimFrame = 24.0f;
                hero->jumpHeightTarget = 3.25f;
                hero->jumpHeightStart = 3.2f;
                hero->jumpRampFrames = FastScaleRoundInt(0xE);
                hero->fallStartDistance = 4.5f;
                hero->fallDelayFrames = FastScaleRoundInt(0x32);
                hero->jumpAnimRetimeScale = 1.0f;
                hero->takeoffYaw = Hero_GetRotationHistory(FastScaleRoundInt(0xA));
                hero->jumpStickDirection = Hero_GetSnapJumpDir();
                hero->highJumpDriftYaw = hero->idealRotZ;

                if (frameTime * 1.5f < hero->flatSpeed)
                    hero->airTargetSpeed = hero->flatSpeed;

                else
                    hero->airTargetSpeed = 0.0f;

                {
                    HeroState *hero = &Hero;

                    hero->highJumpDriftSpeed = 0;
                    hero->canUseItemInJump = 1;
                    hero->canChainHighJump = 1;
                }
            }
        }

        {
            HeroState *hero = &Hero;

            if (hero->fallStartDistance == 0.0f)
                hero->fallStartDistance = hero->jumpHeight * 1.5f;

            if (animMode) {
                int32_t currentState = hero->state;

                if (currentState == HERO_STATE_JUMP)
                    Hero_TransAnim(HERO_ANIM_JUMP, 0, (float)FastScaleRoundInt(5));

                else if (currentState == HERO_STATE_WATER_JUMP)
                    Hero_TransAnim(HERO_ANIM_WATER_EXIT_JUMP, 1, -1.0f);

                else if (currentState == HERO_STATE_RUN_JUMP) {
                    int32_t animation = 8;
                    int32_t frameIndex = FastFloatToInt(hero->animFrame);

                    if (Hero_GetAnim(moby->updateId) == HERO_ANIM_RUN)
                        animation = HeroRunJumpAnims[frameIndex];

                    Hero_TransAnim(animation, 0, (float)FastScaleRoundInt(5));
                }

                else if (currentState == HERO_STATE_HELI_PACK_FWD_JUMP)
                    Hero_TransAnim(HERO_ANIM_LONG_JUMP_HELI, 0, (float)FastScaleRoundInt(5));

                else if (currentState == HERO_STATE_THRUSTER_PACK_FORWARD_JUMP) {
                    if (hero->prevStateType == HERO_STATE_TYPE_JUMP || (hero->prevState == HERO_STATE_CROUCH && FastScaleRoundInt(7) > hero->stateTimer)) {
                        Hero_TransAnim(HERO_ANIM_THRUSTER_PACK_FORWARD, 0, (float)FastScaleRoundInt(8));
                        hero->takeoffFrame += FastScaleRoundInt(3);
                    }

                    else
                        Hero_TransAnim(HERO_ANIM_THRUSTER_PACK_FORWARD, 0, (float)FastScaleRoundInt(5));
                }

                else if (currentState == HERO_STATE_LEDGE_JUMP)
                    Hero_TransAnim(HERO_ANIM_LEDGE_PULL_UP, 0, (float)FastScaleRoundInt(4));

                else if (currentState == HERO_STATE_WALL_JUMP)
                    Hero_TransAnim(HERO_ANIM_WALL_JUMP, 2, (float)FastScaleRoundInt(7));

                else if (currentState == HERO_STATE_ROCKET_JUMP)
                    Hero_TransAnim(HERO_ANIM_GROUND_POUND, 0, (float)FastScaleRoundInt(5));

                else if (currentState == HERO_STATE_DOUBLE_JUMP) {
                    Hero_TransAnim(HERO_ANIM_DOUBLE_JUMP, 3, (float)FastScaleRoundInt(7));
                    hero->animSpeed = transStepScale * 0.8f;
                }

                else if (currentState == HERO_STATE_HELI_JUMP)
                    Hero_TransAnim(HERO_ANIM_HIGH_JUMP_HELI, 0, (float)FastScaleRoundInt(5));

                else if (currentState == HERO_STATE_FLIP_JUMP) {
                    int32_t animation;

                    if (hero->jumpStickDirection == 2)
                        hero->jumpStickDirection = 0;

                    animation = hero->jumpStickDirection + 0x1C;

                    if (optMirrorAnim != 0) {
                        if (animation == 0x1C)
                            animation = 0x1D;

                        else if (animation == 0x1D)
                            animation = 0x1C;
                    }

                    {
                        HeroState *hero = &Hero;

                        if (hero->prevStateType == HERO_STATE_TYPE_JUMP) {
                            Hero_TransAnim(animation, 1, (float)FastScaleRoundInt(4));
                            hero->takeoffFrame = FastScaleRoundInt(1);
                        }

                        else
                            Hero_TransAnim(animation, 0, (float)FastScaleRoundInt(5));
                    }
                }
            }
        }

        break;
    }

    case HERO_STATE_COMBO_ATTACK:
    case HERO_STATE_JUMP_ATTACK:
    case HERO_STATE_THROW_ATTACK:
    case HERO_STATE_WALLOPER_ATTACK:
    case HERO_STATE_THROWING_ITEM:

    case HERO_STATE_CLANK_ATTACK: {
        HeroState *hero = &Hero;

        hero->stateType = HERO_STATE_TYPE_ATTACK;
        hero->speedScale = 1.0f;
        hero->requestedCamType = 0;
        hero->headingLocked = 0;
        hero->meleeTarget = 0;
        hero->meleeHit = 0;

        switch (hero->state) {
        case HERO_STATE_JUMP_ATTACK: {
            UsageStat *stats = ActionUsageStats;
            HeroState *hero;

            if (stats[USAGE_HYPER_STRIKE].count <= 0xFFFE)
                stats[USAGE_HYPER_STRIKE].count = stats[USAGE_HYPER_STRIKE].count + 1;

            if (FastScaleRoundInt(TotalPlayTime) / 600 > stats[USAGE_HYPER_STRIKE].latestTimeBucket)
                stats[USAGE_HYPER_STRIKE].latestTimeBucket = FastScaleRoundInt(TotalPlayTime) / 600;

            stats[USAGE_HYPER_STRIKE].levelMask = stats[USAGE_HYPER_STRIKE].levelMask | (1 << Level) | USAGE_STAT_USED;
            hero = &Hero;
            hero->requestedCamType = 0x50;
            hero->attackRecord = 4;
            hero->savedItem[0] = 0;
            Hero_UpdateAutoTargetAim(8.0f, 1.0471976f, -1.0f);
            hero->slamDescending = 0.0f;
            hero->items[0].timer = 0xA;

            if (animMode) {
                MobyInstance *gadget;
                int32_t blendFrames = FastScaleRoundInt(0xB);

                if (hero->prevState == HERO_STATE_FLIP_JUMP && FastScaleRoundInt(0x2A) > hero->prevStateTimer)
                    blendFrames = FastScaleRoundInt(0x11);

                Hero_TransAnim(HERO_ANIM_HYPERSTRIKE, 4, (float)blendFrames);
                gadget = Hero_HandGadgetID(0);

                if (Hero_isMobyWrench(gadget))
                    MB_transAnim(gadget, 0xA, 4, blendFrames + 2);
            }

            break;
        }

        case HERO_STATE_THROW_ATTACK: {
            UsageStat *stats = ActionUsageStats;
            UsageStat *itemUsage;
            HeroState *hero;

            if (stats[USAGE_WRENCH_THROW].count <= 0xFFFE)
                stats[USAGE_WRENCH_THROW].count = stats[USAGE_WRENCH_THROW].count + 1;

            if (FastScaleRoundInt(TotalPlayTime) / 600 > stats[USAGE_WRENCH_THROW].latestTimeBucket)
                stats[USAGE_WRENCH_THROW].latestTimeBucket = FastScaleRoundInt(TotalPlayTime) / 600;

            stats[USAGE_WRENCH_THROW].levelMask = stats[USAGE_WRENCH_THROW].levelMask | (1 << Level) | USAGE_STAT_USED;
            itemUsage = UsageStats;

            if (itemUsage[TOTAL_GADGETS].count <= 0xFFFE)
                itemUsage[TOTAL_GADGETS].count = itemUsage[TOTAL_GADGETS].count + 1;

            if (FastScaleRoundInt(TotalPlayTime) / 600 > itemUsage[TOTAL_GADGETS].latestTimeBucket)
                itemUsage[TOTAL_GADGETS].latestTimeBucket = FastScaleRoundInt(TotalPlayTime) / 600;

            itemUsage[TOTAL_GADGETS].levelMask = itemUsage[TOTAL_GADGETS].levelMask | (1 << Level) | USAGE_STAT_USED;
            hero = &Hero;
            hero->attackRecord = 3;
            hero->savedItem[0] = 0;
            Hero_UpdateAutoTargetAim(14.0f, 0.5235988f, -1.0f);
            hero->crouchSwingToggle = hero->crouchSwingToggle == 0;

            if (animMode) {
                int32_t blendFrames = FastScaleRoundInt(0xA);

                if (hero->moby->animationId == HERO_ANIM_WRENCH_THROW)
                    blendFrames = FastScaleRoundInt(3);

                if (hero->prevState == HERO_STATE_LOOK)
                    blendFrames = FastScaleRoundInt(0x11);

                Hero_TransAnim(HERO_ANIM_WRENCH_THROW, 0, (float)blendFrames);
                Hero_SetNextAnimFrame(6, 0x15);
            }

            break;
        }

        case HERO_STATE_WALLOPER_ATTACK: {
            HeroState *hero = &Hero;

            if (hero->items[0].moby == 0)
                break;

            if (animMode) {
                Hero_TransAnim(HERO_ANIM_WALLOPER_PUNCH, 4, -1.0f);
                MB_transAnim(hero->items[0].moby, 3, 4, -1);
            }

            Hero_UpdateAutoTargetAim(11.0f, 0.87266463f, -1.0f);
            break;
        }

        case HERO_STATE_COMBO_ATTACK: {
            UsageStat *stats = UsageStats;
            HeroState *hero;
            HeroAttackRow *attack;
            int32_t comboKind;

            if (stats[GADGET_WRENCH].count <= 0xFFFE)
                stats[GADGET_WRENCH].count = stats[GADGET_WRENCH].count + 1;

            if (FastScaleRoundInt(TotalPlayTime) / 600 > stats[GADGET_WRENCH].latestTimeBucket)
                stats[GADGET_WRENCH].latestTimeBucket = FastScaleRoundInt(TotalPlayTime) / 600;

            hero = &Hero;
            stats[GADGET_WRENCH].levelMask = stats[GADGET_WRENCH].levelMask | (1 << Level) | USAGE_STAT_USED;
            attack = &HeroAttackTable[hero->attackRecord];
            hero->savedItem[0] = 0;
            comboKind = 0;

            if (hero->prevStateType == HERO_STATE_TYPE_ATTACK && attack->comboEnds == 0 && hero->animFrame < (float)attack->chainBeforeFrame)
                comboKind = (attack->kind + 1) % 3;

            {
                HeroState *hero = &Hero;

                hero->attackRecord = comboKind;
            }

            Hero_UpdateAutoTargetAim(5.0f, 0.7853982f, 0.7853982f);

            if (animMode) {
                MobyInstance *gadget;
                int32_t animOffset = 0;
                int32_t blendFrames;

                if (comboKind == 0)
                    blendFrames = FastScaleRoundInt(5);

                else if (comboKind == 1) {
                    animOffset = 2;
                    blendFrames = FastScaleRoundInt(7);
                }

                else {
                    animOffset = 4;
                    blendFrames = FastScaleRoundInt(7);
                }

                {
                    HeroState *hero = &Hero;

                    if (hero->headingLocked != 0 && comboKind < 2)
                        blendFrames += FastFloatToInt(FastDiffRots( hero->attackTargetYaw, hero->rotation.z) * 1.5f);
                }

                animOffset = animOffset / 2;
                Hero_TransAnim(comboKind + HERO_ANIM_WRENCH_SWING_RIGHT, animOffset, (float)blendFrames);
                gadget = Hero_HandGadgetID(0);

                if (Hero_isMobyWrench(gadget))
                    MB_transAnim(gadget, comboKind + 3, animOffset, blendFrames);
            }

            break;
        }

        case HERO_STATE_THROWING_ITEM: {
            HeroState *hero;

            if (animMode)
                Hero_TransAnim(HERO_ANIM_THROW, 7, (float)FastScaleRoundInt(9));

            hero = &Hero;

            if (hero->items[0].itemId == GADGET_BOMB_GLOVE && hero->throwTarget != 0) {
                hero->headingLocked = 1;
                hero->attackTargetYaw = FastArcTan(hero->throwTarget->pos.x - hero->position.x, hero->throwTarget->pos.y - hero->position.y);
            }

            break;
        }
        }

        break;
    }

    case HERO_STATE_UNK_BONK: {
        HeroState *hero = &Hero;

        hero->stateType = HERO_STATE_TYPE_BOUNCE;
        hero->requestedCamType = 0;
        hero->storedNeutralSpeed = frameTime * 9.0f;

        if (animMode) {
            MobyInstance *gadget;
            HeroAttackRow *attack = &HeroAttackTable[hero->attackRecord];
            int32_t comboKind = attack->kind;
            int32_t blendFrames;

            if (attack->comboEnds == 1)
                comboKind = 2;

            blendFrames = FastScaleRoundInt(5);
            Hero_TransAnim(comboKind + HERO_ANIM_BONK_0, 5, (float)blendFrames);
            gadget = Hero_HandGadgetID(0);

            if (Hero_isMobyWrench(gadget))
                MB_transAnim(gadget, comboKind + 7, 5, blendFrames);
        }

        break;
    }

    case HERO_STATE_JUMP_BOUNCE: {
        HeroState *hero = &Hero;

        hero->stateType = HERO_STATE_TYPE_BOUNCE;
        hero->requestedCamType = 0;
        hero->pushbackYaw = FastAddRots(hero->rotation.z, 3.1415927f);
        hero->storedNeutralSpeed = frameTime * 9.0f;

        if (animMode)
            Hero_TransAnim(HERO_ANIM_BONK_2, 5, (float)FastScaleRoundInt(8));

        break;
    }

    case HERO_STATE_GET_HIT: {
        HeroState *hero = &Hero;

        COLL_DAM_OUT *damage;

        hero->stateType = HERO_STATE_TYPE_HURT;
        hero->requestedCamType = 0;
        Hero_ScaleMotion(0.5f);
        hero->screenFlashRed = FastScaleRoundInt(0x2D);
        CopyVec4Inline(&hero->velocity, &hero->resolvedVelocity);
        ClampVec3Magnitude(&hero->velocity, frameTime * 7.0f);
        damage = _MB_damage(hero->moby, 1, 0);

        if (damage != 0)
            TakeDamage(FastFloatToInt(damage->damageHp));

        else
            TakeDamage(1);

        {
            HeroState *hero = &Hero;

            hero->postHitInvinc = FastScaleRoundInt(0x4D);

            if (animMode) {
                Hero_TransAnim(HERO_ANIM_HIT, 3, -3.0f);
                hero->moby->animationBlend = HeroAnimBlendCurves[hero->animBlendCurve][(hero->animBlendStep)++];
            }
        }

        break;
    }

    case HERO_STATE_HOLOGUISE_STANDING: {
        HeroState *hero = &Hero;

        hero->stateType = HERO_STATE_TYPE_IDLE;
        hero->requestedCamType = 0;

        if (animMode)
            Hero_TransAnim(HERO_ANIM_IDLE, 0, (float)FastScaleRoundInt(0xE));

        break;
    }

    case HERO_STATE_HOLOGUISE_WAVE: {
        HeroState *hero = &Hero;

        hero->stateType = HERO_STATE_TYPE_IDLE;
        hero->requestedCamType = 0;

        if (animMode) {
            Hero_TransAnim(HERO_ANIM_RUN, 0, (float)FastScaleRoundInt(7));
            Hero_SetNextAnimFrame(0xE, 0x22);
        }

        break;
    }

    case HERO_STATE_HOLOGUISE_SLIP: {
        HeroState *hero = &Hero;

        hero->stateType = HERO_STATE_TYPE_FALL;
        hero->requestedCamType = 0;
        CopyVec4Inline(&hero->velocity, &hero->resolvedVelocity);

        if (animMode)
            Hero_TransAnim(HERO_ANIM_SKID_LEFT, 0, (float)FastScaleRoundInt(0xC));

        break;
    }

    case HERO_STATE_HOLOGUISE_FALLING: {
        HeroState *hero = &Hero;

        hero->stateType = HERO_STATE_TYPE_FALL;
        hero->requestedCamType = 0;
        hero->fallStateGravity = frameTimeSq * 24.0f;
        hero->sticklessDecel = frameTimeSq * 7.0f;
        CopyVec4Inline(&hero->velocity, &hero->resolvedVelocity);

        if (animMode)
            Hero_TransAnim(HERO_ANIM_SKID_LEFT, 0, (float)FastScaleRoundInt(7));

        break;
    }

    case HERO_STATE_HOLOGUISE_WALKING: {
        HeroState *hero = &Hero;

        hero->stateType = HERO_STATE_TYPE_RUN;
        hero->requestedCamType = 0;

        {
            float planarSpeed = FastVec3Length(&hero->resolvedVelocity.x);

            hero->storedNeutralSpeed = planarSpeed;

            if (frameTime * 1.5f < planarSpeed)
                hero->storedNeutralSpeed = frameTime * 1.5f;

            hero->moveAlongStick = 0;

            if (animMode)
                Hero_TransAnim(HERO_ANIM_LOOK_RIGHT, 0, (float)FastScaleRoundInt(8));
        }

        break;
    }

    case HERO_STATE_HOLOGUISE_DYING: {
        HeroState *hero = &Hero;

        hero->stateType = HERO_STATE_TYPE_DYING;
        hero->requestedCamType = 0;
        CopyVec4Inline(&hero->externalMomentum, &hero->resolvedVelocity);

        if (animMode)
            Hero_TransAnim(HERO_ANIM_WALK, 0, (float)FastScaleRoundInt(0xC));

        break;
    }

    case HERO_STATE_HOLOGUISE_DAMAGE: {
        HeroState *hero = &Hero;

        hero->stateType = HERO_STATE_TYPE_HURT;
        hero->requestedCamType = 0;
        Hero_ScaleMotion(0.5f);
        CopyVec4Inline(&hero->velocity, &hero->resolvedVelocity);
        ClampVec3Magnitude(&hero->velocity, frameTime * 5.0f);
        TakeDamage(1);
        hero->postHitInvinc = FastScaleRoundInt(0x4D);

        if (animMode) {
            Hero_TransAnim(HERO_ANIM_LOOK_LEFT, 3, -3.0f);
            hero->moby->animationBlend = HeroAnimBlendCurves[hero->animBlendCurve][(hero->animBlendStep)++];
        }

        break;
    }

    case HERO_STATE_GRINDRAIL_DAMAGE: {
        HeroState *hero = &Hero;

        hero->stateType = HERO_STATE_TYPE_GRIND;
        hero->requestedCamType = 0;

        if (hero->railOffFrames == 0)
            TakeDamage(1);

        hero->postHitInvinc = FastScaleRoundInt(0x4D);
        hero->grindRecoverySpeed = frameTime * 2.5f;

        if (frameTime * 2.5f < hero->grindBaseSpeed)
            hero->grindBaseSpeed = frameTime * 2.5f;

        hero->grindSpeedBoost = 0;
        FastVecZero(&hero->velocity);
        FastVecZero(&hero->displacement);
        hero->velocity.z = frameTime * 10.0f;

        if (animMode)
            Hero_TransAnim(HERO_ANIM_HIT, 2, -3.0f);

        break;
    }

    case HERO_STATE_VISIBOMB: {
        HeroState *hero = &Hero;

        hero->stateType = HERO_STATE_TYPE_BUSY;
        hero->itemUseLocked = 1;
        hero->requestedCamType = 0;
        Hero_TransAnim(Hero_GetIdleAnim(0), 0, (float)FastScaleRoundInt(0xA));
        break;
    }

    case HERO_STATE_WEAPON_FIRST_PERSON_VIEW: {
        HeroState *hero = &Hero;

        hero->requestedCamType = 0x51;
        hero->stateType = HERO_STATE_TYPE_IDLE;

        if (Hero_GetAnim(hero->moby->animationId) != Hero_GetIdleAnim(1))
            Hero_TransAnim(Hero_GetIdleAnim(1), 0, (float)FastScaleRoundInt(5));

        break;
    }

    case HERO_STATE_ACTIVATE_SONIC_SUMMONER_MOUSE: {
        HeroState *hero = &Hero;

        hero->stateType = HERO_STATE_TYPE_BUSY;
        hero->requestedCamType = 0;
        Hero_TransAnim(Hero_GetIdleAnim(0), 0, (float)FastScaleRoundInt(0xA));
        break;
    }

    case HERO_STATE_CUT_SCENE: {
        HeroState *hero = &Hero;

        hero->stateType = HERO_STATE_TYPE_BUSY;
        hero->itemUseLocked = 1;
        hero->requestedCamType = 0;
        Hero_PlayBackpackIdle();
        Hero_TransAnim(Hero_GetIdleAnim(0), 0, (float)FastScaleRoundInt(0xA));
        break;
    }

    case HERO_STATE_IDLE_ANIMATION_LONG_BLEND_ENTRY: {
        HeroState *hero = &Hero;

        hero->stateType = HERO_STATE_TYPE_ITEM_RELEASE_WAIT;
        hero->requestedCamType = 0;
        Hero_TransAnim(Hero_GetIdleAnim(0), 0, (float)FastScaleRoundInt(0xA));
        break;
    }

    case HERO_STATE_TURRET_PLANE_UI: {
        HeroState *hero = &Hero;

        hero->stateType = HERO_STATE_TYPE_BUSY;
        hero->requestedCamType = 0;
        hero->itemSelectBlocked = 1;
        hero->tiltDisabled = 1;
        hero->itemUseLocked = 1;

        if (animMode)
            Hero_TransAnim(Hero_GetIdleAnim(0), 0, -1.0f);

        break;
    }

    case HERO_STATE_CLEAR_VELOCITY: {
        HeroState *hero = &Hero;

        hero->stateType = HERO_STATE_TYPE_BUSY;
        hero->requestedCamType = 0;
        hero->itemSelectBlocked = 1;
        hero->itemUseLocked = 1;
        FastVecZero(&hero->velocity);

        if (animMode)
            Hero_TransAnim(HERO_ANIM_FALL, 0, -1.0f);

        break;
    }

    case HERO_STATE_BOLT_CRANK: {
        HeroState *hero = &Hero;
        MobyInstance *gadget;
        int32_t blendFrames;

        hero->stateType = HERO_STATE_TYPE_BUSY;
        hero->itemSelectBlocked = 1;
        hero->tiltDisabled = 1;
        blendFrames = FastScaleRoundInt(8);
        Hero_TransAnim(HERO_ANIM_PUSH_SIDEWAYS, 2, (float)blendFrames);
        gadget = hero->items[0].moby;

        if (Hero_isMobyWrench(gadget))
            MB_transAnim(gadget, 0xB, 2, blendFrames + FastScaleRoundInt(5));

        break;
    }

    case HERO_STATE_NPC:

    case HERO_STATE_CUSTOM_UI: {
        HeroState *hero = &Hero;

        hero->stateType = HERO_STATE_TYPE_NPC;
        hero->itemUseLocked = 1;
        Hero_PlayBackpackIdle();

        if (animMode)
            Hero_TransAnim(Hero_GetIdleAnim(0), 0, -1.0f);

        break;
    }
    }

    if (hadItemSelectBlocked != 0) {
        HeroState *hero = &Hero;

        if (hero->itemSelectBlocked == 0)
            hero->restoreItem[0] = 1;
    }

    {
        HeroState *hero = &Hero;

        if (hero->onMagnerail == 0 && hero->items[1].itemId == GADGET_MAGNE_BOOTS && hero->savedItem[1] != 0)
            hero->restoreItem[1] = 1;
    }

    {
        HeroState *hero = &Hero;

        if (hero->stateType != HERO_STATE_TYPE_GRIND && hero->items[1].itemId == GADGET_GRIND_BOOTS && hero->savedItem[1] != 0)
            hero->restoreItem[1] = 1;
    }

    if (Hero_IsInSpecialMovementState() == 0) {
        HeroState *hero = &Hero;

        if (hero->items[1].itemId == 0 && hero->savedItem[1] != 0)
            hero->restoreItem[1] = 1;
    }

    {
        HeroState *hero = &Hero;

        if (hero->stateType == HERO_STATE_TYPE_DYING) {
            Hero_PlayBackpackIdle();
            hero->itemUseLocked = 1;
        }

        if (hero->stateType != hero->prevStateType)
            Hero_KillLoopingSounds();

        hero->stateTimer = 0;
        hero->stepFrames = 0;

        if (hero->stateType != hero->prevStateType)
            hero->controlModeTimer = 0;

        hero->animSeqFrames = 0;
    }

    return 1;
}

void Hero_TransitionToDefault(void)
{
    switch (Hero.type) {
    case HERO_TYPE_RATCHET:
        Hero_InitBodyState(HERO_STATE_IDLE, 1);
        break;
    case HERO_TYPE_HOLOGUISE:
        Hero_InitBodyState(HERO_STATE_HOLOGUISE_STANDING, 1);
        break;
    }
}

int32_t Hero_IdleCycleFiringTransition(void)
{
    if ((Hero.state == HERO_STATE_WALK || Hero.state == HERO_STATE_SKID || Hero.state == HERO_STATE_IDLE) && Hero.itemAnimActive) {
        if (Hero.weaponReadyTimer < FastScaleRoundInt(6) && Hero.padMagnitude < 0.7f && !Hero.heldItemAnimations) {
            Hero_PlayBackpackIdle();
            Hero.armLayerFade = 2;
            Hero_InitBodyState(HERO_STATE_THROWING_ITEM, 1);
            return 1;
        }
    }
    return 0;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hero1", Hero_UnderwaterTransitions);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hero1", Hero_SwimSurfTransition);

void Hero_SurfBob(void)
{
    if (Hero.stateTimer > FastScaleRoundInt(10) || Hero.swimBobOffset < 0.0f || Hero.prevStateType == HERO_STATE_TYPE_SWIM || Hero.prev2StateType == HERO_STATE_TYPE_SWIM) {
        if (Hero.state == HERO_STATE_SWIMSURF) {
            AccelDelt(Hero.swimBobOffset, 0.0f, Hero.drownSinkSpeed, transStepScaleSq * 0.03f, transStepScaleSq * 0.3f, frameTime * 1.5f);
            Hero.swimBobVelocity = 0.0f;
        }

        else {
            Hero.swimBobVelocity -= transStepScaleSq * 0.005f * Hero.swimBobOffset + transStepScale * 0.045f * Hero.swimBobVelocity;
            if (FastAbsF(Hero.swimBobOffset) < 0.001f && Hero.swimBobVelocity < 0.0001f)
                Hero.swimBobVelocity = 0.0f;
        }
    }

    Hero.swimBobOffset += Hero.swimBobVelocity;
    if (Hero.state == HERO_STATE_SWIMSURF && 0.0f < Hero.swimBobOffset) {
        if (0.0f < Hero.swimBobVelocity)
            Hero.swimBobVelocity = 0.0f;

        Delt(Hero.swimBobOffset, 0.0f, frameTime * 0.7f);
    }

    if (Hero.state != HERO_STATE_ICEWATER_FREEZE) {
        float targetHeight = Hero.waterHeight;
        if (Hero.stateType == HERO_STATE_TYPE_UNK_22)
            targetHeight = Hero.alternateWaterHeight;

        AccelDelt(Hero.swimWaterLevel, targetHeight, Hero.swimWaterLevelVelocity, transStepScaleSq * 0.027f, transStepScaleSq * 0.3f, 0.0f);
    }

    Hero.position.z = Hero.swimWaterLevel + -0.12f + Hero.swimBobOffset;
}


void Hero_ThrowWrench(void);
void Spawn_Moby11_Vendor(int32_t arg);

struct HeldGadgetVars {
    uint8_t pad_0[0xC];
    int32_t voice;
};

int32_t Hero_GadgetTransitions(void)
{
    int32_t wrenchPressAge;
    int32_t itemAnimPressAge;
    int32_t itemStatePressAge;
    int32_t savedStateTimer;
    uint32_t buttons;
    int32_t frames;
    int32_t window;
    MobyInstance *moby;
    HeroAttackRow *row;
    HeldGadgetVars *equippedGadgetVars;

    if (Hero.itemUseLocked != 0 && (Hero.items[0].itemId != GADGET_WRENCH || Hero.onMagnerail != 1))
        return 0;
    if (Hero.type != HERO_TYPE_RATCHET)
        return 0;
    if (Hero.items[0].moby == 0)
        return 0;
    if (Hero.items[0].state != 2)
        return 0;
    savedStateTimer = Hero.stateTimer;
    buttons = Hero.items[0].buttonMask;

    switch (Hero.items[0].itemId) {
    case GADGET_WRENCH:
        if ((uint32_t)Hero.stateType < 2 || (Hero.stateType == HERO_STATE_TYPE_JUMP && Hero.dustHoverState != 0)) {
            if (Hero.onSlipGround == 0 && PadRingBitsOn(buttons, FastScaleRoundInt(7), &wrenchPressAge) != 0) {
                moby = Hero.items[0].moby;

                if (moby != 0 && Hero_isMobyWrench(moby) != 0 && moby->state == 0) {
                    if ((padState.bits & (PAD_R2 | PAD_R1)) != 0 || ((Hero.state == HERO_STATE_LOOK || Hero.state == HERO_STATE_WEAPON_FIRST_PERSON_VIEW) && FastScaleRoundInt(0x14) < Hero.stateTimer)) {
                        if ((Hero.state == HERO_STATE_LOOK || Hero.state == HERO_STATE_WEAPON_FIRST_PERSON_VIEW) && FastScaleRoundInt(0x14) < Hero.stateTimer)
                            Hero_ThrowWrench();

                        else
                            Hero_InitBodyState(HERO_STATE_THROW_ATTACK, 1);
                    }

                    else if (Hero.onMagnerail == 1)
                        Hero_InitBodyState(HERO_STATE_MAGNE_ATTACK, 1);

                    else
                        Hero_InitBodyState(HERO_STATE_COMBO_ATTACK, 1);
                }
            }
        }

        else if ((Hero.state == HERO_STATE_JUMP || Hero.state == HERO_STATE_RUN_JUMP || Hero.state == HERO_STATE_LAND || Hero.state == HERO_STATE_FALL || (Hero.state == HERO_STATE_DOUBLE_JUMP && Hero.animFrame > 32.0f) || (Hero.state == HERO_STATE_FLIP_JUMP && (Hero.jumpStickDirection != 3 && Hero.animFrame > 18.0f) || (Hero.state == HERO_STATE_FLIP_JUMP && Hero.jumpStickDirection == 3 && Hero.animFrame > 20.0f)) || Hero.state == HERO_STATE_SWING_FALL || Hero.state == HERO_STATE_WALL_JUMP) && FastScaleRoundInt(10) < Hero.stateTimer) {
            window = FastScaleRoundInt(10);

            if (Hero.state == HERO_STATE_FLIP_JUMP || Hero.state == HERO_STATE_DOUBLE_JUMP)
                window = FastScaleRoundInt(0x12);
            if (PadRingBitsOn(buttons, window, 0) != 0) {
                if ((Hero.pastJumpApex == 0 ? Hero.groundDist > 0.1f : Hero.groundDist > 0.57f) || (Hero.state == HERO_STATE_LAND && Hero.groundDist > 0.57f))
                    Hero_InitBodyState(HERO_STATE_JUMP_ATTACK, 1);

                else if (Hero.onSlipGround == 0)
                    Hero_InitBodyState(HERO_STATE_COMBO_ATTACK, 1);
            }
        }

        else if (Hero.stateType == HERO_STATE_TYPE_ATTACK) {
            row = &HeroAttackTable[Hero.attackRecord];

            if (Hero.state == HERO_STATE_THROW_ATTACK && FastScaleRoundInt(0x1e) < Hero.stateTimer && Hero.animChanging == 0 && (float)row->followUpFrame <= Hero.animFrame && (padState.bits & (PAD_R2 | PAD_R1)) != 0 && PadRingBitsOn(buttons, FastScaleRoundInt(0xf), 0) != 0)
                Hero_InitBodyState(HERO_STATE_THROW_ATTACK, 1);

            else if (Hero.animChanging == 0 && (float)row->followUpFrame <= Hero.animFrame) {
                frames = (FastFloatToInt(Hero.animFrame) - row->baseFrame) * 2;

                if (frames < 1)
                    frames = 1;
                if (FastScaleRoundInt(0xf) < frames)
                    frames = FastScaleRoundInt(0xf);
                if (Hero.onSlipGround == 0 && PadRingBitsOn(buttons, frames, 0) != 0) {
                    if ((padState.bits & (PAD_R2 | PAD_R1)) != 0)
                        Hero_InitBodyState(HERO_STATE_THROW_ATTACK, 1);

                    else if (Hero.onMagnerail == 1)
                        Hero_InitBodyState(HERO_STATE_MAGNE_ATTACK, 1);

                    else
                        Hero_InitBodyState(HERO_STATE_COMBO_ATTACK, 1);
                }
            }
        }

        break;
    case GADGET_HOLO_GUISE:
        if (Hero.type == HERO_TYPE_RATCHET && Hero_CanSwitchGadget() != 0 && PadRingBitsOn(buttons, FastScaleRoundInt(7), 0) != 0 && EquippedItems[0] == GADGET_HOLO_GUISE && (int16_t)Hero.items[0].moby->oClass == 0x1e3 && Hero.vehicleToggleTimer == 0) {
            Hero_PlaySound(0x18, 0);
            Hero.vehicleToggleTimer = 0x12;
            Hero.scalePulseStep = 1;
        }

        break;
    case GADGET_PDA:
        if ((uint32_t)Hero.stateType < 3 || Hero.stateType == HERO_STATE_TYPE_JUMP || Hero.stateType == HERO_STATE_TYPE_LAND) {
            if (PadRingBitsOn(buttons, FastScaleRoundInt(8), 0) != 0)
                Spawn_Moby11_Vendor(0);
        }

        break;
    case GADGET_BOLT_GUN:
        if (Hero.stateType == HERO_STATE_TYPE_IDLE || Hero.stateType == HERO_STATE_TYPE_RUN || Hero.stateType == HERO_STATE_TYPE_CROUCH || Hero.stateType == HERO_STATE_TYPE_FALL || Hero.stateType == HERO_STATE_TYPE_JUMP || Hero.stateType == HERO_STATE_TYPE_LAND || Hero.stateType == HERO_STATE_TYPE_GRIND || Hero.state == HERO_STATE_WEAPON_FIRST_PERSON_VIEW) {
            if (Hero.items[0].moby != 0) {
                equippedGadgetVars = (HeldGadgetVars *)Hero.items[0].moby->pVar;

                if ((((padState.bits & buttons) != 0 && FastScaleRoundInt(5) < Hero.items[0].readyFrames) || (padState.bitsOn & buttons) != 0) && Hero_GetWeaponAmmo(-1) != 0) {
                    if (Hero.itemAnimActive == 0)
                        Hero_PlayFiringAnim();
                }

                else if ((padState.bits & buttons) != 0 && Hero_GetWeaponAmmo(-1) == 0 && sound_IsHandlePlaying(Hero.items[0].moby, equippedGadgetVars->voice) == 0)
                    equippedGadgetVars->voice = sound_PlayMobySound(0, 0, Hero.items[0].moby);
            }
        }

        break;
    case GADGET_BOMB_GLOVE:
    case GADGET_MINE_GLOVE:
    case GADGET_GLOVE_OF_DOOM:
    case GADGET_DEFENSE_DROIDS:
    case GADGET_INFLATO_RATCHET:
        if ((Hero.stateType == HERO_STATE_TYPE_IDLE && Hero.state != HERO_STATE_WEAPON_FIRST_PERSON_VIEW) || Hero.stateType == HERO_STATE_TYPE_RUN || Hero.stateType == HERO_STATE_TYPE_CROUCH || Hero.stateType == HERO_STATE_TYPE_LAND || Hero.stateType == HERO_STATE_TYPE_GRIND || (Hero.stateType == HERO_STATE_TYPE_JUMP && Hero.canUseItemInJump != 0) || (Hero.state == HERO_STATE_THROWING_ITEM && Hero.animFrame > 25.0f)) {
            if (Hero.itemAnimActive == 0) {
                int32_t hold;
                window = FastScaleRoundInt(7);
                hold = Hero.items[0].readyFrames;

                if (hold < window)
                    window = hold;
                if (PadRingBitsOn(buttons, window, &itemAnimPressAge) != 0 || ((padState.bits & PAD_CIRCLE) != 0 && FastScaleRoundInt(8) < hold && hold < FastScaleRoundInt(0x11))) {
                    if (Hero_GetWeaponAmmo(-1) != 0) {
                        if (Hero.stateType == HERO_STATE_TYPE_CROUCH || Hero.stateType == HERO_STATE_TYPE_IDLE || Hero.state == HERO_STATE_SKID || (Hero.stateType == HERO_STATE_TYPE_RUN && Hero.padMagnitude < 0.7f))
                            Hero_InitBodyState(HERO_STATE_THROWING_ITEM, 1);

                        else
                            Hero_PlayFiringAnim();
                    }

                    else if (Hero.items[0].moby != 0)
                        sound_PlayMobySound(0, 0, Hero.items[0].moby);
                }
            }
        }

        break;
    case GADGET_WALLOPER:
        if (Hero.stateType == HERO_STATE_TYPE_IDLE || Hero.stateType == HERO_STATE_TYPE_RUN || (Hero.stateType == HERO_STATE_TYPE_JUMP && Hero.dustHoverState != 0)) {
            if (Hero.state != HERO_STATE_LOOK) {
                int32_t limit = FastScaleRoundInt(10);
                int32_t hold = Hero.items[0].readyFrames;
                if (PadRingBitsOn(buttons, hold < limit ? hold : limit, &itemStatePressAge) != 0 && Hero.items[0].moby != 0) {
                    Hero_InitBodyState(HERO_STATE_WALLOPER_ATTACK, 1);

                    if (Hero.items[0].moby != 0)
                        sound_PlayMobySound(0, 0, Hero.items[0].moby);
                }
            }
        }

        break;
    case GADGET_MORPHA_RAY:
        if (Hero.items[0].moby != 0 && (padState.bitsOn & buttons) != 0)
            Hero_PlayFiringAnim();
        break;
    }

    if (Hero.stateTimer == savedStateTimer) {
        if (Hero_GetGadgetMoby(3) == GADGET_ROCKET_PACK && Hero.state != HERO_STATE_ROCKET_HOVER && (Hero.onMagnerail == 0 || UnlockableItems[GADGET_MAGNE_BOOTS] == 0) && Hero.hasClank == 0) {
            FastDecTimer(HeroR1DoubleTapTimer);

            if (HeroR1DoubleTapTimer != 0 && ((uint32_t)Hero.stateType < 2 || Hero.stateType == HERO_STATE_TYPE_CROUCH || ((Hero.stateType == HERO_STATE_TYPE_FALL || Hero.stateType == HERO_STATE_TYPE_JUMP) && Hero.framesGroundedCnt != 0)) && (padState.bits & PAD_R1) != 0 && (padState.bitsOn & PAD_R1) != 0)
                Hero_InitBodyState(HERO_STATE_ROCKET_HOVER, 1);
            if ((padState.bitsOn & PAD_R1) != 0 && Hero.state != HERO_STATE_ROCKET_HOVER)
                HeroR1DoubleTapTimer = FastScaleRoundInt(0x1e);
        }

        else if (Hero.state != HERO_STATE_COMBO_ATTACK && Hero.state != HERO_STATE_ROCKET_HOVER && Hero.state != HERO_STATE_THROW_ATTACK && Hero.state != HERO_STATE_GET_HIT)
            Hero.hoverLatch = 0;
    }

    return Hero.stateTimer < savedStateTimer;
}

int32_t Hero_JumpCheckHeld(int32_t frames, int32_t requireFlip)
{
    int32_t frame;
    if (PadRingBitsOn(PAD_CROSS, frames, &frame)) {
        int32_t hold = Hero_GetJumpHoldTime();
        if ((padState.bits & (PAD_R1 | PAD_R2)) && hold > 0 && PadRingCoincidentBitsOn(PAD_CROSS, PAD_DPAD | PAD_STICK_FLICK, frames + hold, hold)) {
            Hero_InitBodyState(HERO_STATE_FLIP_JUMP, 1);
            return 1;
        }
        if (!requireFlip) {
            Hero_InitBodyState(HERO_STATE_JUMP, 1);
            return 1;
        }
    }
    return 0;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hero1", Hero_UpdateWalkAnim);

void Hero_CleanupAttachedMobys(void)
{
    if (Hero.fidgetPropMoby) {
        DeleteMoby(Hero.fidgetPropMoby);
        Hero.fidgetPropMoby = 0;
    }
    if (Hero.items[3].moby)
        Hero.items[3].moby->modeBits &= ~0x41;
    if (Hero.items[3].moby2)
        Hero.items[3].moby2->modeBits &= ~0x41;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hero1", Hero_GetSpecialIdle);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hero1", func_00242194);

void Hero_JumpLandTransitions(void)
{
    HeroState *hero, *runHero, *idleHero;
    int32_t blendFrames;
    hero = &Hero;
    hero->requestedCamType = 0;
    Hero_GetIdealThrustFromPad(1.0f, 0);
    if (padState.bits & (PAD_R2 | PAD_R1)) {
        Hero_InitBodyState(HERO_STATE_CROUCH, 0);
        Hero_TransAnim(HERO_ANIM_CROUCH, 2, -2.0f);
        Hero_SetNextAnimFrame(HERO_ANIM_WALK, 18);
        return;
    }
    runHero = &Hero;
    if (0.3f < runHero->padMagnitude && runHero->moveLockTimer == 0) {
        if (runHero->onIceGround != 0 || runHero->wading != 0) {
            Hero_InitBodyState(HERO_STATE_WALK, 1);
            return;
        }
        if (Hero_InitBodyState(HERO_STATE_WALK, 0)) {
            runHero->subState = 1;
            blendFrames = FastScaleRoundInt(8);
            if (FastScaleRoundInt(5) < runHero->dustHoverState)
                blendFrames = FastScaleRoundInt(14);
            Hero_TransAnim(HERO_ANIM_RUN, HeroSlideAnimFrames[1], (float)blendFrames);
            runHero->runStartBlending = 1;
        }
        return;
    }
    idleHero = &Hero;
    if ((frameTime * 3.0f < idleHero->forwardSpeed && FastScaleRoundInt(3) < idleHero->dustHoverState) || idleHero->state == HERO_STATE_THRUSTER_PACK_FORWARD_JUMP) {
        if (Hero_InitBodyState(HERO_STATE_SKID, 0)) {
            Hero_TransAnim(HERO_ANIM_SKID_RIGHT, 0, -1.0f);
            ClampVec3Magnitude(&Hero.externalMomentum, frameTime * 5.0f);
        }
        return;
    }
    if (FastScaleRoundInt(12) < idleHero->dustHoverState || (idleHero->animFlags & MOBY_ANIMATION_ENDED)) {
        if (Hero_InitBodyState(HERO_STATE_IDLE, 0)) {
            if (Hero_GetIdleAnim(0) == HERO_ANIM_LOW_HEALTH_IDLE) {
                blendFrames = Hero_GetIdleAnim(0);
                Hero_TransAnim(blendFrames, 0, (float)FastScaleRoundInt(15));
            }

            else if (idleHero->animFlags & MOBY_ANIMATION_ENDED)
                Hero_TransAnim(Hero_GetIdleAnim(0), 0, -2.0f);
        }
    }
}


INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hero1", Hero_CrouchJumpTransitions);

int32_t Hero_ProbeCollAlongVelocity(void)
{
    HeroState *hero = &Hero;
    Vec4 lineStart, lineEnd;
    float heightDelta;

    if (hero->flatSpeed < hero->collRadius / (float)FastScaleRoundInt(20))
        return 0;

    if (0.52359879f < FastDiffRots(FastArcTan(hero->displacement.x, hero->displacement.y), hero->rotation.z))
        return 0;

    CopyVec4Inline(&lineStart, &hero->position);
    lineStart.x += FastAngleSinF(hero->rotation.z) * hero->collRadius * 0.75f;
    lineStart.y += FastAngleCosF(hero->rotation.z) * hero->collRadius * 0.75f;
    CopyVec4Inline(&lineEnd, &lineStart);
    lineStart.z += 0.47f;
    lineEnd.z -= 1.0f;

    if (CollLine(&lineStart, &lineEnd, 2, hero->moby, 0)) {
        heightDelta = MemSlots.collisionPoint.z - hero->position.z;
        if (heightDelta < 0.37f && -1.0f < heightDelta)
            return 1;
    }

    return 0;
}

int32_t Hero_CheckGadgetReady(void)
{
    HeroState *hero = &Hero;

    if (!hero->itemAnimActive || !hero->weaponUp || hero->weaponLowered)
        return 0;

    int32_t gadgetId = Hero_GetGadgetMoby(0);
    if (gadgetId != hero->itemAnimItemId) {
        Hero_PlayBackpackIdle();
        return 0;
    }

    int32_t animation = Gadgets[gadgetId].animation;
    if (!Hero_InitBodyState(0, 0))
        return 0;

    Hero_TransAnim(animation, 0, (float)FastScaleRoundInt(11));

    if (hero->heldItemAnimLayer[0])
        hero->armLayerFade = 1;

    hero->itemHoldAnim = animation;
    return 1;
}


extern float transStepScaleSq;
extern int32_t QuickSwapDefaultItem;
extern int32_t ItemSelectorDisabled;
extern float HeroYawReference[];
extern HeroIdleFidget HeroIdleFidgets[5];
extern GadgetModelEntry Gadgets[37];
extern HeroJumpSpeedTweaks HeroJumpSpeeds;

int32_t Hero_HandleDamage(int32_t damageMode);
int32_t Hero_GadgetTransitions(void);
int32_t Hero_SwimSurfTransition(void);
int32_t Hero_UnderwaterTransitions(void);
int32_t Hero_IdleCycleFiringTransition(void);
int32_t Hero_GetGadgetMoby(int32_t slot);
int32_t Hero_GetSpecialIdle(int32_t *index);
float FastScaleBySpeed(float value);
void Hero_PlayBackpackIdleAnim(void);
int32_t Hero_JumpCheckHeld(int32_t a, int32_t b);
void Hero_CleanupAttachedMobys(void);
int32_t Hero_CheckLedgeAhead(Vec4 *position, float *yaw);
void Hero_PlayFootStep(int32_t groundType, int32_t whichFoot, int32_t playSound);
void Hero_GetIdealThrustForWalk(void);
void Hero_JumpLandTransitions(void);
void Hero_TransitionToDefault(void);
float Hero_PredictLand(float a, float b, float c);
void Hero_GetAnimFrameBlend(float a, float b, float c, float d);
int32_t Hero_CrouchJumpTransitions(void);
void Hero_SetNextAnimBlend(int32_t frames);
int32_t Hero_ProbeCollAlongVelocity(void);
void Hero_UpdateWalkAnim(void);
void sound_KillChannel(int32_t channel);
void HandleHeroDeath(void);
float Hero_RelativeZComponent(Vec4 *vector);
void Hero_SetTiltWobbleParams(float a, float b, int16_t c, uint8_t d, uint8_t e, uint8_t f);
float Hero_GetJumpPeak(Vec4 *position, Vec4 *velocity, int32_t *steps, float step);
void Hero_HandleGadgetSwitching(int32_t item);
float FastVec3DistLen(Vec4 *from, Vec4 *to);
float FastVec3Length(Vec4 *vector);
float FastAngleSinF(float angle);
float FastAngleCosF(float angle);
int32_t PadRingBitsOn(int32_t bits, int32_t frames, int32_t *frame);
int32_t PadRingCoincidentBitsOn(int32_t firstBits, int32_t secondBits, int32_t frames, int32_t window);
float PadRingAng(int32_t frames);
float MB_randRange(float low, float high);
int32_t MB_randRangeInt(int32_t low, int32_t high);


void Hero_Transitions(void)
{
    MobyInstance *moby;
    int32_t previousStateType;
    int32_t previousSubState;
    int32_t previousAnimation;

    Vec4 ledgeProbePosition __attribute__((aligned(16)));
    Vec4 shimmyEntryProbe __attribute__((aligned(16)));
    int32_t fidgetIndex;
    float ledgeHoldProbeYaw;
    float shimmyYawPositive;
    float shimmyYawNegative;
    float shimmyYawContinue;
    int32_t predictedSteps;
    int32_t jumpPressAge;

    moby = Hero.moby;
    previousStateType = Hero.stateType;
    previousSubState = Hero.subState;
    previousAnimation = moby->animationId;

    if (Hero_HandleDamage(1) == 0) {
        if (Hero.health <= 0 && Hero.stateType != HERO_STATE_TYPE_DYING && (Hero.state == HERO_STATE_IDLE || Hero.state == HERO_STATE_WALK))
            Hero_InitBodyState(HERO_STATE_DEATH, 1);

        else if (Hero_GadgetTransitions() == 0 && Hero_SwimSurfTransition() == 0 && Hero_UnderwaterTransitions() == 0 && Hero_IdleCycleFiringTransition() == 0) {
            if ((padState.bitsOn & PAD_TRIANGLE) || (padState.hudBitsOn & PAD_TRIANGLE)) {
                if (Hero.items[0].switchLock != 2 && ItemSelectorDisabled == 0 && (Hero.itemUseLocked == 0 || Hero.type == HERO_TYPE_CLANK || Hero.allowQuickSelect != 0) && (Hero.itemSelectBlocked == 0 || Hero.type == HERO_TYPE_CLANK || Hero.allowQuickSelect != 0) && (Hero.type == HERO_TYPE_RATCHET || Hero.type == HERO_TYPE_HOLOGUISE)) {
                    int32_t hudHandle;

                    if (Hero.quickSwapTapWindow != 0)
                        Hero.itemSelectorTimer = FastScaleRoundInt(0x1B);

                    else
                        Hero.itemSelectorTimer = FastScaleRoundInt(0xF);

                    RegisterHUDCallback(3, 0, QuickSelectHud_Init, UpdateQuickSelect, (HudFunction)Draw_QuickSelectHud, 0, 0);
                    hudHandle = Hero_RegisterHealthHud();
                    Hud_SetEntryMinValueById(hudHandle, FastScaleRoundInt(0xB4));
                    hudHandle = RegisterHUDCallback(2, 0x754E, Hud_DrawTexQuadUV_Fixed, BoltHud_Update, Draw_BoltCountUI, &HeroBolts, 0x98967F);
                    Hud_SetEntryMinValueById(hudHandle, FastScaleRoundInt(0xB4));
                }
            }

            FastDecTimer(Hero.quickSwapTapTimer);
            FastDecTimer(Hero.quickSwapTapWindow);

            if (padState.bitsOn & PAD_TRIANGLE)
                Hero.quickSwapTapTimer = FastScaleRoundInt(0x14);

            if ((Hero.quickSwapTapTimer != 0 || Hero.quickSwapTapWindow != 0) && (padState.digitalBitsOff & PAD_TRIANGLE)) {
                if (Hero.quickSwapTapWindow == 0)
                    Hero.quickSwapTapWindow = FastScaleRoundInt(0x14);

                else {
                    int32_t quickSwapItem = QuickSwapDefaultItem;
                    int32_t quickSwapTarget = quickSwapItem;
                    int32_t currentItemId = Hero.items[0].itemId;

                    if (currentItemId == GADGET_WRENCH)
                        quickSwapTarget = EquippedItems[0];

                    if (quickSwapTarget != 0 && currentItemId != quickSwapItem) {
                        if (ActionUsageStats[31].count < 0xFFFF)
                            ActionUsageStats[31].count++;

                        if (FastScaleRoundInt(TotalPlayTime) / 600 > ActionUsageStats[31].latestTimeBucket)
                            ActionUsageStats[31].latestTimeBucket = FastScaleRoundInt(TotalPlayTime) / 600;

                        ActionUsageStats[31].levelMask = ActionUsageStats[31].levelMask | (1 << Level) | 0x80000000;
                        Hero.pendingItem[0] = quickSwapTarget;
                        Hero.quickSwapTapTimer = 0;
                        Hero.quickSwapTapWindow = 0;
                    }
                }
            }

            if (HeroDeathHeight > Hero.position.z && Hero.groundDist > 2.0f && Hero.type != HERO_TYPE_GIANT_CLANK && Hero.state != HERO_STATE_DEATH_FALL)
                Hero_InitBodyState(HERO_STATE_DEATH_FALL, 1);

            else {
                switch (Hero.state) {
                case HERO_STATE_IDLE:
                    if (padState.bits & (PAD_L2 | PAD_L1)) {
                        Hero_InitBodyState(HERO_STATE_LOOK, 1);
                        break;
                    }

                    Hero_ClearNextAnim();

                    if (Hero.hoverLatch != 0) {
                        if (Hero.onMagnerail == 0 || UnlockableItems[GADGET_MAGNE_BOOTS] == 0) {
                            Hero_InitBodyState(HERO_STATE_ROCKET_HOVER, 1);
                            break;
                        }
                    }

                    {
                        int32_t canFidget;
                        MobyInstance *backpackMoby;
                        int32_t currentIdleAnimation;

                        canFidget = 1;

                        if (Hero_GetGadgetMoby(0) == GADGET_METAL_DETECTOR) {
                            if (Hero.moby->animationId != Hero_GetIdleAnim(0))
                                Hero_TransAnim(Hero_GetIdleAnim(0), 0, -2.0f);

                            canFidget = 0;
                        }

                        if (Hero.items[3].state == 2) {
                            backpackMoby = Hero.items[3].moby;

                            if (backpackMoby != 0 && (backpackMoby->animationFlags & 2) && backpackMoby->animationId != 1)
                                MB_transAnim(backpackMoby, 1, 0, FastScaleRoundInt(7));

                            backpackMoby = Hero.items[3].moby2;

                            if (backpackMoby != 0 && (backpackMoby->animationFlags & 2) && backpackMoby->animationId != 1)
                                MB_transAnim(backpackMoby, 1, 0, FastScaleRoundInt(7));
                        }

                        if (0.61086524f < HeroTweaks[3].rot.z || HeroTweaks[3].rot.y > 0.43633232f) {
                            backpackMoby = Hero.items[3].moby;

                            if (backpackMoby != 0 && backpackMoby->animationId != 1)
                                MB_transAnim(backpackMoby, 1, 0, FastScaleRoundInt(0xC));

                            backpackMoby = Hero.items[3].moby2;

                            if (backpackMoby != 0 && backpackMoby->animationId != 1)
                                MB_transAnim(backpackMoby, 1, 0, FastScaleRoundInt(0xC));
                        }

                        currentIdleAnimation = Hero_GetAnim(moby->animationId);

                        if (currentIdleAnimation == Hero_GetIdleAnim(0) && canFidget) {
                            if (Hero_GetSpecialIdle(&fidgetIndex)) {
                                HeroIdleFidget *fidget;

                                Hero.fidgetIndex = fidgetIndex;
                                fidget = &HeroIdleFidgets[fidgetIndex];
                                Hero.fidgetCooldown = FastScaleRoundInt(0x78);
                                fidget->durationFrames = FastScaleBySpeed(fidget->duration) * 60.0f;

                                if (fidget->useSpecialState != 0)
                                    Hero_InitBodyState(HERO_STATE_FIDGET, 1);

                                else
                                    Hero_TransAnim(fidget->animation, 0, FastScaleRoundInt(0xC));
                            }
                        }

                        else if (Hero.animFlags & 2) {
                            int32_t keepHoldAnimation = 0;

                            if (Hero.itemAnimActive != 0 && Hero.weaponUp != 0) {
                                if (Hero.moby->animationId == Hero.itemHoldAnim || Hero.heldItemAnimLayer[0] != 0)
                                    keepHoldAnimation = 1;
                            }

                            if (!keepHoldAnimation) {
                                Hero.itemAnimActive = 0;

                                if (Hero_GetIdleAnim(0) == 0x54)
                                    Hero_TransAnim(Hero_GetIdleAnim(0), 0, FastScaleRoundInt(0x12));

                                else
                                    Hero_TransAnim(Hero_GetIdleAnim(0), 0, -2.0f);
                            }
                        }
                    }

                    if (FastScaleRoundInt(0xA) < Hero.stateTimer) {
                        if (Hero.items[3].moby2 != 0 && Hero.items[3].moby2->animationId == 1) {
                            if (FastDecTimer(Hero.slot3AnimTimer)) {
                                if (0.55850536f > HeroTweaks[3].rot.z && HeroTweaks[3].rot.y < 0.34906584f && Hero.items[3].state == 2) {
                                    Hero.slot3AnimTimer = MB_randRangeInt( FastScaleRoundInt(0x6E), FastScaleRoundInt(0x10E));
                                    Hero_PlayBackpackIdleAnim();
                                }
                            }
                        }
                    }

                    if (Hero.itemAnimActive != 0 && Hero.animChanging == 0 && Hero.weaponUp != 0 && Hero.weaponLowered == 0) {
                        int32_t gadgetItem = Hero_GetGadgetMoby(0);

                        if (gadgetItem != Hero.itemAnimItemId)
                            Hero_PlayBackpackIdle();

                        else {
                            int32_t gadgetAnimation = Gadgets[gadgetItem].animation;

                            if (Hero.moby->animationId != gadgetAnimation) {
                                if (Hero.heldItemAnimLayer[0] != 0)
                                    Hero.armLayerFade = 1;

                                Hero.itemHoldAnim = gadgetAnimation;
                                Hero_TransAnim(Hero.itemHoldAnim, 0, FastScaleRoundInt(0xB));
                            }
                        }
                    }

                    Hero_GetIdealThrustFromPad(1.0f, 0);

                    if (Hero.onSlipGround != 0 && Hero.framesOffGround == 0) {
                        Hero_InitBodyState(HERO_STATE_SLOPESLIDE, 1);
                        break;
                    }

                    if (Hero.framesNotGrounded > FastScaleRoundInt(4)) {
                        if (Hero.groundDist > 0.4f) {
                            if (Hero.prevState != HERO_STATE_LAND) {
                                Hero_InitBodyState(HERO_STATE_FALL, 1);
                                break;
                            }

                            if (FastScaleRoundInt(0xF) > Hero.stateTimer)
                                break;

                            Hero_InitBodyState(HERO_STATE_FALL, 1);
                            break;
                        }
                    }

                    if (Hero.moveLockTimer != 0)
                        break;

                    {
                        int32_t holdAllowed = 1;

                        if (Hero.prevState == HERO_STATE_LOOK || Hero.prevState == HERO_STATE_WEAPON_FIRST_PERSON_VIEW) {
                            if (FastScaleRoundInt(5) > Hero.stateTimer)
                                holdAllowed = 0;
                        }

                        if (holdAllowed) {
                            if (Hero.onMagnerail != 1) {
                                int32_t jumpBufferFrames = FastScaleRoundInt(7);

                                if (Hero.jumpBufferLockout != 0)
                                    jumpBufferFrames = 1;

                                if (Hero_JumpCheckHeld(jumpBufferFrames, 0))
                                    break;
                            }
                        }
                    }

                    if (Hero.onMagnerail == 1) {
                        if (PadRingBitsOn(PAD_CROSS, FastScaleRoundInt(7), 0)) {
                            Hero_InitBodyState(HERO_STATE_MAGNE_JUMP, 1);
                            break;
                        }
                    }

                    if ((padState.bits & (PAD_R2 | PAD_R1)) && Hero.framesGroundedCnt != 0) {
                        if (Hero.moby->animationId != 0x1A || !(Hero.animFrame < 108.0f)) {
                            Hero_InitBodyState(HERO_STATE_CROUCH, 1);
                            break;
                        }
                    }

                    {
                        int32_t walkAllowed = 1;

                        if (Hero.prevState == HERO_STATE_LOOK || Hero.prevState == HERO_STATE_WEAPON_FIRST_PERSON_VIEW) {
                            if (FastScaleRoundInt(0x18) > Hero.stateTimer && Hero.onMagnerail == 0) {
                                Hero_GetIdealThrustFromPad(1.0f, 0);

                                if (FastDiffRots( Hero.idealRotZ, HeroYawReference[0]) > 1.2217305f)
                                    walkAllowed = 0;
                            }
                        }

                        if (walkAllowed && 0.22f < Hero.padMagnitude) {
                            if (Level == LEVEL_HOVEN) {
                                int32_t groundSound = Hero.groundSoundClass;

                                Hero_PlayFootStep(groundSound, 0, 0);
                                Hero_PlayFootStep(groundSound, 1, 0);
                            }

                            Hero_InitBodyState(HERO_STATE_WALK, 1);
                        }
                    }

                    break;

                case HERO_STATE_FIDGET:
                    if (padState.bits & (PAD_L2 | PAD_L1)) {
                        Hero_InitBodyState(HERO_STATE_LOOK, 1);
                        break;
                    }

                    if (Hero.framesNotGrounded != 0) {
                        Hero_InitBodyState(HERO_STATE_FIDGET_ALT, 1);
                        break;
                    }

                    if (padState.bits & PAD_CROSS) {
                        Hero_InitBodyState(HERO_STATE_FIDGET_ALT, 1);
                        break;
                    }

                    if (padState.bits & (PAD_R2 | PAD_R1)) {
                        Hero_InitBodyState(HERO_STATE_FIDGET_ALT, 1);
                        break;
                    }

                    Hero_GetIdealThrustForWalk();

                    if (Hero.idealSpeed > 0.0f) {
                        Hero_InitBodyState(HERO_STATE_FIDGET_ALT, 1);
                        break;
                    }

                    if (Hero.animFlags & 2) {
                        Hero_CleanupAttachedMobys();
                        Hero_InitBodyState(HERO_STATE_IDLE, 1);
                    }

                    break;

                case HERO_STATE_FIDGET_ALT:
                    if (FastScaleRoundInt(8) < Hero.stateTimer) {
                        Hero_CleanupAttachedMobys();

                        if (Hero.framesNotGrounded != 0) {
                            Hero_InitBodyState(HERO_STATE_FALL, 1);
                            break;
                        }

                        if (Hero_JumpCheckHeld(FastScaleRoundInt(7), 0))
                            break;

                        if (padState.bits & (PAD_R2 | PAD_R1)) {
                            Hero_InitBodyState(HERO_STATE_CROUCH, 1);
                            break;
                        }

                        Hero_GetIdealThrustForWalk();

                        if (Hero.idealSpeed > 0.0f) {
                            Hero_InitBodyState(HERO_STATE_WALK, 1);
                            break;
                        }

                        Hero_InitBodyState(HERO_STATE_IDLE, 1);
                    }

                    break;

                case HERO_STATE_DEATH:
                case HERO_STATE_CLANK_DYING:
                case HERO_STATE_HOLOGUISE_DYING:
                case HERO_STATE_GIANT_CLANK_DYING:
                case HERO_STATE_DROWN:
                case HERO_STATE_ELECTRIC_DEATH:
                case HERO_STATE_ELECTRIC_DEATH_UNDER:
                    if (Hero.animFlags & 2) {
                        HandleHeroDeath();
                        return;
                    }

                    break;

                case HERO_STATE_ICEWATER_FREEZE:
                    if (Hero.stateTimer > FastScaleRoundInt(0xDC)) {
                        HandleHeroDeath();
                        return;
                    }

                    break;

                case HERO_STATE_SWIMUNDER:
                case HERO_STATE_CHARGEUNDER:
                    if (Hero.state == HERO_STATE_SWIMUNDER) {
                        Hero.animSpeed = Hero.storedNeutralSpeed * 15.0f;

                        if (Hero.animSpeed < 0.25f)
                            Hero.animSpeed = 0.25f;

                        if (Hero.animSpeed > 0.75f)
                            Hero.animSpeed = 0.75f;
                    }

                    if (Hero.state == HERO_STATE_SWIMUNDER) {
                        float stillSpeedLimit = frameTime * 2.0f;

                        if (!(padState.bits & (PAD_CROSS | PAD_SQUARE)) && Hero.animFrame > 9.0f && Hero.animFrame < 19.0f && Hero.subState != 1 && Hero.padMagnitude < 0.1f && Hero.storedNeutralSpeed < stillSpeedLimit) {
                            Hero_InitBodyState(HERO_STATE_IDLEUNDER, 1);
                            break;
                        }
                    }

                    if (UnlockableItems[GADGET_HYDRO_PACK] != 0 && (padState.bits & (PAD_R2 | PAD_R1))) {
                        if (Hero.state == HERO_STATE_SWIMUNDER && FastScaleRoundInt(0x14) < Hero.stateTimer) {
                            Hero_InitBodyState(HERO_STATE_CHARGEUNDER, 1);
                            break;
                        }
                    }

                    else if (Hero.state == HERO_STATE_CHARGEUNDER && Hero.padMagnitude > 0.5f) {
                        Hero_InitBodyState(HERO_STATE_SWIMUNDER, 1);
                        break;
                    }

                    if (Hero.state == HERO_STATE_CHARGEUNDER && !(padState.bits & (PAD_CROSS | PAD_SQUARE)) && Hero.subState != 1 && Hero.padMagnitude < 0.7f && !(padState.bits & (PAD_R2 | PAD_R1)))
                        Hero_InitBodyState(HERO_STATE_IDLEUNDER, 1);

                    break;

                case HERO_STATE_IDLEUNDER:
                    if (Hero.animFlags & 2) {
                        if (Hero.moby->animationId != 0x3C)
                            Hero_TransAnim(HERO_ANIM_UNDERWATER_IDLE, 0, FastScaleRoundInt(0xB));
                    }

                    if (0.2f < Hero.padMagnitude || (padState.bits & (PAD_CROSS | PAD_SQUARE)) || (UnlockableItems[GADGET_HYDRO_PACK] != 0 && (padState.bits & (PAD_R2 | PAD_R1)))) {
                        if (UnlockableItems[GADGET_HYDRO_PACK] != 0 && (padState.bits & (PAD_R2 | PAD_R1))) {
                            Hero_InitBodyState(HERO_STATE_CHARGEUNDER, 1);
                            break;
                        }

                        Hero_InitBodyState(HERO_STATE_SWIMUNDER, 1);
                    }

                    break;

                case HERO_STATE_IDLESURF:
                    if (Hero.noWaterJump == 0) {
                        if (PadRingBitsOn(PAD_CROSS, FastScaleRoundInt(8), 0)) {
                            if (FastScaleRoundInt(0xA) < Hero.stateTimer) {
                                Hero_InitBodyState(HERO_STATE_WATER_JUMP, 1);
                                break;
                            }
                        }
                    }

                    Hero.itemSelectBlocked = 1;

                    if (Hero.noWaterDive == 0) {
                        if (PadRingBitsOn(PAD_SQUARE, FastScaleRoundInt(7), 0) || (UnlockableItems[GADGET_HYDRO_PACK] != 0 && PadRingBitsOn(PAD_R2 | PAD_R1, FastScaleRoundInt(7), 0))) {
                            if (UnlockableItems[GADGET_HYDRO_PACK] != 0 && (padState.bits & (PAD_R2 | PAD_R1))) {
                                Hero_InitBodyState(HERO_STATE_CHARGEUNDER, 1);
                                break;
                            }

                            Hero_InitBodyState(HERO_STATE_SWIMUNDER, 1);
                            break;
                        }
                    }

                    if (Hero.wading != 0 && Hero.waterDepth < 0.4f) {
                        if (Hero_InitBodyState(HERO_STATE_IDLE, 0))
                            Hero_TransAnim( Hero_GetIdleAnim(0), 0, FastScaleRoundInt(0x12));
                    }

                    if (0.2f < Hero.padMagnitude) {
                        if (FastScaleRoundInt(0xA) < Hero.stateTimer)
                            Hero_InitBodyState(HERO_STATE_SWIMSURF, 1);
                    }

                    break;

                case HERO_STATE_SWIMSURF:
                    if (Hero.noWaterJump == 0) {
                        if (PadRingBitsOn(PAD_CROSS, FastScaleRoundInt(8), 0)) {
                            Hero_InitBodyState(HERO_STATE_WATER_JUMP, 1);
                            break;
                        }
                    }

                    if (Hero.noWaterDive == 0) {
                        if (PadRingBitsOn(PAD_SQUARE, FastScaleRoundInt(7), 0)) {
                            if (UnlockableItems[GADGET_HYDRO_PACK] != 0 && (padState.bits & (PAD_R2 | PAD_R1))) {
                                Hero_InitBodyState(HERO_STATE_CHARGEUNDER, 1);
                                break;
                            }

                            Hero_InitBodyState(HERO_STATE_SWIMUNDER, 1);
                            break;
                        }
                    }

                    if (Hero.wading != 0 && Hero.waterDepth < 0.7f) {
                        Hero_InitBodyState(HERO_STATE_WADE, 0);
                        Hero_TransAnim(HERO_ANIM_WADE_STRUGGLE, 0, FastScaleRoundInt(0x11));
                        Hero.velocity.z = 0.0f;
                        Hero.displacement.z = 0.0f;
                    }

                    if (0.1f > Hero.padMagnitude && Hero.storedNeutralSpeed == 0.0f && Hero.swimStrokeTimer == 0)
                        Hero_InitBodyState(HERO_STATE_IDLESURF, 1);

                    break;

                case HERO_STATE_GET_HIT_UNDER:
                    if (Hero.health <= 0) {
                        if (Level == LEVEL_QUARTU || Level == LEVEL_VELDIN_ORBIT) {
                            Hero_InitBodyState(HERO_STATE_ELECTRIC_DEATH_UNDER, 1);
                            break;
                        }

                        Hero_InitBodyState(HERO_STATE_DROWN, 1);
                        Hero_TransAnim(HERO_ANIM_DROWNING, 0x28, FastScaleRoundInt(0x12));
                        break;
                    }

                    if (Hero.animFlags & 2) {
                        Hero_InitBodyState(HERO_STATE_IDLEUNDER, 1);
                        break;
                    }

                    if (FastScaleRoundInt(0x32) < Hero.stateTimer)
                        Hero_InitBodyState(HERO_STATE_IDLEUNDER, 0);

                    break;

                case HERO_STATE_GET_HIT_SURF:
                    if (Hero.health <= 0) {
                        Hero_InitBodyState(HERO_STATE_DROWN, 1);
                        Hero_TransAnim(HERO_ANIM_DROWNING, 0x25, FastScaleRoundInt(0x12));
                        break;
                    }

                    if (FastScaleRoundInt(0x32) < Hero.stateTimer)
                        Hero_InitBodyState(HERO_STATE_IDLESURF, 0);

                    break;

                case HERO_STATE_LOOK:
                    if (Hero.type == HERO_TYPE_RATCHET) {
                        if (Hero.weaponUp == 0 || Hero.invisible != 0) {
                            if (padState.bits & (PAD_R2 | PAD_R1)) {
                                if (Hero.moby->animationId != 0xD)
                                    Hero_TransAnim(HERO_ANIM_CROUCH, 0, FastScaleRoundInt(8));
                            }

                            else {
                                int32_t idleAnimation = Hero_GetIdleAnim(1);

                                if (Hero.moby->animationId != idleAnimation)
                                    Hero_TransAnim(idleAnimation, 0, FastScaleRoundInt(8));
                            }
                        }
                    }

                    {
                        MobyInstance *weaponMoby = Hero.items[0].moby;
                        int32_t idleAllowed = 1;

                        if (weaponMoby != 0 && Hero_isMobyWrench(weaponMoby) && weaponMoby->state != 0)
                            idleAllowed = 0;

                        if (padState.bits & (PAD_L2 | PAD_L1))
                            break;

                        if (!idleAllowed)
                            break;
                    }

                    if (Hero.type != HERO_TYPE_RATCHET) {
                        Hero_TransitionToDefault();
                        break;
                    }

                    if (padState.bits & (PAD_R2 | PAD_R1)) {
                        Hero_InitBodyState(HERO_STATE_CROUCH, 1);
                        break;
                    }

                    Hero_InitBodyState(HERO_STATE_IDLE, 0);

                    {
                        int32_t idleAnimation = Hero_GetIdleAnim(1);

                        if (Hero.moby->animationId != idleAnimation)
                            Hero_TransAnim(idleAnimation, 0, FastScaleRoundInt(8));
                    }

                    break;

                case HERO_STATE_ITEM_BUTTON_RELEASE_WAIT:
                    if (padState.bits & Hero.items[0].buttonMask)
                        break;

                    if (Hero.idleReturnDelay != 0)
                        break;

                    Hero_InitBodyState(HERO_STATE_IDLE, 1);
                    break;

                case HERO_STATE_WAIT_FOR_ITEM_RELEASE_THEN_IDLE:
                    if (padState.bits & Hero.items[0].buttonMask)
                        break;

                    if (Hero.idleReturnDelay != 0)
                        break;

                    if (Hero.moby->animationId == 0x36) {
                        Hero_InitBodyState(HERO_STATE_IDLE, 0);
                        break;
                    }

                    Hero_InitBodyState(HERO_STATE_IDLE, 1);
                    break;

                case HERO_STATE_ITEM_BUTTON_HOLD_ANIMATION_WAIT: {
                    int32_t itemButtonMask = Hero.items[0].buttonMask;

                    if (Hero.moby->updateId == 0x2E && Hero.animFrame > 28.0f) {
                        if (padState.bits & itemButtonMask) {
                            Hero_InitBodyState(HERO_STATE_ITEM_BUTTON_RELEASE_WAIT, 1);
                            break;
                        }

                        Hero_InitBodyState(HERO_STATE_IDLE, 1);
                    }
                } break;

                case HERO_STATE_COMBO_ATTACK:
                case HERO_STATE_JUMP_ATTACK:
                case HERO_STATE_THROW_ATTACK:
                    if (Hero.state == HERO_STATE_JUMP_ATTACK) {
                        int32_t slamInterceptFrames = FastFloatToInt(Hero_PredictLand( 60.0f, frameTimeSq * 130.0f, -1.0f));
                        int32_t slamEndFrame = 0x1A;

                        if (Hero.slamDescending == 0.0f)
                            Hero.animSpeed = 0.33f;

                        else if (Hero.slamDescending != 0.0f && Hero.framesNotGrounded != 0 && slamInterceptFrames != 0 && (float)slamEndFrame - Hero.animFrame > 1.0f) {
                            Hero_GetAnimFrameBlend( slamEndFrame, slamInterceptFrames, 0.5f, -1.0f);

                            if (Hero.groundDist < 0.7f && Hero.animSpeed < 0.75f)
                                Hero.animSpeed = 0.75f;
                        }

                        else if (Hero.framesNotGrounded == 0 && Hero.animFrame < (float)slamEndFrame)
                            Hero.animSpeed = 2.0f;

                        else
                            Hero.animSpeed = 1.0f;
                    }

                    {
                        HeroAttackRow *attackRow = &HeroAttackTable[Hero.attackRecord];
                        int32_t comboWindowFrames = (FastFloatToInt(Hero.animFrame) - attackRow->baseFrame) * 2;

                        if ((float)attackRow->interruptFrame < Hero.animFrame && Hero.animChanging == 0 && !(Hero.state == HERO_STATE_THROW_ATTACK && Hero.onMagnerail != 0)) {
                            if (PadRingBitsOn(PAD_CROSS, comboWindowFrames, 0)) {
                                if (padState.bits & (PAD_R2 | PAD_R1)) {
                                    if (Hero_CrouchJumpTransitions())
                                        break;
                                }

                                else if (Hero.noJumps == 0) {
                                    Hero_InitBodyState(HERO_STATE_JUMP, 1);
                                    break;
                                }
                            }
                        }

                        if (Hero.animChanging == 0 && (float)attackRow->endFrame < Hero.animFrame) {
                            Hero_InitBodyState(HERO_STATE_IDLE, 0);
                            break;
                        }
                    }

                    if (Hero.state == HERO_STATE_THROW_ATTACK) {
                        if (Hero.items[0].itemId != GADGET_WRENCH) {
                            Hero_InitBodyState(HERO_STATE_IDLE, 1);
                            break;
                        }

                        if (FastScaleRoundInt(0x64) < Hero.stateTimer && Hero.nextAnimationFrame < 0x1A) {
                            Hero_SetNextAnimBlend(2);
                            Hero.nextAnimationFrame = 0x1A;
                        }
                    }

                    break;

                case HERO_STATE_UNK_BONK:
                case HERO_STATE_JUMP_BOUNCE:
                    if (Hero.animFlags & 2)
                        Hero_InitBodyState(HERO_STATE_IDLE, 1);

                    break;

                case HERO_STATE_WALK:
                case HERO_STATE_ICE_SLIDING:
                case HERO_STATE_WADE:
                case 126:
                    if (Hero.runStartBlending != 0 && (moby->animationBlend > 0.9f || moby->updateId != 0xFF))
                        Hero.runStartBlending = 0;

                    if (Hero.onSlipGround != 0 && Hero.framesOffGround == 0) {
                        Hero_InitBodyState(HERO_STATE_SLOPESLIDE, 1);
                        break;
                    }

                    if (!(Hero.framesNotGrounded < FastScaleRoundInt(5)) && !(Hero.prevStateType == HERO_STATE_TYPE_WATER_SURFACE && Hero.wading != 0) && Hero.groundDist > 1.35f) {
                        if (Hero_ProbeCollAlongVelocity() == 0) {
                            Hero_InitBodyState(HERO_STATE_FALL, 1);
                            break;
                        }
                    }

                    {
                        int32_t jumpBufferFrames = FastScaleRoundInt(9);

                        if (Hero.jumpBufferLockout != 0)
                            jumpBufferFrames = 1;

                        if (PadRingBitsOn(PAD_CROSS, jumpBufferFrames, 0)) {
                            if (!(Hero.framesNotGrounded > FastScaleRoundInt(4)) || Hero.stillFrames != 0) {
                                Hero_GetIdealThrustFromPad(1.0f, 0);

                                if (Hero_JumpCheckHeld(jumpBufferFrames, 1))
                                    break;

                                if (Hero.subState <= 0) {
                                    Hero_InitBodyState(HERO_STATE_JUMP, 1);
                                    break;
                                }

                                if (Hero.idealSpeed > HeroJumpSpeeds.minRunSpeed && FastDiffRots( Hero.idealRotZ, Hero.rotation.z) < 1.0471976f && HeroJumpSpeeds.stepSpeed * frameTime * 0.85f < Hero.flatSpeed) {
                                    Hero_InitBodyState(HERO_STATE_RUN_JUMP, 1);
                                    break;
                                }

                                Hero_InitBodyState(HERO_STATE_JUMP, 1);
                                break;
                            }
                        }
                    }

                    if (Hero.framesNotGrounded != 0)
                        break;

                    if (Hero.onIceGround == 0 || (frameTime * 2.0f > Hero.flatSpeed && Hero.groundSlope < 0.08726646f)) {
                        if (padState.bits & (PAD_L2 | PAD_L1)) {
                            Hero_InitBodyState(HERO_STATE_LOOK, 1);
                            break;
                        }
                    }

                    if (padState.bits & (PAD_R2 | PAD_R1)) {
                        Hero_InitBodyState(HERO_STATE_CROUCH, 1);
                        break;
                    }

                    if (Hero.state == HERO_STATE_WALK) {
                        if (Hero.wading != 0)
                            Hero_InitBodyState(HERO_STATE_WADE, 1);
                    }

                    else if (Hero.state == HERO_STATE_WADE) {
                        if (Hero.wading == 0)
                            Hero_InitBodyState(HERO_STATE_WALK, 1);
                    }

                    if (Hero.stateTimer > FastScaleRoundInt(0xF) || (Hero.prevStateType != HERO_STATE_TYPE_IDLE && Hero.prevStateType != HERO_STATE_TYPE_RUN)) {
                        if ((padState.bitsOn & PAD_STICK_FLICK) && Hero.weaponUp == 0)
                            Hero.sharpTurn = 1;
                    }

                    if (Hero.state == HERO_STATE_WALK) {
                        if (Hero.padMagnitude < 0.17f) {
                            if (frameTime * 2.7f < Hero.speedXY && Hero.weaponUp == 0) {
                                if (Hero.speedXY < frameTime * 4.4f || PadRingAng(4) < 0.8f) {
                                    if (Hero_InitBodyState(HERO_STATE_SKID, 0) == 0)
                                        break;

                                    if (Hero_GetIdleAnim(0) == 0x54)
                                        Hero_TransAnim(Hero_GetIdleAnim(0), 0, FastScaleRoundInt(0x12));

                                    else
                                        Hero_TransAnim(HERO_ANIM_SLIDE, 7, FastScaleRoundInt(9));

                                    break;
                                }

                                Hero_InitBodyState(HERO_STATE_SKID, 1);
                                break;
                            }

                            if (!(Hero.stateTimer > FastScaleRoundInt(0x19)))
                                break;

                            if (Hero_CheckGadgetReady())
                                break;

                            if (Hero_InitBodyState(HERO_STATE_IDLE, 0) == 0)
                                break;

                            if (Hero_GetIdleAnim(0) == 0x54)
                                Hero_TransAnim( Hero_GetIdleAnim(0), 0, FastScaleRoundInt(0x12));

                            else
                                Hero_TransAnim(Hero_GetIdleAnim(0), 0, -1.0f);

                            break;
                        }

                        Hero_UpdateWalkAnim();
                        break;
                    }

                    else if (Hero.state == HERO_STATE_WADE) {
                        if (padState.handsOffStick != 0) {
                            if (FastVec3Length(&Hero.velocity) < frameTime * 3.2f) {
                                if (Hero_InitBodyState(HERO_STATE_IDLE, 0))
                                    Hero_TransAnim(Hero_GetIdleAnim(0), 0, FastScaleRoundInt(0x11));
                            }
                        }

                        Hero.animSpeed = Hero.speedXY * 35.0f;

                        if (Hero.animSpeed < 0.6f)
                            Hero.animSpeed = 0.6f;

                        if (Hero.animSpeed > 1.05f)
                            Hero.animSpeed = 1.05f;
                    }

                    break;

                case HERO_STATE_WALK_TO_POS:
                    if (FastVec3DistLen(&Hero.position, &Hero.targetPose) < 0.2f) {
                        if (frameTime * 2.7f > Hero.speedXY) {
                            if (FastDiffRots( Hero.rotation.z, Hero.targetPose.w) < 0.034906585f) {
                                Hero_InitBodyState(HERO_STATE_IDLE_TO_POS, 1);
                                break;
                            }
                        }

                        if (Hero.type != HERO_TYPE_RATCHET && frameTime * 2.7f <= Hero.speedXY)
                            Hero_InitBodyState(HERO_STATE_SKID_TO_POS, 1);

                        break;
                    }

                    Hero_UpdateWalkAnim();
                    break;

                case HERO_STATE_SKID_TO_POS:
                    if (Hero.animFlags & 2)
                        Hero_InitBodyState(HERO_STATE_WALK_TO_POS, 1);

                    break;

                case HERO_STATE_IDLE_TO_POS:
                    if ((Hero.animFlags & 2) || Hero.stateEntryOption != 0)
                        Hero_InitBodyState(HERO_STATE_IDLE, 1);

                    if (0.2f < FastVec3DistLen(&Hero.position, &Hero.targetPose))
                        Hero_InitBodyState(HERO_STATE_WALK_TO_POS, 1);

                    break;

                case HERO_STATE_SLIDE:
                    if (Hero.selector4 != 0)
                        break;

                    if (Hero.sinkingFloorHold != 0)
                        break;

                    if (Hero.loopSounds[2] != -1) {
                        SoundVoiceWindow *voice = (SoundVoiceWindow *)((char *)&audioState + Hero.loopSounds[2] * sizeof(SoundVoice));

                        if (voice->voice.pMoby == Hero.moby && voice->voice.status != 0)
                            sound_KillChannel(Hero.loopSounds[2]);
                    }

                    Hero.loopSounds[2] = -1;

                    if (Hero_InitBodyState(HERO_STATE_IDLE, 0) == 0)
                        break;

                    Hero_TransAnim( Hero_GetIdleAnim(0), 0, FastScaleRoundInt(0x11));
                    CopyVec4Inline(&Hero.externalMomentum, &Hero.frameMove);
                    break;

                case HERO_STATE_SKID:
                    if (padState.bits & (PAD_L2 | PAD_L1)) {
                        Hero_InitBodyState(HERO_STATE_LOOK, 1);
                        break;
                    }

                    if (Hero.moveLockTimer == 0) {
                        if (padState.bitsOn & PAD_CROSS) {
                            Hero_InitBodyState(HERO_STATE_JUMP, 1);
                            break;
                        }

                        if (padState.bits & (PAD_R2 | PAD_R1)) {
                            Hero_InitBodyState(HERO_STATE_CROUCH, 1);
                            break;
                        }
                    }

                    if (Hero.framesNotGrounded > FastScaleRoundInt(8) && Hero.groundDist > 0.3f) {
                        Hero_InitBodyState(HERO_STATE_FALL, 1);
                        break;
                    }

                    if (Hero.animFlags & 2) {
                        Hero_InitBodyState(HERO_STATE_IDLE, 1);
                        break;
                    }

                    if (!(Hero.padMagnitude > 0.2f))
                        break;

                    if (Hero_GetIdleAnim(0) != 0x54) {
                        if (Hero.storedNeutralSpeed == 0.0f) {
                            Hero_InitBodyState(HERO_STATE_IDLE, 0);
                            break;
                        }
                    }

                    else if (Hero.animFrame > 10.0f) {
                        if (Hero_InitBodyState(HERO_STATE_IDLE, 0))
                            Hero_TransAnim( Hero_GetIdleAnim(0), 0, FastScaleRoundInt(0x11));
                    }

                    if (0.5f < Hero.padMagnitude)
                        Hero_InitBodyState(HERO_STATE_WALK, 1);

                    break;

                case HERO_STATE_CROUCH:
                    if (padState.bits & (PAD_L2 | PAD_L1)) {
                        Hero_InitBodyState(HERO_STATE_LOOK, 1);
                        break;
                    }

                    if (Hero.stateTimer > FastScaleRoundInt(0xB) && !(padState.bits & (PAD_R2 | PAD_R1))) {
                        Hero_InitBodyState(HERO_STATE_IDLE, 0);
                        Hero_TransAnim(Hero_GetIdleAnim(0), 0, -2.0f);
                        break;
                    }

                    if (Hero.onSlipGround != 0 && Hero.framesOffGround == 0) {
                        Hero_InitBodyState(HERO_STATE_SLOPESLIDE, 1);
                        break;
                    }

                    if (Hero.onMagnerail == 1) {
                        if (PadRingBitsOn(PAD_CROSS, FastScaleRoundInt(7), 0)) {
                            Hero_InitBodyState(HERO_STATE_MAGNE_JUMP, 1);
                            break;
                        }
                    }

                    else if (Hero_CrouchJumpTransitions())
                        break;

                    if (PadRingBitsOn(PAD_SQUARE, FastScaleRoundInt(0xF), 0)) {
                        if (Hero.items[0].itemId == GADGET_WRENCH)
                            Hero_InitBodyState(HERO_STATE_THROW_ATTACK, 1);
                    }

                    if (Hero.framesNotGrounded > FastScaleRoundInt(8)) {
                        if (Hero.prevState != HERO_STATE_LAND) {
                            Hero_InitBodyState(HERO_STATE_FALL, 1);
                            break;
                        }

                        if (FastScaleRoundInt(0xF) > Hero.stateTimer)
                            break;

                        Hero_InitBodyState(HERO_STATE_FALL, 1);
                    }

                    break;

                case HERO_STATE_ROCKET_STOMP:
                    if (Hero.stateTimer < FastScaleRoundInt(0xC) && (Hero.prev2State != HERO_STATE_THRUSTER_PACK_FORWARD_JUMP || (Hero.prevState != HERO_STATE_LAND && Hero.prevState != HERO_STATE_FALL)) && Hero.prevState != HERO_STATE_HELI_JUMP && Hero.prevState != HERO_STATE_HELI_PACK_FWD_JUMP && Hero.prevState != HERO_STATE_THRUSTER_PACK_FORWARD_JUMP && Hero.prevState != HERO_STATE_WATER_JUMP && Hero.prevState != HERO_STATE_TAKING_DAMAGE_LAVA && (padState.bitsOn & PAD_CROSS))
                        Hero_InitBodyState(HERO_STATE_THRUSTER_PACK_FORWARD_JUMP, 1);

                    {
                        int32_t interceptFrames = FastFloatToInt(Hero_PredictLand( 60.0f, Hero.riseFallGravity, -1.0f));
                        Hero.predictedLandFrames = interceptFrames;

                        if (Hero.pastApex != 0.0f && Hero.framesOffGround != 0 && interceptFrames != 0) {
                            if (interceptFrames == 2)
                                FastScaleRoundInt(0xA);

                            Hero_GetAnimFrameBlend( Hero.riseFallTargetFrame, Hero.predictedLandFrames, 0.5f, -1.0f);
                        }

                        else
                            Hero.animSpeed = 1.0f;
                    }

                    if (Hero.animFlags & 2)
                        Hero_InitBodyState(HERO_STATE_IDLE, 1);

                    break;

                case HERO_STATE_LEDGE_GRAB:
                    if (13.5f < Hero.animFrame)
                        Hero_InitBodyState(HERO_STATE_LEDGE_IDLE, 0);

                    break;

                case HERO_STATE_LEDGE_IDLE:
                    if ((Hero.animFlags & 2) && Hero.moby->animationId == 0x20)
                        Hero_TransAnim(HERO_ANIM_LEDGE_HANG, 0, FastScaleRoundInt(6));

                    Hero_GetIdealThrustFromPad(1.0f, 0);
                    CopyVec4Inline(&ledgeProbePosition, &Hero.position);
                    ledgeHoldProbeYaw = Hero.rotation.z;

                    if (Hero_CheckLedgeAhead(&ledgeProbePosition, &ledgeHoldProbeYaw) == 0) {
                        Hero_InitBodyState(HERO_STATE_FALL, 1);
                        Hero.noLedge = FastScaleRoundInt(0xA);
                        break;
                    }

                    if ((Hero.padMagnitude > 0.5f && PadRingBitsOn(PAD_CROSS, FastScaleRoundInt(9), 0) && 2.3561945f < FastDiffRots(Hero.idealRotZ, Hero.rotation.z)) || (padState.bitsOn & (PAD_R2 | PAD_R1))) {
                        Hero_InitBodyState(HERO_STATE_FALL, 1);
                        Hero.noLedge = FastScaleRoundInt(0xA);
                        break;
                    }

                    if (PadRingBitsOn(PAD_CROSS, FastScaleRoundInt(0x11), 0)) {
                        Hero_InitBodyState(HERO_STATE_LEDGE_JUMP, 1);
                        break;
                    }

                    if (0.5f < Hero.padMagnitude && FastDiffRots( Hero.idealRotZ, FastAddRots(Hero.rotation.z, 1.5707964f)) < 0.7853982f) {
                        CopyVec4Inline(&shimmyEntryProbe, &Hero.position);
                        shimmyEntryProbe.x += FastAngleSinF(FastAddRots(Hero.rotation.z, 1.5707964f)) * 0.3f;
                        shimmyEntryProbe.y += FastAngleCosF(FastAddRots(Hero.rotation.z, 1.5707964f)) * 0.3f;
                        shimmyYawPositive = Hero.rotation.z;

                        if (Hero_CheckLedgeAhead(&shimmyEntryProbe, &shimmyYawPositive))
                            Hero_InitBodyState(HERO_STATE_LEDGE_TRAVERSE_LEFT, 1);

                        break;
                    }

                    if (0.5f < Hero.padMagnitude && FastDiffRots( Hero.idealRotZ, FastAddRots(Hero.rotation.z, -1.5707964f)) < 0.7853982f) {
                        CopyVec4Inline(&shimmyEntryProbe, &Hero.position);
                        shimmyEntryProbe.x += FastAngleSinF(FastAddRots(Hero.rotation.z, -1.5707964f)) * 0.3f;
                        shimmyEntryProbe.y += FastAngleCosF(FastAddRots(Hero.rotation.z, -1.5707964f)) * 0.3f;
                        shimmyYawNegative = Hero.rotation.z;

                        if (Hero_CheckLedgeAhead(&shimmyEntryProbe, &shimmyYawNegative))
                            Hero_InitBodyState(HERO_STATE_LEDGE_TRAVERSE_RIGHT, 1);
                    }

                    break;

                case HERO_STATE_LEDGE_TRAVERSE_LEFT:

                case HERO_STATE_LEDGE_TRAVERSE_RIGHT: {
                    float shimmyYawOffset;

                    CopyVec4Inline(&ledgeProbePosition, &Hero.position);
                    shimmyYawOffset = 1.5707964f;

                    if (Hero.state == HERO_STATE_LEDGE_TRAVERSE_RIGHT)
                        shimmyYawOffset = -1.5707964f;

                    ledgeProbePosition.x += FastAngleSinF(FastAddRots(Hero.rotation.z, shimmyYawOffset)) * 0.3f;
                    ledgeProbePosition.y += FastAngleCosF(FastAddRots(Hero.rotation.z, shimmyYawOffset)) * 0.3f;
                    shimmyYawContinue = Hero.rotation.z;
                    Hero_GetIdealThrustFromPad(1.0f, 0);

                    if (Hero.padMagnitude < 0.5f || 0.7853982f < FastDiffRots( Hero.idealRotZ, FastAddRots(Hero.rotation.z, shimmyYawOffset)) || Hero_CheckLedgeAhead(&ledgeProbePosition, &shimmyYawContinue) == 0) {
                        if (Hero.animFlags & 2) {
                            Hero_InitBodyState(HERO_STATE_LEDGE_IDLE, 1);
                            break;
                        }
                    }
                }

                    if (0.5f < Hero.padMagnitude && PadRingBitsOn(PAD_CROSS, FastScaleRoundInt(9), 0) && 2.3561945f < FastDiffRots(Hero.idealRotZ, Hero.rotation.z)) {
                        Hero_InitBodyState(HERO_STATE_FALL, 1);
                        Hero.noLedge = FastScaleRoundInt(0x28);
                        break;
                    }

                    if (PadRingBitsOn(PAD_CROSS, FastScaleRoundInt(9), 0))
                        Hero_InitBodyState(HERO_STATE_LEDGE_JUMP, 1);

                    break;

                case HERO_STATE_SLOPESLIDE:
                    if (FastScaleRoundInt(0x12C) < Hero.stateTimer)
                        HandleHeroDeath();

                    if (Hero.onSlipGround != 0)
                        break;

                    if (Hero.framesNotGrounded != 0) {
                        Hero_InitBodyState(HERO_STATE_FALL, 1);
                        break;
                    }

                    Hero_InitBodyState(HERO_STATE_IDLE, 1);
                    break;

                case HERO_STATE_FALL:
                case HERO_STATE_SWING_FALL:
                    if (Hero.subState == 0) {
                        if (!(FastScaleRoundInt(0x12) > Hero.stateTimer) || Hero.groundDist > 1.75f) {
                            Hero_TransAnim(HERO_ANIM_FALL, 0, FastScaleRoundInt(0x10));
                            Hero.subState = 1;

                            if (Hero.state == HERO_STATE_SWING_FALL)
                                Hero.requestedCamType = 7;

                            else
                                Hero.requestedCamType = 0;
                        }
                    }

                    if (Hero.framesNotGrounded == 0) {
                        int32_t landedOffMoby;
                        int32_t heavyLandSubState;

                        Hero_PlayFootStep(Hero.groundSoundClass, 0, 1);
                        Hero_PlayFootStep(Hero.groundSoundClass, 1, 1);

                        if (frameTime * -9.0f > Hero.displacement.z)
                            Hero.displacement.z = frameTime * -9.0f;

                        if (frameTime * -9.0f > Hero.velocity.z)
                            Hero.velocity.z = frameTime * -9.0f;

                        if (Hero.health <= 0) {
                            Hero_InitBodyState(HERO_STATE_DEATH, 1);
                            break;
                        }

                        landedOffMoby = Hero.standingOnMoby == 0;
                        heavyLandSubState = 1;

                        if (!(FastScaleRoundInt(0x5A) > Hero.stateTimer)) {
                            if (Hero_InitBodyState(HERO_STATE_IDLE, 0))
                                Hero_TransAnim(HERO_ANIM_LAND, 4, FastScaleRoundInt(6));

                            if (landedOffMoby)
                                Hero.moveLockTimer = FastScaleRoundInt(0x16);

                            Hero_SetTiltWobbleParams(0.022f, 0.004f, 0xA, 4, 0, 1);
                            break;
                        }

                        if (Hero.subState == heavyLandSubState) {
                            if (Hero_InitBodyState(HERO_STATE_IDLE, 0))
                                Hero_TransAnim(HERO_ANIM_LAND, 9, -1.0f);

                            Hero_ToHeroRelative(&Hero.externalMomentum, &Hero.externalMomentum, 0.0f);
                            ClampVec3Magnitude(&Hero.externalMomentum, frameTime * 7.0f);
                            Hero.moveLockTimer = FastScaleRoundInt(7);

                            if (Hero.prevState == HERO_STATE_SWING_FALL)
                                Hero.moveLockTimer = FastScaleRoundInt(0xA);

                            if (landedOffMoby) {
                                if (FastScaleRoundInt(0x32) < Hero.stateTimer)
                                    Hero.moveLockTimer = FastScaleRoundInt(0x12);
                            }

                            Hero_SetTiltWobbleParams(0.019f, 0.002f, 0xA, 2, 0, 1);
                            break;
                        }

                        if (Hero.padMagnitude > 0.5f && Hero.moveLockTimer == 0) {
                            Hero_InitBodyState(HERO_STATE_WALK, 1);
                            Hero_SetTiltWobbleParams(0.016f, 0.002f, 7, 2, 0, 1);
                            break;
                        }

                        if (frameTime * 3.0f < Hero.flatSpeed) {
                            if (Hero_InitBodyState(HERO_STATE_SKID, 0) == 0)
                                break;

                            Hero_TransAnim(HERO_ANIM_SKID_LEFT, 0, FastScaleRoundInt(0xC));
                            ClampVec3Magnitude(&Hero.externalMomentum, frameTime * 7.7f);
                            break;
                        }

                        Hero_InitBodyState(HERO_STATE_IDLE, 1);
                        Hero_SetTiltWobbleParams(0.016f, 0.002f, 5, 2, 0, 1);
                        break;
                    }

                    if (Hero.health <= 0)
                        break;

                    if ((padState.bits & PAD_CROSS) && UnlockableItems[GADGET_HELI_PACK] != 0 && Hero_GetGadgetMoby(3) != GADGET_HYDRO_PACK && Hero.hasClank == 0 && Hero.moveLockTimer == 0 && Hero.groundDist > 0.6f) {
                        Hero_InitBodyState(HERO_STATE_LAND, 1);
                        break;
                    }

                    if (Hero.stillFrames > FastScaleRoundInt(0x14)) {
                        int32_t jumpBufferFrames = FastScaleRoundInt(6);

                        if (Hero.jumpBufferLockout != 0)
                            jumpBufferFrames = 1;

                        if (Hero_JumpCheckHeld(jumpBufferFrames, 0))
                            break;
                    }

                    if (Hero_GetGadgetMoby(3) == GADGET_ROCKET_PACK && Hero.hasClank == 0) {
                        if (PadRingCoincidentBitsOn( 0x40, 0xA, FastScaleRoundInt(9), FastScaleRoundInt(8))) {
                            if ((padState.bits & (PAD_R2 | PAD_R1)) && (padState.bitsOn & PAD_CROSS)) {
                                if (Hero.pastJumpApex == 0 || Hero.groundDist > 1.5f) {
                                    Hero_InitBodyState(HERO_STATE_THRUSTER_PACK_FORWARD_JUMP, 1);
                                    break;
                                }
                            }
                        }
                    }

                    if (Hero.ledgeFound != 0)
                        Hero_InitBodyState(HERO_STATE_LEDGE_GRAB, 1);

                    break;

                case HERO_STATE_DEATH_FALL:
                    if ((Level == LEVEL_KERWAN && 5.0f > Hero.position.z) || (Level == LEVEL_NEBULA_G34 && 50.0f > Hero.position.z) || (Level == LEVEL_KALEBO_3 && (77.0f > Hero.position.z || (Hero.stateTimer > 0x14 && Hero.wallHit != 0 && Hero.displacement.z >= 0.0f))) || Hero.stateTimer > FastScaleRoundInt(0x78)) {
                        HandleHeroDeath();
                        return;
                    }

                    break;

                case HERO_STATE_ROCKET_HOVER:
                    if (Hero.onSlipGround != 0 && Hero.groundDist < 0.5f) {
                        Hero_InitBodyState(HERO_STATE_SLOPESLIDE, 1);
                        break;
                    }

                    {
                        int32_t r1Repeated = 0;

                        FastDecTimer(R1RepeatTimer);

                        if (R1RepeatTimer != 0) {
                            r1Repeated = 1;

                            if (!((padState.bits & PAD_R1) && (padState.bitsOn & PAD_R1)))
                                r1Repeated = 0;
                        }

                        if (padState.bitsOn & PAD_R1)
                            R1RepeatTimer = FastScaleRoundInt(0x1E);

                        if (!(Hero.stateTimer > FastScaleRoundInt(0x14)))
                            break;

                        if (!(padState.bitsOn & PAD_CROSS) && !r1Repeated)
                            break;
                    }

                    Hero.hoverLatch = 0;
                    Hero.moveLockTimer = FastScaleRoundInt(0x19);

                    if (Hero.framesNotGrounded != 0) {
                        if (Hero_InitBodyState(HERO_STATE_IDLE, 0) == 0)
                            break;

                        Hero_TransAnim(HERO_ANIM_JUMP, 0x17, FastScaleRoundInt(9));
                        Hero_SetTiltWobbleParams(0.016f, 0.002f, 5, 2, 0, 1);
                        break;
                    }

                    if (Hero_InitBodyState(HERO_STATE_IDLE, 0) == 0)
                        break;

                    Hero_TransAnim(Hero_GetIdleAnim(0), 0, -2.0f);
                    Hero_SetTiltWobbleParams(0.016f, 0.002f, 5, 2, 0, 1);
                    break;

                case HERO_STATE_LAND:
                    if (Hero.wallJumpOk != 0) {
                        if (FastScaleRoundInt(9) > Hero.stateTimer) {
                            int32_t wasAirborne = 0;

                            if (Hero.prevState == HERO_STATE_JUMP || Hero.prevState == HERO_STATE_RUN_JUMP || Hero.prevState == HERO_STATE_DOUBLE_JUMP || Hero.prevState == HERO_STATE_WALL_JUMP)
                                wasAirborne = 1;

                            if (wasAirborne)
                                Hero_InitBodyState(HERO_STATE_WALL_JUMP, 1);

                            break;
                        }
                    }

                    if (Hero.stateTimer > FastScaleRoundInt(0x1E) && !(padState.bits & PAD_CROSS) && !(padState.hudBits & PAD_CROSS)) {
                        Hero_InitBodyState(HERO_STATE_FALL, 1);
                        break;
                    }

                    if (Hero.ledgeFound != 0) {
                        Hero_InitBodyState(HERO_STATE_LEDGE_GRAB, 1);
                        break;
                    }

                    if (Hero.framesNotGrounded != 0 && !(Hero.position.z - Hero.groundHeight < 0.4f))
                        break;

                    if (FastScaleRoundInt(0xA) > Hero.stateTimer)
                        Hero.jumpBufferLockout = FastScaleRoundInt(0xC) - Hero.stateTimer;

                    Hero_GetIdealThrustFromPad(1.0f, 0);

                    if (Hero.prevState == HERO_STATE_THRUSTER_PACK_FORWARD_JUMP && FastScaleRoundInt(4) > Hero.stateTimer) {
                        if (Hero_InitBodyState(HERO_STATE_SKID, 0) == 0)
                            break;

                        Hero_TransAnim(HERO_ANIM_SKID_RIGHT, 0, -1.0f);
                        Hero.moveLockTimer = FastScaleRoundInt(0x22);
                        break;
                    }

                    if (padState.bits & (PAD_R2 | PAD_R1)) {
                        Hero_InitBodyState(HERO_STATE_CROUCH, 1);
                        Hero_SetTiltWobbleParams(0.016f, 0.002f, 5, 2, 0, 1);
                        break;
                    }

                    if (Hero.idealSpeed > HeroJumpSpeeds.minRunSpeed && FastDiffRots(Hero.idealRotZ, Hero.rotation.z) < 1.5707964f) {
                        if (Hero.onIceGround != 0 || Hero.wading != 0) {
                            Hero_InitBodyState(HERO_STATE_WALK, 1);
                            break;
                        }

                        Hero_InitBodyState(HERO_STATE_WALK, 0);

                        if (Hero.state == HERO_STATE_WALK) {
                            Hero.subState = 1;
                            Hero_TransAnim(HERO_ANIM_RUN, 2, FastScaleRoundInt(8));
                            Hero.runStartBlending = 1;
                        }

                        Hero_SetTiltWobbleParams(0.016f, 0.002f, 5, 2, 1, 0);
                        break;
                    }

                    if (HeroJumpSpeeds.minRunSpeed < Hero.idealSpeed) {
                        if (Hero.onIceGround != 0 || Hero.wading != 0) {
                            Hero_InitBodyState(HERO_STATE_WALK, 1);
                            break;
                        }

                        Hero_InitBodyState(HERO_STATE_WALK, 0);

                        if (Hero.state == HERO_STATE_WALK) {
                            Hero.subState = 1;
                            Hero_TransAnim(HERO_ANIM_RUN, HeroSlideAnimFrames[1], FastScaleRoundInt(0xC));
                        }

                        Hero_SetTiltWobbleParams(0.016f, 0.002f, 5, 2, 1, 0);
                        break;
                    }

                    if (Hero.framesNotGrounded == 0) {
                        if (Hero_InitBodyState(HERO_STATE_IDLE, 0) == 0)
                            break;

                        Hero_TransAnim(Hero_GetIdleAnim(0), 0, -2.0f);
                        Hero_SetTiltWobbleParams(0.016f, 0.002f, 5, 2, 0, 1);
                        break;
                    }

                    if (Hero_InitBodyState(HERO_STATE_IDLE, 0) == 0)
                        break;

                    Hero_TransAnim(HERO_ANIM_JUMP, 0x17, FastScaleRoundInt(9));
                    Hero_SetTiltWobbleParams(0.016f, 0.002f, 5, 2, 0, 1);
                    break;

                case HERO_STATE_JUMP:
                case HERO_STATE_RUN_JUMP:
                case HERO_STATE_HELI_PACK_FWD_JUMP:
                case HERO_STATE_FLIP_JUMP:
                case HERO_STATE_STORED_HEADING_JUMP:
                case HERO_STATE_ROCKET_JUMP:
                case HERO_STATE_DOUBLE_JUMP:
                case HERO_STATE_HELI_JUMP:
                case HERO_STATE_THRUSTER_PACK_FORWARD_JUMP:
                case HERO_STATE_WALL_JUMP:
                case HERO_STATE_WATER_JUMP:
                case HERO_STATE_LEDGE_JUMP:
                case HERO_STATE_TAKING_DAMAGE_LAVA:
                case HERO_STATE_QUICKSAND_JUMP:
                    if (Hero.canChainHighJump != 0) {
                        int32_t jumpHoldFrames = Hero_GetJumpHoldTime();

                        if (jumpHoldFrames > 0 && (Hero.stateTimer < jumpHoldFrames || Hero.dustHoverState != 0) && Hero.framesGroundedCnt != 0) {
                            if (Hero.state != HERO_STATE_FLIP_JUMP || PadRingBitsOn(PAD_CROSS, FastScaleRoundInt(7), 0)) {
                                int32_t holdAllowed = 1;

                                if (Hero.state == HERO_STATE_LEDGE_JUMP || Hero.dustHoverState != 0) {
                                    if (PadRingBitsOn(PAD_CROSS, FastScaleRoundInt(7), 0) == 0)
                                        holdAllowed = 0;
                                }

                                if (Hero.state == HERO_STATE_FLIP_JUMP) {
                                    if (Hero.dustHoverState == 0)
                                        holdAllowed = 0;
                                }

                                if (holdAllowed) {
                                    if (PadRingBitsOn(0x1F000, FastScaleRoundInt(5), 0)) {
                                        if (padState.bits & (PAD_R2 | PAD_R1)) {
                                            Hero_InitBodyState(HERO_STATE_FLIP_JUMP, 1);
                                            break;
                                        }
                                    }
                                }
                            }
                        }
                    }

                    if (Hero_GetGadgetMoby(3) == GADGET_ROCKET_PACK && Hero.hasClank == 0 && Hero.state != HERO_STATE_THRUSTER_PACK_FORWARD_JUMP && Hero.state != HERO_STATE_WALL_JUMP && Hero.state != HERO_STATE_WATER_JUMP && Hero.state != HERO_STATE_TAKING_DAMAGE_LAVA && Hero.state != HERO_STATE_HELI_JUMP && Hero.state != HERO_STATE_HELI_PACK_FWD_JUMP && Hero.state != HERO_STATE_QUICKSAND_JUMP && (Hero.state == HERO_STATE_DOUBLE_JUMP || FastScaleRoundInt(9) < Hero.stateTimer) && (padState.bits & (PAD_R2 | PAD_R1))) {
                        if (PadRingBitsOn(PAD_CROSS, FastScaleRoundInt(8), 0)) {
                            Hero_InitBodyState(HERO_STATE_THRUSTER_PACK_FORWARD_JUMP, 1);
                            break;
                        }
                    }

                    if (FastScaleRoundInt(7) > Hero.stateTimer && PadRingBitsOn(PAD_R2 | PAD_R1, 2, 0) && Hero.state != HERO_STATE_THRUSTER_PACK_FORWARD_JUMP && Hero.state != HERO_STATE_HELI_PACK_FWD_JUMP && Hero.state != HERO_STATE_WATER_JUMP && Hero.state != HERO_STATE_TAKING_DAMAGE_LAVA && Hero.state != HERO_STATE_WALL_JUMP && Hero.state != HERO_STATE_DOUBLE_JUMP && Hero.state != HERO_STATE_QUICKSAND_JUMP) {
                        if (Hero_GetGadgetMoby(3) == GADGET_HELI_PACK && UnlockableItems[GADGET_HELI_PACK] != 0 && Hero.hasClank == 0 && frameTime * 0.9f < Hero.forwardSpeed)
                            Hero_InitBodyState(HERO_STATE_HELI_PACK_FWD_JUMP, 1);

                        else if (Hero_GetGadgetMoby(3) == GADGET_ROCKET_PACK && Hero.hasClank == 0 && frameTime * 0.9f < Hero.forwardSpeed && Hero.longJumpLockout == 0) {
                            Hero_InitBodyState(HERO_STATE_THRUSTER_PACK_FORWARD_JUMP, 1);
                        }
                    }

                    if (Hero.takeoffFrame + FastScaleRoundInt(8) < Hero.stateTimer && (Hero.pastJumpApex == 0 || FastScaleRoundInt(0xA) < Hero.framesToLand) && Hero.padMagnitude < 0.3f && (Hero.state == HERO_STATE_JUMP || Hero.state == HERO_STATE_RUN_JUMP || Hero.state == HERO_STATE_ROCKET_JUMP || Hero.state == HERO_STATE_HELI_JUMP || Hero.state == HERO_STATE_DOUBLE_JUMP)) {
                        if (PadRingBitsOn(PAD_R2 | PAD_R1, FastScaleRoundInt(9), 0)) {
                            if (Hero_GetGadgetMoby(3) != GADGET_ROCKET_PACK)
                                break;

                            if (Hero.hasClank != 0)
                                break;

                            Hero_InitBodyState(HERO_STATE_ROCKET_STOMP, 1);
                            break;
                        }
                    }

                    if (Hero.jumpMaxFrames < Hero.stateTimer) {
                        if (Hero.dustHoverState == 0) {
                            Hero_InitBodyState(HERO_STATE_FALL, 1);
                            break;
                        }
                    }

                    else if (Hero.dustHoverState == 0 && (Hero.state == HERO_STATE_HELI_PACK_FWD_JUMP || Hero.state == HERO_STATE_THRUSTER_PACK_FORWARD_JUMP) && Hero.wallProbeDistance < 0.9f && Hero.wallHit != 0) {
                        if (FastVec3Length2(&Hero.velocity) > frameTime * 7.0f) {
                            float displacementLength = FastVec3Length2(&Hero.displacement);

                            if (displacementLength < FastVec3Length2(&Hero.velocity) * 0.5f && Hero.ledgeFound == 0 && Hero.groundDist < 2.0f) {
                                Hero_InitBodyState(HERO_STATE_JUMP_BOUNCE, 1);
                                break;
                            }
                        }
                    }

                    {
                        int32_t earlyDoubleJumpAnim;

                        earlyDoubleJumpAnim = 0;

                        if (Hero.state == HERO_STATE_DOUBLE_JUMP && Hero.animFrame < 35.0f)
                            earlyDoubleJumpAnim = 1;

                        if (!(Hero.stateTimer > Hero.takeoffFrame))
                            break;

                        if (Hero.stateTimer == Hero.takeoffFrame + 1) {
                            if (Hero.velocityKeysActive != 0) {
                                float framesToKeyStart = Hero.velocityKeysStartFrame - Hero.stateTimer;

                                if (0.0f < framesToKeyStart)
                                    Hero_GetAnimFrameBlend( Hero.keyedMoveTargetFrame, framesToKeyStart, Hero.jumpAnimRetimeScale, -1.0f);

                                break;
                            }

                            if (Hero.state == HERO_STATE_DOUBLE_JUMP)
                                break;

                            Hero_GetJumpPeak(&Hero.position, &Hero.velocity, &predictedSteps, Hero.jumpGravity);
                            Hero_GetAnimFrameBlend( Hero.apexAnimFrame, predictedSteps, Hero.jumpAnimRetimeScale, -1.0f);

                            if (1.5f < Hero.animSpeed)
                                Hero.animSpeed = 1.5f;

                            break;
                        }

                        if (Hero.velocityKeysActive != 0 && !(Hero.stateTimer < Hero.velocityKeysStartFrame) && Hero.stateTimer < Hero.velocityKeysEndFrame) {
                            float framesToApexAnim = Hero.keyedAnimTargetFrame - Hero.velocityKeysStartFrame;

                            if (0.0f < framesToApexAnim)
                                Hero_GetAnimFrameBlend( Hero.apexAnimFrame, framesToApexAnim, Hero.jumpAnimRetimeScale, -1.0f);

                            break;
                        }

                        if (Hero.inWaterFrames == 1) {
                            Hero_PlaySound(0x11, 0);
                            Hero_SpawnWaterSplash(3, 0x18, 1);
                        }

                        if (Hero.dustHoverState != 0)
                            Hero.dustHoverState = Hero.dustHoverState + 1;

                        else if (Hero.framesNotGrounded == 0 && Hero.pastJumpApex != 0 && !earlyDoubleJumpAnim) {
                            int32_t landAnimFrame;

                            Hero.dustHoverState = FastScaleRoundInt(1);
                            Hero_SetTiltWobbleParams(0.016f, 0.002f, 5, 2, 0, 1);
                            landAnimFrame = FastFloatToInt(Hero.jumpLandAnimFrame) + 2;

                            if (Hero.targetAnimFrame - 1.5f > Hero.animFrame)
                                Hero_TransAnim( Hero_GetAnim(moby->animationId), landAnimFrame, FastScaleRoundInt(7));
                        }

                        if (Hero.dustHoverState != 0)
                            Hero.animSpeed = 1.0f;

                        else if (Hero.pastJumpApex != 0) {
                            if (moby->animationFrame < FastFloatToInt(Hero.jumpLandAnimFrame)) {
                                if (Hero.state == HERO_STATE_DOUBLE_JUMP && Hero.animFrame < 37.0f)
                                    Delt(Hero.animSpeed, 1.0f, transStepScaleSq * 0.15f);

                                else {
                                    int32_t jumpInterceptFrames = FastFloatToInt( Hero_PredictLand( 60.0f, Hero.jumpGravity, -1.0f));
                                    Hero.framesToLand = jumpInterceptFrames;
                                    Hero_GetAnimFrameBlend( Hero.targetAnimFrame, jumpInterceptFrames, Hero.jumpAnimRetimeScale, transStepScaleSq * 0.2f);
                                }

                                if (!earlyDoubleJumpAnim) {
                                    int32_t landAnimFrame = FastFloatToInt(Hero.jumpLandAnimFrame) + 2;

                                    if (Hero.animSpeed > 1.8f)
                                        Hero_TransAnim(Hero_GetAnim( moby->animationId), landAnimFrame, Hero.framesToLand + 3);
                                }

                                if (0.2f > Hero.animSpeed)
                                    Hero.animSpeed = 0.2f;

                                if (Hero.animSpeed > 2.7f)
                                    Hero.animSpeed = 2.7f;
                            }

                            if (Hero.state == HERO_STATE_RUN_JUMP && Hero.targetAnimFrame - Hero.animFrame > 6.0f && (Hero_GetAnim(moby->updateId) == 8 || Hero_GetAnim(moby->updateId) == 9) && moby->updateId == moby->animationId && HeroJumpSpeeds.stepSpeed * frameTime * 0.1f > Hero.idealSpeed && frameTime * 2.5f > Hero.flatSpeed) {
                                float landBlendFrames = (float)FastScaleRoundInt(9) / Hero.animSpeed;

                                if ((float)FastScaleRoundInt(0xA) < landBlendFrames)
                                    landBlendFrames = FastScaleRoundInt(0xA);

                                Hero_TransAnim( 7, (FastFloatToInt(Hero.animFrame) + 4) / 2, landBlendFrames);
                                Hero.state = HERO_STATE_JUMP;
                            }

                            if (FastFloatToInt(Hero.animFrame) == FastFloatToInt(Hero.targetAnimFrame))
                                Hero.animSpeed = 0.0f;
                        }
                    }

                    if (Hero.dustHoverState != 0) {
                        if (Hero.state == HERO_STATE_HELI_PACK_FWD_JUMP) {
                            if (Hero_InitBodyState(HERO_STATE_SKID, 0) == 0)
                                break;

                            Hero_TransAnim(HERO_ANIM_SKID_RIGHT, 0, -2.0f);
                            FastVec3Scale(&Hero.externalMomentum, &Hero.externalMomentum, 0.8f);
                            break;
                        }

                        if (Hero.onSlipGround == 0 && Hero.moveLockTimer == 0) {
                            if (PadRingBitsOn(PAD_CROSS, FastScaleRoundInt(8), 0)) {
                                if (Hero.framesNotGrounded < FastScaleRoundInt(4)) {
                                    if (Hero.idealSpeed > HeroJumpSpeeds.minRunSpeed && FastDiffRots(Hero.idealRotZ, Hero.rotation.z) < 1.0471976f && HeroJumpSpeeds.stepSpeed * frameTime * 0.85f < Hero.flatSpeed) {
                                        Hero_InitBodyState(HERO_STATE_RUN_JUMP, 1);
                                        break;
                                    }

                                    Hero_InitBodyState(HERO_STATE_JUMP, 1);
                                    break;
                                }
                            }
                        }
                    }

                    if (Hero.dustHoverState > FastScaleRoundInt(1) && Hero.state != HERO_STATE_HELI_PACK_FWD_JUMP)
                        Hero_JumpLandTransitions();

                    else if (Hero.pastJumpApex != 0 && !(Hero.fallDelayFrames > Hero.stateTimer) && Hero.groundDist > Hero.fallStartDistance) {
                        Hero_InitBodyState(HERO_STATE_FALL, 1);
                    }

                    if (Hero.state == HERO_STATE_THRUSTER_PACK_FORWARD_JUMP && FastScaleRoundInt(0x3C) < Hero.stateTimer && Hero.groundDist > 1.5f) {
                        Hero_InitBodyState(HERO_STATE_FALL, 1);
                        break;
                    }

                    {
                        int32_t inJumpState = 0;

                        if (Hero.state == HERO_STATE_JUMP || Hero.state == HERO_STATE_RUN_JUMP || Hero.state == HERO_STATE_WALL_JUMP)
                            inJumpState = 1;

                        if (Hero.wallJumpOk != 0 && Hero.dustHoverState == 0 && inJumpState) {
                            if (Hero.state != HERO_STATE_WALL_JUMP || FastScaleRoundInt(0x19) < Hero.stateTimer) {
                                int32_t jumpPressWindow = FastScaleRoundInt(7);

                                if (Hero.state == HERO_STATE_WALL_JUMP)
                                    jumpPressWindow = FastScaleRoundInt(7);

                                if (PadRingBitsOn(PAD_CROSS, jumpPressWindow, &jumpPressAge)) {
                                    if (jumpPressAge < Hero.stateTimer) {
                                        Hero_InitBodyState(HERO_STATE_WALL_JUMP, 1);
                                        break;
                                    }
                                }
                            }
                        }
                    }

                    if (Hero.state == HERO_STATE_HELI_PACK_FWD_JUMP || Hero.state == HERO_STATE_THRUSTER_PACK_FORWARD_JUMP) {
                        if (FastScaleRoundInt(0x19) < Hero.stateTimer && Hero.onFlaggedGroundMoby != 0)
                            Hero.packGlideDelay = FastScaleRoundInt(0x14);
                    }

                    {
                        int32_t jumpPackDelay;
                        int32_t jumpPressFrames;

                        jumpPackDelay = FastScaleRoundInt(0x14);

                        if (Hero.state == HERO_STATE_THRUSTER_PACK_FORWARD_JUMP)
                            jumpPackDelay = FastScaleRoundInt(8);

                        if (Hero.state == HERO_STATE_DOUBLE_JUMP && Hero.groundDist > 4.0f) {
                            if (Hero.pastJumpApex == 0 && Hero.animSpeed < 1.3f)
                                Delt(Hero.animSpeed, 1.3f, transStepScale * 0.1f);

                            jumpPackDelay = FastScaleRoundInt(0x11);
                            Hero.packGlideDelay = jumpPackDelay;
                        }

                        jumpPressFrames = Hero.stateTimer - 4;

                        if (jumpPressFrames < 2)
                            jumpPressFrames = 2;

                        if (FastScaleRoundInt(0x1E) < jumpPressFrames)
                            jumpPressFrames = FastScaleRoundInt(0x1E);

                        if (Hero.dustHoverState == 0 && Hero.state != HERO_STATE_WATER_JUMP && Hero.state != HERO_STATE_LEDGE_JUMP && Hero.state != HERO_STATE_WALL_JUMP && Hero.state != HERO_STATE_FLIP_JUMP && Hero.state != HERO_STATE_TAKING_DAMAGE_LAVA && Hero.state != HERO_STATE_QUICKSAND_JUMP) {
                            if (PadRingBitsOn(PAD_CROSS, jumpPressFrames, 0) || Hero.state == HERO_STATE_DOUBLE_JUMP || Hero.state == HERO_STATE_HELI_JUMP || Hero.state == HERO_STATE_ROCKET_JUMP) {
                                if (Hero.state != HERO_STATE_DOUBLE_JUMP && Hero.itemAnimActive == 0 && (Hero.onSlipGround == 0 || !(Hero.groundDist < 0.4f)) && Hero.canDoubleJump != 0 && FastScaleRoundInt(0xE) < Hero.stateTimer && (Hero.pastJumpApex == 0 || (Hero.groundDist > 0.7f && FastAbsF(Hero_RelativeZComponent(&Hero.velocity)) < frameTime * 5.8f)))
                                    Hero_InitBodyState(HERO_STATE_DOUBLE_JUMP, 1);

                                else if (UnlockableItems[GADGET_HELI_PACK] != 0 && Hero_GetGadgetMoby(3) != GADGET_HYDRO_PACK && Hero.hasClank == 0 && (padState.bits & PAD_CROSS) && jumpPackDelay < Hero.stateTimer && Hero.packGlideDelay < Hero.stateTimer) {
                                    float maxGroundDistance = 0.6f;

                                    if (Hero.state == HERO_STATE_RUN_JUMP || Hero.state == HERO_STATE_JUMP)
                                        maxGroundDistance = 1.0f;

                                    if (Hero.state == HERO_STATE_DOUBLE_JUMP)
                                        maxGroundDistance = 1.5f;

                                    if (maxGroundDistance < Hero.groundDist)
                                        Hero_InitBodyState(HERO_STATE_LAND, 1);
                                }
                            }
                        }
                    }

                    if (Hero.ledgeFound != 0 && Hero.state != HERO_STATE_FLIP_JUMP)
                        Hero_InitBodyState(HERO_STATE_LEDGE_GRAB, 1);

                    break;

                case HERO_STATE_GET_HIT:
                    if (12.5f < Hero.animFrame && Hero.framesNotGrounded != 0 && Hero.groundDist > 1.0f) {
                        Hero_InitBodyState(HERO_STATE_FALL, 1);
                        break;
                    }

                    if (Hero.stateTimer > FastScaleRoundInt(0x1B)) {
                        if (Hero.health <= 0) {
                            Hero_InitBodyState(HERO_STATE_DEATH, 1);
                            break;
                        }

                        if (Hero.prevState == HERO_STATE_ROCKET_HOVER) {
                            Hero_InitBodyState(HERO_STATE_ROCKET_HOVER, 1);
                            break;
                        }

                        Hero_InitBodyState(HERO_STATE_IDLE, 0);
                    }

                    break;

                case HERO_STATE_HOLOGUISE_STANDING:
                    if (Hero.animFlags & 2) {
                        if (Hero.moby->animationId != 0)
                            Hero_TransAnim(HERO_ANIM_IDLE, 0, FastScaleRoundInt(0xC));

                        else if (MB_randRange(0.0f, 1.0f) < 0.5f)
                            Hero_TransAnim(HERO_ANIM_SKID_RIGHT, 0, FastScaleRoundInt(8));
                    }

                    if (padState.bits & (PAD_L2 | PAD_L1)) {
                        Hero_InitBodyState(HERO_STATE_LOOK, 1);
                        break;
                    }

                    if (Hero.framesNotGrounded != 0) {
                        Hero_InitBodyState(HERO_STATE_HOLOGUISE_FALLING, 1);
                        break;
                    }

                    if (padState.bitsOn & PAD_CIRCLE) {
                        Hero_InitBodyState(HERO_STATE_HOLOGUISE_WAVE, 1);
                        break;
                    }

                    if (PadRingBitsOn(PAD_SQUARE, FastScaleRoundInt(7), 0)) {
                        if (Hero.vehicleToggleTimer == 0) {
                            Hero_PlaySound(0x19, 0);
                            Hero.vehicleToggleTimer = 0x12;
                            Hero.scalePulseStep = 1;
                        }

                        Hero_HandleGadgetSwitching(0);
                        break;
                    }

                    Hero_GetIdealThrustFromPad(1.0f, 0);

                    if (Hero.padMagnitude > 0.22f && Hero.idealSpeed > 0.0f)
                        Hero_InitBodyState(HERO_STATE_HOLOGUISE_WALKING, 1);

                    break;

                case HERO_STATE_HOLOGUISE_SLIP:
                    if (FastScaleRoundInt(0x12C) < Hero.stateTimer)
                        HandleHeroDeath();

                    if (Hero.onSlipGround != 0)
                        break;

                    if (Hero.framesNotGrounded != 0) {
                        Hero_InitBodyState(HERO_STATE_HOLOGUISE_FALLING, 1);
                        break;
                    }

                    Hero_InitBodyState(HERO_STATE_HOLOGUISE_STANDING, 1);
                    break;

                case HERO_STATE_HOLOGUISE_WAVE:
                    if (Hero.stateTimer > FastScaleRoundInt(0x2D) && !(padState.bits & PAD_CIRCLE)) {
                        Hero_InitBodyState(HERO_STATE_HOLOGUISE_STANDING, 0);
                        Hero_TransAnim(HERO_ANIM_IDLE, 0, FastScaleRoundInt(0x14));
                    }

                    break;

                case HERO_STATE_HOLOGUISE_FALLING:
                    if (Hero.framesNotGrounded != 0)
                        break;

                    if (frameTime * -9.0f > Hero.displacement.z)
                        Hero.displacement.z = frameTime * -9.0f;

                    if (frameTime * -9.0f > Hero.velocity.z)
                        Hero.velocity.z = frameTime * -9.0f;

                    if (Hero.health <= 0) {
                        Hero_InitBodyState(HERO_STATE_HOLOGUISE_DYING, 1);
                        break;
                    }

                    if (Hero.padMagnitude > 0.5f && FastScaleRoundInt(0x28) > Hero.stateTimer && Hero.moveLockTimer == 0) {
                        Hero_InitBodyState(HERO_STATE_HOLOGUISE_WALKING, 1);
                        break;
                    }

                    Hero_InitBodyState(HERO_STATE_HOLOGUISE_STANDING, 0);
                    Hero_TransAnim(HERO_ANIM_JUMP, 0, -1.0f);
                    Hero.animSpeed = 0.35f;
                    Hero.moveLockTimer = FastScaleRoundInt(0x14);
                    break;

                case HERO_STATE_HOLOGUISE_WALKING:
                    Hero.animSpeed = Hero.speedXY * 54.0f;

                    if (!(Hero.framesNotGrounded < FastScaleRoundInt(5))) {
                        if (Hero.groundDist > 0.8f || Hero.groundSlope > 0.87266463f) {
                            Hero_InitBodyState(HERO_STATE_HOLOGUISE_FALLING, 1);
                            break;
                        }
                    }

                    if (PadRingBitsOn(PAD_SQUARE, FastScaleRoundInt(7), 0)) {
                        if (Hero.vehicleToggleTimer == 0) {
                            Hero_PlaySound(0x19, 0);
                            Hero.vehicleToggleTimer = 0x12;
                            Hero.scalePulseStep = 1;
                        }

                        Hero_HandleGadgetSwitching(0);
                        break;
                    }

                    if (padState.bitsOn & PAD_CIRCLE) {
                        Hero_InitBodyState(HERO_STATE_HOLOGUISE_WAVE, 1);
                        break;
                    }

                    if (Hero.framesNotGrounded == 0 && Hero.padMagnitude < 0.17f)
                        Hero_InitBodyState(HERO_STATE_HOLOGUISE_STANDING, 1);

                    break;

                case HERO_STATE_HOLOGUISE_DAMAGE:
                    if (!(Hero.stateTimer < FastScaleRoundInt(0x20)) && Hero.framesNotGrounded != 0 && Hero.groundDist > 1.0f) {
                        Hero_InitBodyState(HERO_STATE_HOLOGUISE_FALLING, 1);
                        break;
                    }

                    if (Hero.animFlags & 2) {
                        Hero_InitBodyState(HERO_STATE_HOLOGUISE_STANDING, 1);
                        break;
                    }

                    if (FastScaleRoundInt(0x2D) < Hero.stateTimer) {
                        if (Hero.health <= 0) {
                            Hero_InitBodyState(HERO_STATE_HOLOGUISE_DYING, 1);
                            break;
                        }

                        Hero_InitBodyState(HERO_STATE_HOLOGUISE_STANDING, 0);
                    }

                    break;

                case HERO_STATE_WEAPON_FIRST_PERSON_VIEW:
                    if (Hero.type == HERO_TYPE_RATCHET) {
                        if (Hero.weaponUp == 0 || Hero.invisible != 0) {
                            if (padState.bits & (PAD_R2 | PAD_R1)) {
                                if (Hero.moby->animationId != 0xD)
                                    Hero_TransAnim(HERO_ANIM_CROUCH, 0, FastScaleRoundInt(8));
                            }

                            else {
                                int32_t idleAnimation = Hero_GetIdleAnim(1);

                                if (Hero.moby->animationId != idleAnimation)
                                    Hero_TransAnim(idleAnimation, 0, FastScaleRoundInt(8));
                            }
                        }
                    }

                    if (padState.bits & (PAD_L2 | PAD_L1))
                        break;

                    if (Hero.state == HERO_STATE_WEAPON_FIRST_PERSON_VIEW) {
                        int32_t idleAnimation;

                        Hero_InitBodyState(HERO_STATE_IDLE, 0);
                        idleAnimation = Hero_GetIdleAnim(1);

                        if (Hero.moby->animationId != idleAnimation)
                            Hero_TransAnim(idleAnimation, 0, FastScaleRoundInt(8));
                    }

                    ScreenColorEffectDefault.enabled = 0;
                    break;

                case HERO_STATE_WALLOPER_ATTACK:
                    if (Hero.items[0].moby != 0 && Hero.animChanging == 0 && Hero.animFrame > 20.0f)
                        Hero_InitBodyState(HERO_STATE_IDLE, 0);

                    break;

                case HERO_STATE_THROWING_ITEM:
                    if (19.0f < Hero.animFrame && PadRingBitsOn(PAD_CROSS, FastScaleRoundInt(0xB), 0)) {
                        if (padState.bits & (PAD_R2 | PAD_R1)) {
                            Hero_CrouchJumpTransitions();
                            break;
                        }

                        Hero_InitBodyState(HERO_STATE_JUMP, 1);
                        break;
                    }

                    if (21.0f <= Hero.animFrame)
                        Hero_InitBodyState(HERO_STATE_IDLE, 0);

                    break;
                }
            }
        }
    }

    if (previousStateType != Hero.stateType)
        Hero_KillLoopingSounds();

    if ((Hero.prevState == HERO_STATE_FIDGET && Hero.state != HERO_STATE_FIDGET_ALT) || (Hero.prevState == HERO_STATE_FIDGET_ALT && Hero.fidgetPropMoby != 0))
        Hero_CleanupAttachedMobys();

    if (previousSubState != Hero.subState)
        Hero.stepFrames = 0;

    if (previousAnimation != moby->animationId)
        Hero.animSeqFrames = 0;
}


void Hero_PlayBackpackIdleAnim(void)
{
    MobyInstance *first = Hero.items[3].moby;
    MobyInstance *second = Hero.items[3].moby2;
    if (first && second && first->animationId == 1) {
        int32_t firstAnimation;
        int32_t secondAnimation;
        if (Hero_GetBackpackAnim(0, &firstAnimation, &secondAnimation)) {
            MB_transAnim(first, firstAnimation, 0, FastScaleRoundInt(7));
            MB_transAnim(second, secondAnimation, 0, FastScaleRoundInt(7));
        }
    }
}

int32_t Hero_GetBackpackAnimTable(int32_t key, int32_t *outAnimation)
{
    HeroBackpackAnim *anim;
    HeroBackpackAnim *cursor;

    if (Hero_GetGadgetMoby(3) == GADGET_HELI_PACK)
        anim = HeroBackpackAnimsHeli;

    else if (Hero_GetGadgetMoby(3) == GADGET_ROCKET_PACK)
        anim = HeroBackpackAnimsThruster;

    else {
        int32_t hydro = Hero_GetGadgetMoby(3) ^ GADGET_HYDRO_PACK;

        anim = HeroBackpackAnimsHydro;
        if (hydro != 0)
            anim = 0;
    }

    if (anim == 0 || anim->animation == -1)
        goto notFound;

    cursor = anim;
    do {
        if (key == cursor->key) {
            *outAnimation = anim->animation;
            return 1;
        }

        cursor++;
        anim++;
    } while (cursor->animation != -1);

notFound:
    *outAnimation = 0;
    return 0;
}

void Hero_TransBackpackAnim(int32_t animation, int32_t frame, float blendFrames)
{
    if (Hero.items[3].state != 2)
        return;

    MobyInstance *backpack = Hero.items[3].moby;
    MobyInstance *backpackExtra = Hero.items[3].moby2;
    if (backpack == 0 || backpackExtra == 0)
        return;

    int32_t first;
    int32_t second;
    if (Hero_GetBackpackAnim(animation, &first, &second) != 0 && animation != 0) {
        if (backpack->animationId == first)
            return;

        MB_transAnim(backpack, first, frame, (int32_t)blendFrames);
        MB_transAnim(backpackExtra, second, frame, (int32_t)blendFrames);
        return;
    }

    int32_t allowed = 1;
    if (Hero.stateType == 0 && Hero_GetBackpackAnimTable(backpack->animationId, &animation) != 0) {
        if (animation == 0)
            allowed = 0;
    }

    if (!allowed)
        return;

    int32_t blend = FastScaleRoundInt(7);
    if (Hero.prevState == 8 && Hero_GetGadgetMoby(3) == GADGET_HELI_PACK)
        blend = FastScaleRoundInt(19);

    if (backpack->animationId != 1)
        MB_transAnim(backpack, 1, 0, blend);

    if (backpackExtra->animationId != 1)
        MB_transAnim(backpackExtra, 1, 0, blend);
}

int32_t Hero_GetBackpackAnim(int32_t animation, int32_t *first, int32_t *second)
{
    int32_t choices[20];
    int32_t count = 0;
    int32_t heroAnimation = Hero_GetAnim(animation);
    HeroBackpackAnim *table;

    if (Hero_GetGadgetMoby(3) == GADGET_HELI_PACK)
        table = HeroBackpackAnimsHeli;

    else if (Hero_GetGadgetMoby(3) == GADGET_ROCKET_PACK)
        table = HeroBackpackAnimsThruster;

    else {
        table = HeroBackpackAnimsHydro;

        if (Hero_GetGadgetMoby(3) != GADGET_HYDRO_PACK)
            table = 0;
    }

    if (table) {
        for (int32_t index = 0; table[index].animation != -1; index++) {
            if (heroAnimation == table[index].animation)
                choices[count++] = index;
        }
    }

    if (count) {
        int32_t choice = MB_randRangeInt(0, count - 1);
        int32_t index = choices[choice];
        *first = table[index].key;
        *second = table[index].unk3;
        return 1;
    }

    *first = 1;
    return 0;
}

void Hero_SyncBackpackAnimSpeed(void)
{
    int32_t animation;
    int32_t secondAnimation;
    if (Hero.type == HERO_TYPE_RATCHET && Hero.items[3].state == 2) {
        if (Hero_GetBackpackAnim(Hero.moby->animationId, &animation, &secondAnimation)) {
            if (Hero.items[3].moby)
                Hero.items[3].moby->animIScale = Hero.animSpeed;
            if (Hero.items[3].moby2)
                Hero.items[3].moby2->animIScale = Hero.animSpeed;
        }
    }
}

void Hero_ClearBoardMoby(void)
{
    Hero.animLinkMoby = 0;
    Hero.animLinkTable = 0;
}

// Pairs of (animation, board animation), terminated by an animation of -1.
extern int16_t *BoardAnimTable[];

int32_t Hero_GetBoardAnim(int32_t animation, int32_t *boardAnimation)
{
    int16_t *table = BoardAnimTable[0];
    int16_t *pair;

    if (table == 0)
        return 0;

    if (table[0] != -1) {
        pair = table;

        do {
            if (animation == pair[0]) {
                *boardAnimation = pair[1];

                return 1;
            }

            pair += 2;
        } while (pair[0] != -1);
    }

    *boardAnimation = 0;

    return 0;
}

void Hero_TransBoardAnim(int32_t animation, int32_t frame, float blend)
{
    if (Hero.animLinkMoby && Hero.animLinkTable) {
        int32_t boardAnimation;
        if (Hero_GetBoardAnim(animation, &boardAnimation))
            MB_transAnim(Hero.animLinkMoby, boardAnimation, frame, (int32_t)blend);
        else if (Hero.animLinkMoby->animationId)
            MB_transAnim(Hero.animLinkMoby, 0, 0, FastScaleRoundInt(7));
    }
}

int32_t Hero_GetBoardAnim(int32_t animation, int32_t *boardAnimation);

void Hero_SyncBoardAnimSpeed(void)
{
    int32_t boardAnimation;

    if (Hero.animLinkMoby && Hero.animLinkTable && Hero_GetBoardAnim(Hero.moby->animationId, &boardAnimation))
        Hero.animLinkMoby->animIScale = Hero.animSpeed;
}

void Hero_SyncBoardAnimFrame(void)
{
    MobyInstance *moby = Hero.animLinkMoby;
    if (moby) {
        moby->animSpeed = Hero.animFrameRate;
        MobySeq **sequences = moby->pClass->animations;
        MobySeq **previous = &sequences[moby->updateId];
        MobySeq **current = &sequences[moby->animationId];
        moby->animationBlend = Hero.moby->animationBlend;
        moby->previousAnimationFrame = Hero.moby->animationFrame;
        moby->animationFrame = Hero.moby->animationFrame;
        moby->pPreviousAnimationData = (*previous)->frames[moby->previousAnimationFrame];
        moby->pCurrentAnimationData = (*current)->frames[moby->animationFrame];
    }
}

void Hero_TransAnim(int32_t animation, int32_t frame, float blend)
{
    HeroState *blendState;
    HeroState *dispatchState;
    HeroState *hero = &Hero;
    MobyInstance *moby = hero->moby;
    int32_t cacheSlot;
    Vec4 *cachePosition;

    if (hero->animFlags & MOBY_ANIMATION_ENDED)
        moby->animationBlend = 0.0f;

    if (optMirrorAnim != 0) {
        if (animation == 0x31)
            animation = 0x32;

        else if (animation == 0x32)
            animation = 0x31;
    }

    cacheSlot = AnimCache_Register(moby);
    if (cacheSlot >= 0) {
        InterpolateAnimation(moby, cacheSlot | 0x300);
        FlushCache(0);
        cachePosition = &AnimationCachePositions[cacheSlot];
        CopyVec4Inline(cachePosition, (Vec4 *)&moby->bSphere);
        if (moby->updateId != 0xFF)
            moby->previousAnimationId = moby->updateId;

        CopyVec4Inline(cachePosition, &moby->transform.v3);
        moby->updateId = 0xFF;
        moby->previousAnimationFrame = cacheSlot;
    }
    moby->animationFrame = frame;
    moby->animationId = animation;
    UpdateMobyFrameData(moby);
    blendState = &Hero;
    blendState->animSpeed = 1.0f;
    if (blend > 0.0f) {
        blendState->animFrameRate = 1.0f / blend;
        moby->animationBlend = 0.0f;
        blendState->animBlendCurve = -1;
    }

    else {
        blendState->animFrameRate = 1.0f;
        blendState->animBlendCurve = FastFloatToInt(-blend) - 1;
        blendState->animBlendStep = 0;
        moby->animationBlend = 0.0f;
    }

    Hero_ClearNextAnim();
    dispatchState = &Hero;
    moby->soundDesired = moby->pClass->animations[animation]->sound;
    dispatchState->animChanging = 1;
    if (blend < 0.0f)
        blend = HeroAnimBlendFrames[dispatchState->animBlendCurve];

    if (dispatchState->type == HERO_TYPE_RATCHET)
        Hero_TransBackpackAnim(animation, frame, blend);

    Hero_ClearBoardMoby();
    if (dispatchState->animLinkMoby != 0)
        Hero_TransBoardAnim(animation, frame, blend);
}


void UpdateMobyFrameData(MobyInstance *moby);

void Hero_SnapAnim(int32_t animation, int32_t frame)
{
    MobyInstance *moby = Hero.moby;

    moby->animationFrame = frame + 1;
    moby->updateId = animation;
    moby->animationId = animation;
    moby->previousAnimationFrame = frame;
    moby->animationBlend = 0.0f;

    UpdateMobyFrameData(moby);
}

void Hero_SetNextAnimFrame(int32_t animation, int32_t frame)
{
    if (animation >= 0) {
        MobyInstance *moby = Hero.moby;
        if (frame < moby->pClass->animations[moby->animationId]->frameCount) {
            Hero.nextAnimation = animation;
            Hero.nextAnimationFrame = frame;
        }
    }
}

void Hero_ClearNextAnim(void)
{
    Hero.nextAnimation = -1;
    Hero.queuedFrameRequest = 0;
}

void Hero_SetNextAnimBlend(int32_t frames)
{
    if (frames == -1)
        frames = FastScaleRoundInt(5);

    Hero.queuedFrameRequest = frames;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hero1", Hero_UpdateAnim);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hero1", func_00248264);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hero1", Hero_PredictLand);

void Hero_MakeInvisible(void)
{
    Hero.ratchetMoby->modeBits |= DISABLED;

    for (int32_t slot = 0; slot < 7; slot++) {
        // Steps the whole Hero by one item slot so items[0] lands on items[slot].
        HeroState *slotView = (HeroState *)((char *)&Hero + slot * sizeof(HeroItemSlot));

        if (slotView->items[0].moby)
            slotView->items[0].moby->modeBits |= DISABLED;

        if (slotView->items[0].moby2)
            slotView->items[0].moby2->modeBits |= DISABLED;
    }

    if (Hero.items[3].moby3)
        Hero.items[3].moby3->modeBits |= DISABLED;

    if (Hero.type == HERO_TYPE_CLANK) {
        if (Hero.clankGlowMoby)
            Hero.clankGlowMoby->modeBits |= DISABLED;
    }

    if (Hero.items[0].itemId == 8) {
        MobyInstance *gadgetMoby = Hero.items[0].moby;
        if (gadgetMoby && gameMode == GAME_MODE_NORMAL && gadgetMoby->state != 0)
            gadgetMoby->modeBits &= ~0x41;
    }
}

void Hero_MakeVisible(void)
{
    enum { HERO_ITEM_HIDDEN_MODE = DISABLED | UNK_40 };
    Hero.ratchetMoby->modeBits &= ~DISABLED;

    for (int32_t slot = 0; slot < 7; slot++) {
        HeroState *slotView = (HeroState *)((char *)&Hero + slot * sizeof(HeroItemSlot));

        if (slotView->items[0].moby)
            slotView->items[0].moby->modeBits &= ~DISABLED;

        if (slotView->items[0].moby2)
            slotView->items[0].moby2->modeBits &= ~DISABLED;
    }

    if (Hero.items[3].moby3)
        Hero.items[3].moby3->modeBits &= ~DISABLED;

    if (Hero.type == HERO_TYPE_CLANK) {
        if (Hero.clankGlowMoby)
            Hero.clankGlowMoby->modeBits &= ~DISABLED;
    }

    if (Hero.hasClank) {
        if (Hero.items[3].moby)
            Hero.items[3].moby->modeBits |= HERO_ITEM_HIDDEN_MODE;

        if (Hero.items[3].moby2)
            Hero.items[3].moby2->modeBits |= HERO_ITEM_HIDDEN_MODE;

        if (Hero.items[3].moby3)
            Hero.items[3].moby3->modeBits |= HERO_ITEM_HIDDEN_MODE;
    }

    if ((Hero.inSpecialMoveState && Hero.items[0].itemId == GADGET_WRENCH) || Hero.handItemHidden) {
        if (Hero.items[0].moby)
            Hero.items[0].moby->modeBits |= HERO_ITEM_HIDDEN_MODE;
    }
}

enum { HERO_MOBY_HIDDEN = 1 };

void Hero_HideHeroMoby(void)
{
    Hero.moby->modeBits |= HERO_MOBY_HIDDEN;
}

void Hero_ShowHeroMoby(void)
{
    Hero.moby->modeBits &= ~HERO_MOBY_HIDDEN;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hero1", func_00248918);

void Hero_SetTiltWobbleParams(float randomBase, float randomHalfRange, int16_t updates, uint8_t count, uint8_t setFlags, uint8_t clearFlags)
{
    Hero.items[6].effectUpdatesLeft = updates;
    Hero.items[6].effectCountPerPoint = count;
    Hero.items[6].effectFlags = (Hero.items[6].effectFlags & ~clearFlags) | setFlags;
    Hero.items[6].effectRandomBase = randomBase;
    Hero.items[6].effectRandomHalfRange = randomHalfRange;
}

float Hero_GetThrustRelativeToGravity(void)
{
    Mtx4 rotation;
    Vec4 heading;
    Vec4 zAngles;
    Vec4 yAngles;

    heading.x = FastAngleSinF(0.0f);
    heading.y = FastAngleCosF(0.0f);
    heading.z = 0.0f;
    FastEulerToMtx1(&rotation, &Hero.rotation);
    HeroState *hero = &Hero;
    FastTransformVec4(&heading, &heading, &rotation);
    if (hero->groundNormal.x != 0.0f || hero->groundNormal.y != 0.0f) {
        Vec4 reference = hero->groundNormal;
        FastVecZero(&zAngles);
        FastVecZero(&yAngles);
        zAngles.z = -FastArcTan(hero->groundNormal.x, hero->groundNormal.y);
        FastEulerToMtx1(&rotation, &zAngles);
        FastTransformVec4(&heading, &heading, &rotation);
        FastTransformVec4(&reference, &reference, &rotation);
        yAngles.y = -FastArcTan(reference.z, reference.x);
        FastEulerToMtx1(&rotation, &yAngles);
        FastTransformVec4(&heading, &heading, &rotation);
        zAngles.z = -zAngles.z;
        FastEulerToMtx1(&rotation, &zAngles);
        FastTransformVec4(&heading, &heading, &rotation);
    }

    return FastArcTan(heading.x, heading.y);
}


int32_t Hero_GetSpecialPadState(void)
{
    HeroState *hero = &Hero;
    int32_t state = hero->state;
    int32_t onMagnerail = hero->onMagnerail;

    if (state == HERO_STATE_MAGNE_WALK || state == HERO_STATE_MAGNE_JUMP || state == HERO_STATE_MAGNE_ATTACK || (hero->onMagnetGround != 0 && UnlockableItems[GADGET_MAGNE_BOOTS] != 0 && state == 0 && hero->framesNotGrounded < FastScaleRoundInt(4)))
        onMagnerail = 1;

    return onMagnerail;
}

void Hero_AddGravity(Vec4 *out, Vec4 *vector, float scale)
{
    Vec4 gravity;

    switch (Hero.gravityMode) {
    case 0:
        out->z = vector->z - scale;
        return;

    case 1:
        FastVec3Normalize(&gravity, &Hero.groundNormal, -scale);
        FastVec3Add(out, vector, &gravity);
        break;

    case 2:
        if (Hero.state == HERO_STATE_BOARD && Hero.framesNotGrounded == 0) {
            FastVec3Normalize(&gravity, &Hero.groundNormal, -scale);
        } else {
            FastVec3Normalize(&gravity, &ParticleProximityAxis, scale);
        }

        FastVec3Add(out, vector, &gravity);
        break;
    }
}

void FastVecZero(Vec4 *vector);
void FastTransformVec4(Vec4 *out, Vec4 *in, Mtx4 *matrix);
void FastVec3Add(Vec4 *out, Vec4 *first, Vec4 *second);

void Hero_GetPolarOffset(Vec4 *out, float x, float y, float z)
{
    out->x = FastAngleSinF(y) * x;
    out->y = FastAngleCosF(y) * x;
    out->z = z;

    FastTransformVec4(out, out, &Hero.mtx);
    FastVec3Add(out, out, &Hero.position);
}

void FastVecZero(Vec4 *vector);
void FastTransformVec4(Vec4 *out, Vec4 *in, Mtx4 *matrix);
void FastVec3Add(Vec4 *out, Vec4 *first, Vec4 *second);

void Hero_GetHeroRelativePos(Vec4 *out, float x, float y, float z)
{
    FastVecZero(out);
    out->x = x;
    out->y = y;
    out->z = z;

    FastTransformVec4(out, out, &Hero.mtx);
    FastVec3Add(out, out, &Hero.position);
}

void Hero_AddGravity(float amount, float *out, float *in);

void Hero_SubGravity(float amount, float *out, float *in)
{
    Hero_AddGravity(-amount, out, in);
}

void Hero_ToWorldVector(Vec4 *out, Vec4 *position, float distance)
{
    Mtx4 matrix;
    Vec4 offset;
    switch (Hero.gravityMode) {
    case 0:
        CopyVec4Inline(out, position);
        out->x += FastAngleSinF(Hero.moby->rotation.z) * distance;
        out->y += FastAngleCosF(Hero.moby->rotation.z) * distance;
        break;
    case 1:
    case 2:
        offset.x = FastAngleSinF(0.0f) * distance;
        offset.y = FastAngleCosF(0.0f) * distance;
        offset.z = 0.0f;
        FastEulerToMtx1(&matrix, &Hero.moby->rotation);
        FastTransformVec4(&offset, &offset, &matrix);
        FastVec3Add(out, position, &offset);
        break;
    }
}

void Hero_ToWorldPos(Vec4 *out, Vec4 *position, float height)
{
    Mtx4 matrix;
    Vec4 offset;
    switch (Hero.gravityMode) {
    case 0:
        CopyVec4Inline(out, position);
        out->z += height;
        break;
    case 1:
    case 2:
        FastVecZero(&offset);
        offset.z = height;
        FastEulerToMtx1(&matrix, &Hero.moby->rotation);
        FastTransformVec4(&offset, &offset, &matrix);
        FastVec3Add(out, position, &offset);
        break;
    }
}

void Hero_ForwardComponent(Vec4 *out, Vec4 *vector)
{
    Vec4 normal;
    switch (Hero.gravityMode) {
    case 0:
        CopyVec4Inline(out, vector);
        out->z = 0.0f;
        break;
    case 1:
        FastVec3Normalize(&normal, &Hero.groundNormal, 1.0f);
        FastVec3Scale(&normal, &normal, FastVec3Dot(&normal, vector));
        FastSubVec3(out, vector, &normal);
        break;
    case 2:
        FastVec3Scale(&normal, &Hero.gravityDir, FastVec3Dot(&Hero.gravityDir, vector));
        FastSubVec3(out, vector, &normal);
        break;
    }
}

float Hero_RelativeXYLength(Vec4 *vector)
{
    Mtx4 matrix;
    Mtx4 inverse;
    Vec4 relative;
    switch (Hero.gravityMode) {
    case 0:
        return FastVec3Length(&vector->x);
    case 1:
    case 2:
        FastEulerToMtx1(&matrix, &Hero.moby->rotation);
        FastMtx3Transpose(&inverse, &matrix);
        FastTransformVec4(&relative, vector, &inverse);
        return FastVec3Length(&relative.x);
    }

    return 0.0f;
}

float Hero_RelativeZComponent(Vec4 *vector)
{
    Mtx4 matrix;
    Vec4 up;
    switch (Hero.gravityMode) {
    case 0:
        return vector->z;
    case 1:
    case 2:
        FastVecZero(&up);
        up.z = 1.0f;
        FastEulerToMtx1(&matrix, &Hero.moby->rotation);
        FastTransformVec4(&up, &up, &matrix);
        return FastVec3Dot(&up, vector);
    }

    return 0.0f;
}

void Hero_ToHeroRelative(Vec4 *out, Vec4 *vector, float height)
{
    switch (Hero.gravityMode) {
    case 0:
        CopyVec4Inline(out, vector);
        out->z = height;
        break;
    case 1:
    case 2:
        FastTransformVec4(out, vector, &Hero.gravityMtx);
        out->z = height;
        FastTransformVec4(out, out, &Hero.mtx);
        break;
    }
}

void Hero_SetRelativeZ(Vec4 *out, Vec4 *vector, float height)
{
    switch (Hero.gravityMode) {
    case 0:
        FastVec3RSqrtScale(out, vector, height);
        break;
    case 1:
    case 2:
        FastTransformVec4(out, vector, &Hero.gravityMtx);
        FastVec3RSqrtScale(out, out, height);
        FastTransformVec4(out, out, &Hero.mtx);
        break;
    }
}

float Hero_GetJumpPeak(Vec4 *position, Vec4 *velocity, int32_t *frames, float gravity)
{
    switch (Hero.gravityMode) {
    case 0: {
        int32_t peakFrame = FastFloatToInt(velocity->z / gravity);
        float time = FastIntToFloat(peakFrame);
        float falling = FastIntToFloat((peakFrame * peakFrame + peakFrame) >> 1);
        float height = position->z + velocity->z * time - falling * gravity;
        if (frames)
            *frames = peakFrame;

        return height;
    }
    case 1:
    case 2: {
        int32_t peakFrame = FastFloatToInt(Hero_RelativeZComponent(velocity) / gravity);
        if (frames)
            *frames = peakFrame;

        return position->z + velocity->z * 0.5f;
    }
    }

    return 0.0f;
}

float Hero_RelativeZAngle(Vec4 *vector)
{
    Vec4 relative;
    switch (Hero.gravityMode) {
    case 0:
        return FastArcTan(vector->z, FastVec3Length(&vector->x));
    case 1:
    case 2:
        CopyVec4Inline(&relative, vector);
        FastTransformVec4(&relative, &relative, &Hero.gravityMtx);
        return FastArcTan(relative.z, FastVec3Length(&relative.x));
    }

    return 0.0f;
}

int32_t hero_ConsumeAmmo(int32_t item, int32_t count)
{
    if (item == -1)
        item = Hero.items[0].itemId;
    if (!VendorPrices[item].maxAmmo)
        return 1;
    int32_t ammo = WeaponAmmo[item];
    if (ammo < count)
        return 0;
    WeaponAmmo[item] = ammo - count;
    WeaponAmmoConsumed[item] += count;
    return 1;
}

int32_t hero_GiveAmmo(int32_t item, int32_t count)
{
    WeaponAmmo[item] += count;
    if (VendorPrices[item].maxAmmo) {
        int32_t excess = WeaponAmmo[item] - VendorPrices[item].maxAmmo;
        if (excess > 0) {
            WeaponAmmo[item] = VendorPrices[item].maxAmmo;
            return excess;
        }
    }
    return 0;
}

int32_t Hero_GetWeaponAmmo(int32_t item)
{
    if (item == -1)
        item = Hero.items[0].itemId;

    if (!VendorPrices[item].maxAmmo)
        return 1;

    return WeaponAmmo[item];
}

void Hero_StartHit(Vec4 *position, int32_t option, float rotation)
{
    CopyVec4Inline(&Hero.targetPose, position);
    Hero.targetPose.w = rotation;
    Hero.stateEntryOption = option;

    if ((uint32_t)(Hero.state - HERO_STATE_WALK_TO_POS) >= 3)
        Hero_InitBodyState(HERO_STATE_WALK_TO_POS, 1);
}

int32_t Hero_GetSpecialStateKind(void)
{
    switch (Hero.state) {
    case HERO_STATE_WALK_TO_POS:
    case HERO_STATE_SKID_TO_POS:
        return 1;
    case HERO_STATE_IDLE_TO_POS:
        return 2;
    default:
        return 0;
    }
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hero1", Hero_MoveWithPlatform);

int32_t MB_CollideSplineWall(int32_t spline, float radius, Vec4 *position, Vec4 *out);

void Hero_CollideSplineWall(void)
{
    if (MB_CollideSplineWall(Hero.splineWall, Hero.collRadius, &Hero.position, &Hero.position))
        Hero.splineWallHitTimer = 4;
}

void Hero_UpdateManipulatorSpin(void)
{
    MobyInstance *slot4Moby, *slot4SecondaryMoby, *slot5Moby;
    int32_t targetColor;
    slot4Moby = Hero.items[4].moby;
    if (slot4Moby) {
        if (gameMode == GAME_MODE_SCENE)
            Hero.item4GlowPhase = FastAddRots(Hero.item4GlowPhase, frameTime * 1.2217305f);

        else
            Hero.item4GlowPhase = FastAddRots(Hero.item4GlowPhase, frameTime * 2.0943952f);
        slot4Moby->glowRgba = FastTweenColor(0xD2D2D2, 0x285050, FastAngleCosF(Hero.item4GlowPhase) * 0.5f + 0.5f);
    }

    slot4SecondaryMoby = Hero.items[4].moby2;
    if (slot4SecondaryMoby) {
        if (gameMode != GAME_MODE_SCENE) {
            float phase;
            Hero.item4AltGlowPhase = phase = FastAddRots(Hero.item4AltGlowPhase, frameTime * 2.9670596f);
            targetColor = 0x1EE628;
            if (0.0f < phase && phase < 1.9198622f)
                targetColor = 0x1E1ED2;
            slot4SecondaryMoby->glowRgba = FastTweenColor(slot4SecondaryMoby->glowRgba, targetColor, 0.07f);
        }

        else {
            float phase;
            Hero.item4AltGlowPhase = phase = FastAddRots(Hero.item4AltGlowPhase, frameTime * 1.5707964f);
            slot4SecondaryMoby->glowRgba = FastTweenColor(0x1E1ED2, 0x1E1E50, FastAngleCosF(phase) * 0.5f + 0.5f);
        }
    }

    slot5Moby = Hero.items[5].moby;
    if (slot5Moby) {
        if (gameMode == GAME_MODE_SCENE)
            Hero.item5GlowPhase = FastAddRots(Hero.item4AltGlowPhase, frameTime * 1.3962634f);

        else
            Hero.item5GlowPhase = FastAddRots(Hero.item4AltGlowPhase, frameTime * 1.9198622f);
        slot5Moby->glowRgba = FastTweenColor(0xAAC8AA, 0x965050, FastAngleCosF(Hero.item5GlowPhase) * 0.5f + 0.5f);
        if (slot5Moby) {
            if (!Hero.item5Manipulator.state)
                AttachManipulator(slot5Moby, 0, &Hero.item5Manipulator);

        else
                FastQuatToEuler(&Hero.item5Manipulator.q, Hero.item5GlowPhase, 0);
        }
    }
}


void Hero_UpdateGadgetsInScene(MobyInstance *moby)
{
    if (gameMode == GAME_MODE_SCENE || gameMode == 6) {
        for (int32_t index = 0; index < SceneLoad.mobyCount; index++) {
            MobyInstance *sceneMoby = SceneLoad.mobys[index];
            if ((uint32_t)(sceneMoby->oClass - 0x509) < 2)
                sceneMoby->modeBits |= DISABLE_Z_WRITE;
        }

        Hero_GetJoint9Mtx(moby);
        Hero_UpdateGadgetMobys();
        Hero_UpdateManipulatorSpin();

        HeroState *hero = &Hero;
        if (hero->items[4].moby)
            hero->items[4].moby->modeBits &= ~DISABLED;

        if (hero->items[4].moby2)
            hero->items[4].moby2->modeBits &= ~DISABLED;

        if (hero->items[5].moby)
            hero->items[5].moby->modeBits &= ~DISABLED;
    }
}

extern uint8_t SceneScratchA[];

// Applies the hero's head scale to the moby in a scene or in space, and in a few levels to the
// scene mobys that follow their class scale.
void Hero_UpdateInScene(MobyInstance *moby)
{
    float scale = HeroHeadScale;
    if (gameMode == GAME_MODE_SPACE && scale > 1.33f)
        scale = 1.33f;

    Manipulator *manipulator = (Manipulator *)SceneScratchA;
    if (manipulator->state == 0) {
        AttachManipulator(moby, 0x18, manipulator);
        manipulator->scale.x = scale;
        manipulator->scale.y = scale;
        manipulator->scale.z = scale;
    }

    int32_t level = Level;
    if (level == 2 || level == 9 || level == 11 || level == 13) {
        for (int32_t index = 0; index < SceneLoad.mobyCount; index++) {
            MobyInstance *sceneMoby = SceneLoad.mobys[index];
            if (sceneMoby != 0) {
                int16_t oClass = sceneMoby->oClass;
                if (oClass == 0x1B1 || oClass == 0x50A || oClass == 0x509)
                    sceneMoby->scale = sceneMoby->pClass->scale * scale;
            }
        }
    }

    Hero_UpdateGadgetsInScene(moby);
}

void Hero_SnapMobyToBonePose(MobyInstance *sourceMoby, MobyInstance *destinationMoby)
{
    Mtx4 bone;

    GetMobyJointMatrix(sourceMoby, 4, &bone);
    CopyVec4Inline(&destinationMoby->pos, &bone.v3);
    FastMtx4Copy(&destinationMoby->transform, &bone);
    PostUpdateMobyBsphere(destinationMoby);

    if ((int16_t)destinationMoby->oClass == OCLASS_SONIC_SUMMONER)
        Hero_BuildPoseFromJoints(SummonerPoseJoints, AttachmentPoseBuffer, destinationMoby->pClass, 6, sourceMoby);

    else
        Hero_BuildPoseFromJoints(AttachmentPoseJoints, AttachmentPoseBuffer, destinationMoby->pClass, 0, sourceMoby);

    destinationMoby->animationState = 0;
    destinationMoby->pPreviousAnimationData = AttachmentPoseBuffer;
    destinationMoby->animationBlend = 0.0f;
    destinationMoby->pCurrentAnimationData = AttachmentPoseBuffer;
}


void SetPositionAfterMovie(void)
{
    Vec4 position;
    FastVec3Scale(&position, &Hero.mtx.v0, -0.75f);
    FastVec3Add(&position, &position, &Hero.position);
    position.z += 0.5f;
    position.z = MB_CollLineDown(&position, 0.5f, 0);
    if (FastAbsF(Hero.position.z - position.z) > 0.3f)
        return;
    Hero_StartHit(&Hero.position, 1, Hero.rotation.z);
    CopyVec4Inline(&Hero.position, &position);
}

int32_t Hero_RegisterHealthHud(void)
{
    return RegisterHUDCallback(1, 0x7535, HudEntry_InitNanotech, HudEntry_DrawIcon, Draw_NanotechUI, &Hero.health, 8);
}

int32_t Hero_FindHudEntry(int32_t id)
{
    int32_t index;
    for (index = 0; Hud.icons[index].id != 0xffff && Hud.icons[index].id != id; index++)
        ;
    return index;
}
