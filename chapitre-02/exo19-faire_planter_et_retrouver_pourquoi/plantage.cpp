#if defined(__ANDROID__)
#include <android/log.h>
#endif

#include <cstdio>

static volatile int* g_pointeurNul = nullptr;

static int LireLePointeurNul() {
    return *g_pointeurNul;
}

int PlanterVolontairement() {
#if defined(__ANDROID__)
    __android_log_print(ANDROID_LOG_INFO, "Salle", "plantage volontaire : lecture d'un pointeur nul");
#else
    std::fprintf(stderr, "plantage volontaire : lecture d'un pointeur nul\n");
#endif
    return LireLePointeurNul();
}
