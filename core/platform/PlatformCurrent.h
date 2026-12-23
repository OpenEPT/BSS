#ifndef PLATFORMCURRENT_H
#define PLATFORMCURRENT_H

#include <QObject>
#include "core/SimulatorTypes.h"

/*******************************************************************************
 * PlatformCurrent - current consumed by the platform while the algo runs.
 ******************************************************************************/
class PlatformCurrent : public QObject
{
    Q_OBJECT

public:
    explicit PlatformCurrent(platformType_e platform, QObject *parent = nullptr);

    void           setPlatform(platformType_e platform) { this->platform = platform; }
    platformType_e getPlatform() const                  { return platform; }

public slots:
    void onPlatformCurrentRequested();

signals:
    void platformCurrentReady(float currentA);

private:
    platformType_e platform;
};

#endif // PLATFORMCURRENT_H
