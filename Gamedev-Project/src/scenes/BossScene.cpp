// Runs the boss fight. Rocky cycles through waiting, telegraphing, charging,
// stunned and recovering, so his charge has to be dodged rather than blocked.
// Dashing carries Roary clear and makes him briefly invulnerable, on a cooldown,
// and touching Rocky while he is stunned takes health off him. The scene shows a
// win or lose message once either side runs out.
//
// Dashing past Rocky while he is charging parries him, and the next punish then
// takes two health off instead of one. Because the dash is also the way out of a
// charge, going for a parry means spending the escape to earn the bonus.
//
// Once Rocky is down to half health Sebastian joins and the rest of the fight
// has both of them going at once: Rocky charging along the ground and Sebastian
// slamming down from above. Sebastian cannot be hurt - Rocky is the ring leader
// and beating him ends the floor - so the bird is purely something to dodge.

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

    // The controls card. The dash is the whole fight, so it gets two entries:
    // what the key does, and the thing a player would never guess - that
    // dashing INTO a charge is rewarded rather than punished.
    static const TutorialStep kSteps[] = {
        {"WASD / ARROWS", "MOVE",  "STAY OUT OF THE RED CHARGE LANE",        DemoAction::Run},
        {"SPACE",         "DASH",  "A SHORT BURST - NOTHING CAN HURT YOU",   DemoAction::Strafe},
        {"SPACE",         "PARRY", "DASH THROUGH A CHARGE: NEXT HIT DOUBLES", DemoAction::Jump},
        {"TOUCH ROCKY",   "ATTACK", "ONLY WHILE HE IS DOWN AFTER A CRASH",   DemoAction::Stomp},
    };

    if (!ctx().debugStart.skipIntro) {
        tutorial_.begin("TOP FLOOR - RIVAL SHOWDOWN",
                        "BEAT ROCKY. THE OTHER TWO CANNOT BE HURT.",
                        kSteps, 4);
    }

    return true;
}

void BossScene::returnToMenu() {
    ctx().manager.requestScene(SceneId::LevelSelect);
}

void BossScene::handleInput(const Input& input) {
    // While the card is up it owns the input, so a press meant to dismiss it
    // cannot also fire a dash.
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

    if (input.wasPressed(GLFW_KEY_SPACE)) {
        startDash();
    }
}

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

        // Same moment, opposite outcome: the contact test above is Roary being
        // caught by the charge, this one is him dashing through it on purpose.
        checkParry();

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

void BossScene::setIbisState(IbisState state, float duration) {
    ibisState_ = state;
    ibisTimer_ = duration;
}

