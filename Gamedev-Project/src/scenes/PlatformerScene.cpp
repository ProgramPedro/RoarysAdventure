#include "scenes/PlatformerScene.h"

#include "core/Camera.h"
#include "core/Config.h"
#include "core/GameProgress.h"
#include "core/Input.h"
#include "core/MascotModels.h"
#include "core/Renderer.h"
#include "core/SceneContext.h"
#include "core/SceneManager.h"
#include "scenes/PlatformerLevel.h"

#include <GLFW/glfw3.h>
#include <glm/common.hpp>
#include <glm/geometric.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <cmath>
#include <iostream>
#include <string>

namespace {

// Moves `value` toward `target` at `rate` per second without overshooting.
float moveToward(float value, float target, float maxDelta) {
    if (std::abs(target - value) <= maxDelta) return target;
    return value + (target > value ? maxDelta : -maxDelta);
}

// Picks the right acceleration for what the player is doing: speeding up,
// slowing to a stop, or reversing. Turning around gets the sharpest rate,
// which is what makes a platformer feel responsive rather than slippery.
float accelerationFor(float current, float target, bool grounded) {
    using namespace cfg::plat;

    if (target == 0.0f) {
        return grounded ? kGroundDecel : kAirDecel;
    }
    const bool reversing = (current != 0.0f) && ((current > 0.0f) != (target > 0.0f));
    if (reversing) {
        return grounded ? kGroundTurn : kAirTurn;
    }
    return grounded ? kGroundAccel : kAirAccel;
}

} // namespace

//=============================================================================
// Lifecycle
//=============================================================================

bool PlatformerScene::init() {
    // Static platforms never change, so build their boxes once.
    staticSolids_.clear();
    staticSolids_.reserve(static_cast<std::size_t>(level1::kPlatformCount));
    for (int i = 0; i < level1::kPlatformCount; ++i) {
        staticSolids_.push_back(
            Aabb::fromCenterSize(level1::kPlatforms[i].center, level1::kPlatforms[i].size));
    }

    movingPlatforms_.clear();
    for (int i = 0; i < level1::kMovingPlatformCount; ++i) {
        const level1::MovingPlatformDef& def = level1::kMovingPlatforms[i];

        MovingPlatform platform;
        platform.from = def.from;
        platform.to = def.to;
        platform.size = def.size;
        platform.speed = def.speed;
        platform.travel = def.startOffset;
        platform.center = glm::mix(def.from, def.to, def.startOffset);
        movingPlatforms_.push_back(platform);
    }

    coinTaken_.assign(static_cast<std::size_t>(level1::kCoinCount), false);
    itemBlockUsed_.assign(static_cast<std::size_t>(level1::kItemBlockCount), false);
    bouncePadSquash_.assign(static_cast<std::size_t>(level1::kBouncePadCount), 0.0f);
    poppedCoins_.clear();

    enemies_.clear();
    for (int i = 0; i < level1::kEnemyCount; ++i) {
        const level1::EnemyDef& def = level1::kEnemies[i];

        Enemy enemy;
        enemy.kind = def.kind;
        enemy.minX = def.minX;
        enemy.maxX = def.maxX;
        enemy.speed = def.speed;
        enemy.position = glm::vec3((def.minX + def.maxX) * 0.5f, def.feetY, def.z);
        enemy.direction = (i % 2 == 0) ? 1 : -1;   // stagger so they are not in lockstep
        enemies_.push_back(enemy);
    }

    coinsCollected_ = 0;
    enemiesDefeated_ = 0;
    lives_ = cfg::plat::kStartingLives;
    invulnerableTimer_ = 0.0f;
    falls_ = 0;
    reachedGoal_ = false;
    goalHoldTimer_ = 0.0f;
    elapsedTime_ = 0.0f;

    // --at on the command line starts you somewhere else, for playtesting a
    // particular fork without replaying everything before it.
    const glm::vec3 start = ctx().debugStart.overridePosition
                          ? ctx().debugStart.position
                          : level1::kSpawnPoint;

    player_ = Aabb::fromCenterSize(start, cfg::plat::kPlayerSize);
    checkpointIndex_ = 0;
    checkpointFlash_ = 0.0f;
    velocity_ = glm::vec3(0.0f);
    grounded_ = false;
    jumping_ = false;
    coyoteTimer_ = 0.0f;
    jumpBufferTimer_ = 0.0f;
    facingYaw_ = 0.0f;

    rebuildSolids();
    updateCamera(0.0f, true);

    // The controls card. Ordered the way the level teaches them: you move,
    // then you jump, then you meet something to land on, and R is the escape
    // hatch for when a jump goes wrong.
    static const TutorialStep kSteps[] = {
        {"WASD / ARROWS", "MOVE",    "RUN ALONG THE PLATFORMS",            DemoAction::Run},
        {"SPACE",         "JUMP",    "HOLD FOR A FULL JUMP, TAP FOR A HOP", DemoAction::Jump},
        {"LAND ON TOP",   "STOMP",   "SQUASHES A WALKER - NEVER A SPIKER",  DemoAction::Stomp},
        {"R",             "RESPAWN", "BACK TO YOUR LAST CHECKPOINT FLAG",   DemoAction::Restart},
    };

    if (!ctx().debugStart.skipIntro) {
        tutorial_.begin("FLOOR 1 - PLATFORM PERIL",
                    "CLIMB TO THE TOP. SIGNS AT EACH FORK SAY WHICH WAY IS SAFE.",
                        kSteps, 4);
    }
    return true;
}

void PlatformerScene::restartFromStart() {
    // Out of lives: back to the beginning with a full bar. Coins already
    // collected are kept - this is a class project, not a punishment.
    // Out of lives: a full bar back, but you keep the checkpoint you reached.
    // Coins already collected are kept too - this is a class project, not a
    // punishment.
    lives_ = cfg::plat::kStartingLives;
    invulnerableTimer_ = cfg::plat::kInvulnerableTime;
    respawn();
}

void PlatformerScene::respawn() {
    // Back to the last checkpoint you stood on. Predictable beats generous:
    // reappearing at "wherever you happened to be standing" makes a death
    // cost an amount you cannot guess in advance, and a player who cannot
    // predict the cost of a risk will not take one.
    player_.center = level1::kCheckpoints[checkpointIndex_].position;
    velocity_ = glm::vec3(0.0f);
    jumping_ = false;
    coyoteTimer_ = 0.0f;
    jumpBufferTimer_ = 0.0f;
    ++falls_;
}

