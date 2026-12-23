#ifndef BATTERYCURRENTGENERATOR_H
#define BATTERYCURRENTGENERATOR_H

#include <QObject>
#include "core/SimulatorTypes.h"

class Algo;

/*******************************************************************************
 * BatteryCurrentGenerator - battery current from system current and the flag
 * decided by the algorithm:
 *
 *   N, S:  iBat = iSys                (platform off)
 *   P:     iBat = iSys + iPlatform    (platform runs the algorithm)
 ******************************************************************************/
class BatteryCurrentGenerator : public QObject
{
    Q_OBJECT

public:
    explicit BatteryCurrentGenerator(QObject *parent = nullptr);

    void setAlgo(Algo *algo) { this->algo = algo; }

    // Runs one simulation step and emits batteryCurrentReady()
    void step(double iSys);

    const batteryCurrents_t &getCurrents()   const { return currents;   }
    currentFlag_e            getOutputFlag() const { return outputFlag; }

signals:
    void batteryCurrentReady(double iSys, double iPlatform, double iBat, double Ts);

private:
    Algo              *algo       = nullptr;
    currentFlag_e      outputFlag = CURRENT_FLAG_N;
    batteryCurrents_t  currents;
};

#endif // BATTERYCURRENTGENERATOR_H
