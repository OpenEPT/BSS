#ifndef VOLTAGEESTIMATOR_H
#define VOLTAGEESTIMATOR_H

#include <QObject>
#include "core/SimulatorTypes.h"

class BatteryModel;

/*******************************************************************************
 * VoltageEstimator - terminal voltage from the 2RC battery model.
 ******************************************************************************/
class VoltageEstimator : public QObject
{
    Q_OBJECT

public:
    explicit VoltageEstimator(QObject *parent = nullptr);

    // Sets the model and resets the RC voltages
    void init(BatteryModel *model);

    const terminalVoltages_t &getVoltages() const { return voltages; }

public slots:
    void calculateTerminalVoltage(float iSys, float iPlatform, float iBat, float Ts = SAMPLE_PERIOD_S);

signals:
    void terminalVoltageCalculated(double vTerminal, float iSys, float iPlatform, double iBat, double soc);

private:
    BatteryModel       *batteryModel = nullptr;
    terminalVoltages_t  voltages;
};

#endif // VOLTAGEESTIMATOR_H