//=============================================================================
// Input
//=============================================================================

void PlatformerScene::handleInput(const Input& input) {
    // The card gets first refusal. It lets Escape through, so a player who
    // opened the wrong floor is never trapped behind it.
    if (tutorial_.handleInput(input)) {
        moveInput_ = glm::vec2(0.0f);
        jumpHeld_ = false;
        return;
    }
    if (input.wasPressed(GLFW_KEY_ESCAPE)) {
        ctx().manager.requestScene(SceneId::LevelSelect);
        return;
    }

    // Debug shortcut, same as the placeholder scenes so testing stays uniform.
    if (input.wasPressed(GLFW_KEY_C)) {
        std::cout << "[Floor 1] DEBUG complete - " << coinsCollected_ << "/"
                  << level1::kTotalCoins << " coins, " << falls_ << " fall(s), "
                  << enemiesDefeated_ << " squashed\n";
        ctx().progress.markCompleted(0);
        ctx().manager.requestScene(SceneId::LevelSelect);
        return;
    }

    if (reachedGoal_) {
        moveInput_ = glm::vec2(0.0f);
        return;
    }

    if (input.wasPressed(GLFW_KEY_R)) {
        respawn();
    }

    // The camera looks down -Z, so W moves away from it.
    moveInput_ = glm::vec2(0.0f);
    if (input.isDown(GLFW_KEY_A) || input.isDown(GLFW_KEY_LEFT))  moveInput_.x -= 1.0f;
    if (input.isDown(GLFW_KEY_D) || input.isDown(GLFW_KEY_RIGHT)) moveInput_.x += 1.0f;
    if (input.isDown(GLFW_KEY_W) || input.isDown(GLFW_KEY_UP))    moveInput_.y -= 1.0f;
    if (input.isDown(GLFW_KEY_S) || input.isDown(GLFW_KEY_DOWN))  moveInput_.y += 1.0f;

    // Diagonals must not be faster than cardinals.
    if (moveInput_.x != 0.0f && moveInput_.y != 0.0f) {
        moveInput_ = glm::normalize(moveInput_);
    }

    jumpHeld_ = input.isDown(GLFW_KEY_SPACE);

    // Remember the press for a moment. If Roary is still falling, the jump
    // fires the instant he lands instead of being swallowed.
    if (input.wasPressed(GLFW_KEY_SPACE)) {
        jumpBufferTimer_ = cfg::plat::kJumpBufferTime;
    }
}

//=============================================================================
// Update
//=============================================================================

void PlatformerScene::update(float deltaTime) {
    // Nothing in the level moves while the card is up - enemies included, so
    // you are not ambushed by something that walked over while you read.
    if (tutorial_.active()) {
        tutorial_.update(deltaTime);
        return;
    }
    elapsedTime_ += deltaTime;

    if (reachedGoal_) {
        // Hold on the finish for a beat, then report the win and head back.
        goalHoldTimer_ -= deltaTime;
        if (goalHoldTimer_ <= 0.0f) {
            std::cout << "[Floor 1] REACHED THE GOAL - " << coinsCollected_ << "/"
                      << level1::kTotalCoins << " coins, " << falls_ << " fall(s), "
                      << enemiesDefeated_ << " squashed\n";
            ctx().progress.markCompleted(0);
            ctx().manager.requestScene(SceneId::LevelSelect);
        }
        updateCamera(deltaTime, false);
        return;
    }

    if (invulnerableTimer_ > 0.0f) {
        invulnerableTimer_ = std::max(0.0f, invulnerableTimer_ - deltaTime);
    }
    for (float& squash : bouncePadSquash_) {
        squash = std::max(0.0f, squash - deltaTime);
    }

    updateMovingPlatforms(deltaTime);
    rebuildSolids();
    updatePlayer(deltaTime);
    updateEnemies(deltaTime);
    resolveEnemyContacts();
    updateCheckpoints(deltaTime);
    collectCoins();
    updatePoppedCoins(deltaTime);
    checkGoal();
    updateCamera(deltaTime, false);
}

//-----------------------------------------------------------------------------
// Moving platforms.
//
// The ordering here is the important part, and it is the one described in
// Maddy Thorson's write-up of the Celeste / TowerFall physics:
//
//   1. work out who is riding BEFORE the platform moves, because moving it
//      first would change the answer
//   2. move the platform
//   3. carry the riders by the exact same amount, with no collision check -
//      a rider can never be crushed by the platform it is standing on
//   4. anyone who is merely overlapping (walked into its side) gets pushed
//
// Done in any other order you get the classic bugs: sinking through the
// platform, jittering, or being flung off it.
//-----------------------------------------------------------------------------
void PlatformerScene::updateMovingPlatforms(float deltaTime) {
    for (MovingPlatform& platform : movingPlatforms_) {
        const Aabb before = Aabb::fromCenterSize(platform.center, platform.size);

        // --- step 1: is Roary standing on this platform right now? ----------
        const bool riding =
            overlapsOnOtherAxes(player_, before, 1) &&
            std::abs(player_.bottom() - before.top()) < 0.14f;

        // --- step 2: advance it along its path ------------------------------
        const float pathLength = glm::length(platform.to - platform.from);
        if (pathLength > 0.0001f) {
            platform.travel += static_cast<float>(platform.direction)
                             * (platform.speed / pathLength) * deltaTime;

            // Ping-pong between the endpoints.
            if (platform.travel >= 1.0f) {
                platform.travel = 1.0f;
                platform.direction = -1;
            } else if (platform.travel <= 0.0f) {
                platform.travel = 0.0f;
                platform.direction = 1;
            }
        }

        const glm::vec3 newCenter = glm::mix(platform.from, platform.to, platform.travel);
        platform.lastDelta = newCenter - platform.center;
        platform.center = newCenter;

        // --- step 3 / 4: carry, or push out of the way ----------------------
        if (riding) {
            player_.center += platform.lastDelta;
        } else {
            const Aabb after = Aabb::fromCenterSize(platform.center, platform.size);
            if (overlaps(player_, after)) {
                // Shove the player out along whichever axis the platform
                // actually moved on.
                for (int axis = 0; axis < 3; ++axis) {
                    if (std::abs(platform.lastDelta[axis]) < 0.0001f) continue;

                    if (platform.lastDelta[axis] > 0.0f) {
                        player_.center[axis] = after.max()[axis] + player_.halfExtents[axis];
                    } else {
                        player_.center[axis] = after.min()[axis] - player_.halfExtents[axis];
                    }
                }
            }
        }
    }
}

