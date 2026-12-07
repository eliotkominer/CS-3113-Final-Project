#include "CS3113/LevelC.h"

// Global Constants
constexpr int SCREEN_WIDTH  = 1000,
              SCREEN_HEIGHT = 660,
              FPS           = 120;

// hud strip sits above the map
constexpr int HUD_HEIGHT = 72;

constexpr Vector2 ORIGIN = { SCREEN_WIDTH / 2, HUD_HEIGHT + LEVEL_HEIGHT * TILE_DIMENSION / 2 };

constexpr float FIXED_TIMESTEP = 1.0f / 60.0f;

constexpr int WINS_NEEDED = 3;

// Global Variables
AppStatus gAppStatus   = RUNNING;
float gPreviousTicks   = 0.0f,
      gTimeAccumulator = 0.0f;

Scene                     *gCurrentScene = nullptr;
std::map<SceneID, Scene *> gLevels       = {};

SceneID gCurrentSceneID = LEVEL_A;

int gStudentWins = 0;
int gTeacherWins = 0;
// screens go title -> how to play -> match, each one is just a flag
bool gMatchOver = false;
bool gOnTitle = true;
bool gOnHowTo = false;

// how to play demo, one row each for student, teacher, principal
Entity *gDemoStudent = nullptr;
Entity *gDemoPencil = nullptr;
Entity *gDemoPencilTarget = nullptr;
Entity *gDemoTeacher = nullptr;
Entity *gDemoTest = nullptr;
Entity *gDemoTestTarget = nullptr;
Entity *gDemoPrincipal = nullptr;
Entity *gDemoChased = nullptr;
Entity *gDemoIgnored = nullptr;
float gDemoPencilTimer = 0.0f;
float gDemoTestTimer = 0.0f;
float gDemoPauseTimer = 0.0f;

// all the ui text is baked into images
Texture2D gTitleTexture;
Texture2D gPressStartTexture;
Texture2D gPressContinueTexture;
Texture2D gHowToTexture;
Texture2D gStudentNameTexture;
Texture2D gTeacherNameTexture;
Texture2D gMapNameTextures[3];
Texture2D gStudentRoundTexture;
Texture2D gTeacherRoundTexture;
Texture2D gDrawTexture;
Texture2D gStudentMatchTexture;
Texture2D gTeacherMatchTexture;
Texture2D gPlayAgainTexture;

// 101 frames each, one per health value
Texture2D gGpaLabelsTexture;
Texture2D gSalaryLabelsTexture;

Sound gMatchWinSound;

// Function Declarations
void switchToScene(Scene *scene);
void initialise();
void processInput();
void update();
bool isMatchPoint();
void endRound();
Entity *makeDemoEntity(Vector2 position, Vector2 scale, const char *texturePath, EntityType type);
void initialiseHowTo();
void updateDemoShot(Entity *shooter, Entity *projectile, Entity *target, float *timer, float direction, float deltaTime);
void updateHowTo(float deltaTime);
void drawDemoHealth(Entity *player);
void renderHowTo();
void shutdownHowTo();
void restartMatch();
void drawImage(Texture2D texture, float centreX, float y);
void drawPlayerHud(Texture2D name, Texture2D labels, int health, int wins, float x, bool alignRight);
void renderHud();
void renderTitle();
void render();
void shutdown();

void switchToScene(Scene *scene)
{
    if (gCurrentScene) gCurrentScene->shutdown();
    gCurrentScene = scene;
    gCurrentScene->initialise();
}

