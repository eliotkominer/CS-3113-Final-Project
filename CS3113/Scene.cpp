#include "Scene.h"

Scene::Scene() : mOrigin{ {} } {}

Scene::Scene(Vector2 origin, const char *bgHexCode)
    : mOrigin{ origin }, mBGColourHexCode{ bgHexCode }
{}

void Scene::loadRound(unsigned int *levelData, const char *tilesetPath, const char *deskPath, const char *musicPath)
{
    // fresh state each round
    mGameState = GameState();

    mGameState.bgm = LoadMusicStream(musicPath);
    SetMusicVolume(mGameState.bgm, 0.33f);
    PlayMusicStream(mGameState.bgm);

    mGameState.pencilSound = LoadSound("assets/game/pencil_throw.wav");
    mGameState.testSound = LoadSound("assets/game/test_throw.wav");
    mGameState.hitSound = LoadSound("assets/game/hit.wav");
    mGameState.missSound = LoadSound("assets/game/miss.wav");
    mGameState.eliminatedSound = LoadSound("assets/game/eliminated.wav");
    mGameState.principalSound = LoadSound("assets/game/principal_hit.wav");
    mGameState.explosionSound = LoadSound("assets/game/explosion.mp3");

    mGameState.explosionTexture = LoadTexture("assets/game/explosion.png");

    // the fragment shader does the flashing
    mHealthShader.load("shaders/vertex.glsl", "shaders/fragment.glsl");

    int deskCount = 0;

    for (int i = 0; i < LEVEL_WIDTH * LEVEL_HEIGHT; i++)
    {
        mFloorData[i] = FLOOR;
        // desks are entities now, so the map only keeps walls
        mWallData[i] = levelData[i] == WALL ? WALL : 0;
        if (levelData[i] == DESK || levelData[i] == DESK_VERTICAL) deskCount++;
    }

    // separate floor map so it never collides
    mGameState.floor = new Map(
        LEVEL_WIDTH, LEVEL_HEIGHT,
        (unsigned int *) mFloorData,
        tilesetPath,
        TILE_DIMENSION,
        3, 1,
        mOrigin
    );

    mGameState.map = new Map(
        LEVEL_WIDTH, LEVEL_HEIGHT,
        (unsigned int *) mWallData,
        tilesetPath,
        TILE_DIMENSION,
        3, 1,
        mOrigin
    );

    float studentX = mGameState.map->getLeftBoundary() + TILE_DIMENSION * 1.5f;
    float teacherX = mGameState.map->getRightBoundary() - TILE_DIMENSION * 1.5f;

    mGameState.solidCount = 2 + deskCount;
    mGameState.solids = new Entity[mGameState.solidCount];
    mGameState.student = &mGameState.solids[0];
    mGameState.teacher = &mGameState.solids[1];

    mGameState.student->setTexture("assets/game/student.png");
    mGameState.student->setPosition({ studentX, mOrigin.y });

    mGameState.teacher->setTexture("assets/game/teacher.png");
    mGameState.teacher->setPosition({ teacherX, mOrigin.y });

    for (int i = 0; i < 2; i++)
    {
        mGameState.solids[i].setScale({ PLAYER_WIDTH, PLAYER_HEIGHT });
        mGameState.solids[i].setColliderDimensions({ COLLIDER_SIZE, COLLIDER_SIZE });
        mGameState.solids[i].setSpeed(Entity::DEFAULT_SPEED);
        mGameState.solids[i].setEntityType(PLAYER);
        mGameState.solids[i].setHealth(MAX_HEALTH);
    }

    int desk = 2;

    for (int row = 0; row < LEVEL_HEIGHT; row++)
    {
        for (int col = 0; col < LEVEL_WIDTH; col++)
        {
            unsigned int tile = levelData[row * LEVEL_WIDTH + col];
            if (tile != DESK && tile != DESK_VERTICAL) continue;

            Entity *entity = &mGameState.solids[desk++];
            entity->setTexture(deskPath);
            entity->setEntityType(BLOCK);
            entity->setScale({ DESK_LENGTH, DESK_DEPTH });
            entity->setPosition({
                mGameState.map->getLeftBoundary() + col * TILE_DIMENSION + TILE_DIMENSION / 2.0f,
                mGameState.map->getTopBoundary() + row * TILE_DIMENSION + TILE_DIMENSION / 2.0f
            });

            // collider matches the desk shape, swapped when sideways
            if (tile == DESK_VERTICAL)
            {
                entity->setAngle(90.0f);
                entity->setColliderDimensions({ DESK_DEPTH, DESK_LENGTH });
            }
            else entity->setColliderDimensions({ DESK_LENGTH, DESK_DEPTH });
        }
    }
    mGameState.teacher->setAngle(180.0f);
    mGameState.teacher->setFacing({ -1.0f, 0.0f });

    mGameState.principal = new Entity(
        { mOrigin.x, mGameState.map->getTopBoundary() + TILE_DIMENSION * 1.5f },
        { PLAYER_WIDTH * 1.2f, PLAYER_HEIGHT * 1.2f },
        "assets/game/principal.png",
        NPC
    );
    mGameState.principal->setColliderDimensions({ COLLIDER_SIZE, COLLIDER_SIZE });
    mGameState.principal->setSpeed(PRINCIPAL_SPEED);
    mGameState.principal->setAIType(FOLLOWER);
    mGameState.principal->setAIState(WALKING);
    mGameState.principal->setAngle(90.0f);

    mGameState.ruler = new Entity(
        mGameState.principal->getPosition(),
        { RULER_SPRITE_SIZE, RULER_SPRITE_SIZE },
        "assets/game/ruler.png",
        BLOCK
    );

    mGameState.pencils = new Entity[MAX_PROJECTILES];
    mGameState.tests = new Entity[MAX_PROJECTILES];

    for (int i = 0; i < MAX_PROJECTILES; i++)
    {
        mGameState.pencils[i].setTexture("assets/game/pencil.png");
        mGameState.pencils[i].setScale(PENCIL_SIZE);
        mGameState.pencils[i].setColliderDimensions(PENCIL_COLLIDER);
        mGameState.pencils[i].setSpeed(PENCIL_SPEED);
        mGameState.pencils[i].setEntityType(PROJECTILE);
        mGameState.pencils[i].deactivate();

        mGameState.tests[i].setTexture("assets/game/test.png");
        mGameState.tests[i].setScale(TEST_SIZE);
        mGameState.tests[i].setColliderDimensions(TEST_COLLIDER);
        mGameState.tests[i].setSpeed(TEST_SPEED);
        mGameState.tests[i].setEntityType(PROJECTILE);
        mGameState.tests[i].deactivate();
    }
}

