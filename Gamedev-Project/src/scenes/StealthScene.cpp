// Runs the stealth floor: movement with collision against the room and its inner
// walls, the guard's patrol, vision cone and alert state, the four paws, and the
// door that unlocks once all of them are taken. A thrown rock flies straight ahead
// until it reaches its range or the first wall, and draws the guard to that spot.
// Being seen returns Roary to the start and resets the guard, but the paws he has
// already collected stay collected.
//
// Rocks are the floor's resource and there are only two. The guard's lap ends
// with him pausing in the exit's room facing the door, so leaving usually means
// spending one to pull him away - which is what makes an earlier throw a real
// decision. They are not refilled when he is caught.

#include "scenes/StealthScene.h"

#include "core/MascotModels.h"

#include "core/Camera.h"
#include "core/GameProgress.h"
#include "core/Input.h"
#include "core/Renderer.h"
#include "core/SceneContext.h"
#include "core/SceneManager.h"

#include <GLFW/glfw3.h>
#include <glm/common.hpp>
#include <glm/geometric.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/trigonometric.hpp>

#include <algorithm>
#include <cmath>
#include <string>

namespace {
const float kWallStep = 0.1f;

float floorDistance(const glm::vec3& a, const glm::vec3& b) {
    const float dx = b.x - a.x;
    const float dz = b.z - a.z;
    return std::sqrt(dx * dx + dz * dz);
}

float angleToward(const glm::vec3& from, const glm::vec3& to) {
    return glm::degrees(std::atan2(to.x - from.x, to.z - from.z));
}

glm::mat4 visionConeTransform(const glm::vec3& apex, float facingDeg,
                              float range, float width, float thickness) {
    glm::mat4 model(1.0f);
    model = glm::translate(model, apex);
    model = glm::rotate(model, glm::radians(facingDeg), glm::vec3(0, 1, 0));
    model = glm::rotate(model, glm::radians(-90.0f), glm::vec3(1, 0, 0));
    model = glm::translate(model, glm::vec3(0.0f, -range * 0.5f, 0.0f));
    model = glm::scale(model, glm::vec3(width, range, thickness));
    return model;
}

}

bool StealthScene::init() {
    playerPos_        = cfg::kF3StartPos;
    moveDir_          = glm::vec2(0.0f);
    facingDeg_        = 180.0f;
    sneaking_         = false;
    caughtFlashTimer_ = 0.0f;

    resetGuard();

    itemCollected_.fill(false);

    rocksLeft_ = cfg::kF3RockCount;

    // The controls card, ordered the way the floor teaches them: you move,
    // then you learn that moving slower keeps you hidden, then the rock -
    // which is the floor's one scarce resource and the thing most worth
    // explaining before it is spent.
    static const TutorialStep kSteps[] = {
        {"WASD / ARROWS", "MOVE",   "KEEP OUT OF THE GUARD'S CONE",        DemoAction::Run},
        {"SHIFT",         "SNEAK",  "SLOWER, BUT HE CANNOT SEE AS FAR",    DemoAction::Strafe},
        {"E",             "THROW",  "ONLY TWO ROCKS - THEY PULL HIM AWAY", DemoAction::Jump},
    };

    if (!ctx().debugStart.skipIntro) {
        tutorial_.begin("FLOOR 3 - SILENT PAWS",
                        "COLLECT ALL FOUR PAWS, THEN LEAVE BY THE DOOR.",
                        kSteps, 3);
    }

    return true;
}

void StealthScene::returnToMenu() {
    ctx().manager.requestScene(SceneId::LevelSelect);
}

