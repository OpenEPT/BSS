#include "core/battery/VoltageEstimator.h"
#include "core/battery/BatteryModel.h"
#include <cmath>
#include <QDebug>

VoltageEstimator::VoltageEstimator(QObject *parent)
    : QObject(parent)
{
}

void VoltageEstimator::init(BatteryModel *model)
{
    batteryModel = model;
    voltages     = {};
}

void VoltageEstimator::calculateTerminalVoltage(float iSys, float iPlatform, float iBat, float Ts)
{
    if (!batteryModel) {
        qWarning() << "VoltageEstimator: batteryModel not initialized!";
        return;
    }

    batteryParameters_t params = batteryModel->stepAndGetParams(iBat, Ts);

    double alphaSlow = std::exp(-Ts / (params.rSlow * params.cSlow));
    double alphaFast = std::exp(-Ts / (params.rFast * params.cFast));

    voltages.vSlow = (voltages.vSlow - iBat * params.rSlow) * alphaSlow + iBat * params.rSlow;
    voltages.vFast = (voltages.vFast - iBat * params.rFast) * alphaFast + iBat * params.rFast;

    voltages.vTerminal = batteryModel->getOcv() - iBat * params.rInternal - voltages.vSlow - voltages.vFast;

    emit terminalVoltageCalculated(voltages.vTerminal, iSys, iPlatform, iBat, batteryModel->getSoc());
}
