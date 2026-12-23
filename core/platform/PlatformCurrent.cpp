#include "core/platform/PlatformCurrent.h"

PlatformCurrent::PlatformCurrent(platformType_e platform, QObject *parent)
    : QObject(parent)
    , platform(platform)
{
}

void PlatformCurrent::onPlatformCurrentRequested()
{
    float currentMa = static_cast<float>(platformCurrentMa(platform));
    emit platformCurrentReady(currentMa / 1000);   // [mA] -> [A]
}
