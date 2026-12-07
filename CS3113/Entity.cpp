#include "Entity.h"

Entity::Entity()
    : mPosition{ 0.0f, 0.0f }, mMovement{ 0.0f, 0.0f },
      mVelocity{ 0.0f, 0.0f }, mAcceleration{ 0.0f, 0.0f },
      mFacing{ 1.0f, 0.0f },
      mScale{ DEFAULT_SIZE, DEFAULT_SIZE },
      mColliderDimensions{ DEFAULT_SIZE, DEFAULT_SIZE },
      mTexture{}, mTextureType{ SINGLE }, mAngle{ 0.0f },
      mSpriteSheetDimensions{}, mDirection{ RIGHT },
      mAnimationAtlas{ {} }, mAnimationIndices{}, mFrameSpeed{ 0 },
      mEntityType{ EMPTY }
{}

Entity::Entity(
    Vector2     position,
    Vector2     scale,
    const char *textureFilepath,
    EntityType  entityType
)
    : mPosition{ position }, mVelocity{ 0.0f, 0.0f },
      mAcceleration{ 0.0f, 0.0f }, mFacing{ 1.0f, 0.0f }, mScale{ scale },
      mMovement{ 0.0f, 0.0f }, mColliderDimensions{ scale },
      mTexture{ LoadTexture(textureFilepath) }, mTextureType{ SINGLE },
      mDirection{ RIGHT }, mAnimationAtlas{ {} }, mAnimationIndices{},
      mFrameSpeed{ 0 }, mSpeed{ DEFAULT_SPEED }, mAngle{ 0.0f },
      mEntityType{ entityType }
{}

Entity::Entity(
    Vector2                               position,
    Vector2                               scale,
    const char                           *textureFilepath,
    TextureType                           textureType,
    Vector2                               spriteSheetDimensions,
    std::map<Direction, std::vector<int>> animationAtlas,
    EntityType                            entityType
)
    : mPosition{ position }, mVelocity{ 0.0f, 0.0f },
      mAcceleration{ 0.0f, 0.0f }, mFacing{ 1.0f, 0.0f },
      mMovement{ 0.0f, 0.0f }, mScale{ scale }, mColliderDimensions{ scale },
      mTexture{ LoadTexture(textureFilepath) }, mTextureType{ ATLAS },
      mSpriteSheetDimensions{ spriteSheetDimensions },
      mAnimationAtlas{ animationAtlas }, mDirection{ RIGHT },
      mAnimationIndices{ animationAtlas.at(RIGHT) },
      mFrameSpeed{ DEFAULT_FRAME_SPEED }, mAngle{ 0.0f },
      mSpeed{ DEFAULT_SPEED }, mEntityType{ entityType }
{}

Entity::~Entity()
{
    UnloadTexture(mTexture);
}

void Entity::checkCollisionY(
    Entity *collidableEntities, int collisionCheckCount
)
{
    for (int i = 0; i < collisionCheckCount; i++)
    {
        Entity *collidableEntity = &collidableEntities[i];

        if (isColliding(collidableEntity))
        {
            // ignore barely touching on the sides
            float xDistance = fabs(mPosition.x - collidableEntity->mPosition.x);
            float xOverlap = fabs(xDistance - (mColliderDimensions.x / 2.0f) - (collidableEntity->mColliderDimensions.x / 2.0f));

            if (xOverlap < Y_COLLISION_THRESHOLD) continue;

            float yDistance = fabs(mPosition.y - collidableEntity->mPosition.y);
            float yOverlap  = fabs(
                yDistance - (mColliderDimensions.y / 2.0f) -
                (collidableEntity->mColliderDimensions.y / 2.0f)
            );

            // STEP 3: "Unclip" ourselves from the other entity, and zero our
            //         vertical velocity.
            if (mVelocity.y > 0)
            {
                mPosition.y        -= yOverlap;
                mVelocity.y         = 0;
                mIsCollidingBottom  = true;
            }
            else if (mVelocity.y < 0)
            {
                mPosition.y     += yOverlap;
                mVelocity.y      = 0;
                mIsCollidingTop  = true;
            }
        }
    }
}

void Entity::checkCollisionX(
    Entity *collidableEntities, int collisionCheckCount
)
{
    for (int i = 0; i < collisionCheckCount; i++)
    {
        Entity *collidableEntity = &collidableEntities[i];

        if (isColliding(collidableEntity))
        {
            float yDistance = fabs(mPosition.y - collidableEntity->mPosition.y);
            float yOverlap  = fabs(
                yDistance - (mColliderDimensions.y / 2.0f) -
                (collidableEntity->mColliderDimensions.y / 2.0f)
            );

            if (yOverlap < Y_COLLISION_THRESHOLD) continue;

            float xDistance = fabs(mPosition.x - collidableEntity->mPosition.x);
            float xOverlap  = fabs(
                xDistance - (mColliderDimensions.x / 2.0f) -
                (collidableEntity->mColliderDimensions.x / 2.0f)
            );

            if (mVelocity.x > 0)
            {
                mPosition.x       -= xOverlap;
                mVelocity.x        = 0;
                mIsCollidingRight  = true;
            }
            else if (mVelocity.x < 0)
            {
                mPosition.x      += xOverlap;
                mVelocity.x       = 0;
                mIsCollidingLeft  = true;
            }
        }
    }
}

