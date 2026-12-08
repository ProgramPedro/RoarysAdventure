#include "core/TutorialOverlay.h"

#include "core/Camera.h"
#include "core/Config.h"
#include "core/Input.h"
#include "core/MascotModels.h"
#include "core/Renderer.h"
#include "core/SceneContext.h"

#include <GLFW/glfw3.h>
#include <algorithm>
#include <cmath>
#include <string>

namespace {

// How long each control stays on screen before the panel moves to the next.
constexpr float kStepSeconds = 2.4f;

// The fade-in. Short enough not to feel like a loading screen.
constexpr float kFadeSeconds = 0.32f;

constexpr float kBlurRadiusPixels = 7.0f;
constexpr float kBackdropDim = 0.55f;

float wrap01(float value) { return value - std::floor(value); }

// Eased 0 -> 1 -> 0, for a loop that pauses at both ends instead of snapping.
float pingPong(float t) {
    const float x = wrap01(t);
    return x < 0.5f ? (x * 2.0f) : (2.0f - x * 2.0f);
}

} // namespace

//=============================================================================
// Lifecycle
//=============================================================================

void TutorialOverlay::begin(const char* title, const char* goal,
                            const TutorialStep* steps, int stepCount) {
    active_ = true;
    captured_ = false;
    fade_ = 0.0f;
    clock_ = 0.0f;
    stepTimer_ = kStepSeconds;
    current_ = 0;

    title_ = title;
    goal_ = goal;
    steps_ = steps;
    stepCount_ = stepCount;
}

void TutorialOverlay::close() {
    active_ = false;
    captured_ = false;
}

bool TutorialOverlay::handleInput(const Input& input) {
    if (!active_) return false;

    // Escape is deliberately NOT swallowed: a player who opens the wrong floor
    // should be able to leave without sitting through the card.
    if (input.wasPressed(GLFW_KEY_ESCAPE)) return false;

    if (input.wasPressed(GLFW_KEY_SPACE) || input.wasPressed(GLFW_KEY_ENTER) ||
        input.wasPressed(GLFW_KEY_KP_ENTER)) {
        close();
    }

    // Arrow keys and A/D step through the controls by hand, for anyone who
    // wants to look at one again rather than wait for the loop.
    if (input.wasPressed(GLFW_KEY_RIGHT) || input.wasPressed(GLFW_KEY_D)) {
        current_ = (current_ + 1) % std::max(1, stepCount_);
        stepTimer_ = kStepSeconds;
    }
    if (input.wasPressed(GLFW_KEY_LEFT) || input.wasPressed(GLFW_KEY_A)) {
        current_ = (current_ + std::max(1, stepCount_) - 1) % std::max(1, stepCount_);
        stepTimer_ = kStepSeconds;
    }

    return true;   // the scene must not act on anything else this frame
}

void TutorialOverlay::update(float deltaTime) {
    if (!active_) return;

    clock_ += deltaTime;
    fade_ = std::min(1.0f, fade_ + deltaTime / kFadeSeconds);

    if (stepCount_ > 1) {
        stepTimer_ -= deltaTime;
        if (stepTimer_ <= 0.0f) {
            current_ = (current_ + 1) % stepCount_;
            stepTimer_ = kStepSeconds;
        }
    }
}

//=============================================================================
// Render
//=============================================================================

