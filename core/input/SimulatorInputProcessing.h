#ifndef SIMULATORINPUTPROCESSING_H
#define SIMULATORINPUTPROCESSING_H

#include <QString>
#include <QVector>
#include <functional>
#include "core/SimulatorTypes.h"

/*******************************************************************************
 * SimulatorInput - loads all CSV input files of the simulator.
 *
 * Every load...() replaces its data only if the file could be opened.
 ******************************************************************************/
class SimulatorInput
{
public:
    bool loadCurrentCSV      (const QString &filePath);
    bool loadOcvPolynomialCSV(const QString &filePath);
    bool loadParametersCSV   (const QString &filePath);
    bool loadOcvSocCurveCSV  (const QString &filePath);
    bool loadNoiseCSV        (const QString &filePath);
    bool loadAlgoDynamicsCSV (const QString &filePath);

    const QVector<float>               &getTime()            const { return systemTime;        }
    const QVector<float>               &getCurrent()         const { return systemCurrent;     }
    const QVector<double>              &getOcvPolynomial()   const { return ocvPolynomial;     }
    const QVector<batteryParameters_t> &getBatteryParams()   const { return batteryParams;     }
    const algoBatteryColumns_t         &getAlgoBatteryColumns() const { return algoBatteryColumns; }
    const QVector<ocvSocPoint_t>       &getOcvSocCurve()     const { return ocvSocCurve;       }
    const QVector<algoDynamicsEntry_t> &getAlgoDynamics()    const { return algoDynamics;      }
    int                                 getNumberOfSamples() const { return systemCurrent.size(); }
    noiseSample_t                       getNoise(int index)  const;

private:
    /* Opens filePath, skips headerLines and calls onRow for every non-empty
     * (trimmed) line. Returns false if the file cannot be opened. */
    static bool readCsv(const QString &filePath, const char *description, int headerLines,
                        const std::function<void(const QString &line)> &onRow);

    QVector<float>               systemTime;      // [ms]
    QVector<float>               systemCurrent;   // [mA]
    QVector<double>              ocvPolynomial;   // highest power first
    QVector<ocvSocPoint_t>       ocvSocCurve;
    QVector<batteryParameters_t> batteryParams;
    algoBatteryColumns_t         algoBatteryColumns;   // same file, double precision
    QVector<noiseSample_t>       noise;
    QVector<algoDynamicsEntry_t> algoDynamics;
};

#endif // SIMULATORINPUTPROCESSING_H