void StealthScene::handleInput(const Input& input) {
    // While the card is up it owns the input: it returns true once it has
    // consumed the press, so nothing below runs and Roary cannot wander off
    // behind it.
    if (tutorial_.handleInput(input)) {
        return;
    }

    if (input.wasPressed(GLFW_KEY_ESCAPE)) {
        returnToMenu();
        return;
    }

    if (input.wasPressed(GLFW_KEY_C)) {
        ctx().progress.markCompleted(kFloorIndex);
        returnToMenu();
        return;
    }

    glm::vec2 direction(0.0f);

    if (input.isDown(GLFW_KEY_W) || input.isDown(GLFW_KEY_UP))    direction.y -= 1.0f;
    if (input.isDown(GLFW_KEY_S) || input.isDown(GLFW_KEY_DOWN))  direction.y += 1.0f;
    if (input.isDown(GLFW_KEY_A) || input.isDown(GLFW_KEY_LEFT))  direction.x -= 1.0f;
    if (input.isDown(GLFW_KEY_D) || input.isDown(GLFW_KEY_RIGHT)) direction.x += 1.0f;

    const float length = glm::length(direction);
    moveDir_ = (length > 0.0f) ? direction / length : glm::vec2(0.0f);

    sneaking_ = input.isDown(GLFW_KEY_LEFT_SHIFT)
             || input.isDown(GLFW_KEY_RIGHT_SHIFT);

    if (input.wasPressed(GLFW_KEY_E)) {
        throwRock();
    }
}

bool StealthScene::pointInsideWall(const glm::vec3& point) {
    for (int i = 0; i < cfg::kF3InnerWallCount; ++i) {
        const cfg::F3WallSlab& wall = cfg::kF3InnerWalls[i];

        const bool insideX = std::fabs(point.x - wall.centerX) < wall.sizeX * 0.5f;
        const bool insideZ = std::fabs(point.z - wall.centerZ) < wall.sizeZ * 0.5f;

        if (insideX && insideZ) {
            return true;
        }
    }
    return false;
}

glm::vec3 StealthScene::walkUntilWall(const glm::vec3& from, const glm::vec3& to,
                                      bool& outBlocked) {
    const float distance = floorDistance(from, to);
    const int steps = std::max(1, static_cast<int>(std::ceil(distance / kWallStep)));

    glm::vec3 lastClear = from;

    for (int i = 1; i <= steps; ++i) {
        const float t = static_cast<float>(i) / static_cast<float>(steps);
        const glm::vec3 point = from + (to - from) * t;

        if (pointInsideWall(point)) {
            outBlocked = true;
            return lastClear;
        }
        lastClear = point;
    }

    outBlocked = false;
    return to;
}

glm::vec3 StealthScene::clampToRoom(const glm::vec3& position, float radius) const {
    const float limitX = cfg::kF3RoomHalfX - radius;
    const float limitZ = cfg::kF3RoomHalfZ - radius;

    return glm::vec3(std::clamp(position.x, -limitX, limitX),
                     position.y,
                     std::clamp(position.z, -limitZ, limitZ));
}

void StealthScene::resolveInnerWalls(glm::vec3& position, int axis, float delta,
                                     float radius) const {
    if (delta == 0.0f) {
        return;
    }

    for (int i = 0; i < cfg::kF3InnerWallCount; ++i) {
        const cfg::F3WallSlab& wall = cfg::kF3InnerWalls[i];

        const float minX = wall.centerX - wall.sizeX * 0.5f;
        const float maxX = wall.centerX + wall.sizeX * 0.5f;
        const float minZ = wall.centerZ - wall.sizeZ * 0.5f;
        const float maxZ = wall.centerZ + wall.sizeZ * 0.5f;

        const bool overlapping =
            position.x + radius > minX && position.x - radius < maxX &&
            position.z + radius > minZ && position.z - radius < maxZ;

        if (!overlapping) {
            continue;
        }

        if (axis == 0) {
            position.x = (delta > 0.0f) ? minX - radius : maxX + radius;
        } else {
            position.z = (delta > 0.0f) ? minZ - radius : maxZ + radius;
        }
    }
}