void PlatformerScene::rebuildSolids() {
    solids_ = staticSolids_;

    for (const MovingPlatform& platform : movingPlatforms_) {
        solids_.push_back(Aabb::fromCenterSize(platform.center, platform.size));
    }
    // Item blocks are solid from every side - you can stand on them, and you
    // bonk your head on them, which is how the coin gets knocked loose.
    for (int i = 0; i < level1::kItemBlockCount; ++i) {
        solids_.push_back(Aabb::fromCenterSize(level1::kItemBlocks[i],
                                               cfg::plat::kItemBlockSize));
    }
    for (int i = 0; i < level1::kBouncePadCount; ++i) {
        solids_.push_back(Aabb::fromCenterSize(level1::kBouncePads[i].center,
                                               level1::kBouncePads[i].size));
    }
}

void PlatformerScene::updatePlayer(float deltaTime) {
    using namespace cfg::plat;

    const bool wasGrounded = grounded_;

    // --- horizontal: accelerate toward the speed the stick is asking for ----
    const glm::vec2 targetSpeed = moveInput_ * kMaxRunSpeed;

    velocity_.x = moveToward(velocity_.x, targetSpeed.x,
                             accelerationFor(velocity_.x, targetSpeed.x, grounded_) * deltaTime);
    velocity_.z = moveToward(velocity_.z, targetSpeed.y,
                             accelerationFor(velocity_.z, targetSpeed.y, grounded_) * deltaTime);

    // --- jump ---------------------------------------------------------------
    // Allowed if Roary is on the ground OR left it recently enough (coyote
    // time). Both timers are cleared on launch so one press is one jump.
    const bool canJump = grounded_ || coyoteTimer_ > 0.0f;
    if (jumpBufferTimer_ > 0.0f && canJump) {
        velocity_.y = jumpSpeed();
        jumping_ = true;
        grounded_ = false;
        coyoteTimer_ = 0.0f;
        jumpBufferTimer_ = 0.0f;
    }

    // Letting go while still rising cuts the jump short.
    if (jumping_ && !jumpHeld_ && velocity_.y > 0.0f) {
        velocity_.y *= kJumpCutMultiplier;
        jumping_ = false;
    }

    // --- gravity, heavier on the way down -----------------------------------
    const float gravityScale = (velocity_.y < 0.0f) ? kFallGravityMultiplier : 1.0f;
    velocity_.y -= gravity() * gravityScale * deltaTime;

    // Terminal velocity, so a long fall cannot tunnel through a platform.
    velocity_.y = std::max(velocity_.y, -42.0f);

    // --- move, one axis at a time -------------------------------------------
    // Y first: settle landing and head-bumps before anything else, so the
    // grounded flag is correct for this frame.
    const bool wasRising = velocity_.y > 0.0f;
    const bool hitVertical = moveAxis(player_, 1, velocity_.y * deltaTime, solids_);
    if (hitVertical) {
        grounded_ = (velocity_.y < 0.0f);
        if (grounded_) {
            jumping_ = false;
        }
        velocity_.y = 0.0f;

        if (wasRising) {
            // Came up into something: if it was an item block, knock its coin out.
            punchItemBlockAbove();
        } else {
            // Landed: a bounce pad under us overrides the landing entirely.
            checkBouncePads();
        }
    } else {
        grounded_ = false;
    }

    if (moveAxis(player_, 0, velocity_.x * deltaTime, solids_)) velocity_.x = 0.0f;
    if (moveAxis(player_, 2, velocity_.z * deltaTime, solids_)) velocity_.z = 0.0f;

    // --- timers ---------------------------------------------------------------
    if (grounded_) {
        coyoteTimer_ = kCoyoteTime;
    } else if (coyoteTimer_ > 0.0f) {
        coyoteTimer_ = std::max(0.0f, coyoteTimer_ - deltaTime);
    }
    if (jumpBufferTimer_ > 0.0f) {
        jumpBufferTimer_ = std::max(0.0f, jumpBufferTimer_ - deltaTime);
    }

    // --- face the way we are going ------------------------------------------
    const glm::vec2 horizontal(velocity_.x, velocity_.z);
    if (glm::length(horizontal) > 0.4f) {
        const float target = glm::degrees(std::atan2(velocity_.x, velocity_.z));
        // Shortest way round, so turning from +179 to -179 does not spin.
        float difference = target - facingYaw_;
        while (difference > 180.0f)  difference -= 360.0f;
        while (difference < -180.0f) difference += 360.0f;
        facingYaw_ += difference * std::min(1.0f, 12.0f * deltaTime);
    }

    // --- checkpoints and falling ---------------------------------------------
    // Only static platforms are remembered: respawning onto where a moving
    // platform USED to be would drop you straight into the void.
    if (grounded_ && !wasGrounded) {
        bool onStatic = false;
        for (const Aabb& solid : staticSolids_) {
            if (overlapsOnOtherAxes(player_, solid, 1) &&
                std::abs(player_.bottom() - solid.top()) < 0.14f) {
                onStatic = true;
                break;
            }
        }
        if (onStatic) {

        }
    }

    if (player_.center.y < level1::kKillPlaneY) {
        respawn();
    }
}


//-----------------------------------------------------------------------------
// Enemies
//-----------------------------------------------------------------------------

Aabb PlatformerScene::enemyBox(const Enemy& enemy) const {
    const glm::vec3 size = cfg::plat::kEnemySize;
    return Aabb::fromCenterSize(enemy.position + glm::vec3(0.0f, size.y * 0.5f, 0.0f), size);
}

