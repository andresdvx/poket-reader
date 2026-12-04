#include <poket/filesystem.hpp>

#include <cerrno>
#include <sys/stat.h>

namespace poket {

int ensureDirectory(const char* path) {
    if (::mkdir(path, 0777) == 0) {
        return 0;
    }

    const int error = errno;
    if (error != EEXIST) {
        return error;
    }

    struct stat entry {};
    if (::stat(path, &entry) != 0) {
        return errno;
    }
    return S_ISDIR(entry.st_mode) ? 0 : ENOTDIR;
}

int prepareStorage() {
    const int error = ensureDirectory("sdmc:/3ds");
    if (error != 0) {
        return error;
    }
    return ensureDirectory(appDirectory);
}

} // namespace poket