void StealthScene::movePlayer(float deltaTime) {
    if (moveDir_ == glm::vec2(0.0f)) {
        return;
    }

    const float speed  = sneaking_ ? cfg::kF3SneakSpeed : cfg::kF3WalkSpeed;
    const float radius = cfg::kF3PlayerRadius;

    const float deltaX = moveDir_.x * speed * deltaTime;
    const float deltaZ = moveDir_.y * speed * deltaTime;

    playerPos_.x += deltaX;
    resolveInnerWalls(playerPos_, 0, deltaX, radius);

    playerPos_.z += deltaZ;
    resolveInnerWalls(playerPos_, 2, deltaZ, radius);

    playerPos_ = clampToRoom(playerPos_, radius);

    facingDeg_ = glm::degrees(std::atan2(moveDir_.x, moveDir_.y));
}

void StealthScene::collectNearbyItems() {
    for (int i = 0; i < cfg::kF3ItemCount; ++i) {
        if (!itemCollected_[i] &&
            floorDistance(playerPos_, cfg::kF3ItemPositions[i]) <= cfg::kF3ItemPickupRadius) {
            itemCollected_[i] = true;
        }
    }
}

int StealthScene::collectedCount() const {
    return static_cast<int>(
        std::count(itemCollected_.begin(), itemCollected_.end(), true));
}

bool StealthScene::doorIsOpen() const {
    return collectedCount() == cfg::kF3ItemCount;
}

void StealthScene::checkDoor() {
    const glm::vec3 door(cfg::kF3RoomHalfX, 0.0f, cfg::kF3DoorZ);

    // Reaching the door is all it takes. What makes it hard is where the door
    // is: the guard's lap ends with him pausing in this room looking straight
    // at it, so the last few steps are the ones most likely to be watched.
    if (doorIsOpen() && floorDistance(playerPos_, door) <= cfg::kF3DoorTriggerRadius) {
        ctx().progress.markCompleted(kFloorIndex);
        returnToMenu();
    }
}

void StealthScene::resetGuard() {
    const glm::vec3& first = cfg::kF3PatrolPoints[0].position;
    patrolIndex_ = 1;

    guardPos_        = first;
    guardFacingDeg_  = angleToward(first, cfg::kF3PatrolPoints[patrolIndex_].position);
    guardPauseTimer_ = 0.0f;
    guardAlertTimer_ = 0.0f;
}

void StealthScene::updateGuard(float deltaTime) {
    float targetFacingDeg = guardFacingDeg_;

    if (guardIsDistracted()) {
        guardAlertTimer_ = std::max(0.0f, guardAlertTimer_ - deltaTime);
        targetFacingDeg = guardIsDistracted() ? angleToward(guardPos_, guardAlertTarget_)
                                              : guardFacingBeforeAlert_;
    } else if (guardPauseTimer_ > 0.0f) {
        guardPauseTimer_ = std::max(0.0f, guardPauseTimer_ - deltaTime);
    } else {
        const cfg::F3PatrolPoint& point = cfg::kF3PatrolPoints[patrolIndex_];
        const float distance = floorDistance(guardPos_, point.position);
        const float step     = cfg::kF3GuardSpeed * deltaTime;

        if (distance <= step) {
            guardPos_        = point.position;
            guardPauseTimer_ = point.pauseSeconds;
            patrolIndex_     = (patrolIndex_ + 1) % cfg::kF3PatrolCount;
        } else {
            const glm::vec3 direction = (point.position - guardPos_) / distance;
            guardPos_ += direction * step;
            targetFacingDeg = angleToward(guardPos_, point.position);
        }
    }

    guardFacingDeg_ = targetFacingDeg;
}

float StealthScene::visionRange() const {
    return sneaking_ ? cfg::kF3VisionRange * cfg::kF3SneakVisionMul : cfg::kF3VisionRange;
}

bool StealthScene::guardCanSeePlayer() const {
    const float distance = floorDistance(guardPos_, playerPos_);

    if (distance > visionRange()) {
        return false;
    }
    if (distance < 0.01f) {
        return true;
    }

    const float facingRad = glm::radians(guardFacingDeg_);
    const glm::vec3 forward(std::sin(facingRad), 0.0f, std::cos(facingRad));
    const glm::vec3 toPlayer = (playerPos_ - guardPos_) / distance;

    if (glm::dot(forward, toPlayer) < std::cos(glm::radians(cfg::kF3VisionHalfAngleDeg))) {
        return false;
    }

    bool blocked = false;
    walkUntilWall(guardPos_, playerPos_, blocked);
    return !blocked;
}

