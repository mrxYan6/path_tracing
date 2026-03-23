#pragma once

#include <iosfwd>
#include <mutex>

namespace pt {

class ProgressReporter {
public:
    ProgressReporter(std::ostream* terminal, std::ostream* log);

    void begin(int totalSteps);
    void report(int completedSteps, int totalSteps);
    void finish();

private:
    std::ostream* terminal_ {nullptr};
    std::ostream* log_ {nullptr};
    int lastPercent_ {-1};
    std::mutex mutex_;
};

}  // namespace pt
