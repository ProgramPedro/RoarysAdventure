// BossScene.cpp, Top floor, Rival Showdown
// Rocky loops through Waiting, Telegraph, Charging, Stunned and Recover. Dodge his charge so
// he hits the wall, then touch him while he is stunned to damage him. Beating Rocky wins.
// As his health drops, Sebastian and then Owlsley join in. They cannot be hurt, they only attack.

#include "scenes/BossScene.h"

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

bool BossScene::init() {
    resetFight();
    return true;
}

void BossScene::returnToMenu() {
    ctx().manager.requestScene(SceneId::LevelSelect);
}

void BossScene::handleInput(const Input& input) {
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

    if (input.wasPressed(GLFW_KEY_SPACE)) {
        startDash();
    }
}

// A short burst that cannot be steered, and Roary cannot be hurt while it lasts
void BossScene::startDash() {
    if (dashCooldown_ > 0.0f || dashTimer_ > 0.0f) {
        return;
    }

    if (moveDir_ != glm::vec2(0.0f)) {
        dashDir_ = moveDir_;
    } else {
        const float facingRad = glm::radians(facingDeg_);
        dashDir_ = glm::vec2(std::sin(facingRad), std::cos(facingRad));
    }

    dashTimer_    = cfg::kF4DashDuration;
    dashCooldown_ = cfg::kF4DashCooldown;
}

void BossScene::updateDash(float deltaTime) {
    if (dashCooldown_ > 0.0f) {
        dashCooldown_ = std::max(0.0f, dashCooldown_ - deltaTime);
    }

    if (dashTimer_ > 0.0f) {
        dashTimer_ = std::max(0.0f, dashTimer_ - deltaTime);
    }
}

// If the position is too far from the centre, scale it back onto the edge
glm::vec3 BossScene::clampToArena(const glm::vec3& position, float radius) const {
    const float limit = cfg::kF4ArenaRadius - radius;
    const float distance = std::sqrt(position.x * position.x +
                                     position.z * position.z);

    if (distance <= limit || distance < 1e-5f) {
        return position;
    }

    const float scale = limit / distance;
    return glm::vec3(position.x * scale, position.y, position.z * scale);
}

void BossScene::movePlayer(float deltaTime) {
    if (dashTimer_ > 0.0f) {
        playerPos_ += glm::vec3(dashDir_.x, 0.0f, dashDir_.y)
                    * cfg::kF4DashSpeed * deltaTime;
        playerPos_ = clampToArena(playerPos_, cfg::kF4PlayerRadius);

        facingDeg_ = glm::degrees(std::atan2(dashDir_.x, dashDir_.y));
        return;
    }

    if (moveDir_ == glm::vec2(0.0f)) {
        return;
    }

    playerPos_ += glm::vec3(moveDir_.x, 0.0f, moveDir_.y)
                * cfg::kF4WalkSpeed * deltaTime;
    playerPos_ = clampToArena(playerPos_, cfg::kF4PlayerRadius);

    facingDeg_ = glm::degrees(std::atan2(moveDir_.x, moveDir_.y));
}

void BossScene::setRockyState(RockyState state, float duration) {
    rockyState_ = state;
    rockyTimer_ = duration;
}

