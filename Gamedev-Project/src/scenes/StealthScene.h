#pragma once

// Floor 3, Silent Paws: sneak around a patrolling guard, collect the four paws,
// and leave through the door that opens once you have them all. Shift sneaks,
// which is slower but shortens the guard's vision, and E throws one of a limited
// supply of rocks to pull his attention somewhere else. The tuning lives in the
// cfg::kF3 values in Config.h.
//
// There are only two rocks, and the guard's patrol ends with him pausing in the
// exit's room looking at the door, so getting out usually costs one. That is
// what makes an earlier throw a decision rather than a free button.

#include "core/Config.h"
#include "core/Scene.h"
#include "core/TutorialOverlay.h"

#include <array>
#include <glm/vec2.hpp>
#include <glm/vec3.hpp>

class StealthScene : public Scene {
public:
    bool init() override;
    void handleInput(const Input& input) override;
    void update(float deltaTime) override;
    void render() override;

    const char* name() const override { return "StealthScene"; }

private:
    static const int kFloorIndex = 2;

    void returnToMenu();

    void movePlayer(float deltaTime);
    glm::vec3 clampToRoom(const glm::vec3& position, float radius) const;
    void resolveInnerWalls(glm::vec3& position, int axis, float delta,
                           float radius) const;

    static bool pointInsideWall(const glm::vec3& point);
    static glm::vec3 walkUntilWall(const glm::vec3& from, const glm::vec3& to,
                                   bool& outBlocked);

    void updateGuard(float deltaTime);
    void resetGuard();
    float visionRange() const;
    bool guardCanSeePlayer() const;
    bool guardIsDistracted() const { return guardAlertTimer_ > 0.0f; }

    void getCaught();

    void collectNearbyItems();
    int  collectedCount() const;
    bool doorIsOpen() const;
    void checkDoor();

    // Where a rock thrown right now would come to rest. Shared by the throw
    // and by the aim preview, so what is drawn is exactly what will happen.
    glm::vec3 rockLanding() const;

    void throwRock();

    void drawRoom();
    void drawRoary();
    void drawGuard();
    void drawVisionCone();
    void drawItems();
    void drawAimPreview();
    void drawDoor();
    void drawUi();

    float px(float designPixels) const;

    glm::vec3 playerPos_{0.0f};
    glm::vec2 moveDir_{0.0f, 0.0f};
    float     facingDeg_        = 180.0f;
    bool      sneaking_         = false;
    float     caughtFlashTimer_ = 0.0f;

    glm::vec3 guardPos_{0.0f};
    float     guardFacingDeg_         = 0.0f;
    int       patrolIndex_            = 0;
    float     guardPauseTimer_        = 0.0f;
    float     guardAlertTimer_        = 0.0f;
    glm::vec3 guardAlertTarget_{0.0f};
    float     guardFacingBeforeAlert_ = 0.0f;

    std::array<bool, cfg::kF3ItemCount> itemCollected_{};

    int rocksLeft_ = 0;

    float uiScale_ = 1.0f;

    // The controls card shown when the floor opens, the same one Floors 1
    // and 2 use. It freezes the scene until dismissed.
    TutorialOverlay tutorial_;
};