void initialise()
{
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Extra Credit");
    InitAudioDevice();

    gTitleTexture = LoadTexture("assets/game/ui/title.png");
    gPressStartTexture = LoadTexture("assets/game/ui/press_start.png");
    gPressContinueTexture = LoadTexture("assets/game/ui/press_continue.png");
    gHowToTexture = LoadTexture("assets/game/ui/how_to_play.png");
    gStudentNameTexture = LoadTexture("assets/game/ui/student_name.png");
    gTeacherNameTexture = LoadTexture("assets/game/ui/teacher_name.png");
    gMapNameTextures[LEVEL_A] = LoadTexture("assets/game/ui/map_a.png");
    gMapNameTextures[LEVEL_B] = LoadTexture("assets/game/ui/map_b.png");
    gMapNameTextures[LEVEL_C] = LoadTexture("assets/game/ui/map_c.png");
    gStudentRoundTexture = LoadTexture("assets/game/ui/student_round.png");
    gTeacherRoundTexture = LoadTexture("assets/game/ui/teacher_round.png");
    gDrawTexture = LoadTexture("assets/game/ui/draw.png");
    gStudentMatchTexture = LoadTexture("assets/game/ui/student_match.png");
    gTeacherMatchTexture = LoadTexture("assets/game/ui/teacher_match.png");
    gPlayAgainTexture = LoadTexture("assets/game/ui/play_again.png");
    gGpaLabelsTexture = LoadTexture("assets/game/ui/gpa_labels.png");
    gSalaryLabelsTexture = LoadTexture("assets/game/ui/salary_labels.png");
    gMatchWinSound = LoadSound("assets/game/match_win.wav");

    gLevels[LEVEL_A] = new LevelA(ORIGIN, "#2B2B2B");
    gLevels[LEVEL_B] = new LevelB(ORIGIN, "#1E2A33");
    gLevels[LEVEL_C] = new LevelC(ORIGIN, "#1F1A24");

    switchToScene(gLevels[LEVEL_A]);
    initialiseHowTo();

    SetTargetFPS(FPS);
}

void processInput()
{
    if (IsKeyPressed(KEY_Q) || WindowShouldClose()) gAppStatus = TERMINATED;

    // space moves to the next screen, ticks reset so menu time isnt simulated
    if (gOnTitle)
    {
        if (IsKeyPressed(KEY_SPACE))
        {
            gOnTitle = false;
            gOnHowTo = true;
            gPreviousTicks = (float) GetTime();
        }
        return;
    }

    if (gOnHowTo)
    {
        if (IsKeyPressed(KEY_SPACE))
        {
            gOnHowTo = false;
            gPreviousTicks = (float) GetTime();
        }
        return;
    }

    if (gMatchOver)
    {
        if (IsKeyPressed(KEY_SPACE)) restartMatch();
        return;
    }

    Entity *student = gCurrentScene->getState().student;
    Entity *teacher = gCurrentScene->getState().teacher;

    student->resetMovement();
    teacher->resetMovement();

    if (IsKeyDown(KEY_A)) student->moveLeft();
    else if (IsKeyDown(KEY_D)) student->moveRight();

    if (IsKeyDown(KEY_W)) student->moveUp();
    else if (IsKeyDown(KEY_S)) student->moveDown();

    if (IsKeyDown(KEY_F)) student->setShooting(true);

    if (IsKeyDown(KEY_LEFT)) teacher->moveLeft();
    else if (IsKeyDown(KEY_RIGHT)) teacher->moveRight();

    if (IsKeyDown(KEY_UP)) teacher->moveUp();
    else if (IsKeyDown(KEY_DOWN)) teacher->moveDown();

    if (IsKeyDown(KEY_SLASH)) teacher->setShooting(true);

    if (GetLength(student->getMovement()) > 1.0f) student->normaliseMovement();
    if (GetLength(teacher->getMovement()) > 1.0f) teacher->normaliseMovement();

    // debug map skip, doesnt count as a round
    if (IsKeyPressed(KEY_N))
    {
        gCurrentSceneID = (SceneID) ((gCurrentSceneID + 1) % 3);
        switchToScene(gLevels[gCurrentSceneID]);
        gCurrentScene->setMatchPoint(isMatchPoint());
    }
}

void update()
{
    float ticks = (float) GetTime();
    float deltaTime = ticks - gPreviousTicks;
    gPreviousTicks  = ticks;

    deltaTime += gTimeAccumulator;

    if (deltaTime < FIXED_TIMESTEP)
    {
        gTimeAccumulator = deltaTime;
        return;
    }

    while (deltaTime >= FIXED_TIMESTEP)
    {
        // the demo uses the same fixed timestep as the levels
        if (gOnHowTo) updateHowTo(FIXED_TIMESTEP);
        else gCurrentScene->update(FIXED_TIMESTEP);
        deltaTime -= FIXED_TIMESTEP;
    }
}

// one more round win ends the match for someone
bool isMatchPoint()
{
    return gStudentWins == WINS_NEEDED - 1 || gTeacherWins == WINS_NEEDED - 1;
}