void Scene::shoot(Entity *shooter, Entity *pool, int speed, float cooldown, Sound sound)
{
    for (int i = 0; i < MAX_PROJECTILES; i++)
    {
        if (pool[i].isActive()) continue;

        Vector2 facing = shooter->getFacing();
        Vector2 start = Vector2Add(shooter->getPosition(), Vector2Scale(facing, 26.0f));

        pool[i].setPosition(start);
        pool[i].setMovement(facing);
        pool[i].setSpeed(speed);
        pool[i].activate();

        shooter->setShootCooldown(cooldown);
        PlaySound(sound);
        return;
    }
}

void Scene::updateProjectiles(Entity *pool, Entity *target, int damage, float deltaTime)
{
    for (int i = 0; i < MAX_PROJECTILES; i++)
    {
        Entity *projectile = &pool[i];
        if (!projectile->isActive()) continue;

        projectile->update(deltaTime, nullptr, mGameState.map, mGameState.solids + 2, mGameState.solidCount - 2);
        // pencils point where they fly, test papers stay upright
        if (pool == mGameState.tests) projectile->setAngle(0.0f);

        // touching a wall or desk is a miss
        if (projectile->hitSomething())
        {
            projectile->deactivate();
            PlaySound(mGameState.missSound);
            continue;
        }

        if (!mGameState.roundOver && projectile->isColliding(target))
        {
            target->takeDamage(damage);
            projectile->deactivate();
            PlaySound(mGameState.hitSound);
        }
    }
}

void Scene::checkPrincipal(Entity *player, float *contactTimer, float deltaTime)
{
    if (*contactTimer > 0.0f) *contactTimer -= deltaTime;
    if (*contactTimer > 0.0f) return;

    int damage = 0;
    if (mGameState.principal->isColliding(player)) damage = PRINCIPAL_DAMAGE;
    else if (rulerTouches(player)) damage = RULER_DAMAGE;

    if (damage == 0) return;

    player->takeDamage(damage);
    *contactTimer = PRINCIPAL_HIT_COOLDOWN;
    PlaySound(mGameState.principalSound);
}