void StealthScene::getCaught() {
    playerPos_        = cfg::kF3StartPos;
    moveDir_          = glm::vec2(0.0f);
    facingDeg_        = 180.0f;
    caughtFlashTimer_ = cfg::kF3CaughtFlashTime;

    // Rocks are NOT handed back. They are the floor's scarce resource, and a
    // capture that refilled them would make throwing one free.

    resetGuard();
}

// Where a rock thrown right now would stop: at its full range, at the first
// wall, or against the guard if the throw passes close to him. The preview and
// the throw both call this, so the marker cannot promise something the throw
// does not do.
glm::vec3 StealthScene::rockLanding() const {
    const float facingRad = glm::radians(facingDeg_);
    const glm::vec3 forward(std::sin(facingRad), 0.0f, std::cos(facingRad));
    const glm::vec3 target = clampToRoom(playerPos_ + forward * cfg::kF3RockThrowRange, 0.0f);

    bool blocked = false;
    glm::vec3 landing = walkUntilWall(playerPos_, target, blocked);

    // Does the throw pass close to the guard on its way? Find the point on the
    // flight line nearest to him: project him onto the line and clamp that to
    // the segment, so a guard behind the player or beyond the landing point
    // does not count.
    const glm::vec3 flight = landing - playerPos_;
    const float flightLengthSq = flight.x * flight.x + flight.z * flight.z;

    if (flightLengthSq > 0.0001f) {
        const float along = ((guardPos_.x - playerPos_.x) * flight.x +
                             (guardPos_.z - playerPos_.z) * flight.z) / flightLengthSq;
        const float clamped = std::clamp(along, 0.0f, 1.0f);
        const glm::vec3 nearest = playerPos_ + flight * clamped;

        // Close enough to hit him: the rock stops there rather than carrying
        // on. Without this a throw from point blank overshoots him entirely
        // and the noise lands out of earshot - see kF3RockCatchRadius.
        if (floorDistance(nearest, guardPos_) <= cfg::kF3RockCatchRadius) {
            landing = nearest;
        }
    }

    return landing;
}

void StealthScene::throwRock() {
    if (rocksLeft_ <= 0) {
        return;
    }
    --rocksLeft_;

    const glm::vec3 landing = rockLanding();

    if (floorDistance(guardPos_, landing) <= cfg::kF3NoiseRadius) {
        if (!guardIsDistracted()) {
            guardFacingBeforeAlert_ = guardFacingDeg_;
        }
        guardAlertTimer_  = cfg::kF3GuardAlertTime;
        guardAlertTarget_ = landing;
    }
}

void StealthScene::update(float deltaTime) {
    // The card freezes the floor. The guard does not patrol and nothing can
    // catch Roary while the player is still reading.
    if (tutorial_.active()) {
        tutorial_.update(deltaTime);
        return;
    }

    movePlayer(deltaTime);
    collectNearbyItems();
    checkDoor();
    updateGuard(deltaTime);

    if (guardCanSeePlayer()) {
        getCaught();
    }

    caughtFlashTimer_ = std::max(0.0f, caughtFlashTimer_ - deltaTime);
}

void StealthScene::render() {
    Renderer& renderer = ctx().renderer;
    const int width  = ctx().framebufferWidth;
    const int height = ctx().framebufferHeight;

    uiScale_ = static_cast<float>(height) / cfg::kUiReferenceHeight;

    renderer.drawBackground(
        glm::mix(cfg::kBgTop, cfg::kF3Wall, 0.70f),
        glm::mix(cfg::kBgBottom, cfg::kF3Wall, 0.30f),
        cfg::kF3Light,
        glm::vec2(0.0f, 0.1f),
        cfg::kBgGlowRadius,
        0.10f);

    Camera camera(cfg::kF3CameraPos, cfg::kF3CameraTarget);
    camera.setFovDegrees(cfg::kF3CameraFovDeg);
    renderer.setCamera(camera.view(), camera.perspective(width, height));

    drawRoom();
    drawDoor();
    drawAimPreview();   // on the deck, under everything standing on it
    drawItems();
    drawGuard();
    drawRoary();
    drawVisionCone();
    drawUi();

    // Last, so the blur takes in the HUD as well as the world.
    tutorial_.render(ctx(), uiScale_);
}

