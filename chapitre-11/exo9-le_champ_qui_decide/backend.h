#pragma once

#include <cstdint>

enum class TypeBackend {
    Simulateur,
    Casque
};

struct DescSession {
    TypeBackend backend = TypeBackend::Simulateur;
    int hz = 72;
};

struct PoseTete {
    double x;
    double y;
    double lacet;
};

class IBackend {
public:
    virtual ~IBackend() = default;
    virtual const char* Nom() const = 0;
    virtual PoseTete Pose(int trame) const = 0;
};

IBackend* CreerBackend(const DescSession& desc, bool& replie);
