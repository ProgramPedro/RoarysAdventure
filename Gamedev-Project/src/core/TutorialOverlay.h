#pragma once
//=============================================================================
// TutorialOverlay - the "here are the controls" card that opens a level.
//
// The screen freezes and blurs, and a panel appears with Roary demonstrating
// one control at a time in a little 3D window, next to the key you press to
// do it. It cycles through the controls on its own; Space or Enter dismisses
// it and the level begins.
//
// WHY A DEMONSTRATION RATHER THAN A LIST
//   A line of text saying "SPACE - JUMP" tells you the binding but not what
//   the verb means in this game. Watching Roary actually leave the ground
//   answers "how high?" and "how far?" in a way no label does, and those are
//   the two questions a new player actually has.
//
// USING IT IN A SCENE
//   1. declare a TutorialOverlay member
//   2. call begin(...) at the end of init(), with a table of steps
//   3. at the top of handleInput(), update() and render(), give it first
//      refusal - see PlatformerScene for the three-line pattern
//
// It does not own the game loop: the scene keeps running its own frame and
// simply skips its update while active() is true, so nothing moves behind
// the panel.
//=============================================================================

struct SceneContext;
class Input;

//-----------------------------------------------------------------------------
// What the little Roary does while a step is on screen. Each one is a short
// loop, built out of the same primitives as the rest of the game.
//-----------------------------------------------------------------------------
enum class DemoAction {
    Run,      // runs on the spot, leaning into it
    Jump,     // a full jump arc, landing and going again
    Stomp,    // drops onto an enemy, squashes it, bounces off
    Strafe,   // slides left and right across the frame
    Restart,  // blinks out and reappears
};

struct TutorialStep {
    const char* keys;   // what you press, e.g. "SPACE"
    const char* what;   // what it does, e.g. "JUMP"
    const char* note;   // one short clarifying line, or nullptr
    DemoAction  demo;
};

class TutorialOverlay {
public:
    // `steps` must outlive the overlay - point it at a static table.
    void begin(const char* title, const char* goal,
               const TutorialStep* steps, int stepCount);

    bool active() const { return active_; }
    void close();

    // Returns true if it consumed the input, which means the scene should not
    // act on it this frame.
    bool handleInput(const Input& input);

    void update(float deltaTime);

    // Call LAST in the scene's render(), after the world and the HUD: it
    // freezes and blurs whatever has been drawn, so anything drawn afterwards
    // would sit on top of the panel.
    void render(SceneContext& context, float uiScale);

private:
    void drawDemoWindow(SceneContext& context, float x, float y,
                        float width, float height);
    void drawRoaryDemo(SceneContext& context, DemoAction action, float phase);

    bool  active_ = false;
    bool  captured_ = false;      // has the frozen frame been grabbed yet
    float fade_ = 0.0f;           // 0..1, eases the blur and the panel in
    float clock_ = 0.0f;          // seconds since it opened
    float stepTimer_ = 0.0f;      // time left on the current step
    int   current_ = 0;

    const char* title_ = "";
    const char* goal_ = "";
    const TutorialStep* steps_ = nullptr;
    int stepCount_ = 0;
};