void StealthScene::drawRoom() {
    Renderer& renderer = ctx().renderer;

    const float halfX  = cfg::kF3RoomHalfX;
    const float halfZ  = cfg::kF3RoomHalfZ;
    const float thick  = cfg::kF3WallThick;
    const float height = cfg::kF3WallHeight;

    renderer.drawBoxAt(glm::vec3(0.0f, -0.10f, 0.0f),
                       glm::vec3(halfX * 2.0f, 0.20f, halfZ * 2.0f),
                       cfg::kF3Floor);

    const auto drawWall = [&](float centerX, float centerZ,
                              float sizeX, float sizeZ, float wallHeight) {
        renderer.drawBoxAt(glm::vec3(centerX, wallHeight * 0.5f, centerZ),
                           glm::vec3(sizeX, wallHeight, sizeZ),
                           cfg::kF3WallIn);
    };

    const float spanX = halfX * 2.0f + thick * 2.0f;
    const float spanZ = halfZ * 2.0f;

    drawWall(0.0f, -halfZ - thick * 0.5f, spanX, thick, height);
    drawWall(-halfX - thick * 0.5f, 0.0f, thick, spanZ, height);
    drawWall( halfX + thick * 0.5f, 0.0f, thick, spanZ, height);
    drawWall(0.0f, halfZ + thick * 0.5f, spanX, thick, cfg::kF3NearWallHeight);

    for (int i = 0; i < cfg::kF3InnerWallCount; ++i) {
        const cfg::F3WallSlab& wall = cfg::kF3InnerWalls[i];
        drawWall(wall.centerX, wall.centerZ, wall.sizeX, wall.sizeZ,
                 cfg::kF3InnerWallHeight);
    }
}

void StealthScene::drawDoor() {
    const glm::vec3 color = doorIsOpen() ? cfg::kF3DoorOpen : cfg::kF3DoorLocked;

    ctx().renderer.drawBoxAt(
        glm::vec3(cfg::kF3RoomHalfX + cfg::kF3WallThick * 0.5f,
                  cfg::kF3DoorHeight * 0.5f,
                  cfg::kF3DoorZ),
        glm::vec3(cfg::kF3WallThick * 1.2f, cfg::kF3DoorHeight, cfg::kF3DoorWidth),
        color);
}

void StealthScene::drawItems() {
    for (int i = 0; i < cfg::kF3ItemCount; ++i) {
        if (itemCollected_[i]) {
            continue;
        }

        const glm::vec3& item = cfg::kF3ItemPositions[i];
        ctx().renderer.drawSphereAt(glm::vec3(item.x, cfg::kF3ItemHoverY, item.z),
                                    glm::vec3(cfg::kF3ItemSize),
                                    cfg::kF3ItemPaw);
    }
}

void StealthScene::drawGuard() {
    Renderer& renderer = ctx().renderer;

    const float bodyHeight = cfg::kF3GuardBodyHeight;
    const float headSize   = cfg::kF3GuardHeadSize;
    const float width      = cfg::kF3GuardRadius * 2.0f;

    renderer.drawBoxAt(guardPos_ + glm::vec3(0.0f, bodyHeight * 0.5f, 0.0f),
                       glm::vec3(width, bodyHeight, width),
                       cfg::kF3GuardBody);

    renderer.drawBoxAt(guardPos_ + glm::vec3(0.0f, bodyHeight + headSize * 0.5f, 0.0f),
                       glm::vec3(headSize),
                       cfg::kF3GuardHead);
}

