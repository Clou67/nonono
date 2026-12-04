#include "stdint.h"
#include "common.h"
#include "gameglobals.h"
#include "vuchain.h"
#include "music.h"
#include "draw.h"
#include "update.h"
#include "wad.h"
#include "hero.h"
#include "memcard.h"
#include "movie.h"
#include "sound.h"
#include "sce.h"
#include "fastfunc.h"
#include "pad.h"
#include "mobyutil.h"

int32_t ControllerIdleFrames = 0;

void update_stub(void)
{
}

extern int32_t HudSelectorSuppressed[];
extern int32_t DrawSdata15F2F0;
extern int32_t DrawSdata15F2F4;
extern int32_t LameShadowCount;

void ResetGameCounters(void)
{
    MobyFnListCnt = 0;
    HudSelectorSuppressed[0] = 0;
    PreDrawCnt = 0;
    PostPreDrawCnt = 0;
    PostDrawCnt = 0;
    LameShadowCount = 0;
    DrawSdata15F2F0 = 0;
    DrawSdata15F2F4 = 0;
}

void UpdateGameCounters(void)
{
    if (padState.bits != 0 || padState.analog[2] != 0.0f || padState.analog[3] != 0.0f || padState.analog[0] != 0.0f || padState.analog[1] != 0.0f)
        ControllerIdleFrames = 0;

    else
        ControllerIdleFrames++;

    worldUpdateTime++;
    TotalPlayTime++;
    if (CountAdaptiveBolts != 0) {
        if (ControllerIdleFrames < (int32_t)((float)FastScaleRoundInt(15) * 60.0f))
            AdaptiveBoltFrames++;
    }
}


INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/update", UpdateGameplay);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/update", mode_movieUnInit);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/update", mode_sceneUnInit);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/update", UpdateSceneCamera);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/update", UpdateInLevelMovie);

void PlayInfobotMovie(int32_t movie)
{
    int32_t sector;
    int32_t length;
    if (movie < 0)
        return;

    if (videoModePal) {
        sector = bootAssets.palInfobotMovies[movie].offset;
        length = bootAssets.palInfobotMovies[movie].length;
    }

    else {
        sector = bootAssets.infobotMovies[movie].offset;
        length = bootAssets.infobotMovies[movie].length;
    }

    if (!Hero.health)
        HandleHeroDeath();

    else if (!Hero.outOfBounds)
        StartMovie(sector, length, gameLanguage);
}

void PlayHelpMovie(int32_t movie)
{
    int32_t sector;
    int32_t length;
    if (movie < 0)
        return;

    if (videoModePal) {
        sector = bootAssets.palHelpMovies[movie].offset;
        length = bootAssets.palHelpMovies[movie].length;
    }

    else {
        sector = bootAssets.helpMovies[movie].offset;
        length = bootAssets.helpMovies[movie].length;
    }

    StartMovie(sector, length, 0);
}

void PlaySpecialMovie(int32_t movie)
{
    int32_t sector;
    int32_t length;
    if (movie < 0)
        return;

    if (videoModePal) {
        sector = bootAssets.palSpecialMovies[movie].offset;
        length = bootAssets.palSpecialMovies[movie].length;
    }

    else {
        sector = bootAssets.specialMovies[movie].offset;
        length = bootAssets.specialMovies[movie].length;
    }

    StartMovie(sector, length, gameLanguage);
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/update", StartMovie);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/update", mode_cinematicInit);

void UpdateCinematic(void)
{
    FlushCache(0);
    sound_StopAllSounds();
    music_Stop();
    snd_StreamSafeCdSync(0);

    while (g_memcard.stage >= MC_STAGE_FORMAT || g_memcard.nextstage >= 0)
        memcard_Update();

    playMpegMovie(PendingMovieSector, PendingMovieLength, (uint8_t *)(((int32_t)PendingMovieDecoderMemory + 0x3F) & ~0x3F), (MoviePlayer *)(((int32_t)PendingMoviePlayerMemory + 0x3F) & ~0x3F), PendingMovieLanguage);
    sceCdSync(0);
    mode_cinematicInit();
}

void mode_creditsInit(void)
{
    music_Sync(0);
    FadeToBlack(8);

    CutscenePlaying = 1;
    screenFade = 1.0f;
    gameMode = GAME_MODE_CREDITS;
    FastMemSet(&Credits, 0, sizeof(Credits));

    vu1_bufSize -= 0xE0000;
    Credits.firstBuffer = MemSlots.vu1_chain[0] + vu1_bufSize;
    Credits.secondBuffer = MemSlots.vu1_chain[1] + vu1_bufSize;

    if (videoModePal)
        music_LoadFile(Credits.firstBuffer, bootAssets.palCreditsSlides[Credits.slide].offset, bootAssets.palCreditsSlides[Credits.slide].length);

    else
        music_LoadFile(Credits.firstBuffer, bootAssets.creditsSlides[Credits.slide].offset, bootAssets.creditsSlides[Credits.slide].length);

    music_Sync(1);
    Credits.slide++;

    if (videoModePal)
        music_LoadFile(Credits.secondBuffer, bootAssets.palCreditsSlides[Credits.slide].offset, bootAssets.palCreditsSlides[Credits.slide].length);

    else
        music_LoadFile(Credits.secondBuffer, bootAssets.creditsSlides[Credits.slide].offset, bootAssets.creditsSlides[Credits.slide].length);
}

void mode_creditsUnInit(void)
{
    VU1_syncChain(1);
    FadeToBlack(12);
    music_StopLoad();

    gameMode = GAME_MODE_NORMAL;
    CutscenePlaying = 1;
    screenFade = 0.0f;
    VU1_setBufSizeByLevel();
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/update", UpdateCredits);
