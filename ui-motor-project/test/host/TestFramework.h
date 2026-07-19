#pragma once

// Deliberately tiny - avoids pulling in a full unit-testing framework for a
// handful of host-side logic tests. Each TEST_CASE prints PASS/FAIL and the
// process exit code reflects overall success, which is all run_host_tests.sh
// needs.

#include <cstdio>
#include <functional>
#include <string>
#include <vector>

namespace testfw {

inline std::vector<std::pair<std::string, std::function<bool()>>> &registry() {
    static std::vector<std::pair<std::string, std::function<bool()>>> r;
    return r;
}

struct Registrar {
    Registrar(const std::string &name, std::function<bool()> fn) { registry().emplace_back(name, fn); }
};

inline int runAll() {
    int failures = 0;
    for (auto &[name, fn] : registry()) {
        const bool ok = fn();
        std::printf("[%s] %s\n", ok ? "PASS" : "FAIL", name.c_str());
        if (!ok) failures++;
    }
    std::printf("---\n%zu tests, %d failed\n", registry().size(), failures);
    return failures == 0 ? 0 : 1;
}

} // namespace testfw

#define TEST_CASE(name) \
    static bool name(); \
    static testfw::Registrar registrar_##name(#name, name); \
    static bool name()

#define CHECK(cond)                                                              \
    do {                                                                         \
        if (!(cond)) {                                                           \
            std::printf("  CHECK failed at %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            return false;                                                        \
        }                                                                        \
    } while (0)