void endRound()
{
    GameState state = gCurrentScene->getState();

    if (state.winner == STUDENT_WINS) gStudentWins++;
    else if (state.winner == TEACHER_WINS) gTeacherWins++;

    if (gStudentWins >= WINS_NEEDED || gTeacherWins >= WINS_NEEDED)
    {
        gMatchOver = true;
        StopMusicStream(state.bgm);
        PlaySound(gMatchWinSound);
        return;
    }

    gCurrentSceneID = state.nextSceneID;
    switchToScene(gLevels[gCurrentSceneID]);
    gCurrentScene->setMatchPoint(isMatchPoint());
}

void restartMatch()
{
    gStudentWins = 0;
    gTeacherWins = 0;
    gMatchOver = false;

    gCurrentSceneID = LEVEL_A;
    switchToScene(gLevels[gCurrentSceneID]);

    // ignore time spent on the win screen
    gPreviousTicks = (float) GetTime();
}

Entity *makeDemoEntity(Vector2 position, Vector2 scale, const char *texturePath, EntityType type)
{
    Entity *entity = new Entity(position, scale, texturePath, type);
    entity->setColliderDimensions({ COLLIDER_SIZE, COLLIDER_SIZE });
    return entity;
}

void initialiseHowTo()
{
    float studentRow = 190.0f;
    float teacherRow = 345.0f;
    float principalRow = 500.0f;

    gDemoStudent = makeDemoEntity({ 90.0f, studentRow }, { PLAYER_WIDTH, PLAYER_HEIGHT }, "assets/game/student.png", PLAYER);
    gDemoPencilTarget = makeDemoEntity({ 420.0f, studentRow }, { PLAYER_WIDTH, PLAYER_HEIGHT }, "assets/game/teacher.png", PLAYER);
    gDemoPencilTarget->setAngle(180.0f);
    gDemoPencil = makeDemoEntity({ 0.0f, studentRow }, PENCIL_SIZE, "assets/game/pencil.png", PROJECTILE);
    gDemoPencil->setColliderDimensions(PENCIL_COLLIDER);
    gDemoPencil->setSpeed(PENCIL_SPEED);
    gDemoPencil->deactivate();

    gDemoTeacher = makeDemoEntity({ 420.0f, teacherRow }, { PLAYER_WIDTH, PLAYER_HEIGHT }, "assets/game/teacher.png", PLAYER);
    gDemoTeacher->setAngle(180.0f);
    gDemoTestTarget = makeDemoEntity({ 90.0f, teacherRow }, { PLAYER_WIDTH, PLAYER_HEIGHT }, "assets/game/student.png", PLAYER);
    gDemoTest = makeDemoEntity({ 0.0f, teacherRow }, TEST_SIZE, "assets/game/test.png", PROJECTILE);
    gDemoTest->setColliderDimensions(TEST_COLLIDER);
    gDemoTest->setSpeed(TEST_SPEED);
    gDemoTest->deactivate();

    // chased one gets full health, ignored one half
    gDemoChased = makeDemoEntity({ 90.0f, principalRow }, { PLAYER_WIDTH, PLAYER_HEIGHT }, "assets/game/student.png", PLAYER);
    gDemoIgnored = makeDemoEntity({ 420.0f, principalRow }, { PLAYER_WIDTH, PLAYER_HEIGHT }, "assets/game/teacher.png", PLAYER);
    gDemoIgnored->setAngle(180.0f);
    gDemoIgnored->setHealth(MAX_HEALTH / 2);
    gDemoPrincipal = makeDemoEntity({ 255.0f, principalRow - 40.0f }, { PLAYER_WIDTH * 1.2f, PLAYER_HEIGHT * 1.2f }, "assets/game/principal.png", NPC);
    gDemoPrincipal->setSpeed(PRINCIPAL_SPEED * 2);
    gDemoPrincipal->setAIType(FOLLOWER);
    gDemoPrincipal->setAIState(WALKING);
    gDemoPrincipal->setAngle(90.0f);
}

void updateDemoShot(Entity *shooter, Entity *projectile, Entity *target, float *timer, float direction, float deltaTime)
{
    *timer -= deltaTime;

    if (*timer <= 0.0f && !projectile->isActive())
    {
        projectile->setPosition({ shooter->getPosition().x + 26.0f * direction, shooter->getPosition().y });
        projectile->setMovement({ direction, 0.0f });
        projectile->activate();
        *timer = 1.0f;
    }

    projectile->update(deltaTime, nullptr, nullptr, nullptr, 0);
    if (projectile == gDemoTest) projectile->setAngle(0.0f);

    if (projectile->isColliding(target))
    {
        projectile->deactivate();
        target->takeDamage(0);
    }

    // targets only update so their red flash wears off
    target->update(deltaTime, nullptr, nullptr, nullptr, 0);
}