void BossScene::updateIbis(float deltaTime) {
    // He waits in the wings until Rocky is worn down to half.
    if (ibisState_ == IbisState::Away) {
        if (rockyHealth_ <= cfg::kF4IbisJoinHealth && rockyHealth_ > 0) {
            // Drop in above Roary so his arrival is impossible to miss, then
            // start on a hover rather than attacking immediately - landing on
            // somebody the instant you appear is not a fight, it is an ambush.
            ibisPos_ = glm::vec3(playerPos_.x, cfg::kF4IbisHoverY, playerPos_.z);
            ibisEntryTextTimer_ = cfg::kF4IbisEntryTextTime;
            setIbisState(IbisState::Hover, cfg::kF4IbisHoverTime);
        }
        return;
    }

    ibisTimer_ = std::max(0.0f, ibisTimer_ - deltaTime);
    ibisEntryTextTimer_ = std::max(0.0f, ibisEntryTextTimer_ - deltaTime);

    const float toPlayerX = playerPos_.x - ibisPos_.x;
    const float toPlayerZ = playerPos_.z - ibisPos_.z;
    const float flatDistance = std::sqrt(toPlayerX * toPlayerX + toPlayerZ * toPlayerZ);

    if (flatDistance > 0.01f) {
        ibisFacingDeg_ = glm::degrees(std::atan2(toPlayerX, toPlayerZ));
    }

    switch (ibisState_) {
    case IbisState::Hover: {
        // Drift after Roary, slower than he can run. Being followed rather
        // than tracked perfectly is what lets the player get out from under
        // him before the mark even appears.
        if (flatDistance > 0.1f) {
            const float step = std::min(cfg::kF4IbisDriftSpeed * deltaTime, flatDistance);
            ibisPos_.x += (toPlayerX / flatDistance) * step;
            ibisPos_.z += (toPlayerZ / flatDistance) * step;
        }

        // Climb back to hover height if he is still low from the last slam.
        ibisPos_.y = std::min(cfg::kF4IbisHoverY,
                              ibisPos_.y + cfg::kF4IbisRiseSpeed * deltaTime);

        if (ibisTimer_ <= 0.0f && ibisPos_.y >= cfg::kF4IbisHoverY - 0.05f) {
            // Snapshot. From here the circle stays put, so walking out of it
            // always works - which is the whole dodge.
            ibisMarkPos_ = glm::vec3(playerPos_.x, 0.0f, playerPos_.z);
            setIbisState(IbisState::Marking, cfg::kF4IbisMarkTime);
        }
        break;
    }

    case IbisState::Marking: {
        // Slide over the marked spot while the warning is up, so he is
        // directly above it when he drops.
        const float dx = ibisMarkPos_.x - ibisPos_.x;
        const float dz = ibisMarkPos_.z - ibisPos_.z;
        const float distance = std::sqrt(dx * dx + dz * dz);

        if (distance > 0.01f) {
            const float step = std::min(cfg::kF4IbisDriftSpeed * 2.0f * deltaTime,
                                        distance);
            ibisPos_.x += (dx / distance) * step;
            ibisPos_.z += (dz / distance) * step;
        }

        if (ibisTimer_ <= 0.0f) {
            setIbisState(IbisState::Slamming, 0.0f);
        }
        break;
    }

    case IbisState::Slamming: {
        ibisPos_.y -= cfg::kF4IbisSlamSpeed * deltaTime;

        if (ibisPos_.y <= 0.0f) {
            ibisPos_.y = 0.0f;
            checkSlamContact();
            setIbisState(IbisState::Recover, cfg::kF4IbisRecoverTime);
        }
        break;
    }

    case IbisState::Recover:
        if (ibisTimer_ <= 0.0f) {
            setIbisState(IbisState::Hover, cfg::kF4IbisHoverTime);
        }
        break;

    case IbisState::Away:
        break;
    }
}

void BossScene::checkSlamContact() {
    if (isInvulnerable()) {
        return;
    }

    const float dx = playerPos_.x - ibisMarkPos_.x;
    const float dz = playerPos_.z - ibisMarkPos_.z;
    const float reach = cfg::kF4IbisSlamRadius + cfg::kF4PlayerRadius;

    if (dx * dx + dz * dz <= reach * reach) {
        takeHit();
    }
}

// Circle against circle on the floor plane. Shared by everything that can
// make contact with Roary, so the three bosses all judge a hit the same way.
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

void BossScene::checkParry() {
    // Only while actually dashing, and only once per charge - a second pass
    // through him should not re-arm a bonus that is already banked.
    if (dashTimer_ <= 0.0f || parryReady_) {
        return;
    }

    const float dx = playerPos_.x - rockyPos_.x;
    const float dz = playerPos_.z - rockyPos_.z;
    const float reach = cfg::kF4ParryRange + cfg::kF4PlayerRadius;

    if (dx * dx + dz * dz > reach * reach) {
        return;
    }

    parryReady_     = true;
    parryGlowTimer_ = cfg::kF4ParryGlowTime;
    parryTextTimer_ = cfg::kF4ParryTextTime;
}

void BossScene::tryPunish() {
    if (rockyState_ != RockyState::Stunned ||
        !touchesPlayer(rockyPos_, cfg::kF4RockyPunishRange)) {
        return;
    }

    // A banked parry doubles this hit and is used up by it.
    const int damage = parryReady_ ? cfg::kF4ParryDamage : 1;
    parryReady_ = false;

    rockyHealth_ = std::max(0, rockyHealth_ - damage);

    if (rockyHealth_ <= 0) {
        setRockyState(RockyState::Beaten, 0.0f);
        victory_      = true;
        outcomeTimer_ = cfg::kF4VictoryTime;
        return;
    }

    setRockyState(RockyState::Recover, cfg::kF4RockyRecoverTime);

}



