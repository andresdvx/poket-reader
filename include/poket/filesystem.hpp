#pragma once

namespace poket {

inline constexpr char appDirectory[] = "sdmc:/3ds/poket-reader";

// Returns zero on success or the errno value from the failed operation.
int ensureDirectory(const char* path);
int prepareStorage();

} // namespace poket
