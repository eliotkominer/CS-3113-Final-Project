#include "LevelB.h"

LevelB::LevelB() : Scene{ {}, nullptr } {}
LevelB::LevelB(Vector2 origin, const char *bgHexCode) : Scene{ origin, bgHexCode } {}

LevelB::~LevelB() { shutdown(); }

void LevelB::initialise()
{
    loadRound((unsigned int *) mLevelData, "assets/game/tileset_b.png", "assets/game/desk_b.png", "assets/game/music_b.mp3");
}

void LevelB::update(float deltaTime)
{
    updateRound(deltaTime);

    // delay is up, go to the next map
    if (mGameState.roundOver && mGameState.roundEndTimer <= 0.0f) mGameState.nextSceneID = LEVEL_C;
}

void LevelB::render()
{
    renderRound();
}

void LevelB::shutdown()
{
    unloadRound();
}