void PlatformerScene::updateEnemies(float deltaTime) {
    for (Enemy& enemy : enemies_) {
        if (!enemy.alive) {
            // Keep ticking so the squash animation can finish playing.
            enemy.squashTimer = std::max(0.0f, enemy.squashTimer - deltaTime);
            continue;
        }

        enemy.position.x += static_cast<float>(enemy.direction) * enemy.speed * deltaTime;

        // Turn round at the ends of the patrol. The bounds come straight from
        // the level data, so an enemy can never walk off its own platform.
        if (enemy.position.x <= enemy.minX) {
            enemy.position.x = enemy.minX;
            enemy.direction = 1;
        } else if (enemy.position.x >= enemy.maxX) {
            enemy.position.x = enemy.maxX;
            enemy.direction = -1;
        }
    }
}

void PlatformerScene::resolveEnemyContacts() {
    for (Enemy& enemy : enemies_) {
        if (!enemy.alive) continue;

        const Aabb box = enemyBox(enemy);
        if (!overlaps(player_, box)) continue;

        // A stomp means coming DOWN onto the top of it. The grace margin makes
        // a near miss read as a stomp rather than a death, which is the right
        // way to be wrong.
        const bool comingDown = velocity_.y < 0.0f;
        const bool onTop = player_.bottom() >= box.top() - cfg::plat::kStompGrace;
        const bool stompable = (enemy.kind == level1::EnemyKind::Walker);

        if (comingDown && onTop && stompable) {
            enemy.alive = false;
            enemy.squashTimer = cfg::plat::kEnemySquashTime;
            ++enemiesDefeated_;

            // Bounce off. This is what makes stomping feel like a move rather
            // than an accident, and it lets you chain one into the next jump.
            velocity_.y = cfg::plat::kStompBounceSpeed;
            jumping_ = false;
            grounded_ = false;
        } else {
            takeDamage(enemy.position);
        }
    }
}

void PlatformerScene::takeDamage(const glm::vec3& source) {
    if (invulnerableTimer_ > 0.0f) {
        return;  // still flashing from the last hit
    }

    --lives_;
    invulnerableTimer_ = cfg::plat::kInvulnerableTime;

    // Knock Roary back and up, away from whatever hit him, so he is not left
    // standing inside it taking the hit again the moment the timer expires.
    glm::vec3 away = player_.center - source;
    away.y = 0.0f;
    if (glm::length(away) < 0.001f) {
        away = glm::vec3(-1.0f, 0.0f, 0.0f);
    }
    away = glm::normalize(away);

    velocity_.x = away.x * cfg::plat::kHitKnockback;
    velocity_.z = away.z * cfg::plat::kHitKnockback;
    velocity_.y = cfg::plat::kHitKnockUp;
    grounded_ = false;
    jumping_ = false;

    if (lives_ <= 0) {
        restartFromStart();
    }
}

//-----------------------------------------------------------------------------
// Item blocks and bounce pads
//-----------------------------------------------------------------------------

void PlatformerScene::punchItemBlockAbove() {
    for (int i = 0; i < level1::kItemBlockCount; ++i) {
        if (itemBlockUsed_[static_cast<std::size_t>(i)]) continue;

        const Aabb block = Aabb::fromCenterSize(level1::kItemBlocks[i],
                                                cfg::plat::kItemBlockSize);

        // Directly overhead, and our head is right under its underside.
        if (!overlapsOnOtherAxes(player_, block, 1)) continue;
        if (std::abs(player_.top() - block.min().y) > 0.25f) continue;

        itemBlockUsed_[static_cast<std::size_t>(i)] = true;
        ++coinsCollected_;

        PoppedCoin coin;
        coin.origin = glm::vec3(block.center.x, block.max().y, block.center.z);
        coin.timer = cfg::plat::kPoppedCoinTime;
        poppedCoins_.push_back(coin);
        return;   // one block per bonk
    }
}

void PlatformerScene::checkBouncePads() {
    for (int i = 0; i < level1::kBouncePadCount; ++i) {
        const Aabb pad = Aabb::fromCenterSize(level1::kBouncePads[i].center,
                                              level1::kBouncePads[i].size);

        if (!overlapsOnOtherAxes(player_, pad, 1)) continue;
        if (std::abs(player_.bottom() - pad.top()) > 0.25f) continue;

        velocity_.y = cfg::plat::kBouncePadSpeed;
        grounded_ = false;
        jumping_ = false;
        bouncePadSquash_[static_cast<std::size_t>(i)] = cfg::plat::kBouncePadSquash;
        return;
    }
}

void PlatformerScene::updatePoppedCoins(float deltaTime) {
    for (PoppedCoin& coin : poppedCoins_) {
        coin.timer -= deltaTime;
    }
    poppedCoins_.erase(
        std::remove_if(poppedCoins_.begin(), poppedCoins_.end(),
                       [](const PoppedCoin& coin) { return coin.timer <= 0.0f; }),
        poppedCoins_.end());
}

//-----------------------------------------------------------------------------
// Lighting up a checkpoint. You have to be ON the ground near it - touching one
// in mid-air on the way past would bank progress you have not actually made.
//-----------------------------------------------------------------------------
void PlatformerScene::updateCheckpoints(float deltaTime) {
    checkpointFlash_ = std::max(0.0f, checkpointFlash_ - deltaTime);
    if (!grounded_) return;

    // Only ever forward: walking back down the tower must not un-bank it.
    for (int i = level1::kCheckpointCount - 1; i > checkpointIndex_; --i) {
        const level1::CheckpointDef& point = level1::kCheckpoints[i];

        const float dx = player_.center.x - point.position.x;
        const float dz = player_.center.z - point.position.z;
        const float dy = std::abs(player_.center.y - point.position.y);

        if (dx * dx + dz * dz <= point.radius * point.radius && dy < 1.6f) {
            checkpointIndex_ = i;
            checkpointFlash_ = 1.8f;
            std::cout << "[Floor 1] checkpoint: " << point.name << '\n';
            break;
        }
    }
}

void PlatformerScene::collectCoins() {
    for (int i = 0; i < level1::kCoinCount; ++i) {
        if (coinTaken_[static_cast<std::size_t>(i)]) continue;

        if (glm::distance(player_.center, level1::kCoins[i]) < cfg::plat::kCoinRadius + 0.55f) {
            coinTaken_[static_cast<std::size_t>(i)] = true;
            ++coinsCollected_;
        }
    }
}

void PlatformerScene::checkGoal() {
    const Aabb goal = Aabb::fromCenterSize(level1::kGoalPoint, level1::kGoalSize);
    if (!reachedGoal_ && overlaps(player_, goal)) {
        reachedGoal_ = true;
        goalHoldTimer_ = cfg::plat::kGoalHoldTime;
    }
}

