#include "path_tracer/core/progress_reporter.h"

#include <algorithm>
#include <iostream>

namespace pt {

ProgressReporter::ProgressReporter(std::ostream* terminal, std::ostream* log)
    : terminal_(terminal), log_(log) {}

void ProgressReporter::begin(int totalSteps) {
    const std::lock_guard<std::mutex> lock(mutex_);
    if (terminal_ != nullptr) {
        *terminal_ << "render progress: 0/" << totalSteps << '\n';
    }
    if (log_ != nullptr) {
        *log_ << "render progress: 0/" << totalSteps << '\n';
    }
    lastPercent_ = 0;
}

void ProgressReporter::report(int completedSteps, int totalSteps) {
    const std::lock_guard<std::mutex> lock(mutex_);
    const int percent = totalSteps == 0 ? 100 : std::clamp((completedSteps * 100) / totalSteps, 0, 100);
    if (percent <= lastPercent_) {
        return;
    }
    lastPercent_ = percent;
    if (terminal_ != nullptr) {
        *terminal_ << "render progress: " << completedSteps << '/' << totalSteps << " (" << percent << "%)\n";
    }
    if (log_ != nullptr) {
        *log_ << "render progress: " << completedSteps << '/' << totalSteps << " (" << percent << "%)\n";
    }
}

void ProgressReporter::finish() {
    const std::lock_guard<std::mutex> lock(mutex_);
    if (terminal_ != nullptr) {
        *terminal_ << "render progress: done\n";
    }
    if (log_ != nullptr) {
        *log_ << "render progress: done\n";
    }
}

}  // namespace pt