void updateHowTo(float deltaTime)
{
    updateDemoShot(gDemoStudent, gDemoPencil, gDemoPencilTarget, &gDemoPencilTimer, 1.0f, deltaTime);
    updateDemoShot(gDemoTeacher, gDemoTest, gDemoTestTarget, &gDemoTestTimer, -1.0f, deltaTime);

    gDemoChased->update(deltaTime, nullptr, nullptr, nullptr, 0);

    // after a hit he waits, then starts over
    if (gDemoPauseTimer > 0.0f)
    {
        gDemoPauseTimer -= deltaTime;
        if (gDemoPauseTimer <= 0.0f)
        {
            gDemoPrincipal->setPosition({ 255.0f, 460.0f });
            gDemoPrincipal->setAngle(90.0f);
        }
        return;
    }

    gDemoPrincipal->update(deltaTime, gDemoChased, nullptr, nullptr, 0);

    if (gDemoPrincipal->isColliding(gDemoChased))
    {
        gDemoChased->takeDamage(0);
        gDemoPrincipal->resetMovement();
        gDemoPauseTimer = 0.8f;
    }
}

void drawDemoHealth(Entity *player)
{
    float x = player->getPosition().x - 25.0f;
    float y = player->getPosition().y - 40.0f;
    float fill = 50.0f * player->getHealth() / (float) MAX_HEALTH;

    DrawRectangle(x, y, 50, 6, ColorFromHex("#5A1E1E"));
    DrawRectangle(x, y, fill, 6, player->getHealth() > 30 ? ColorFromHex("#3CB043") : ColorFromHex("#E0A030"));
}

void renderHowTo()
{
    ClearBackground(ColorFromHex("#141414"));

    // text is baked in, the moving parts are real entities drawn on top
    drawImage(gHowToTexture, SCREEN_WIDTH / 2.0f, 0.0f);

    gDemoStudent->render();
    gDemoPencilTarget->render();
    gDemoPencil->render();

    gDemoTeacher->render();
    gDemoTestTarget->render();
    gDemoTest->render();

    gDemoChased->render();
    gDemoIgnored->render();
    gDemoPrincipal->render();
    drawDemoHealth(gDemoChased);
    drawDemoHealth(gDemoIgnored);

    if ((int) (GetTime() * 2.0) % 2 == 0) drawImage(gPressStartTexture, SCREEN_WIDTH / 2.0f, 600.0f);
}

void shutdownHowTo()
{
    delete gDemoStudent;
    delete gDemoPencil;
    delete gDemoPencilTarget;
    delete gDemoTeacher;
    delete gDemoTest;
    delete gDemoTestTarget;
    delete gDemoPrincipal;
    delete gDemoChased;
    delete gDemoIgnored;
}

void drawImage(Texture2D texture, float centreX, float y)
{
    Rectangle textureArea = { 0.0f, 0.0f, (float) texture.width, (float) texture.height };
    Rectangle destinationArea = { centreX, y, (float) texture.width, (float) texture.height };
    Vector2 originOffset = { texture.width / 2.0f, 0.0f };

    DrawTexturePro(texture, textureArea, destinationArea, originOffset, 0.0f, WHITE);
}

void drawPlayerHud(Texture2D name, Texture2D labels, int health, int wins, float x, bool alignRight)
{
    float barWidth = 300.0f;
    float barX = alignRight ? x - barWidth : x;
    float nameX = alignRight ? x - name.width : x;

    drawImage(name, nameX + name.width / 2.0f, 10.0f);

    for (int i = 0; i < WINS_NEEDED; i++)
    {
        float pipX = alignRight ? nameX - 22.0f - i * 18.0f : nameX + name.width + 10.0f + i * 18.0f;
        DrawRectangle(pipX, 13, 12, 12, DARKGRAY);
        if (i < wins) DrawRectangle(pipX + 2, 15, 8, 8, GOLD);
    }

    if (health < 0) health = 0;
    float fill = barWidth * health / (float) MAX_HEALTH;

    DrawRectangle(barX, 38, barWidth, 20, ColorFromHex("#5A1E1E"));
    DrawRectangle(barX, 38, fill, 20, health > 30 ? ColorFromHex("#3CB043") : ColorFromHex("#E0A030"));
    DrawRectangleLines(barX, 38, barWidth, 20, BLACK);

    // student label goes right of the bar, teacher label left of it
    Rectangle textureArea = getUVRectangle(&labels, health, MAX_HEALTH + 1, 1);
    float labelX = alignRight ? barX - 10.0f - textureArea.width : barX + barWidth + 10.0f;
    Rectangle destinationArea = { labelX, 39.0f, textureArea.width, textureArea.height };

    DrawTexturePro(labels, textureArea, destinationArea, { 0.0f, 0.0f }, 0.0f, WHITE);
}

