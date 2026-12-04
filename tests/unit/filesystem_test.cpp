#include <poket/filesystem.hpp>

#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <filesystem>

int main() {
    char directory[] = "/tmp/poket-filesystem-XXXXXX";
    if (::mkdtemp(directory) == nullptr) {
        std::perror("mkdtemp");
        return 1;
    }

    const std::filesystem::path root(directory);
    const auto child = root / "library";
    const auto missingParent = root / "missing" / "library";
    const auto file = root / "file";
    bool passed = true;

    const auto checkError = [&passed](const char* scenario, int actual, int expected) {
        if (actual != expected) {
            std::fprintf(stderr, "%s: expected %d, got %d\n", scenario, expected, actual);
            passed = false;
        }
    };

    checkError("create directory", poket::ensureDirectory(child.c_str()), 0);
    checkError("existing directory", poket::ensureDirectory(child.c_str()), 0);
    checkError("missing parent", poket::ensureDirectory(missingParent.c_str()), ENOENT);

    if (auto* stream = std::fopen(file.c_str(), "w")) {
        std::fclose(stream);
        checkError("existing file", poket::ensureDirectory(file.c_str()), ENOTDIR);
    } else {
        std::perror("fopen");
        passed = false;
    }

    std::filesystem::remove_all(root);
    return passed ? 0 : 1;
}
