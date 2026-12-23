#ifndef SIMPLOT_H
#define SIMPLOT_H

#include <QHash>
#include <QSharedPointer>
#include "Windows/Plot/plot.h"   // the OpenEPT GUI plot (OpenEPT/GUI Source/Windows/Plot)

// Line width of the simulator's graphs
#define PLOT_LINE_WIDTH 2

/*******************************************************************************
 * SimPlot - the OpenEPT GUI Plot with what the simulator needs on top.
 *
 * The look and the tools (zoom, move, tracking, axis lock, save image, style)
 * are the GUI's Plot, so a change there shows up in the simulator as well.
 * Added here, without touching Plot:
 *   - several line graphs with their own pen and name (one per algorithm)
 *   - append without replot for live plotting, one replot per refresh
 *   - level of detail: graphs with many points keep the full data here and
 *     the graph only holds a min/max decimated copy of the visible range
 *
 * Plot keeps its QCustomPlot private; SimPlot reaches it as its child widget.
 ******************************************************************************/
class SimPlot : public Plot
{
    Q_OBJECT

public:
    explicit SimPlot(int mw, int mh, bool aEnableTracking = true, QWidget *parent = nullptr,
                     bool aEnableLegend = false);

    void addLineGraph(QColor color, QString name = "");
    void addLineGraphWithStyle(QColor color, QString name, Qt::PenStyle style, int width = 1);
    void setGraphLineStyle(int graphIndex, Qt::PenStyle style, QColor color, const QString &name);
    void setGraphLineWidth(int graphIndex, int width);
    void setGraphName(int graphIndex, QString name);

    void setGraphData(int graphIndex, QVector<double> data, QVector<double> keys);       // + rescale, replot
    void setGraphDataOnly(int graphIndex, QVector<double> data, QVector<double> keys);   // no replot
    void appendGraphDataOnly(int graphIndex, const QVector<double> &data, const QVector<double> &keys);
    void refreshLive();     // rescale + queued replot, if replot is active
    void replotOnly();      // rescale + replot
    void replotAll() { replotOnly(); }
    void setReplotActive(bool active) { liveReplot = active; }

    void clearAllGraphs();  // remove every graph, leave one empty graph 0
    void clear();           // Plot::clear() + level-of-detail data
    void enableLegend(bool enable);

    int       graphCount() const;
    QCPGraph *getGraph(int index) const;

private slots:
    void onXRangeChanged(const QCPRange &range);

private:
    QCustomPlot *qcp = nullptr;
    bool         liveReplot  = true;

    QHash<QCPGraph *, QSharedPointer<QCPGraphDataContainer>> lodFull;
    bool         lodUpdating = false;
    void setGraphLod(QCPGraph *g, const QVector<double> &keys, const QVector<double> &values);
    void appendGraphLod(QCPGraph *g, const QVector<double> &keys, const QVector<double> &values);
    void fillLod(QCPGraph *g, QCPGraphDataContainer::const_iterator begin,
                 QCPGraphDataContainer::const_iterator end);
    void rescaleFull();
};

#endif // SIMPLOT_H
