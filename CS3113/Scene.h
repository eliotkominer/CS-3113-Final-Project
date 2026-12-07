#ifndef SCENE_H
#define SCENE_H

#include "ShaderProgram.h"

constexpr int LEVEL_WIDTH = 20;
constexpr int LEVEL_HEIGHT = 12;

// tilesets go floor, desk, wall
constexpr int FLOOR = 1;
constexpr int DESK = 2;
constexpr int WALL = 3;
// desks turned sideways, not in the tileset
constexpr int DESK_VERTICAL = 4;

constexpr float DESK_LENGTH = 48.0f;
constexpr float DESK_DEPTH = 40.0f;

constexpr float TILE_DIMENSION = 48.0f;
constexpr float PLAYER_WIDTH = 36.0f;
constexpr float PLAYER_HEIGHT = 44.0f;
constexpr float COLLIDER_SIZE = 30.0f;

constexpr int MAX_HEALTH = 100;
constexpr int MAX_PROJECTILES = 10;

constexpr int PENCIL_DAMAGE = 8;
constexpr int TEST_DAMAGE = 12;
constexpr int PENCIL_SPEED = 550;
constexpr int TEST_SPEED = 400;
constexpr float PENCIL_COOLDOWN = 0.3f;
constexpr float TEST_COOLDOWN = 0.45f;

// pencil png is 66 x 18, test png is 15 x 18
constexpr Vector2 PENCIL_SIZE = { 44.0f, 12.0f };
constexpr Vector2 PENCIL_COLLIDER = { 14.0f, 12.0f };
constexpr Vector2 TEST_SIZE = { 30.0f, 36.0f };
constexpr Vector2 TEST_COLLIDER = { 22.0f, 26.0f };

constexpr int PRINCIPAL_SPEED = 70;
constexpr int PRINCIPAL_DAMAGE = 20;
constexpr float PRINCIPAL_HIT_COOLDOWN = 1.0f;

constexpr int RULER_DAMAGE = 15;
constexpr float RULER_REACH = 80.0f;
constexpr float RULER_SPIN_SPEED = 75.0f;
// ruler.png is drawn diagonally across its square
constexpr float RULER_SPRITE_SIZE = 64.0f;
constexpr float RULER_SPRITE_ANGLE = 45.0f;

constexpr float ROUND_END_DELAY = 3.5f;

// explosion sheet is 5 x 4, last 3 cells empty
constexpr int EXPLOSION_FRAMES = 17;
constexpr int EXPLOSION_COLUMNS = 5;
constexpr int EXPLOSION_ROWS = 4;
constexpr float EXPLOSION_FPS = 12.0f;
constexpr float EXPLOSION_SIZE = 220.0f;

constexpr float DEATH_ANIMATION_TIME = EXPLOSION_FRAMES / EXPLOSION_FPS;

enum Winner { NO_WINNER, STUDENT_WINS, TEACHER_WINS };

struct GameState
{
    // players are the first two solids, desks are the rest
    Entity *solids = nullptr;
    int solidCount = 0;

    // null so unused levels delete safely
    Entity *student = nullptr;
    Entity *teacher = nullptr;
    Entity *principal = nullptr;
    Entity *ruler = nullptr;

    Entity *pencils = nullptr;
    Entity *tests = nullptr;

    Map *map = nullptr;
    Map *floor = nullptr;

    Music bgm = {};
    Sound pencilSound = {};
    Sound testSound = {};
    Sound hitSound = {};
    Sound missSound = {};
    Sound eliminatedSound = {};
    Sound principalSound = {};
    Sound explosionSound = {};

    Texture2D explosionTexture = {};

    float studentContactTimer = 0.0f;
    float teacherContactTimer = 0.0f;

    // -1 means still alive
    float studentDeathTimer = -1.0f;
    float teacherDeathTimer = -1.0f;

    bool matchPoint = false;
    float rulerAngle = 0.0f;

    bool roundOver = false;
    float roundEndTimer = 0.0f;
    Winner winner = NO_WINNER;

    SceneID nextSceneID = NO_SCENE;
};

class Scene
{
protected:
    GameState   mGameState;
    Vector2     mOrigin;
    const char *mBGColourHexCode = "#000000";

    unsigned int mFloorData[LEVEL_WIDTH * LEVEL_HEIGHT];
    unsigned int mWallData[LEVEL_WIDTH * LEVEL_HEIGHT];

    // kept out of GameState so getState copies dont unload it
    ShaderProgram mHealthShader;

    void loadRound(unsigned int *levelData, const char *tilesetPath, const char *deskPath, const char *musicPath);
    void updateRound(float deltaTime);
    void renderRound();
    void unloadRound();

    void shoot(Entity *shooter, Entity *pool, int speed, float cooldown, Sound sound);
    void updateProjectiles(Entity *pool, Entity *target, int damage, float deltaTime);
    void checkPrincipal(Entity *player, float *contactTimer, float deltaTime);
    void updateRuler(float deltaTime);
    bool rulerTouches(Entity *player);
    void checkElimination();
    void updateDeath(Entity *player, float *deathTimer, float deltaTime);
    void renderDeath(Entity *player, float deathTimer);

public:
    Scene();
    Scene(Vector2 origin, const char *bgHexCode);
    // virtual so level destructors run
    virtual ~Scene() {}

    virtual void initialise() = 0;
    virtual void update(float deltaTime) = 0;
    virtual void render() = 0;
    virtual void shutdown() = 0;

    void setMatchPoint(bool matchPoint) { mGameState.matchPoint = matchPoint; }

    GameState   getState()           const { return mGameState;       }
    Vector2     getOrigin()          const { return mOrigin;          }
    const char *getBGColourHexCode() const { return mBGColourHexCode; }
};

#endif // SCENE_H
