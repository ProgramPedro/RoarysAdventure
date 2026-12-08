#pragma once
//=============================================================================
// PerfMonitor - measures how fast the game actually runs, per play segment.
//
// WHY AVERAGE FRAME RATE IS NOT ENOUGH
//   A game that holds 120 fps but drops one 40 ms frame every few seconds
//   reads as "smooth with a stutter", and an average hides that completely.
//   So this records the WORST frame as well as the mean, plus how many frames
//   missed the display's refresh window - which is the number that actually
//   corresponds to a visible hitch.
//
// WHAT A SEGMENT IS
//   One stretch of play on one screen. main() starts a new segment whenever
//   the scene changes, so the report comes out per floor rather than as one
//   number for the whole session - "Floor 2 ran at X" is a useful sentence,
//   "the game ran at X" is not.
//
//   The first few frames of a segment are skipped. Shaders compile and
//   textures upload on frame one, so including it would put a 200 ms outlier
//   in every single measurement and make the worst-frame figure meaningless.
//
// Press F3 in game to show the live readout.
//=============================================================================

#include <string>
#include <vector>

class Renderer;

class PerfMonitor {
public:
    struct Report {
        std::string segment;
        int   frames = 0;
        float seconds = 0.0f;
        float averageMs = 0.0f;
        float worstMs = 0.0f;
        float percentile99Ms = 0.0f;   // the worst 1% of frames
        int   framesOver16ms = 0;      // missed a 60 Hz refresh
        int   framesOver33ms = 0;      // visible hitch at any refresh rate
        float averageFps = 0.0f;
    };

    // Starts measuring a new segment, reporting the one that just ended.
    void beginSegment(const std::string& name);

    // One frame's worth. deltaTime is in seconds, as main() measures it.
    void sample(float deltaTime);

    // The segment currently being measured, finished off.
    Report current() const;

    bool hasSamples() const { return samples_.size() > kWarmupFrames; }

    void setOverlayVisible(bool visible) { overlayVisible_ = visible; }
    void toggleOverlay() { overlayVisible_ = !overlayVisible_; }
    bool overlayVisible() const { return overlayVisible_; }

    // The live readout, top-left. Drawn by main() so no scene has to know.
    void drawOverlay(Renderer& renderer, int framebufferWidth, int framebufferHeight) const;

    // One line per segment, printed to the console. This is the evidence that
    // goes in the report, so the format is meant to be pasted as-is.
    static void printReport(const Report& report);

    // Everything measured this run, for a summary at exit.
    const std::vector<Report>& history() const { return history_; }
    void finish();

private:
    // Frames ignored at the start of a segment while the GPU warms up.
    static constexpr std::size_t kWarmupFrames = 20;

    std::string segmentName_ = "startup";
    std::vector<float> samples_;      // frame times in milliseconds
    std::vector<Report> history_;
    bool overlayVisible_ = false;

    // A short rolling window, so the on-screen number is readable rather than
    // flickering with every frame.
    float rollingMs_ = 16.0f;
};
