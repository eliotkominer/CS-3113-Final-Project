#include "LevelA.h"

LevelA::LevelA() : Scene{ {}, nullptr } {}
LevelA::LevelA(Vector2 origin, const char *bgHexCode) : Scene{ origin, bgHexCode } {}

LevelA::~LevelA() { shutdown(); }

void LevelA::initialise()
{
    loadRound((unsigned int *) mLevelData, "assets/game/tileset_a.png", "assets/game/desk_a.png", "assets/game/music_a.mp3");
}

void LevelA::update(float deltaTime)
{
    updateRound(deltaTime);

    // delay is up, go to the next map
    if (mGameState.roundOver && mGameState.roundEndTimer <= 0.0f) mGameState.nextSceneID = LEVEL_B;
}

void LevelA::render()
{
    renderRound();
}

void LevelA::shutdown()
{
    unloadRound();
}