// Rocky's state machine. Each state runs until its timer runs out or he hits the wall
void BossScene::updateRocky(float deltaTime) {
    if (rockyState_ == RockyState::Beaten) {
        return;
    }

    rockyTimer_ = std::max(0.0f, rockyTimer_ - deltaTime);

    const float toPlayerX = playerPos_.x - rockyPos_.x;
    const float toPlayerZ = playerPos_.z - rockyPos_.z;
    const float toPlayerDeg = glm::degrees(std::atan2(toPlayerX, toPlayerZ));

    switch (rockyState_) {
    case RockyState::Waiting: {
        // Face Roary and walk toward him until he is close enough
        rockyFacingDeg_ = toPlayerDeg;

        const float distance = std::sqrt(toPlayerX * toPlayerX + toPlayerZ * toPlayerZ);
        if (distance > cfg::kF4RockyKeepDistance) {
            rockyPos_.x += (toPlayerX / distance) * cfg::kF4RockyWalkSpeed * deltaTime;
            rockyPos_.z += (toPlayerZ / distance) * cfg::kF4RockyWalkSpeed * deltaTime;
            rockyPos_ = clampToArena(rockyPos_, cfg::kF4RockyRadius);
        }

        if (rockyTimer_ <= 0.0f) {
            setRockyState(RockyState::Telegraph, cfg::kF4RockyTelegraphTime);
        }
        break;
    }

    case RockyState::Telegraph: {
        // His aim is locked, so stepping to the side dodges the charge
        if (rockyTimer_ <= 0.0f) {
            const float facingRad = glm::radians(rockyFacingDeg_);
            chargeDir_ = glm::vec2(std::sin(facingRad), std::cos(facingRad));
            setRockyState(RockyState::Charging, 0.0f);
        }
        break;
    }

    case RockyState::Charging: {
        rockyPos_.x += chargeDir_.x * cfg::kF4RockyChargeSpeed * deltaTime;
        rockyPos_.z += chargeDir_.y * cfg::kF4RockyChargeSpeed * deltaTime;

        checkChargeContact();

        // If the clamp had to move him, he just hit the wall
        const glm::vec3 clamped = clampToArena(rockyPos_, cfg::kF4RockyRadius);
        const bool hitTheWall = (clamped.x != rockyPos_.x || clamped.z != rockyPos_.z);
        rockyPos_ = clamped;

        if (hitTheWall) {
            setRockyState(RockyState::Stunned, cfg::kF4RockyStunTime);
        }
        break;
    }

    case RockyState::Stunned:
        if (rockyTimer_ <= 0.0f) {
            setRockyState(RockyState::Recover, cfg::kF4RockyRecoverTime);
        }
        break;

    case RockyState::Recover:
        if (rockyTimer_ <= 0.0f) {
            setRockyState(RockyState::Waiting, cfg::kF4RockyWaitTime);
        }
        break;

    case RockyState::Beaten:
        break;
    }
}

// Two circles touch when the distance between them is at most their radii added
bool BossScene::touchesPlayer(const glm::vec3& position, float radius) const {
    const float dx = playerPos_.x - position.x;
    const float dz = playerPos_.z - position.z;
    const float reach = radius + cfg::kF4PlayerRadius;
    return dx * dx + dz * dz <= reach * reach;
}

void BossScene::checkChargeContact() {
    if (!isInvulnerable() && touchesPlayer(rockyPos_, cfg::kF4RockyRadius)) {
        takeHit();
    }
}

// Sebastian joins when Rocky drops to kF4SebJoinHealth, Owlsley at kF4OwlJoinHealth
void BossScene::tryPunish() {
    if (rockyState_ != RockyState::Stunned ||
        !touchesPlayer(rockyPos_, cfg::kF4RockyPunishRange)) {
        return;
    }

    rockyHealth_ = std::max(0, rockyHealth_ - 1);
    playerInvulnTimer_ = cfg::kF4PlayerHitInvuln;

    if (rockyHealth_ <= 0) {
        setRockyState(RockyState::Beaten, 0.0f);
        victory_      = true;
        outcomeTimer_ = cfg::kF4VictoryTime;
        return;
    }

    setRockyState(RockyState::Recover, cfg::kF4RockyRecoverTime);

    if (rockyHealth_ == cfg::kF4SebJoinHealth) {
        startSebAim();
    }
    if (rockyHealth_ == cfg::kF4OwlJoinHealth) {
        owlPos_ = cfg::kF4OwlStartPos;
        startOwlPass();
    }
}

// Sebastian marks the spot where Roary is standing, and it blasts after a short delay
void BossScene::startSebAim() {
    blastPos_  = playerPos_;
    sebAiming_ = true;
    sebTimer_  = cfg::kF4BlastDelay;
}

