#include "backend.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>

#if defined(_WIN32)
#include <windows.h>
#else
#include <dlfcn.h>
#endif

namespace {

class BackendSimulateur final : public IBackend {
public:
    const char* Nom() const override {
        return "simulateur";
    }

    // Pose scriptée
    PoseTete Pose(int trame) const override {
        const double t = trame / 72.0;
        return {0.04 * std::sin(6.2831853 * 0.5 * t),
                1.70 + 0.02 * std::sin(6.2831853 * 0.7 * t),
                0.35 * std::sin(6.2831853 * 0.8 * t)};
    }
};

class BackendCasque final : public IBackend {
public:
    const char* Nom() const override {
        return "casque";
    }

    PoseTete Pose(int) const override {
        return {0.0, 0.0, 0.0};
    }
};

bool ChargerRuntime() {
    const char* force = std::getenv("XR_RUNTIME_LIB");
#if defined(_WIN32)
    HMODULE m = LoadLibraryA(force != nullptr ? force : "openxr_loader.dll");
    if (m == nullptr) {
        return false;
    }
    FreeLibrary(m);
    return true;
#else
    void* m = dlopen(force != nullptr ? force : "libopenxr_loader.so.1", RTLD_LAZY);
    if (m == nullptr) {
        return false;
    }
    dlclose(m);
    return true;
#endif
}

}  

IBackend* CreerBackend(const DescSession& desc, bool& replie) {
    replie = false;
    if (desc.backend == TypeBackend::Casque) {
        if (ChargerRuntime()) {
            return new BackendCasque();
        }
        std::fprintf(stderr, "[fabrique] runtime XR introuvable : repli sur le simulateur\n");
        replie = true;
    }
    return new BackendSimulateur();
}