void PlatformerScene::updateCamera(float deltaTime, bool snap) {
    const glm::vec3 target = player_.center + cfg::plat::kCameraOffset;

    if (snap) {
        cameraPosition_ = target;
        return;
    }
    // Frame-rate independent smoothing: the same easing at any frame rate.
    const float blend = 1.0f - std::exp(-cfg::plat::kCameraFollow * deltaTime);
    cameraPosition_ += (target - cameraPosition_) * blend;
}

bool PlatformerScene::findGroundShadow(float& outY) const {
    bool found = false;
    float best = 0.0f;

    for (const Aabb& solid : solids_) {
        if (!overlapsOnOtherAxes(player_, solid, 1)) continue;
        if (solid.top() > player_.bottom() + 0.05f) continue;  // above us

        if (!found || solid.top() > best) {
            best = solid.top();
            found = true;
        }
    }

    outY = best;
    return found;
}

//=============================================================================
// Render
//=============================================================================

void PlatformerScene::render() {
    Renderer& renderer = ctx().renderer;
    const int width = ctx().framebufferWidth;
    const int height = ctx().framebufferHeight;

    uiScale_ = static_cast<float>(height) / cfg::kUiReferenceHeight;

    // Floor 1's bright sky, tinted from the theme color.
    renderer.drawBackground(glm::mix(cfg::kBgTop, cfg::kF1Wall, 0.55f),
                            glm::mix(cfg::kBgBottom, cfg::kF1Wall, 0.25f),
                            cfg::kBgGlow, glm::vec2(0.0f, 0.1f),
                            cfg::kBgGlowRadius, 0.30f);

    Camera camera(cameraPosition_, player_.center + cfg::plat::kCameraLookAt);
    camera.setFovDegrees(cfg::plat::kCameraFovDeg);
    renderer.setCamera(camera.view(), camera.perspective(width, height));

    drawWorld();
    drawHud();

    // Last, so the blur takes in the HUD as well as the world.
    tutorial_.render(ctx(), uiScale_);
}

void PlatformerScene::drawWorld() {
    Renderer& renderer = ctx().renderer;

    // --- static platforms ----------------------------------------------------
    for (int i = 0; i < level1::kPlatformCount; ++i) {
        const level1::PlatformDef& platform = level1::kPlatforms[i];
        const glm::vec3 top = platform.warm ? cfg::plat::kPlatformWarm
                                            : cfg::plat::kPlatformCool;

        // A darker body with a bright cap: the cap is the surface you land on,
        // so making it read clearly is a gameplay matter, not decoration.
        renderer.drawBoxAt(platform.center, platform.size, cfg::plat::kPlatformEdge);
        renderer.drawBoxAt(platform.center + glm::vec3(0.0f, platform.size.y * 0.5f, 0.0f),
                           glm::vec3(platform.size.x, 0.16f, platform.size.z), top);
    }

    // --- moving platforms ----------------------------------------------------
    for (const MovingPlatform& platform : movingPlatforms_) {
        renderer.drawBoxAt(platform.center, platform.size, cfg::plat::kPlatformEdge);
        renderer.drawBoxAt(platform.center + glm::vec3(0.0f, platform.size.y * 0.5f, 0.0f),
                           glm::vec3(platform.size.x, 0.16f, platform.size.z),
                           cfg::plat::kMovingPlatform);
    }

    // --- route signs and checkpoint flags ------------------------------------
    drawRouteSigns();
    drawCheckpoints();

    // --- item blocks ---------------------------------------------------------
    for (int i = 0; i < level1::kItemBlockCount; ++i) {
        const bool used = itemBlockUsed_[static_cast<std::size_t>(i)];
        const glm::vec3 center = level1::kItemBlocks[i];
        const glm::vec3 size = cfg::plat::kItemBlockSize;

        if (used) {
            renderer.drawBoxAt(center, size, cfg::plat::kItemBlockSpent);
            continue;
        }

        // A live block pulses gently so it reads as "hit me".
        const float pulse = 0.5f + 0.5f * std::sin(elapsedTime_ * 4.0f
                                                   + static_cast<float>(i));
        renderer.drawBoxAt(center, size, cfg::plat::kItemBlockLive,
                           1.0f, 0.20f + 0.25f * pulse);

        // A band around the middle, so it is clearly a container and not just
        // another platform.
        renderer.drawBoxAt(center, glm::vec3(size.x * 1.04f, size.y * 0.22f, size.z * 1.04f),
                           cfg::plat::kItemBlockTrim, 1.0f, 0.35f);
    }

    // --- bounce pads -----------------------------------------------------------
    for (int i = 0; i < level1::kBouncePadCount; ++i) {
        const level1::BouncePadDef& pad = level1::kBouncePads[i];
        const float squash = bouncePadSquash_[static_cast<std::size_t>(i)]
                           / cfg::plat::kBouncePadSquash;

        // Squashes flat the instant it fires, then springs back.
        const float height = pad.size.y * (1.0f - 0.55f * squash);

        renderer.drawBoxAt(pad.center, glm::vec3(pad.size.x, pad.size.y * 0.4f, pad.size.z),
                           cfg::plat::kPlatformEdge);
        renderer.drawCylinderAt(glm::vec3(pad.center.x,
                                          pad.center.y - pad.size.y * 0.5f + height * 0.5f,
                                          pad.center.z),
                                glm::vec3(pad.size.x * 0.9f, height, pad.size.z * 0.9f),
                                cfg::plat::kBouncePadColor, 1.0f, 0.45f);
    }

    // --- coins knocked out of blocks -------------------------------------------
    for (const PoppedCoin& coin : poppedCoins_) {
        const float t = 1.0f - coin.timer / cfg::plat::kPoppedCoinTime;  // 0..1
        const float rise = cfg::plat::kPoppedCoinRise * std::sin(t * 1.5707963f);

        renderer.setDepthWrite(false);
        renderer.drawCylinder(
            makeTransform(coin.origin + glm::vec3(0.0f, 0.4f + rise, 0.0f),
                          glm::vec3(0.46f, 0.09f, 0.46f),
                          glm::vec3(90.0f, elapsedTime_ * 420.0f, 0.0f)),
            cfg::kF1Coin, 1.0f - t, 1.0f);
        renderer.setDepthWrite(true);
    }

    // --- coins ----------------------------------------------------------------
    for (int i = 0; i < level1::kCoinCount; ++i) {
        if (coinTaken_[static_cast<std::size_t>(i)]) continue;

        const float bob = std::sin(elapsedTime_ * 2.4f + static_cast<float>(i)) * 0.12f;
        renderer.drawCylinder(
            makeTransform(level1::kCoins[i] + glm::vec3(0.0f, bob, 0.0f),
                          glm::vec3(0.52f, 0.10f, 0.52f),
                          glm::vec3(90.0f, elapsedTime_ * cfg::plat::kCoinSpinRate, 0.0f)),
            cfg::kF1Coin, 1.0f, 0.45f);
    }

    // --- goal -----------------------------------------------------------------
    const float goalPulse = 0.5f + 0.5f * std::sin(elapsedTime_ * 3.0f);
    renderer.drawCylinderAt(level1::kGoalPoint,
                            glm::vec3(level1::kGoalSize.x * 1.6f, level1::kGoalSize.y,
                                      level1::kGoalSize.z * 1.6f),
                            cfg::plat::kGoalColor, 1.0f, 0.35f + 0.35f * goalPulse);
    for (int i = 0; i < 3; ++i) {
        const float y = 0.7f + static_cast<float>(i) * 0.5f;
        renderer.drawCylinderAt(level1::kGoalPoint + glm::vec3(0.0f, y, 0.0f),
                                glm::vec3(1.1f - static_cast<float>(i) * 0.22f, 0.07f,
                                          1.1f - static_cast<float>(i) * 0.22f),
                                cfg::plat::kGoalColor,
                                0.30f + 0.20f * goalPulse, 1.0f);
    }

    // --- depth cues -----------------------------------------------------------
    drawDepthCues();

    // --- enemies ------------------------------------------------------------
    drawEnemies();

    // --- Roary ------------------------------------------------------------------
    // Blink while invulnerable. Skipping whole frames is the clearest signal
    // that the hit registered and that he cannot be hit again yet.
    const bool blinkedOut = invulnerableTimer_ > 0.0f &&
                            std::fmod(invulnerableTimer_ * 11.0f, 1.0f) < 0.45f;
    if (!blinkedOut) {
        mascots::drawRoary(renderer,
                           glm::vec3(player_.center.x, player_.bottom(), player_.center.z),
                           cfg::plat::kPlayerSize.y, facingYaw_);
    }
}