// Sebastian aims, blasts, waits a moment, then aims again
void BossScene::updateSebastian(float deltaTime) {
    sebTimer_ -= deltaTime;
    if (sebTimer_ > 0.0f) {
        return;
    }

    if (sebAiming_) {
        if (!isInvulnerable() && touchesPlayer(blastPos_, cfg::kF4BlastRadius)) {
            takeHit();
        }
        sebAiming_ = false;
        sebTimer_  = cfg::kF4SebWaitTime;
    } else {
        startSebAim();
    }
}

// Owlsley flies across the arena through the middle, starting halfway through a zig
void BossScene::startOwlPass() {
    const float distance = std::sqrt(owlPos_.x * owlPos_.x + owlPos_.z * owlPos_.z);
    owlForward_ = (distance > 0.01f) ? glm::vec2(-owlPos_.x, -owlPos_.z) / distance
                                     : glm::vec2(0.0f, 1.0f);
    owlZigTimer_ = cfg::kF4OwlZigTime * 0.5f;
    owlResting_  = false;
}

// Owlsley zig zags across the arena and hurts Roary on contact. When he reaches the
// edge he lands for a moment, then flies across again.
void BossScene::updateOwlsley(float deltaTime) {
    if (owlResting_) {
        owlTimer_ -= deltaTime;
        if (owlTimer_ <= 0.0f) {
            startOwlPass();
        }
        return;
    }

    // Switch between the two diagonals every kF4OwlZigTime seconds
    owlZigTimer_ -= deltaTime;
    if (owlZigTimer_ <= 0.0f) {
        owlZigTimer_ = cfg::kF4OwlZigTime;
        owlZigSign_  = -owlZigSign_;
    }

    // The side direction is the forward direction turned 90 degrees
    const glm::vec2 side(-owlForward_.y, owlForward_.x);
    const glm::vec2 direction = glm::normalize(owlForward_ + side * owlZigSign_);
    owlPos_.x += direction.x * cfg::kF4OwlSpeed * deltaTime;
    owlPos_.z += direction.y * cfg::kF4OwlSpeed * deltaTime;

    if (!isInvulnerable() && touchesPlayer(owlPos_, cfg::kF4OwlRadius)) {
        takeHit();
    }

    // If the clamp had to move him, he reached the edge and lands
    const glm::vec3 clamped = clampToArena(owlPos_, cfg::kF4OwlRadius);
    if (clamped.x != owlPos_.x || clamped.z != owlPos_.z) {
        owlPos_     = clamped;
        owlResting_ = true;
        owlTimer_   = cfg::kF4OwlRestTime;
    }
}

void BossScene::takeHit() {
    hearts_ = std::max(0, hearts_ - 1);
    playerInvulnTimer_ = cfg::kF4PlayerHitInvuln;

    if (hearts_ <= 0) {
        victory_      = false;
        outcomeTimer_ = cfg::kF4DefeatTime;
    }
}

void BossScene::resetFight() {
    playerPos_ = cfg::kF4StartPos;
    moveDir_   = glm::vec2(0.0f);
    facingDeg_ = 180.0f;

    dashTimer_    = 0.0f;
    dashCooldown_ = 0.0f;
    dashDir_      = glm::vec2(0.0f, 1.0f);

    hearts_ = cfg::kF4MaxHearts;
    playerInvulnTimer_ = 0.0f;

    rockyHealth_    = cfg::kF4RockyHealth;
    rockyPos_       = cfg::kF4RockyStartPos;
    rockyFacingDeg_ = 0.0f;
    setRockyState(RockyState::Waiting, cfg::kF4RockyWaitTime);

    outcomeTimer_ = 0.0f;
    victory_      = false;
}