// Shows where the next rock lands and how far its noise carries. Drawn on the
// deck whenever a rock is left, so the two numbers that decide whether a throw
// works - the range and the hearing radius - are both visible before you
// spend one rather than guessed at afterwards.
void StealthScene::drawAimPreview() {
    if (rocksLeft_ <= 0) {
        return;
    }

    Renderer& renderer = ctx().renderer;
    const glm::vec3 landing = rockLanding();

    renderer.setDepthWrite(false);

    // The reach of the noise, drawn first and faint. This is the circle the
    // guard has to be standing in.
    renderer.drawCylinderAt(glm::vec3(landing.x, 0.02f, landing.z),
                            glm::vec3(cfg::kF3NoiseRadius * 2.0f, 0.02f,
                                      cfg::kF3NoiseRadius * 2.0f),
                            cfg::kF3AimNoiseColor, cfg::kF3AimNoiseAlpha, 1.0f);

    // The landing spot itself, brighter and small, so the centre of that
    // circle is unambiguous.
    renderer.drawCylinderAt(glm::vec3(landing.x, 0.03f, landing.z),
                            glm::vec3(0.70f, 0.02f, 0.70f),
                            cfg::kF3AimMarkColor, cfg::kF3AimMarkAlpha, 1.0f);

    renderer.setDepthWrite(true);
}

void StealthScene::drawRoary() {
    const float tint = (caughtFlashTimer_ > 0.0f) ? 0.6f : 0.0f;

    mascots::drawRoary(ctx().renderer, playerPos_,
                       mascots::kRoaryNaturalHeight * cfg::kF3PlayerScale,
                       facingDeg_, 0.0f, tint, cfg::kF3CaughtTint);
}

void StealthScene::drawVisionCone() {
    Renderer& renderer = ctx().renderer;

    const float range = visionRange();
    const float width = 2.0f * range * std::tan(glm::radians(cfg::kF3VisionHalfAngleDeg));

    const glm::vec3 coneColor = guardIsDistracted() ? cfg::kF3ConeAlerted : cfg::kF3ConeCalm;
    const glm::vec3 apex(guardPos_.x, cfg::kF3ConeApexY, guardPos_.z);

    renderer.setDepthWrite(false);
    renderer.drawPyramid(
        visionConeTransform(apex, guardFacingDeg_, range, width, cfg::kF3ConeHeight),
        coneColor, cfg::kF3ConeAlpha, 1.0f);
    renderer.setDepthWrite(true);
}

float StealthScene::px(float designPixels) const {
    return designPixels * uiScale_;
}

void StealthScene::drawUi() {
    TextRenderer& text = ctx().renderer.text();
    const int width  = ctx().framebufferWidth;
    const int height = ctx().framebufferHeight;

    text.begin(width, height);

    const float centerX = static_cast<float>(width) * 0.5f;
    const float bottom  = static_cast<float>(height);
    const float hint    = px(cfg::kHintScale);

    text.drawCentered(cfg::kFloorInfo[kFloorIndex].name, centerX, px(32.0f),
                      px(cfg::kFloorNameScale), cfg::kTextPrimary);

    text.draw("PAWS " + std::to_string(collectedCount())
                  + "/" + std::to_string(cfg::kF3ItemCount),
              px(24.0f), px(24.0f), hint, cfg::kTextPrimary);
    text.draw("ROCKS " + std::to_string(rocksLeft_)
                  + "/" + std::to_string(cfg::kF3RockCount),
              px(24.0f), px(54.0f), hint, cfg::kTextPrimary);

    // Once the paws are in, point the player at the exit. The guard standing in
    // front of it is the problem they then have to solve.
    if (doorIsOpen()) {
        text.drawCentered("THE DOOR IS OPEN - GET PAST THE GUARD",
                          centerX, bottom - px(160.0f), hint, cfg::kTextComplete);
    }

    text.drawCentered("WASD - MOVE     SHIFT - SNEAK     E - THROW A ROCK",
                      centerX, bottom - px(90.0f), hint, cfg::kTextPrimary);
    text.drawCentered("ESC - BACK TO THE TOWER     C - DEBUG COMPLETE",
                      centerX, bottom - px(54.0f), hint, cfg::kTextDim);

    text.end();
}