//-----------------------------------------------------------------------------
// Making a 3D jump readable on a 2D screen.
//
// This camera is fixed, so moving AWAY from it and moving UP look almost
// identical: a platform drawn higher on screen might be higher, or it might
// just be further back, and there is nothing in a still frame to tell you
// which. That ambiguity is the single hardest thing about judging a jump here
// and it is a property of the projection, not something tuning can fix.
//
// What fixes it is giving the eye a second reference point on the SAME object:
//
//   1. a shadow on the surface below, which says where Roary is horizontally
//   2. a vertical line joining him to it, whose LENGTH says how high he is
//
// One alone is ambiguous; together they resolve it, because the line is drawn
// in the same perspective as everything else and the eye reads its length
// against the platforms around it. This is why so many 3D platformers draw
// one, and it costs almost nothing.
//-----------------------------------------------------------------------------
void PlatformerScene::drawDepthCues() {
    Renderer& renderer = ctx().renderer;

    float shadowY = 0.0f;
    if (!findGroundShadow(shadowY)) return;

    const float drop = std::clamp(player_.bottom() - shadowY, 0.0f, 9.0f);
    const float closeness = 1.0f - drop / 9.0f;

    renderer.setDepthWrite(false);

    // --- the drop line ------------------------------------------------------
    // Drawn as a stack of short segments rather than one tall box: evenly
    // spaced rungs give the eye something to count, which reads as a height
    // far better than a smooth bar does.
    if (drop > 0.35f) {
        constexpr float kRungSpacing = 0.55f;
        const int rungs = std::min(14, static_cast<int>(drop / kRungSpacing));

        for (int i = 0; i < rungs; ++i) {
            const float y = shadowY + 0.12f + static_cast<float>(i) * kRungSpacing;
            // Faintest at the top, so the line does not compete with Roary.
            const float strength = 1.0f - static_cast<float>(i) / static_cast<float>(rungs + 1);

            renderer.drawBoxAt(glm::vec3(player_.center.x, y, player_.center.z),
                               glm::vec3(0.09f, 0.20f, 0.09f),
                               cfg::plat::kDropLineColor, 0.30f + 0.45f * strength, 0.9f);
        }
    }

    // --- the shadow ---------------------------------------------------------
    // Shrinks and fades with height. A ring around it keeps the outline
    // readable even on a bright platform cap, where a flat disc washes out.
    const float radius = 0.95f * (0.45f + 0.55f * closeness);

    renderer.drawCylinderAt(glm::vec3(player_.center.x, shadowY + 0.03f, player_.center.z),
                            glm::vec3(radius, 0.02f, radius),
                            cfg::plat::kShadowColor, 0.34f + 0.34f * closeness, 1.0f);

    renderer.drawCylinderAt(glm::vec3(player_.center.x, shadowY + 0.05f, player_.center.z),
                            glm::vec3(radius * 1.26f, 0.015f, radius * 1.26f),
                            cfg::plat::kDropLineColor, 0.20f + 0.34f * closeness, 0.9f);

    renderer.setDepthWrite(true);
}

//-----------------------------------------------------------------------------
// The checkpoint flags.
//-----------------------------------------------------------------------------
void PlatformerScene::drawCheckpoints() {
    Renderer& renderer = ctx().renderer;

    for (int i = 0; i < level1::kCheckpointCount; ++i) {
        const level1::CheckpointDef& point = level1::kCheckpoints[i];
        const bool lit = (i <= checkpointIndex_);

        // Feet, not centre: the stored position is where Roary reappears.
        const glm::vec3 base = point.position
                             - glm::vec3(0.0f, cfg::plat::kPlayerSize.y * 0.5f, 0.0f);

        renderer.drawBoxAt(base + glm::vec3(0.0f, cfg::plat::kFlagHeight * 0.5f, 0.0f),
                           glm::vec3(0.10f, cfg::plat::kFlagHeight, 0.10f),
                           cfg::plat::kSignPostColor);

        // A lit flag flies out and pulses; an unlit one hangs limp and grey.
        const glm::vec3 color = lit ? cfg::plat::kFlagLit : cfg::plat::kFlagDim;
        const float pulse = lit
            ? 0.55f + 0.45f * std::sin(elapsedTime_ * 3.4f + static_cast<float>(i))
            : 0.0f;
        const float span = lit ? 0.85f : 0.42f;

        renderer.drawBoxAt(base + glm::vec3(span * 0.5f, cfg::plat::kFlagHeight - 0.30f, 0.0f),
                           glm::vec3(span, 0.46f, 0.05f),
                           color, 1.0f, 0.25f + 0.45f * pulse);
    }
}