// Lays out the next crossing. The line starts outside the rim, zig zags
// through alternating corners, and ends outside the far rim, so he enters and
// leaves the arena rather than popping in and out of it.
void BossScene::planOwlPass() {
    // A new angle every pass, so the player cannot learn one safe spot.
    owlEntryDeg_ += cfg::kF4OwlAngleStep;

    const float entryRad = glm::radians(owlEntryDeg_);
    const float reach = cfg::kF4ArenaRadius + cfg::kF4OwlEntryMargin;

    const glm::vec3 entry(std::sin(entryRad) * reach, 0.0f,
                          std::cos(entryRad) * reach);
    const glm::vec3 exit = -entry;   // straight across, out the far side

    // The straight line from entry to exit, and the direction at right angles
    // to it. Offsetting the middle corners along that perpendicular is what
    // bends the line into a zig zag.
    const glm::vec3 along = exit - entry;
    const float length = std::sqrt(along.x * along.x + along.z * along.z);
    const glm::vec3 side = (length > 0.01f)
        ? glm::vec3(-along.z / length, 0.0f, along.x / length)
        : glm::vec3(1.0f, 0.0f, 0.0f);

    const int last = cfg::kF4OwlPathPoints - 1;

    for (int i = 0; i <= last; ++i) {
        const float t = static_cast<float>(i) / static_cast<float>(last);
        const glm::vec3 base = entry + along * t;

        // Ends stay on the straight line; only the middle corners swing, and
        // they alternate sides. Without the zero at both ends he would enter
        // and leave at an angle to the arena instead of crossing it.
        const float swing = (i == 0 || i == last)
            ? 0.0f
            : cfg::kF4OwlZigSwing * ((i % 2 == 0) ? 1.0f : -1.0f);

        owlPath_[static_cast<std::size_t>(i)] = base + side * swing;
    }

    owlPos_  = owlPath_[0];
    owlLeg_  = 0;
    owlLegT_ = 0.0f;
}