void Entity::checkCollisionY(Map *map)
{
    if (map == nullptr) return;

    Vector2 topCentreProbe = { mPosition.x,
                               mPosition.y - (mColliderDimensions.y / 2.0f) };
    Vector2 topLeftProbe   = { mPosition.x - (mColliderDimensions.x / 2.0f),
                               mPosition.y - (mColliderDimensions.y / 2.0f) };
    Vector2 topRightProbe  = { mPosition.x + (mColliderDimensions.x / 2.0f),
                               mPosition.y - (mColliderDimensions.y / 2.0f) };

    Vector2 bottomCentreProbe = {
        mPosition.x, mPosition.y + (mColliderDimensions.y / 2.0f)
    };
    Vector2 bottomLeftProbe  = { mPosition.x - (mColliderDimensions.x / 2.0f),
                                 mPosition.y + (mColliderDimensions.y / 2.0f) };
    Vector2 bottomRightProbe = { mPosition.x + (mColliderDimensions.x / 2.0f),
                                 mPosition.y + (mColliderDimensions.y / 2.0f) };

    float xOverlap = 0.0f;
    float yOverlap = 0.0f;

    // COLLISION ABOVE (jumping upward)
    if ((map->isSolidTileAt(topCentreProbe, &xOverlap, &yOverlap) ||
         map->isSolidTileAt(topLeftProbe, &xOverlap, &yOverlap) ||
         map->isSolidTileAt(topRightProbe, &xOverlap, &yOverlap)) &&
        mVelocity.y < 0.0f)
    {
        mPosition.y     += yOverlap; // push down
        mVelocity.y      = 0.0f;
        mIsCollidingTop  = true;
    }

    // COLLISION BELOW (falling downward)
    if ((map->isSolidTileAt(bottomCentreProbe, &xOverlap, &yOverlap) ||
         map->isSolidTileAt(bottomLeftProbe, &xOverlap, &yOverlap) ||
         map->isSolidTileAt(bottomRightProbe, &xOverlap, &yOverlap)) &&
        mVelocity.y > 0.0f)
    {
        mPosition.y        -= yOverlap; // push up
        mVelocity.y         = 0.0f;
        mIsCollidingBottom  = true;
    }
}

void Entity::checkCollisionX(Map *map)
{
    if (map == nullptr) return;

    float left = mPosition.x - (mColliderDimensions.x / 2.0f);
    float right = mPosition.x + (mColliderDimensions.x / 2.0f);
    float top = mPosition.y - (mColliderDimensions.y / 2.0f);
    float bottom = mPosition.y + (mColliderDimensions.y / 2.0f);

    // corners too, not just the centre
    Vector2 rightProbes[3] = { { right, mPosition.y }, { right, top }, { right, bottom } };
    Vector2 leftProbes[3] = { { left, mPosition.y }, { left, top }, { left, bottom } };

    float xOverlap = 0.0f;
    float yOverlap = 0.0f;

    for (int i = 0; i < 3; i++)
    {
        // COLLISION ON RIGHT (moving right)
        if (map->isSolidTileAt(rightProbes[i], &xOverlap, &yOverlap) &&
            mVelocity.x > 0.0f && yOverlap >= 0.5f)
        {
            mPosition.x       -= xOverlap * 1.01f; // push left
            mVelocity.x        = 0.0f;
            mIsCollidingRight  = true;
        }

        // COLLISION ON LEFT (moving left)
        if (map->isSolidTileAt(leftProbes[i], &xOverlap, &yOverlap) &&
            mVelocity.x < 0.0f && yOverlap >= 0.5f)
        {
            mPosition.x      += xOverlap * 1.01f; // push right
            mVelocity.x       = 0.0f;
            mIsCollidingLeft  = true;
        }
    }
}

bool Entity::isColliding(Entity *other) const
{
    if (!other->isActive() || other == this) return false;

    float xDistance =
        fabs(mPosition.x - other->getPosition().x) -
        ((mColliderDimensions.x + other->getColliderDimensions().x) / 2.0f);
    float yDistance =
        fabs(mPosition.y - other->getPosition().y) -
        ((mColliderDimensions.y + other->getColliderDimensions().y) / 2.0f);

    return xDistance < 0.0f && yDistance < 0.0f;
}

