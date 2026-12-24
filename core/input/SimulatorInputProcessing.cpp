#include "core/input/SimulatorInputProcessing.h"
#include <QFile>
#include <QTextStream>
#include <QStringList>
#include <QDebug>

/*******************************************************************************
 * Helpers
 ******************************************************************************/
bool SimulatorInput::readCsv(const QString &filePath, const char *description, int headerLines,
                             const std::function<void(const QString &line)> &onRow)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qWarning() << "Failed to open" << description << "file:" << filePath;
        return false;
    }

    QTextStream in(&file);
    for (int i = 0; i < headerLines; i++)
        in.readLine();

    while (!in.atEnd()) {
        QString line = in.readLine().trimmed();
        if (line.isEmpty()) continue;
        onRow(line);
    }

    qDebug() << "File" << filePath << "loaded successfully";
    return true;
}

noiseSample_t SimulatorInput::getNoise(int index) const
{
    if (index < 0 || index >= noise.size())
        return noiseSample_t{};
    return noise[index];
}

/*******************************************************************************
 * Loaders
 ******************************************************************************/

// Format: 3 header lines, then "current[mA],time[ms]"
bool SimulatorInput::loadCurrentCSV(const QString &filePath)
{
    QVector<float> current, time;
    bool ok = readCsv(filePath, "current", 3, [&](const QString &line) {
        QStringList parts = line.split(",");
        if (parts.size() < 1) return;   // BUG-6: should be < 2, parts[1] is read below

        current.append(parts[0].toFloat());
        time.append(parts[1].toFloat());
    });
    if (!ok) return false;

    systemCurrent = current;
    systemTime    = time;
    return true;
}

// Format: 1 header line, then one coefficient per line (highest power first)
bool SimulatorInput::loadOcvPolynomialCSV(const QString &filePath)
{
    QVector<double> coefficients;
    bool ok = readCsv(filePath, "OCV polynomial", 1, [&](const QString &line) {
        coefficients.append(line.toDouble());
    });
    if (!ok) return false;

    ocvPolynomial = coefficients;
    return true;
}

// Format: 1 header line, then "region,dod,rSlow,cSlow,rFast,cFast,rInternal,rBorder,rAverage"
bool SimulatorInput::loadParametersCSV(const QString &filePath)
{
    QVector<batteryParameters_t> params;
    algoBatteryColumns_t         cols;
    bool ok = readCsv(filePath, "parameters", 1, [&](const QString &line) {
        QStringList parts = line.split(",", Qt::KeepEmptyParts);
        if (parts.size() < 9) {
            qWarning() << "Invalid row:" << line;
            return;
        }

        batteryParameters_t p;
        p.region    = parts[0].toInt();
        p.dod       = parts[1].toFloat();
        p.rSlow     = parts[2].toFloat();
        p.cSlow     = parts[3].toFloat();
        p.rFast     = parts[4].toFloat();
        p.cFast     = parts[5].toFloat();
        p.rInternal = parts[6].toFloat();
        p.rBorder   = parts[7].toFloat();
        p.rAverage  = parts[8].toFloat();
        params.append(p);

        cols.socPct.append  (parts[1].toDouble());
        cols.rSlow.append   (parts[2].toDouble());
        cols.cSlow.append   (parts[3].toDouble());
        cols.rFast.append   (parts[4].toDouble());
        cols.cFast.append   (parts[5].toDouble());
        cols.rAverage.append(parts[8].toDouble());
    });
    if (!ok) return false;

    batteryParams      = params;
    algoBatteryColumns = cols;
    return true;
}

// Format: 1 header line, then "soc,ocv"
bool SimulatorInput::loadOcvSocCurveCSV(const QString &filePath)
{
    QVector<ocvSocPoint_t> curve;
    bool ok = readCsv(filePath, "OCV SoC curve", 1, [&](const QString &line) {
        QStringList parts = line.split(",", Qt::KeepEmptyParts);
        // BUG-6: no size check, parts[1] is read unconditionally
        curve.append({parts[0].toFloat(), parts[1].toFloat()});
    });
    if (!ok) return false;

    ocvSocCurve = curve;
    return true;
}

// Format: no header, "currentNoise[A],voltageNoise[V]"
bool SimulatorInput::loadNoiseCSV(const QString &filePath)
{
    QVector<noiseSample_t> samples;
    bool ok = readCsv(filePath, "noise", 0, [&](const QString &line) {
        QStringList parts = line.split(",");
        if (parts.size() < 2) return;

        samples.append({parts[0].toFloat(), parts[1].toFloat()});
    });
    if (!ok) return false;

    noise += samples;   // BUG-7: appended, not replaced -> reloading keeps the old data first
    return true;
}

// Format: 1 header line ("Flag,Exe"), then "<N|P>,<algo index>"
bool SimulatorInput::loadAlgoDynamicsCSV(const QString &filePath)
{
    QVector<algoDynamicsEntry_t> dynamics;
    bool ok = readCsv(filePath, "algo flags", 1, [&](const QString &line) {
        QStringList parts = line.split(",");
        if (parts.size() < 2) return;

        algoDynamicsEntry_t entry;
        // BUG-5: only "P" is recognised, "S" (and anything else) becomes N
        entry.flag      = (parts[0].trimmed().toUpper() == "P") ? CURRENT_FLAG_P : CURRENT_FLAG_N;
        entry.algoIndex = parts[1].toInt();
        dynamics.append(entry);
    });
    if (!ok) return false;

    algoDynamics = dynamics;
    return true;
}