void TutorialOverlay::render(SceneContext& context, float uiScale) {
    if (!active_ || stepCount_ <= 0) return;

    Renderer& renderer = context.renderer;
    TextRenderer& text = renderer.text();

    const float width = static_cast<float>(context.framebufferWidth);
    const float height = static_cast<float>(context.framebufferHeight);
    const auto px = [uiScale](float design) { return design * uiScale; };

    // Grab the finished frame once. Everything after this is drawn over a
    // still, so the blur only has to be computed from one snapshot.
    if (!captured_) {
        renderer.captureBackdrop();
        captured_ = true;
    }

    const float ease = fade_ * fade_ * (3.0f - 2.0f * fade_);   // smoothstep
    renderer.drawBackdropBlur(kBlurRadiusPixels * ease,
                              1.0f - (1.0f - kBackdropDim) * ease);

    // --- the panel ----------------------------------------------------------
    const float panelWidth = px(cfg::tut::kPanelWidth);
    const float panelHeight = px(cfg::tut::kPanelHeight);
    const float panelX = (width - panelWidth) * 0.5f;
    // Rises slightly as it fades in, which reads as the card arriving rather
    // than the screen simply getting darker.
    const float panelY = (height - panelHeight) * 0.5f + px(26.0f) * (1.0f - ease);

    text.begin(context.framebufferWidth, context.framebufferHeight);

    text.fillRect(panelX, panelY, panelWidth, panelHeight, cfg::tut::kPanelFill, 0.94f * ease);
    text.fillRect(panelX, panelY, panelWidth, px(4.0f), cfg::kFiuGold, 0.95f * ease);
    text.fillRect(panelX, panelY + panelHeight - px(4.0f), panelWidth, px(4.0f),
                  cfg::kFiuGold, 0.95f * ease);

    text.drawCentered(title_, width * 0.5f, panelY + px(20.0f),
                      px(cfg::tut::kTitleScale), cfg::kTextPrimary, ease);
    text.drawCentered(goal_, width * 0.5f, panelY + px(60.0f),
                      px(cfg::tut::kGoalScale), cfg::kFiuGold, ease * 0.95f);

    // --- the demonstration window -------------------------------------------
    const float demoSize = px(cfg::tut::kDemoSize);
    const float demoX = panelX + px(28.0f);
    const float demoY = panelY + px(88.0f);

    text.fillRect(demoX - px(3.0f), demoY - px(3.0f),
                  demoSize + px(6.0f), demoSize + px(6.0f),
                  cfg::tut::kDemoFrame, 0.9f * ease);
    text.fillRect(demoX, demoY, demoSize, demoSize, cfg::tut::kDemoFill, 1.0f * ease);
    text.end();

    // The 3D bit has to happen outside the text batch, which turns depth
    // testing off for its own drawing.
    if (ease > 0.25f) {
        drawDemoWindow(context, demoX, demoY, demoSize, demoSize);
    }

    // --- the control list ----------------------------------------------------
    text.begin(context.framebufferWidth, context.framebufferHeight);

    const float listX = demoX + demoSize + px(30.0f);
    const float listTop = panelY + px(92.0f);
    const float rowHeight = px(cfg::tut::kRowHeight);

    for (int i = 0; i < stepCount_; ++i) {
        const TutorialStep& step = steps_[i];
        const bool live = (i == current_);
        const float rowY = listTop + static_cast<float>(i) * rowHeight;

        if (live) {
            // A lit bar behind the control being demonstrated, so the panel
            // answers "which one is he doing?" without the player guessing.
            const float pulse = 0.72f + 0.28f * std::sin(clock_ * 5.0f);
            text.fillRect(listX - px(10.0f), rowY - px(5.0f),
                          panelWidth - (listX - panelX) - px(18.0f), rowHeight - px(5.0f),
                          cfg::tut::kRowLit, 0.30f * pulse * ease);
            text.fillRect(listX - px(10.0f), rowY - px(5.0f), px(4.0f), rowHeight - px(5.0f),
                          cfg::kFiuGold, 0.95f * ease);
        }

        const glm::vec3 keyColor = live ? cfg::kFiuGold : cfg::kTextDim;
        const glm::vec3 whatColor = live ? cfg::kTextPrimary : cfg::kTextDim;
        const float alpha = (live ? 1.0f : 0.62f) * ease;

        text.draw(step.keys, listX, rowY, px(cfg::tut::kRowScale), keyColor, alpha);
        text.draw(step.what, listX + px(cfg::tut::kKeyColumnWidth), rowY,
                  px(cfg::tut::kRowScale), whatColor, alpha);

        // The note goes on its own line starting at the left of the row, not
        // indented under the second column: indented, the longest of them ran
        // off the side of the panel.
        if (step.note != nullptr) {
            text.draw(step.note, listX, rowY + px(23.0f),
                      px(cfg::tut::kNoteScale), cfg::kTextDim, alpha * 0.85f);
        }
    }

    // --- footer ---------------------------------------------------------------
    const float blink = 0.55f + 0.45f * std::sin(clock_ * 3.6f);
    text.drawCentered("PRESS SPACE TO PLAY", width * 0.5f,
                      panelY + panelHeight - px(34.0f), px(2.6f),
                      cfg::kTextComplete, blink * ease);

    text.end();
}