void renderHud()
{
    GameState state = gCurrentScene->getState();

    DrawRectangle(0, 0, SCREEN_WIDTH, HUD_HEIGHT, ColorFromHex("#141414"));

    drawPlayerHud(gStudentNameTexture, gGpaLabelsTexture, state.student->getHealth(), gStudentWins, 20.0f, false);
    drawPlayerHud(gTeacherNameTexture, gSalaryLabelsTexture, state.teacher->getHealth(), gTeacherWins, SCREEN_WIDTH - 20.0f, true);

    drawImage(gMapNameTextures[gCurrentSceneID], SCREEN_WIDTH / 2.0f, 10.0f);

    if (gMatchOver)
    {
        DrawRectangle(0, ORIGIN.y - 50, SCREEN_WIDTH, 100, Fade(BLACK, 0.7f));
        drawImage(gStudentWins >= WINS_NEEDED ? gStudentMatchTexture : gTeacherMatchTexture, ORIGIN.x, ORIGIN.y - 36);
        drawImage(gPlayAgainTexture, ORIGIN.x, ORIGIN.y + 10);
    }
    else if (state.roundOver && state.roundEndTimer < ROUND_END_DELAY - DEATH_ANIMATION_TIME)
    {
        Texture2D message = gDrawTexture;
        if (state.winner == STUDENT_WINS) message = gStudentRoundTexture;
        else if (state.winner == TEACHER_WINS) message = gTeacherRoundTexture;

        DrawRectangle(0, ORIGIN.y - 50, SCREEN_WIDTH, 60, Fade(BLACK, 0.7f));
        drawImage(message, ORIGIN.x, ORIGIN.y - 36);
    }
}

void renderTitle()
{
    ClearBackground(ColorFromHex("#141414"));

    // the whole title is one screen sized image, only the prompt is separate
    drawImage(gTitleTexture, SCREEN_WIDTH / 2.0f, 0.0f);

    // on for half a second, off for half a second
    if ((int) (GetTime() * 2.0) % 2 == 0) drawImage(gPressContinueTexture, SCREEN_WIDTH / 2.0f, 540.0f);
}

void render()
{
    BeginDrawing();

    // only draw the screen whose flag is on
    if (gOnTitle) renderTitle();
    else if (gOnHowTo) renderHowTo();
    else
    {
        gCurrentScene->render();
        renderHud();
    }

    EndDrawing();
}

void shutdown()
{
    for (std::pair<const SceneID, Scene *> &entry : gLevels)
        delete entry.second;
    gLevels.clear();

    shutdownHowTo();

    UnloadTexture(gTitleTexture);
    UnloadTexture(gPressStartTexture);
    UnloadTexture(gPressContinueTexture);
    UnloadTexture(gHowToTexture);
    UnloadTexture(gStudentNameTexture);
    UnloadTexture(gTeacherNameTexture);
    for (int i = 0; i < 3; i++) UnloadTexture(gMapNameTextures[i]);
    UnloadTexture(gStudentRoundTexture);
    UnloadTexture(gTeacherRoundTexture);
    UnloadTexture(gDrawTexture);
    UnloadTexture(gStudentMatchTexture);
    UnloadTexture(gTeacherMatchTexture);
    UnloadTexture(gPlayAgainTexture);
    UnloadTexture(gGpaLabelsTexture);
    UnloadTexture(gSalaryLabelsTexture);
    UnloadSound(gMatchWinSound);

    CloseAudioDevice();
    CloseWindow();
}

int main(void)
{
    initialise();

    while (gAppStatus == RUNNING)
    {
        processInput();

        // title and win screen freeze the game, how to play only runs its demo
        if (!gMatchOver && !gOnTitle)
        {
            update();

            if (!gOnHowTo && gCurrentScene->getState().nextSceneID != NO_SCENE) endRound();
        }

        render();
    }

    shutdown();

    return 0;
}