void Scene::updateRuler(float deltaTime)
{
    if (!mGameState.matchPoint) return;

    if (!mGameState.roundOver) mGameState.rulerAngle += RULER_SPIN_SPEED * deltaTime;

    // ruler starts at the principal and points out along rulerAngle
    float radians = mGameState.rulerAngle * PI / 180.0f;
    Vector2 direction = { cos(radians), sin(radians) };

    mGameState.ruler->setPosition(Vector2Add(mGameState.principal->getPosition(), Vector2Scale(direction, RULER_REACH / 2.0f)));
    mGameState.ruler->setAngle(mGameState.rulerAngle + RULER_SPRITE_ANGLE);
}

bool Scene::rulerTouches(Entity *player)
{
    if (!mGameState.matchPoint || !player->isActive()) return false;

    float radians = mGameState.rulerAngle * PI / 180.0f;
    Vector2 direction = { cos(radians), sin(radians) };

    // check a few points along the outer part of the ruler
    for (int i = 2; i <= 8; i++)
    {
        Vector2 point = Vector2Add(mGameState.principal->getPosition(), Vector2Scale(direction, RULER_REACH * i / 8.0f));

        if (fabs(point.x - player->getPosition().x) < player->getColliderDimensions().x / 2.0f &&
            fabs(point.y - player->getPosition().y) < player->getColliderDimensions().y / 2.0f)
            return true;
    }

    return false;
}

void Scene::checkElimination()
{
    bool studentDown = mGameState.student->getHealth() <= 0;
    bool teacherDown = mGameState.teacher->getHealth() <= 0;

    if (!studentDown && !teacherDown) return;

    // explode right away
    if (studentDown)
    {
        mGameState.studentDeathTimer = 0.0f;
        mGameState.student->deactivate();
    }
    if (teacherDown)
    {
        mGameState.teacherDeathTimer = 0.0f;
        mGameState.teacher->deactivate();
    }
    PlaySound(mGameState.explosionSound);

    // both down at once is a draw
    if (studentDown && !teacherDown) mGameState.winner = TEACHER_WINS;
    else if (teacherDown && !studentDown) mGameState.winner = STUDENT_WINS;
    else mGameState.winner = NO_WINNER;

    mGameState.roundOver = true;
    mGameState.roundEndTimer = ROUND_END_DELAY;
    PlaySound(mGameState.eliminatedSound);
}

void Scene::updateDeath(Entity *player, float *deathTimer, float deltaTime)
{
    if (*deathTimer < 0.0f) return;

    *deathTimer += deltaTime;
}

void Scene::renderDeath(Entity *player, float deathTimer)
{
    if (deathTimer < 0.0f)
    {
        float healthPercent = player->getHealth() / (float) MAX_HEALTH;
        if (healthPercent < 0.0f) healthPercent = 0.0f;

        // one player per begin/end so each gets its own uniforms
        mHealthShader.begin();
        // these match the uniforms in fragment.glsl
        mHealthShader.setFloat("time", (float) GetTime());
        mHealthShader.setFloat("healthPercent", healthPercent);
        mHealthShader.setFloat("hitFlash", player->getFlashTimer() > 0.0f ? 1.0f : 0.0f);
        player->render();
        mHealthShader.end();
        return;
    }

    int frame = (int) (deathTimer * EXPLOSION_FPS);
    if (frame >= EXPLOSION_FRAMES) return;

    Rectangle textureArea = getUVRectangle(&mGameState.explosionTexture, frame, EXPLOSION_ROWS, EXPLOSION_COLUMNS);
    Rectangle destinationArea = { player->getPosition().x, player->getPosition().y, EXPLOSION_SIZE, EXPLOSION_SIZE };
    Vector2 originOffset = { EXPLOSION_SIZE / 2.0f, EXPLOSION_SIZE / 2.0f };

    DrawTexturePro(mGameState.explosionTexture, textureArea, destinationArea, originOffset, 0.0f, WHITE);
}