//-----------------------------------------------------------------------------
// The little 3D window. The viewport is narrowed to the panel's inset, the
// depth buffer cleared inside it, and Roary drawn with his own camera - so the
// demo is the real model doing the real motion, not an illustration that could
// drift out of step with the game.
//-----------------------------------------------------------------------------
void TutorialOverlay::drawDemoWindow(SceneContext& context, float x, float y,
                                     float width, float height) {
    Renderer& renderer = context.renderer;

    const glm::mat4 savedViewProjection = renderer.viewProjection();

    renderer.pushViewportRect(x, y, width, height);

    Camera camera(cfg::tut::kDemoCameraPos, cfg::tut::kDemoCameraTarget);
    camera.setFovDegrees(cfg::tut::kDemoFovDeg);
    renderer.setCamera(camera.view(),
                       camera.perspective(static_cast<int>(width),
                                          static_cast<int>(height)));

    // A plinth, so Roary has something to stand on and the eye has a floor to
    // measure a jump against.
    renderer.drawBoxAt(glm::vec3(0.0f, -0.16f, 0.0f), glm::vec3(3.4f, 0.32f, 2.2f),
                       cfg::tut::kDemoFloor);
    renderer.drawBoxAt(glm::vec3(0.0f, 0.01f, 0.0f), glm::vec3(3.4f, 0.06f, 2.2f),
                       cfg::tut::kDemoFloorTop, 1.0f, 0.3f);

    const float phase = clock_ * cfg::tut::kDemoLoopSpeed;
    drawRoaryDemo(context, steps_[current_].demo, phase);

    renderer.popViewport();

    // Put the scene's camera back, or anything drawn afterwards inherits the
    // demo's tiny perspective.
    renderer.setCamera(glm::mat4(1.0f), savedViewProjection);
}

void TutorialOverlay::drawRoaryDemo(SceneContext& context, DemoAction action, float phase) {
    Renderer& renderer = context.renderer;
    constexpr float kRoaryHeight = 1.15f;

    switch (action) {
    case DemoAction::Run: {
        // On the spot, leaning into the run and bobbing with the stride.
        const float stride = std::sin(phase * 6.2f);
        const float bob = std::abs(std::sin(phase * 6.2f)) * 0.07f;
        mascots::drawRoary(renderer, glm::vec3(stride * 0.45f, bob, 0.0f),
                           kRoaryHeight, stride > 0.0f ? 68.0f : -68.0f);
        break;
    }
    case DemoAction::Jump: {
        // A real arc: up, hang, down, short pause, repeat.
        const float t = wrap01(phase * 0.55f);
        const float air = (t < 0.72f) ? (t / 0.72f) : 0.0f;
        const float lift = 4.0f * air * (1.0f - air);   // parabola, peaks at 1
        mascots::drawRoary(renderer, glm::vec3(0.0f, lift * 1.15f, 0.0f),
                           kRoaryHeight, 0.0f);
        break;
    }
    case DemoAction::Stomp: {
        // Drops onto a little enemy, flattens it, bounces away.
        const float t = wrap01(phase * 0.42f);
        const bool squashed = (t > 0.45f);

        const float enemyHeight = squashed ? 0.16f : 0.42f;
        renderer.drawSphereAt(glm::vec3(0.0f, enemyHeight * 0.5f, 0.0f),
                              glm::vec3(0.62f, enemyHeight, 0.62f),
                              cfg::plat::kWalkerBody);

        // Falling for the first 45%, then kicked back up.
        const float height = (t < 0.45f)
            ? 1.30f * (1.0f - t / 0.45f) * (1.0f - t / 0.45f)
            : 1.05f * std::sin((t - 0.45f) / 0.55f * 3.14159f);

        mascots::drawRoary(renderer, glm::vec3(0.0f, enemyHeight + height, 0.0f),
                           kRoaryHeight, 0.0f);
        break;
    }
    case DemoAction::Strafe: {
        // Side to side, leaning the way he is going.
        const float slide = (pingPong(phase * 0.34f) * 2.0f - 1.0f);
        mascots::drawRoary(renderer, glm::vec3(slide * 1.05f, 0.0f, 0.0f),
                           kRoaryHeight, 0.0f, slide * 13.0f);
        break;
    }
    case DemoAction::Restart: {
        // Blinks out and comes back, which is what the key does.
        const float t = wrap01(phase * 0.42f);
        if (t < 0.45f || std::fmod(t * 22.0f, 1.0f) > 0.45f) {
            mascots::drawRoary(renderer, glm::vec3(0.0f), kRoaryHeight, 0.0f);
        }
        break;
    }
    }
}
