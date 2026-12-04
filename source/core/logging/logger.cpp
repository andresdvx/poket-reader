#include <poket/logger.hpp>

#include <3ds.h>
#include <cstdio>
#include <cstring>

namespace poket {

void initializeLogging() {
    consoleDebugInit(debugDevice_SVC);
}

void logError(const char* operation, int error) {
    std::fprintf(stderr, "[Poket Reader] %s: %s (errno %d)\n",
                 operation, std::strerror(error), error);
    std::fflush(stderr);
}

} // namespace poket