//-----------------------------------------------------------------------------
// The signposts at the two forks.
//
// A post with a colored panel on it, drawn in the world so it sits in the
// scene properly, plus a screen-space label added later by drawSignLabels().
// The panel color alone carries the message - green for the safe branch,
// amber for the risky one - so the sign still reads if the text is too far
// away to be drawn.
//
// These are NOT added to solids_, so Roary walks straight through them.
//-----------------------------------------------------------------------------
void PlatformerScene::drawRouteSigns() {
    Renderer& renderer = ctx().renderer;
    using namespace cfg::plat;

    for (int i = 0; i < level1::kRouteSignCount; ++i) {
        const level1::RouteSignDef& sign = level1::kRouteSigns[i];
        const bool risky = (sign.risk == level1::RouteRisk::Risky);
        const glm::vec3 accent = risky ? kSignRiskColor : kSignSafeColor;

        // The post, standing on the floor.
        renderer.drawBoxAt(sign.base + glm::vec3(0.0f, kSignPostHeight * 0.5f, 0.0f),
                           kSignPostSize, kSignPostColor);

        // The panel. Faces the camera, which never rotates on this floor, so
        // no rotation is needed - it is just a thin box in the XY plane.
        const glm::vec3 panelCenter = sign.base + glm::vec3(0.0f, kSignPostHeight, 0.0f);
        renderer.drawBoxAt(panelCenter, kSignPanelSize, kSignPostColor);

        // A bright face on the front of the panel, pushed proud of the board
        // so the two are not coplanar and cannot z-fight.
        renderer.drawBoxAt(panelCenter + glm::vec3(0.0f, 0.0f, kSignPanelSize.z * 0.56f),
                           glm::vec3(kSignPanelSize.x * 0.90f, kSignPanelSize.y * 0.74f,
                                     kSignPanelSize.z * 0.22f),
                           accent, 1.0f, 0.45f);

        // An arrow-ish chevron under the panel pointing down the branch, so
        // the sign says WHICH WAY and not just "something is here". The risky
        // branches all run toward the camera and the safe ones away from it,
        // which is what the sign of the offset below encodes.
        const float toward = risky ? 1.0f : -1.0f;
        for (int step = 0; step < 3; ++step) {
            const float t = static_cast<float>(step);
            renderer.drawBoxAt(sign.base + glm::vec3(0.0f, 0.12f, toward * (0.55f + t * 0.55f)),
                               glm::vec3(0.62f - t * 0.14f, 0.07f, 0.20f),
                               accent, 0.55f - t * 0.13f, 1.0f);
        }

        // A soft pulse on the panel edge so the signs catch the eye at the
        // moment you arrive at the fork rather than after you have jumped.
        const float pulse = 0.5f + 0.5f * std::sin(elapsedTime_ * 2.6f + static_cast<float>(i));
        renderer.drawBoxAt(panelCenter + glm::vec3(0.0f, kSignPanelSize.y * 0.5f, 0.0f),
                           glm::vec3(kSignPanelSize.x * 1.02f, 0.06f, kSignPanelSize.z * 1.3f),
                           accent, 0.35f + 0.45f * pulse, 1.0f);
    }
}

//-----------------------------------------------------------------------------
// The text on the signs.
//
// Drawn in screen space rather than as 3D letters: the font is a bitmap one
// that only knows how to draw flat, and projecting the panel's position into
// screen coordinates gives the same result for far less work. Labels fade out
// with distance so distant forks do not clutter the view.
//-----------------------------------------------------------------------------
void PlatformerScene::drawSignLabels() {
    Renderer& renderer = ctx().renderer;
    TextRenderer& text = renderer.text();
    using namespace cfg::plat;

    for (int i = 0; i < level1::kRouteSignCount; ++i) {
        const level1::RouteSignDef& sign = level1::kRouteSigns[i];

        // Two anchors, both in WORLD space and stacked above the panel. Using
        // world positions rather than a fixed pixel offset means the two lines
        // spread apart as you get close, exactly like the sign itself does.
        const float panelTop = kSignPostHeight + kSignPanelSize.y * 0.5f;
        const glm::vec3 titleAt  = sign.base + glm::vec3(0.0f, panelTop + 1.05f, 0.0f);
        const glm::vec3 detailAt = sign.base + glm::vec3(0.0f, panelTop + 0.45f, 0.0f);

        const float distance = glm::length(titleAt - player_.center);
        if (distance > kSignLabelRange) continue;

        glm::vec3 titleScreen(0.0f);
        glm::vec3 detailScreen(0.0f);
        const int fbWidth = ctx().framebufferWidth;
        const int fbHeight = ctx().framebufferHeight;
        if (!worldToScreen(titleAt, renderer.viewProjection(), fbWidth, fbHeight, titleScreen) ||
            !worldToScreen(detailAt, renderer.viewProjection(), fbWidth, fbHeight, detailScreen)) {
            continue;   // behind the camera
        }

        // Full strength up close, gone by the time you are a fork away.
        const float fade = std::clamp((kSignLabelRange - distance) / (kSignLabelRange * 0.40f),
                                      0.0f, 1.0f);

        // Text grows as you approach, so the sign you are standing at is the
        // one that reads loudest. Clamped at both ends so it never gets silly.
        const float nearness = std::clamp(10.0f / std::max(distance, 1.0f), 0.70f, 1.45f);

        const bool risky = (sign.risk == level1::RouteRisk::Risky);
        const glm::vec3 accent = risky ? kSignRiskColor : kSignSafeColor;

        text.drawCentered(sign.title, titleScreen.x, titleScreen.y,
                          2.6f * uiScale_ * nearness, accent, fade);
        text.drawCentered(sign.detail, detailScreen.x, detailScreen.y,
                          1.7f * uiScale_ * nearness, cfg::kTextPrimary, fade * 0.85f);
    }
}

