#include "core/PerfMonitor.h"

#include "core/Config.h"
#include "core/Renderer.h"

#include <algorithm>
#include <cstdio>
#include <iostream>

void PerfMonitor::beginSegment(const std::string& name) {
    if (hasSamples()) {
        const Report report = current();
        history_.push_back(report);
        printReport(report);
    }
    segmentName_ = name;
    samples_.clear();
}

void PerfMonitor::sample(float deltaTime) {
    const float milliseconds = deltaTime * 1000.0f;
    samples_.push_back(milliseconds);

    // Exponential smoothing for the on-screen figure only; the recorded
    // statistics always use the raw samples.
    rollingMs_ += (milliseconds - rollingMs_) * 0.08f;
}

PerfMonitor::Report PerfMonitor::current() const {
    Report report;
    report.segment = segmentName_;

    if (samples_.size() <= kWarmupFrames) return report;

    // Drop the warm-up frames before measuring anything.
    std::vector<float> measured(samples_.begin() + kWarmupFrames, samples_.end());

    report.frames = static_cast<int>(measured.size());

    float total = 0.0f;
    for (const float milliseconds : measured) {
        total += milliseconds;
        report.worstMs = std::max(report.worstMs, milliseconds);
        if (milliseconds > 16.7f) ++report.framesOver16ms;
        if (milliseconds > 33.3f) ++report.framesOver33ms;
    }

    report.seconds = total / 1000.0f;
    report.averageMs = total / static_cast<float>(report.frames);
    report.averageFps = (report.averageMs > 0.0f) ? 1000.0f / report.averageMs : 0.0f;

    // The 99th percentile: sort and take the frame 1% from the worst end. A
    // single freak frame moves the maximum but not this, so reporting both
    // separates "one hitch" from "consistently uneven".
    std::sort(measured.begin(), measured.end());
    const std::size_t index =
        static_cast<std::size_t>(static_cast<float>(measured.size()) * 0.99f);
    report.percentile99Ms = measured[std::min(index, measured.size() - 1)];

    return report;
}

void PerfMonitor::finish() {
    if (hasSamples()) {
        const Report report = current();
        history_.push_back(report);
        printReport(report);
    }

    if (history_.empty()) return;

    // A combined line, so the report can quote one figure for the whole run
    // as well as the per-floor breakdown.
    int frames = 0;
    float seconds = 0.0f;
    float worst = 0.0f;
    int over16 = 0;
    int over33 = 0;
    for (const Report& report : history_) {
        frames += report.frames;
        seconds += report.seconds;
        worst = std::max(worst, report.worstMs);
        over16 += report.framesOver16ms;
        over33 += report.framesOver33ms;
    }

    const float averageMs = (frames > 0) ? (seconds * 1000.0f / static_cast<float>(frames)) : 0.0f;

    std::printf("\n[Perf] WHOLE SESSION   %d frames over %.1fs\n", frames, seconds);
    std::printf("[Perf]   average %.2f ms (%.0f fps)   worst %.2f ms\n",
                averageMs, (averageMs > 0.0f) ? 1000.0f / averageMs : 0.0f, worst);
    std::printf("[Perf]   frames over 16.7ms: %d   over 33.3ms: %d\n", over16, over33);
    std::fflush(stdout);
}

void PerfMonitor::printReport(const Report& report) {
    if (report.frames <= 0) return;
    std::printf("[Perf] %-20s %5d frames  %6.1fs  avg %5.2f ms (%3.0f fps)  "
                "99th %5.2f ms  worst %6.2f ms  >16.7ms %d  >33.3ms %d\n",
                report.segment.c_str(), report.frames, report.seconds,
                report.averageMs, report.averageFps, report.percentile99Ms,
                report.worstMs, report.framesOver16ms, report.framesOver33ms);
    std::fflush(stdout);
}

void PerfMonitor::drawOverlay(Renderer& renderer, int framebufferWidth,
                              int framebufferHeight) const {
    if (!overlayVisible_) return;

    TextRenderer& text = renderer.text();
    const float scale = static_cast<float>(framebufferHeight) / cfg::kUiReferenceHeight;

    const Report report = current();

    char line[160];
    std::snprintf(line, sizeof(line), "%.1f MS  %.0f FPS", rollingMs_,
                  (rollingMs_ > 0.0f) ? 1000.0f / rollingMs_ : 0.0f);

    char detail[160];
    std::snprintf(detail, sizeof(detail), "AVG %.2f  WORST %.2f  OVER 16.7MS %d",
                  report.averageMs, report.worstMs, report.framesOver16ms);

    text.begin(framebufferWidth, framebufferHeight);
    text.fillRect(10.0f * scale, 10.0f * scale, 300.0f * scale, 52.0f * scale,
                  cfg::kBgBottom, 0.78f);
    text.draw(line, 20.0f * scale, 18.0f * scale, 3.0f * scale, cfg::kTextComplete);
    text.draw(detail, 20.0f * scale, 42.0f * scale, 1.6f * scale, cfg::kTextDim);
    text.end();
}
