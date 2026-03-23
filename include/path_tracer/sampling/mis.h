#pragma once

namespace pt {

inline double balanceHeuristic(double primaryPdf, double competingPdf) {
    if (primaryPdf <= 0.0) {
        return 0.0;
    }
    const double total = primaryPdf + competingPdf;
    if (total <= 0.0) {
        return 0.0;
    }
    return primaryPdf / total;
}

}  // namespace pt
