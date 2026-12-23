#include "core/measured/MeasurementFile.h"

#include <QFile>
#include <algorithm>
#include <QRegularExpression>
#include <QStringList>
#include <QTextStream>

namespace
{

constexpr double DEFAULT_ROW_PERIOD_MS = 10.0;   // rows without a time column
constexpr int    MAX_HEADER_SEARCH     = 50;     // lines searched for the header row

struct column_t
{
    int    index = -1;
    double scale = 1.0;    // file unit -> V / mA / ms / %
};

QStringList splitRow(const QString &line)
{
    static const QRegularExpression sep("[,;\\t]");
    return line.split(sep);
}

// First name of `names` found in `header` (lower case, trimmed, units in [] removed)
int findColumn(const QStringList &header, const QStringList &names)
{
    for (const QString &name : names)
        for (int i = 0; i < header.size(); i++)
            if (header[i] == name) return i;
    return -1;
}

QStringList normaliseHeader(const QStringList &raw)
{
    static const QRegularExpression unit("\\[.*\\]|\\(.*\\)");
    QStringList out;
    for (QString c : raw) {
        c.remove(unit);
        out << c.trimmed().toLower();
    }
    return out;
}

} // namespace

bool MeasurementFile::load(const QString &path, measurementData_t *data, QString *error)
{
    auto fail = [error](const QString &msg) { if (error) *error = msg; return false; };

    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return fail(QString("Cannot open %1").arg(path));
    QTextStream in(&file);

    // ── Header row ───────────────────────────────────────────────────────────
    column_t time, voltage, current, soc;
    bool     headerFound = false;
    for (int lineNo = 0; lineNo < MAX_HEADER_SEARCH && !in.atEnd(); lineNo++) {
        const QStringList h = normaliseHeader(splitRow(in.readLine()));

        // OpenEPT GUI recording
        voltage.index = findColumn(h, {"voltage"});
        current.index = findColumn(h, {"current"});
        if (voltage.index >= 0 && current.index >= 0) {
            time.index    = findColumn(h, {"voltime", "time"});
            data->format  = "OpenEPT recording (V, mA, ms)";
            headerFound   = true;
            break;
        }

        // BSS-DataStorage measurements / generic CSV in SI units
        voltage.index = findColumn(h, {"v_meas_v", "v_v", "vb", "v"});
        current.index = findColumn(h, {"i_meas_a", "i_a", "ib", "i"});
        if (voltage.index >= 0 && current.index >= 0) {
            current.scale = 1000.0;                       // A -> mA
            time.index    = findColumn(h, {"time_s", "t_s", "t"});
            time.scale    = 1000.0;                       // s -> ms
            if (time.index < 0) {
                time.index = findColumn(h, {"time_ms"});
                time.scale = 1.0;
            }
            soc.index     = findColumn(h, {"soc_true", "soc"});
            soc.scale     = 100.0;                        // [0..1] -> %
            data->format  = "Dataset (s, A, V)";
            headerFound   = true;
            break;
        }
    }
    if (!headerFound)
        return fail("No voltage/current header row found. Expected an OpenEPT recording "
                    "(Voltage,VolTime,Current,CurTime) or a dataset (time_s,i_meas_A,v_meas_V).");

    // ── Rows ─────────────────────────────────────────────────────────────────
    data->keysMs.clear();
    data->voltageV.clear();
    data->currentMa.clear();
    data->socTruePct.clear();

    const int needed = std::max({time.index, voltage.index, current.index, soc.index}) + 1;
    int       badRows = 0;
    while (!in.atEnd()) {
        const QString line = in.readLine().trimmed();
        if (line.isEmpty()) continue;
        const QStringList p = splitRow(line);
        if (p.size() < needed) { badRows++; continue; }

        bool okV = false, okI = false, okT = true, okS = true;
        const double v = p[voltage.index].toDouble(&okV) * voltage.scale;
        const double i = p[current.index].toDouble(&okI) * current.scale;
        const double t = time.index >= 0 ? p[time.index].toDouble(&okT) * time.scale
                                         : data->keysMs.size() * DEFAULT_ROW_PERIOD_MS;
        const double s = soc.index >= 0 ? p[soc.index].toDouble(&okS) * soc.scale : 0.0;
        if (!okV || !okI || !okT || !okS) { badRows++; continue; }

        data->keysMs.append(t);
        data->voltageV.append(v);
        data->currentMa.append(i);
        if (soc.index >= 0) data->socTruePct.append(s);
    }
    if (time.index < 0) data->format += ", no time column: 10 ms per row";

    if (data->keysMs.isEmpty())
        return fail(QString("%1 has a header but no valid rows").arg(path));
    if (badRows > 0 && error)
        *error = QString("%1 rows skipped (not numeric or too few columns)").arg(badRows);
    return true;
}
