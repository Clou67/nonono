#include "common.h"
#include "gameglobals.h"
#include "vuchain.h"
#include "music.h"
#include "draw.h"
#include "update.h"
#include "wad.h"
#include "hero.h"

void update_stub(void)
{
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/update", ResetGameCounters);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/update", UpdateGameCounters);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/update", UpdateGameplay);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/update", mode_movieUnInit);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/update", mode_sceneUnInit);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/update", UpdateSceneCamera);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/update", UpdateInLevelMovie);

void PlayInfobotMovie(int movie)
{
    int sector;
    int length;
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

void PlayHelpMovie(int movie)
{
    int sector;
    int length;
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

void PlaySpecialMovie(int movie)
{
    int sector;
    int length;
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

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/update", UpdateCinematic);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/update", mode_creditsInit);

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