// sprites face right at angle 0
void Entity::faceMovement()
{
    if (GetLength(mMovement) == 0.0f) return;

    mFacing = mMovement;

    if (mMovement.x > 0.0f && mMovement.y < 0.0f) mAngle = 315.0f;
    else if (mMovement.x > 0.0f && mMovement.y > 0.0f) mAngle = 45.0f;
    else if (mMovement.x < 0.0f && mMovement.y > 0.0f) mAngle = 135.0f;
    else if (mMovement.x < 0.0f && mMovement.y < 0.0f) mAngle = 225.0f;
    else if (mMovement.x > 0.0f) mAngle = 0.0f;
    else if (mMovement.x < 0.0f) mAngle = 180.0f;
    else if (mMovement.y > 0.0f) mAngle = 90.0f;
    else mAngle = 270.0f;
}

void Entity::animate(float deltaTime)
{
    mAnimationIndices = mAnimationAtlas.at(mDirection);

    mAnimationTime        += deltaTime;
    float secondsPerFrame  = 1.0f / mFrameSpeed;

    if (mAnimationTime >= secondsPerFrame)
    {
        mAnimationTime = 0.0f;

        mCurrentFrameIndex++;
        mCurrentFrameIndex %= mAnimationIndices.size();
    }
}

void Entity::AIWander() { moveLeft(); }

void Entity::AIFollow(Entity *target)
{
    switch (mAIState)
    {
    case IDLE:
        if (Vector2Distance(mPosition, target->getPosition()) < 250.0f)
            mAIState = WALKING;
        break;

    case WALKING:
        // small deadzone so he doesnt jitter
        resetMovement();

        if (mPosition.x > target->getPosition().x + 2.0f) moveLeft();
        else if (mPosition.x < target->getPosition().x - 2.0f) moveRight();

        if (mPosition.y > target->getPosition().y + 2.0f) moveUp();
        else if (mPosition.y < target->getPosition().y - 2.0f) moveDown();

        if (GetLength(mMovement) > 1.0f) normaliseMovement();

    default:
        break;
    }
}

void Entity::AIActivate(Entity *target)
{
    switch (mAIType)
    {
    case WANDERER:
        AIWander();
        break;

    case FOLLOWER:
        AIFollow(target);
        break;

    default:
        break;
    }
}

void Entity::update(
    float   deltaTime,
    Entity *player,
    Map    *map,
    Entity *collidableEntities,
    int     collisionCheckCount
)
{
    if (mEntityStatus == INACTIVE) return;

    if (mEntityType == NPC && player != nullptr) AIActivate(player);

    if (mFlashTimer > 0.0f) mFlashTimer -= deltaTime;
    if (mShootCooldown > 0.0f) mShootCooldown -= deltaTime;

    resetColliderFlags();
    faceMovement();

    mVelocity.x = mMovement.x * mSpeed + mAcceleration.x * deltaTime;
    mVelocity.y = mMovement.y * mSpeed + mAcceleration.y * deltaTime;

    mPosition.y += mVelocity.y * deltaTime;
    checkCollisionY(collidableEntities, collisionCheckCount);
    checkCollisionY(map);

    mPosition.x += mVelocity.x * deltaTime;
    checkCollisionX(collidableEntities, collisionCheckCount);
    checkCollisionX(map);

    if (mTextureType == ATLAS && GetLength(mMovement) != 0)
        animate(deltaTime);
}

void Entity::render()
{
    if (mEntityStatus == INACTIVE) return;

    Rectangle textureArea;

    switch (mTextureType)
    {
    case SINGLE:
        textureArea = { // top-left corner
                        0.0f,
                        0.0f,

                        // bottom-right corner (of texture)
                        static_cast<float>(mTexture.width),
                        static_cast<float>(mTexture.height)
        };
        break;
    case ATLAS:
        textureArea = getUVRectangle(
            &mTexture,
            mAnimationIndices[mCurrentFrameIndex],
            mSpriteSheetDimensions.x,
            mSpriteSheetDimensions.y
        );

    default:
        break;
    }

    Rectangle destinationArea = { mPosition.x,
                                  mPosition.y,
                                  static_cast<float>(mScale.x),
                                  static_cast<float>(mScale.y) };

    Vector2 originOffset = { static_cast<float>(mScale.x) / 2.0f,
                             static_cast<float>(mScale.y) / 2.0f };

    Color tint = mFlashTimer > 0.0f ? RED : WHITE;

    DrawTexturePro(
        mTexture, textureArea, destinationArea, originOffset, mAngle, tint
    );

    // displayCollider();
}

void Entity::displayCollider()
{
    Rectangle colliderBox = { mPosition.x - mColliderDimensions.x / 2.0f,
                              mPosition.y - mColliderDimensions.y / 2.0f,
                              mColliderDimensions.x,
                              mColliderDimensions.y };

    DrawRectangleLines(
        colliderBox.x,      // Top-left X
        colliderBox.y,      // Top-left Y
        colliderBox.width,  // Width
        colliderBox.height, // Height
        GREEN               // Color
    );
}