void BossScene::update(float deltaTime) {
    if (outcomeTimer_ > 0.0f) {
        outcomeTimer_ = std::max(0.0f, outcomeTimer_ - deltaTime);

        if (outcomeTimer_ <= 0.0f) {
            if (victory_) {
                ctx().progress.markCompleted(kFloorIndex);
                returnToMenu();
            } else {
                resetFight();
            }
        }
        return;
    }

    if (playerInvulnTimer_ > 0.0f) {
        playerInvulnTimer_ = std::max(0.0f, playerInvulnTimer_ - deltaTime);
    }

    updateDash(deltaTime);
    movePlayer(deltaTime);

    updateRocky(deltaTime);
    tryPunish();

    if (sebastianJoined()) {
        updateSebastian(deltaTime);
    }
    if (owlsleyJoined()) {
        updateOwlsley(deltaTime);
    }
}

void BossScene::render() {
    Renderer& renderer = ctx().renderer;
    const int width  = ctx().framebufferWidth;
    const int height = ctx().framebufferHeight;

    uiScale_ = static_cast<float>(height) / cfg::kUiReferenceHeight;

    renderer.drawBackground(
        glm::mix(cfg::kBgTop, cfg::kF4Wall, 0.55f),
        glm::mix(cfg::kBgBottom, cfg::kF4Wall, 0.25f),
        cfg::kFiuGold,
        glm::vec2(0.0f, 0.25f),
        cfg::kBgGlowRadius,
        0.30f);

    Camera camera(cfg::kF4CameraPos, cfg::kF4CameraTarget);
    camera.setFovDegrees(cfg::kF4CameraFovDeg);
    renderer.setCamera(camera.view(), camera.perspective(width, height));

    drawArena();
    drawRocky();
    drawSebastian();
    drawOwlsley();
    drawPlayer();
    drawUi();
}

void BossScene::drawArena() {
    ctx().renderer.drawCylinderAt(
        glm::vec3(0.0f, -cfg::kF4DeckThickness * 0.5f, 0.0f),
        glm::vec3(cfg::kF4ArenaRadius * 2.0f, cfg::kF4DeckThickness, cfg::kF4ArenaRadius * 2.0f),
        cfg::kF4Deck);
}

// His tint shows what he is doing. Red means he is about to charge, orange means he can be hit
void BossScene::drawRocky() {
    if (rockyState_ == RockyState::Beaten) {
        return;
    }

    float tint = 0.0f;
    glm::vec3 tintColor(1.0f);

    if (rockyState_ == RockyState::Telegraph) {
        tint = 0.5f;
        tintColor = cfg::kF4WarnTint;
    } else if (rockyState_ == RockyState::Stunned) {
        tint = 0.5f;
        tintColor = cfg::kF4StunTint;
    }

    mascots::drawBull(ctx().renderer, rockyPos_, cfg::kF4RockyHeight,
                      rockyFacingDeg_, tint, tintColor);
}

// A simple Sebastian made of a few shapes, facing the camera. While he aims, a red circle
// shows where the blast will land.
void BossScene::drawSebastian() {
    if (!sebastianJoined()) {
        return;
    }

    Renderer& renderer = ctx().renderer;

    const glm::vec3 feet = cfg::kF4SebPos;
    const glm::vec3 head = feet + glm::vec3(0.0f, 1.70f, 0.0f);

    renderer.drawSphereAt(feet + glm::vec3(0.0f, 0.90f, 0.0f),
                          glm::vec3(0.95f, 1.00f, 0.80f), cfg::kIbisJersey);
    renderer.drawSphereAt(head, glm::vec3(0.80f, 0.80f, 0.80f), cfg::kIbisBody);

    mascots::drawEyePair(renderer, head + glm::vec3(0.0f, 0.10f, 0.32f), 0.36f, 0.20f,
                         cfg::kIbisBody, cfg::kEyeDark);

    renderer.drawBoxAt(head + glm::vec3(0.0f, -0.10f, 0.60f),
                       glm::vec3(0.16f, 0.14f, 0.60f), cfg::kIbisBill);

    if (sebAiming_) {
        renderer.setDepthWrite(false);
        renderer.drawCylinderAt(glm::vec3(blastPos_.x, 0.03f, blastPos_.z),
                                glm::vec3(cfg::kF4BlastRadius * 2.0f, 0.02f,
                                          cfg::kF4BlastRadius * 2.0f),
                                cfg::kF4WarnTint, 0.35f, 1.0f);
        renderer.setDepthWrite(true);
    }
}