// Telegraph, cross, leave, repeat. He is only dangerous while Flying, and the
// path has been on the deck for kF4OwlTelegraphTime before that starts.
void BossScene::updateOwlsley(float deltaTime) {
    if (owlState_ == OwlState::Away) {
        if (rockyHealth_ <= cfg::kF4OwlJoinHealth && rockyHealth_ > 0) {
            planOwlPass();
            owlState_ = OwlState::Telegraph;
            owlTimer_ = cfg::kF4OwlTelegraphTime;
        }
        return;
    }

    owlTimer_ = std::max(0.0f, owlTimer_ - deltaTime);

    switch (owlState_) {
    case OwlState::Telegraph:
        // He waits offstage at the entry point while the line is up.
        if (owlTimer_ <= 0.0f) {
            owlState_ = OwlState::Flying;
        }
        break;

    case OwlState::Flying: {
        const int last = cfg::kF4OwlPathPoints - 1;

        // Walk along the current leg at a fixed speed. Converting the speed
        // into "fraction of this leg per second" keeps him moving at the same
        // rate whether a leg is long or short.
        const glm::vec3& from = owlPath_[static_cast<std::size_t>(owlLeg_)];
        const glm::vec3& to   = owlPath_[static_cast<std::size_t>(owlLeg_ + 1)];

        const float dx = to.x - from.x;
        const float dz = to.z - from.z;
        const float legLength = std::sqrt(dx * dx + dz * dz);

        if (legLength > 0.01f) {
            owlLegT_ += (cfg::kF4OwlFlySpeed / legLength) * deltaTime;
        } else {
            owlLegT_ = 1.0f;
        }

        while (owlLegT_ >= 1.0f && owlLeg_ < last - 1) {
            owlLegT_ -= 1.0f;
            ++owlLeg_;
        }

        owlPos_ = from + (to - from) * std::min(owlLegT_, 1.0f);

        if (!isInvulnerable() && touchesPlayer(owlPos_, cfg::kF4OwlRadius)) {
            takeHit();
        }

        // Off the far side: go away and line up another crossing.
        if (owlLeg_ >= last - 1 && owlLegT_ >= 1.0f) {
            owlState_ = OwlState::Gone;
            owlTimer_ = cfg::kF4OwlGapTime;
        }
        break;
    }

    case OwlState::Gone:
        if (owlTimer_ <= 0.0f) {
            planOwlPass();
            owlState_ = OwlState::Telegraph;
            owlTimer_ = cfg::kF4OwlTelegraphTime;
        }
        break;

    case OwlState::Away:
        break;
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

    parryReady_     = false;
    parryGlowTimer_ = 0.0f;
    parryTextTimer_ = 0.0f;

    ibisState_          = IbisState::Away;
    ibisTimer_          = 0.0f;
    ibisPos_            = glm::vec3(0.0f, cfg::kF4IbisHoverY, 0.0f);
    ibisFacingDeg_      = 0.0f;
    ibisMarkPos_        = glm::vec3(0.0f);
    ibisEntryTextTimer_ = 0.0f;

    owlState_    = OwlState::Away;
    owlTimer_    = 0.0f;
    owlPos_      = glm::vec3(0.0f);
    owlLeg_      = 0;
    owlLegT_     = 0.0f;
    owlEntryDeg_ = 0.0f;

    outcomeTimer_ = 0.0f;
    victory_      = false;
}

void BossScene::update(float deltaTime) {
    // The card freezes the fight. Rocky does not charge and Roary cannot be
    // hit while the player is still reading.
    if (tutorial_.active()) {
        tutorial_.update(deltaTime);
        return;
    }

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

    parryGlowTimer_ = std::max(0.0f, parryGlowTimer_ - deltaTime);
    parryTextTimer_ = std::max(0.0f, parryTextTimer_ - deltaTime);

    updateDash(deltaTime);
    movePlayer(deltaTime);

    updateRocky(deltaTime);

    // After Rocky, so the health he just lost is what decides whether
    // Sebastian joins this frame. The two then run side by side, each on its
    // own timer - that is what makes their attacks overlap.
    updateIbis(deltaTime);
    tryPunish();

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
    drawSlamMark();   // on the deck, so it sits under everything standing on it
    drawOwlPath();    // same - the telegraph lies under the characters
    drawOpeningRing();
    drawRocky();
    drawIbis();
    drawOwlsley();
    drawPlayer();
    drawUi();

    // Last, so the blur takes in the HUD as well as the arena.
    tutorial_.render(ctx(), uiScale_);
}

void BossScene::drawArena() {
    ctx().renderer.drawCylinderAt(
        glm::vec3(0.0f, -cfg::kF4DeckThickness * 0.5f, 0.0f),
        glm::vec3(cfg::kF4ArenaRadius * 2.0f, cfg::kF4DeckThickness, cfg::kF4ArenaRadius * 2.0f),
        cfg::kF4Deck);
}

void BossScene::drawRocky() {
    if (rockyState_ == RockyState::Beaten) {
        return;
    }

    float tint = 0.0f;
    glm::vec3 tintColor(1.0f);

    if (parryGlowTimer_ > 0.0f) {
        tint = 0.6f;
        tintColor = cfg::kF4RockyParryTint;
    } else if (rockyState_ == RockyState::Telegraph) {
        tint = 0.5f;
        tintColor = cfg::kF4WarnTint;
    } else if (rockyState_ == RockyState::Stunned) {
        tint = 0.5f;
        tintColor = cfg::kF4StunTint;
    }

    mascots::drawBull(ctx().renderer, rockyPos_, cfg::kF4RockyHeight,
                      rockyFacingDeg_, tint, tintColor);
}

void BossScene::drawSlamMark() {
    // Only while the warning is up. Once he is falling the bird itself is the
    // warning, and leaving the circle drawn would say "still safe to stand
    // here" at the exact moment it stops being true.
    if (ibisState_ != IbisState::Marking) {
        return;
    }

    Renderer& renderer = ctx().renderer;

    // Brightens as the drop approaches, the same way Rocky's lane does, so
    // both telegraphs are read the same way.
    const float progress = (cfg::kF4IbisMarkTime > 0.0f)
        ? 1.0f - (ibisTimer_ / cfg::kF4IbisMarkTime)
        : 1.0f;

    renderer.setDepthWrite(false);
    renderer.drawCylinderAt(glm::vec3(ibisMarkPos_.x, 0.03f, ibisMarkPos_.z),
                            glm::vec3(cfg::kF4IbisSlamRadius * 2.0f, 0.02f,
                                      cfg::kF4IbisSlamRadius * 2.0f),
                            cfg::kF4SlamMarkColor,
                            cfg::kF4SlamMarkAlpha * (0.45f + progress * 0.55f),
                            1.0f);
    renderer.setDepthWrite(true);
}

void BossScene::drawOpeningRing() {
    // Only while he is actually down. Drawing it any other time would say
    // "hit him now" at a moment when walking into him costs a heart.
    if (rockyState_ != RockyState::Stunned) {
        return;
    }

    Renderer& renderer = ctx().renderer;

    // Pulses, so it reads as an invitation rather than as scenery. The ring is
    // on the DECK rather than on Rocky himself because the thing being taught
    // is "come to this spot", and a mark on the floor says that better than a
    // colour change on a body does.
    const float pulse = 1.0f + std::sin(rockyTimer_ * 9.0f) * 0.06f;

    renderer.setDepthWrite(false);
    renderer.drawCylinderAt(glm::vec3(rockyPos_.x, 0.025f, rockyPos_.z),
                            glm::vec3(cfg::kF4OpeningRadius * 2.0f * pulse, 0.02f,
                                      cfg::kF4OpeningRadius * 2.0f * pulse),
                            cfg::kF4OpeningColor, cfg::kF4OpeningAlpha, 1.0f);
    renderer.setDepthWrite(true);
}

void BossScene::drawIbis() {
    if (!ibisInFight()) {
        return;
    }

    Renderer& renderer = ctx().renderer;

    // A shadow on the deck directly below him. While he is in the air this is
    // the only thing that says WHERE he is - the bird himself is drawn high up
    // and the camera makes that hard to judge.
    renderer.setDepthWrite(false);
    renderer.drawCylinderAt(glm::vec3(ibisPos_.x, 0.015f, ibisPos_.z),
                            glm::vec3(cfg::kF4IbisRadius * 2.2f, 0.02f,
                                      cfg::kF4IbisRadius * 2.2f),
                            cfg::kF4IbisShadow, cfg::kF4IbisShadowAlpha, 1.0f);
    renderer.setDepthWrite(true);

    mascots::drawIbis(renderer, ibisPos_, cfg::kF4IbisModelHeight, ibisFacingDeg_);
}

// Owlsley zig zags across the arena and rests at the rim before flying again.
// He is drawn from primitives rather than the shared mascot model because he
// The zig zag drawn on the deck while he lines up. This is the whole dodge:
// the player reads the line and stands off it. Once he is moving the line
// comes down, because by then the bird itself is the warning.
void BossScene::drawOwlPath() {
    if (owlState_ != OwlState::Telegraph) {
        return;
    }

    Renderer& renderer = ctx().renderer;

    // Brightens as the crossing approaches, the same way Rocky's lane and
    // Sebastian's circle do, so all three telegraphs read the same way.
    const float progress = (cfg::kF4OwlTelegraphTime > 0.0f)
        ? 1.0f - (owlTimer_ / cfg::kF4OwlTelegraphTime)
        : 1.0f;
    const float alpha = cfg::kF4OwlPathAlpha * (0.40f + progress * 0.60f);

    renderer.setDepthWrite(false);

    // One flat box per leg, each rotated to lie along it. Drawing the path as
    // segments rather than one shape is what lets it bend.
    for (int i = 0; i + 1 < cfg::kF4OwlPathPoints; ++i) {
        const glm::vec3& from = owlPath_[static_cast<std::size_t>(i)];
        const glm::vec3& to   = owlPath_[static_cast<std::size_t>(i + 1)];

        const float dx = to.x - from.x;
        const float dz = to.z - from.z;
        const float length = std::sqrt(dx * dx + dz * dz);
        if (length < 0.01f) {
            continue;
        }

        const glm::vec3 middle = (from + to) * 0.5f;
        const float angleDeg = glm::degrees(std::atan2(dx, dz));

        renderer.drawBox(
            makeTransform(glm::vec3(middle.x, 0.035f, middle.z),
                          glm::vec3(cfg::kF4OwlPathWidth, 0.02f, length),
                          glm::vec3(0.0f, angleDeg, 0.0f)),
            cfg::kF4OwlPathColor, alpha, 1.0f);
    }

    renderer.setDepthWrite(true);
}

// Owlsley himself, only while he is actually crossing. Between passes he is
// offstage and nothing is drawn.
void BossScene::drawOwlsley() {
    if (owlState_ != OwlState::Flying) {
        return;
    }

    Renderer& renderer = ctx().renderer;

    const glm::vec3 feet = owlPos_ + glm::vec3(0.0f, cfg::kF4OwlFlyHeight, 0.0f);
    const glm::vec3 head = feet + glm::vec3(0.0f, 1.70f, 0.0f);

    // Shadow on the deck, so his position reads even though he is airborne.
    renderer.setDepthWrite(false);
    renderer.drawCylinderAt(glm::vec3(owlPos_.x, 0.015f, owlPos_.z),
                            glm::vec3(cfg::kF4OwlRadius * 2.2f, 0.02f,
                                      cfg::kF4OwlRadius * 2.2f),
                            cfg::kF4IbisShadow, cfg::kF4IbisShadowAlpha, 1.0f);
    renderer.setDepthWrite(true);

    renderer.drawSphereAt(feet + glm::vec3(0.0f, 0.90f, 0.0f),
                          glm::vec3(1.00f, 1.00f, 0.85f), cfg::kOwlJersey);
    renderer.drawSphereAt(head, glm::vec3(1.05f, 0.90f, 0.90f), cfg::kOwlBody);

    mascots::drawEyePair(renderer, head + glm::vec3(0.0f, 0.08f, 0.36f), 0.48f, 0.28f,
                         cfg::kOwlEye, cfg::kEyeDark);

    // The signature orange brow, which is what makes him read as FAU's owl.
    renderer.drawBoxAt(head + glm::vec3(0.0f, 0.30f, 0.38f),
                       glm::vec3(0.80f, 0.12f, 0.12f), cfg::kOwlBrow);
}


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
    // The dash, as a bar that fills rather than a word. Round 1 testers
    // spammed the dash because READY / RECHARGING says whether it is up but
    // never how long is left, so there was nothing to time against.
    const float dashCharge = (cfg::kF4DashCooldown > 0.0f)
        ? 1.0f - std::clamp(dashCooldown_ / cfg::kF4DashCooldown, 0.0f, 1.0f)
        : 1.0f;
    const bool dashReady = (dashCooldown_ <= 0.0f);

    const float barX = px(24.0f);
    const float barY = px(88.0f);
    const float barW = px(cfg::kF4DashBarWidth);
    const float barH = px(cfg::kF4DashBarHeight);

    text.fillRect(barX - px(2.0f), barY - px(2.0f), barW + px(4.0f), barH + px(4.0f),
                  cfg::kF4DashBarTrack, 0.75f);
    text.fillRect(barX, barY, barW * dashCharge, barH,
                  dashReady ? cfg::kF4OpeningColor : cfg::kTextLocked, 0.95f);

    text.draw(dashReady ? "DASH READY" : "DASH",
              barX, barY + barH + px(6.0f), hint,
              dashReady ? cfg::kF4OpeningColor : cfg::kTextDim);

    // Naming him matters: an unexplained second attacker reads as a bug.
    if (ibisInFight()) {
        text.draw("SEBASTIAN - CANNOT BE HURT, BEAT ROCKY",
                  px(24.0f), px(150.0f), hint, cfg::kIbisJersey);
    }

    // The parry says two things: that it happened, and that the bonus is still
    // in hand. Without the second line the player forgets they are holding it.
    // Says what the opening IS, not just that one exists. Round 1 showed the
    // stun was invisible as an opportunity: testers saw him hit the wall and
    // kept their distance, because nothing connected being stunned to being
    // vulnerable.
    if (rockyState_ == RockyState::Stunned && outcomeTimer_ <= 0.0f) {
        text.drawCentered("ROCKY IS DOWN - TOUCH HIM TO ATTACK",
                          centerX, bottom * 0.62f, px(cfg::kHintScale * 1.4f),
                          cfg::kF4OpeningColor);
    }

    if (parryTextTimer_ > 0.0f) {
        text.drawCentered("PARRY!", centerX, bottom * 0.30f,
                          px(cfg::kFloorNameScale), cfg::kF4RockyParryTint);
    }

    if (ibisEntryTextTimer_ > 0.0f) {
        text.drawCentered("SEBASTIAN JOINS THE FIGHT!", centerX, bottom * 0.24f,
                          px(cfg::kFloorNameScale), cfg::kIbisJersey);
    }

    if (parryReady_) {
        text.draw("PARRY READY - NEXT HIT DOES DOUBLE",
                  px(24.0f), px(114.0f), hint, cfg::kF4RockyParryTint);
    }

    if (outcomeTimer_ > 0.0f) {
        text.drawCentered(victory_ ? "ROCKY IS DOWN!" : "KNOCKED OUT - TRY AGAIN",
                          centerX, bottom * 0.42f, px(cfg::kFloorNameScale),
                          victory_ ? cfg::kTextComplete : cfg::kTextLocked);
    }

    text.drawCentered("WASD - MOVE     SPACE - DASH (THROUGH A CHARGE TO PARRY)",
                      centerX, bottom - px(90.0f), hint, cfg::kTextPrimary);
    text.drawCentered("ESC - BACK TO THE TOWER     C - DEBUG COMPLETE",
                      centerX, bottom - px(54.0f), hint, cfg::kTextDim);

    text.end();
}