void Scene::updateRound(float deltaTime)
{
    UpdateMusicStream(mGameState.bgm);

    Entity *student = mGameState.student;
    Entity *teacher = mGameState.teacher;
    Entity *principal = mGameState.principal;

    if (student->getHealth() <= 0) student->resetMovement();
    if (teacher->getHealth() <= 0) teacher->resetMovement();

    student->update(deltaTime, nullptr, mGameState.map, mGameState.solids, mGameState.solidCount);
    teacher->update(deltaTime, nullptr, mGameState.map, mGameState.solids, mGameState.solidCount);

    // chase the higher hp player, closer one on a tie
    Entity *target = student;

    if (teacher->getHealth() > student->getHealth()) target = teacher;
    else if (teacher->getHealth() == student->getHealth() &&
        Vector2Distance(principal->getPosition(), teacher->getPosition()) <
        Vector2Distance(principal->getPosition(), student->getPosition()))
        target = teacher;

    if (mGameState.roundOver)
    {
        target = nullptr;
        principal->resetMovement();
    }

    // no map so he walks through desks
    principal->update(deltaTime, target, nullptr, nullptr, 0);
    updateRuler(deltaTime);

    if (student->isShooting() && student->isActive() && !mGameState.roundOver &&
        student->getShootCooldown() <= 0.0f)
        shoot(student, mGameState.pencils, PENCIL_SPEED, PENCIL_COOLDOWN, mGameState.pencilSound);

    if (teacher->isShooting() && teacher->isActive() && !mGameState.roundOver &&
        teacher->getShootCooldown() <= 0.0f)
        shoot(teacher, mGameState.tests, TEST_SPEED, TEST_COOLDOWN, mGameState.testSound);

    student->setShooting(false);
    teacher->setShooting(false);

    updateProjectiles(mGameState.pencils, teacher, PENCIL_DAMAGE, deltaTime);
    updateProjectiles(mGameState.tests, student, TEST_DAMAGE, deltaTime);

    updateDeath(student, &mGameState.studentDeathTimer, deltaTime);
    updateDeath(teacher, &mGameState.teacherDeathTimer, deltaTime);

    if (mGameState.roundOver)
    {
        mGameState.roundEndTimer -= deltaTime;
        return;
    }

    checkPrincipal(student, &mGameState.studentContactTimer, deltaTime);
    checkPrincipal(teacher, &mGameState.teacherContactTimer, deltaTime);
    checkElimination();
}

void Scene::renderRound()
{
    ClearBackground(ColorFromHex(mBGColourHexCode));

    mGameState.floor->render();
    mGameState.map->render();

    for (int i = 2; i < mGameState.solidCount; i++) mGameState.solids[i].render();

    for (int i = 0; i < MAX_PROJECTILES; i++)
    {
        mGameState.pencils[i].render();
        mGameState.tests[i].render();
    }

    if (mGameState.matchPoint) mGameState.ruler->render();
    mGameState.principal->render();

    renderDeath(mGameState.student, mGameState.studentDeathTimer);
    renderDeath(mGameState.teacher, mGameState.teacherDeathTimer);
}

void Scene::unloadRound()
{
    // already unloaded
    if (mGameState.map == nullptr) return;

    delete[] mGameState.solids;
    mGameState.solids = nullptr;
    mGameState.student = nullptr;
    mGameState.teacher = nullptr;
    delete mGameState.principal;
    mGameState.principal = nullptr;
    delete mGameState.ruler;
    mGameState.ruler = nullptr;

    delete[] mGameState.pencils;
    mGameState.pencils = nullptr;
    delete[] mGameState.tests;
    mGameState.tests = nullptr;

    delete mGameState.map;
    mGameState.map = nullptr;
    delete mGameState.floor;
    mGameState.floor = nullptr;

    UnloadMusicStream(mGameState.bgm);
    mGameState.bgm = {};
    UnloadSound(mGameState.pencilSound);
    UnloadSound(mGameState.testSound);
    UnloadSound(mGameState.hitSound);
    UnloadSound(mGameState.missSound);
    UnloadSound(mGameState.eliminatedSound);
    UnloadSound(mGameState.principalSound);
    UnloadSound(mGameState.explosionSound);
    UnloadTexture(mGameState.explosionTexture);
    mHealthShader.unload();
    mGameState.explosionSound = {};
    mGameState.explosionTexture = {};
    mGameState.pencilSound = {};
    mGameState.testSound = {};
    mGameState.hitSound = {};
    mGameState.missSound = {};
    mGameState.eliminatedSound = {};
    mGameState.principalSound = {};
}
