#include "path_tracer/core/render_request.h"

#include "../test_support.h"

int main() {
    pt::RenderRequest request;
    request.sceneId = "cornell-box";
    request.outputName = "threads_validation";
    request.width = 32;
    request.height = 32;
    request.samplesPerPixel = 1;
    request.maxDepth = 1;

    request.requestedThreads = 0;
    const auto zeroErrors = request.validate();
    TEST_CHECK(!zeroErrors.empty());
    TEST_CHECK(zeroErrors.front() == "thread count must be positive");

    request.requestedThreads = -4;
    const auto negativeErrors = request.validate();
    TEST_CHECK(!negativeErrors.empty());
    TEST_CHECK(negativeErrors.front() == "thread count must be positive");

    request.requestedThreads = 2;
    TEST_CHECK(request.validate().empty());
    return 0;
}