// A simple Owlsley made of a few shapes, facing the camera. He hovers while flying
// and sits on the floor while he rests.
void BossScene::drawOwlsley() {
    if (!owlsleyJoined()) {
        return;
    }

    Renderer& renderer = ctx().renderer;

    const float     height = owlResting_ ? 0.0f : cfg::kF4OwlFlyHeight;
    const glm::vec3 feet   = owlPos_ + glm::vec3(0.0f, height, 0.0f);
    const glm::vec3 head   = feet + glm::vec3(0.0f, 1.70f, 0.0f);

    renderer.drawSphereAt(feet + glm::vec3(0.0f, 0.90f, 0.0f),
                          glm::vec3(1.00f, 1.00f, 0.85f), cfg::kOwlJersey);
    renderer.drawSphereAt(head, glm::vec3(1.05f, 0.90f, 0.90f), cfg::kOwlBody);

    mascots::drawEyePair(renderer, head + glm::vec3(0.0f, 0.08f, 0.36f), 0.48f, 0.28f,
                         cfg::kOwlEye, cfg::kEyeDark);

    renderer.drawBoxAt(head + glm::vec3(0.0f, 0.30f, 0.38f),
                       glm::vec3(0.80f, 0.12f, 0.12f), cfg::kOwlBrow);
}

// Tinted pale blue while he cannot be hurt
void BossScene::drawPlayer() {
    const float tint = isInvulnerable() ? cfg::kF4InvulnTintMix : 0.0f;

    mascots::drawRoary(ctx().renderer, playerPos_,
                       mascots::kRoaryNaturalHeight * cfg::kF4PlayerScale,
                       facingDeg_, 0.0f, tint, cfg::kF4InvulnTint);
}

float BossScene::px(float designPixels) const {
    return designPixels * uiScale_;
}

void BossScene::drawUi() {
    TextRenderer& text = ctx().renderer.text();

    const int   width   = ctx().framebufferWidth;
    const int   height  = ctx().framebufferHeight;
    const float centerX = static_cast<float>(width) * 0.5f;
    const float bottom  = static_cast<float>(height);
    const float hint    = px(cfg::kHintScale);

    text.begin(width, height);

    text.drawCentered(cfg::kFloorInfo[kFloorIndex].name, centerX, px(32.0f),
                      px(cfg::kFloorNameScale), cfg::kTextPrimary);

    text.draw("HEARTS " + std::to_string(hearts_) + "/" + std::to_string(cfg::kF4MaxHearts),
              px(24.0f), px(24.0f), hint, cfg::kTextPrimary);
    text.draw("ROCKY " + std::to_string(rockyHealth_) + "/" + std::to_string(cfg::kF4RockyHealth),
              px(24.0f), px(54.0f), hint, cfg::kTextPrimary);
    text.draw(dashCooldown_ <= 0.0f ? "DASH READY" : "DASH RECHARGING",
              px(24.0f), px(84.0f), hint, cfg::kTextPrimary);

    if (outcomeTimer_ > 0.0f) {
        text.drawCentered(victory_ ? "ROCKY IS DOWN!" : "KNOCKED OUT - TRY AGAIN",
                          centerX, bottom * 0.42f, px(cfg::kFloorNameScale),
                          victory_ ? cfg::kTextComplete : cfg::kTextLocked);
    }

    text.drawCentered("WASD - MOVE     SPACE - DASH",
                      centerX, bottom - px(90.0f), hint, cfg::kTextPrimary);
    text.drawCentered("ESC - BACK TO THE TOWER     C - DEBUG COMPLETE",
                      centerX, bottom - px(54.0f), hint, cfg::kTextDim);

    text.end();
}
