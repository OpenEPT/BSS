#ifndef MEASUREMENTFILE_H
#define MEASUREMENTFILE_H

#include <QString>
#include <QVector>

/*******************************************************************************
 * MeasurementFile - measured battery voltage and current from a file.
 *
 * The samples are returned in the units the OpenEPT device stream uses
 * (Device::sigVoltageCurrentSamplesReceived): voltage [V], current [mA],
 * keys [ms]. The same MeasuredAlgoRunner slot can then take samples from a
 * file or live from a device.
 *
 * Recognised formats (the header row is found automatically, rows above it
 * are skipped):
 *   - OpenEPT GUI recording:   Voltage,VolTime,Current,CurTime   (V, ms, mA, ms)
 *   - BSS-DataStorage dataset: time_s,i_meas_A,v_meas_V[,soc_true]
 *                              (or i_A / v_V when there are no *_meas_* columns)
 *   - any CSV with voltage/current columns and no time column: 10 ms per row
 ******************************************************************************/
struct measurementData_t
{
    QVector<double> keysMs;      // [ms]
    QVector<double> voltageV;    // [V]
    QVector<double> currentMa;   // [mA], > 0 = discharge
    QVector<double> socTruePct;  // [%] reference SoC, empty if the file has none
    QString         format;      // human readable name of the detected format
};

namespace MeasurementFile
{
    bool load(const QString &path, measurementData_t *data, QString *error);
}

#endif // MEASUREMENTFILE_H