//-----------------------------------------------------------------------------
// The enemies are original creatures, built from the same rounded primitives
// as the mascots so they sit in the same world.
//-----------------------------------------------------------------------------
void PlatformerScene::drawEnemies() {
    Renderer& renderer = ctx().renderer;
    const glm::vec3 size = cfg::plat::kEnemySize;

    for (const Enemy& enemy : enemies_) {
        if (!enemy.alive && enemy.squashTimer <= 0.0f) continue;

        const bool spiker = (enemy.kind == level1::EnemyKind::Spiker);
        const glm::vec3 body = spiker ? cfg::plat::kSpikerBody : cfg::plat::kWalkerBody;

        // A squashed enemy flattens into the floor over its last few frames.
        float squash = 1.0f;
        if (!enemy.alive) {
            squash = enemy.squashTimer / cfg::plat::kEnemySquashTime;
        }

        const float height = size.y * (0.18f + 0.82f * squash);
        const float width = size.x * (1.0f + 0.5f * (1.0f - squash));
        const glm::vec3 center = enemy.position + glm::vec3(0.0f, height * 0.5f, 0.0f);

        // Waddle: lean into the direction of travel.
        const float waddle = enemy.alive
            ? std::sin(elapsedTime_ * 9.0f + enemy.position.x) * 7.0f : 0.0f;

        renderer.drawSphere(makeTransform(center, glm::vec3(width, height, size.z),
                                          glm::vec3(0.0f, 0.0f, waddle)),
                            body);

        if (!enemy.alive) continue;   // no feet or eyes on a pancake

        // Feet.
        for (int side = 0; side < 2; ++side) {
            const float x = (side == 0 ? -0.24f : 0.24f);
            renderer.drawSphereAt(enemy.position + glm::vec3(x, 0.10f, 0.0f),
                                  glm::vec3(0.26f, 0.18f, 0.30f),
                                  spiker ? cfg::plat::kSpikerSpike : cfg::plat::kWalkerFoot);
        }

        // Eyes, looking the way it is walking.
        const float lookZ = size.z * 0.42f;
        mascots::drawEyePair(renderer,
                             enemy.position + glm::vec3(0.0f, height * 0.62f, lookZ),
                             0.30f, 0.15f, cfg::kEyeWhite, cfg::kEyeDark);

        // A Spiker wears its warning on top: these spikes are why stomping it
        // hurts instead of helping.
        if (spiker) {
            for (int i = 0; i < 4; ++i) {
                const float angle = 6.2831853f * static_cast<float>(i) / 4.0f;
                renderer.drawPyramidAt(
                    enemy.position + glm::vec3(std::sin(angle) * 0.20f,
                                               height + 0.10f,
                                               std::cos(angle) * 0.20f),
                    glm::vec3(0.20f, 0.30f, 0.20f), cfg::plat::kSpikerSpike);
            }
        }
    }
}

void PlatformerScene::drawHud() {
    Renderer& renderer = ctx().renderer;
    TextRenderer& text = renderer.text();

    const float width = static_cast<float>(ctx().framebufferWidth);
    const float height = static_cast<float>(ctx().framebufferHeight);
    const float centerX = width * 0.5f;
    const auto px = [this](float designPixels) { return designPixels * uiScale_; };

    text.begin(ctx().framebufferWidth, ctx().framebufferHeight);

    // World-anchored labels first, so the HUD proper draws on top of them.
    drawSignLabels();

    const cfg::FloorInfo& info = cfg::kFloorInfo[0];
    text.drawCentered(info.name, centerX, px(26.0f),
                      px(cfg::kFloorNameScale), cfg::kTextPrimary);
    text.drawCentered(info.description, centerX, px(72.0f),
                      px(cfg::kDescriptionScale), cfg::kTextDim);

    // Counters, top right.
    const std::string coins = "COINS " + std::to_string(coinsCollected_) +
                              "/" + std::to_string(level1::kTotalCoins);
    text.draw(coins, width - px(24.0f) - TextRenderer::measureWidth(coins, px(3.0f)),
              px(26.0f), px(3.0f), cfg::kFiuGold);

    // Lives, drawn as pips so they read at a glance.
    std::string livesLabel = "LIVES ";
    for (int i = 0; i < cfg::plat::kStartingLives; ++i) {
        livesLabel += (i < lives_) ? "*" : "-";
    }
    text.draw(livesLabel,
              width - px(24.0f) - TextRenderer::measureWidth(livesLabel, px(3.0f)),
              px(62.0f), px(3.0f),
              lives_ > 1 ? cfg::kTextComplete : cfg::kTextLocked);

    const std::string fallsLabel = "FALLS " + std::to_string(falls_) +
                                   "   SQUASHED " + std::to_string(enemiesDefeated_);
    text.draw(fallsLabel,
              width - px(24.0f) - TextRenderer::measureWidth(fallsLabel, px(cfg::kHintScale)),
              px(100.0f), px(cfg::kHintScale), cfg::kTextDim);

    if (checkpointFlash_ > 0.0f && !reachedGoal_) {
        const std::string flash =
            std::string("CHECKPOINT - ") + level1::kCheckpoints[checkpointIndex_].name;
        text.drawCentered(flash, centerX, height * 0.34f, px(3.4f),
                          cfg::plat::kFlagLit, std::min(1.0f, checkpointFlash_));
    }

    if (reachedGoal_) {
        const std::string banner = (coinsCollected_ == level1::kTotalCoins)
            ? "FLOOR CLEARED - ALL COINS!"
            : "FLOOR CLEARED!";
        text.drawCentered(banner, centerX, height * 0.42f,
                          px(5.0f), cfg::kTextComplete);
    }

    text.drawCentered("WASD - MOVE     SPACE - JUMP     R - RESPAWN",
                      centerX, height - px(78.0f), px(cfg::kHintScale), cfg::kTextPrimary);
    text.drawCentered("ESC - BACK TO THE TOWER     C - DEBUG COMPLETE",
                      centerX, height - px(48.0f), px(cfg::kHintScale), cfg::kTextDim);

    text.end();
}
