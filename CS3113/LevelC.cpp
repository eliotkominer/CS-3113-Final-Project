#include "LevelC.h"

LevelC::LevelC() : Scene{ {}, nullptr } {}
LevelC::LevelC(Vector2 origin, const char *bgHexCode) : Scene{ origin, bgHexCode } {}

LevelC::~LevelC() { shutdown(); }

void LevelC::initialise()
{
    loadRound((unsigned int *) mLevelData, "assets/game/tileset_c.png", "assets/game/desk_c.png", "assets/game/music_c.mp3");
}

void LevelC::update(float deltaTime)
{
    updateRound(deltaTime);

    // delay is up, go to the next map
    if (mGameState.roundOver && mGameState.roundEndTimer <= 0.0f) mGameState.nextSceneID = LEVEL_A;
}

void LevelC::render()
{
    renderRound();
}

void LevelC::shutdown()
{
    unloadRound();
}
