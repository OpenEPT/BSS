#include "SimPlot.h"

namespace {
constexpr int LOD_THRESHOLD = 20000;   // points; below this a graph holds all its data
constexpr int LOD_BUCKETS   = 2000;    // min/max buckets of a decimated graph
}

SimPlot::SimPlot(int mw, int mh, bool aEnableTracking, QWidget *parent, bool aEnableLegend)
    : Plot(mw, mh, aEnableTracking, parent)
{
    qcp = findChild<QCustomPlot *>();
    Q_ASSERT(qcp);
    if (qcp->graphCount() > 0) {
        QPen pen = qcp->graph(0)->pen();
        pen.setWidth(PLOT_LINE_WIDTH);
        qcp->graph(0)->setPen(pen);
    }
    qcp->legend->setVisible(aEnableLegend);
    connect(qcp->xAxis, SIGNAL(rangeChanged(QCPRange)), this, SLOT(onXRangeChanged(QCPRange)));

    // Click on a legend entry hides / shows its line; a hidden line has a grey name
    connect(qcp, &QCustomPlot::legendClick, this,
            [this](QCPLegend *, QCPAbstractLegendItem *item, QMouseEvent *) {
                auto *pItem = qobject_cast<QCPPlottableLegendItem *>(item);
                if (!pItem) return;
                QCPAbstractPlottable *p = pItem->plottable();
                p->setVisible(!p->visible());
                pItem->setTextColor(p->visible() ? QColor(0, 0, 0) : QColor(180, 180, 180));
                qcp->replot();
            });
}

int SimPlot::graphCount() const             { return qcp->graphCount(); }
QCPGraph *SimPlot::getGraph(int index) const { return qcp->graph(index); }

// ── Graph style ───────────────────────────────────────────────────────────
void SimPlot::addLineGraph(QColor color, QString name)
{
    addLineGraphWithStyle(color, name, Qt::SolidLine, PLOT_LINE_WIDTH);
}

void SimPlot::addLineGraphWithStyle(QColor color, QString name, Qt::PenStyle style, int width)
{
    QCPGraph *g = qcp->addGraph();
    QPen pen(color);
    pen.setStyle(style);
    pen.setWidth(width > 0 ? width : PLOT_LINE_WIDTH);
    g->setPen(pen);
    if (!name.isEmpty()) g->setName(name);
}

void SimPlot::setGraphLineStyle(int graphIndex, Qt::PenStyle style, QColor color, const QString &name)
{
    if (graphIndex >= qcp->graphCount()) return;
    QPen pen(color);
    pen.setStyle(style);
    pen.setWidth(PLOT_LINE_WIDTH);
    qcp->graph(graphIndex)->setPen(pen);
    if (!name.isEmpty()) qcp->graph(graphIndex)->setName(name);
}

void SimPlot::setGraphLineWidth(int graphIndex, int width)
{
    if (graphIndex >= qcp->graphCount()) return;
    QPen pen = qcp->graph(graphIndex)->pen();
    pen.setWidth(width);
    qcp->graph(graphIndex)->setPen(pen);
}

void SimPlot::setGraphName(int graphIndex, QString name)
{
    if (graphIndex < qcp->graphCount()) qcp->graph(graphIndex)->setName(name);
}

void SimPlot::enableLegend(bool enable)
{
    qcp->legend->setVisible(enable);
    qcp->replot();
}

// ── Data ──────────────────────────────────────────────────────────────────
void SimPlot::setGraphData(int graphIndex, QVector<double> data, QVector<double> keys)
{
    if (graphIndex >= qcp->graphCount()) return;
    setGraphLod(qcp->graph(graphIndex), keys, data);
    replotOnly();
}

void SimPlot::setGraphDataOnly(int graphIndex, QVector<double> data, QVector<double> keys)
{
    if (graphIndex >= qcp->graphCount()) return;
    setGraphLod(qcp->graph(graphIndex), keys, data);
}

void SimPlot::appendGraphDataOnly(int graphIndex, const QVector<double> &data, const QVector<double> &keys)
{
    if (graphIndex >= qcp->graphCount()) return;
    appendGraphLod(qcp->graph(graphIndex), keys, data);
}

void SimPlot::refreshLive()
{
    if (!liveReplot) return;
    rescaleFull();
    qcp->replot(QCustomPlot::rpQueuedReplot);
}

void SimPlot::replotOnly()
{
    rescaleFull();
    qcp->replot();
}

void SimPlot::clearAllGraphs()
{
    lodFull.clear();
    while (qcp->graphCount() > 1) qcp->removeGraph(qcp->graphCount() - 1);
    // Graph 0 belongs to Plot (setData, appendData...): keep the object, reset it
    if (qcp->graphCount() == 0) qcp->addGraph();
    QCPGraph *g0 = qcp->graph(0);
    g0->data()->clear();
    g0->setName(QString());
    QPen pen(QColor(40, 110, 255));
    pen.setWidth(PLOT_LINE_WIDTH);
    g0->setPen(pen);
    qcp->replot();
}

void SimPlot::clear()
{
    lodFull.clear();
    Plot::clear();
}

// ── Level of detail ───────────────────────────────────────────────────────
// Drawing millions of points on every replot (resize, docking, zoom) is slow.
// Big graphs keep the full data in lodFull; the graph gets the min and max
// point of each bucket, which looks the same at screen resolution.
void SimPlot::fillLod(QCPGraph *g, QCPGraphDataContainer::const_iterator begin,
                      QCPGraphDataContainer::const_iterator end)
{
    QVector<QCPGraphData> out;
    const int count = int(end - begin);
    if (count <= 0) { g->data()->clear(); return; }
    if (count <= LOD_THRESHOLD) {
        out.reserve(count);
        for (auto it = begin; it != end; ++it) out.append(*it);
    } else {
        const int step = (count + LOD_BUCKETS - 1) / LOD_BUCKETS;
        out.reserve(2 * LOD_BUCKETS + 2);
        for (auto bStart = begin; bStart < end; bStart += qMin(step, int(end - bStart))) {
            auto bEnd = bStart + qMin(step, int(end - bStart));
            auto minIt = bStart, maxIt = bStart;
            for (auto it = bStart; it != bEnd; ++it) {
                if (it->value < minIt->value) minIt = it;
                if (it->value > maxIt->value) maxIt = it;
            }
            if (bStart != minIt && bStart != maxIt) out.append(*bStart);
            if (minIt < maxIt)      { out.append(*minIt); out.append(*maxIt); }
            else if (maxIt < minIt) { out.append(*maxIt); out.append(*minIt); }
            else                      out.append(*minIt);
        }
        if (out.last().key != (end - 1)->key) out.append(*(end - 1));
    }
    g->data()->set(out, true);
}

void SimPlot::setGraphLod(QCPGraph *g, const QVector<double> &keys, const QVector<double> &values)
{
    const int n = qMin(keys.size(), values.size());
    if (n <= LOD_THRESHOLD) {
        lodFull.remove(g);
        g->setData(keys.mid(0, n), values.mid(0, n), true);
        return;
    }
    QVector<QCPGraphData> v(n);
    for (int i = 0; i < n; i++) { v[i].key = keys[i]; v[i].value = values[i]; }
    auto full = QSharedPointer<QCPGraphDataContainer>::create();
    full->set(v, true);
    lodFull[g] = full;
    const QCPRange r = qcp->xAxis->range();
    fillLod(g, full->findBegin(r.lower), full->findEnd(r.upper));
}

void SimPlot::appendGraphLod(QCPGraph *g, const QVector<double> &keys, const QVector<double> &values)
{
    if (!lodFull.contains(g)) {
        g->addData(keys, values, true);
        if (g->dataCount() <= LOD_THRESHOLD) return;
        auto full = QSharedPointer<QCPGraphDataContainer>::create();
        full->set(*g->data());
        lodFull[g] = full;
        return;   // decimated copy is refreshed by the next refreshLive / replotOnly
    }
    const int n = qMin(keys.size(), values.size());
    QVector<QCPGraphData> v(n);
    for (int i = 0; i < n; i++) { v[i].key = keys[i]; v[i].value = values[i]; }
    lodFull[g]->add(v, true);
}

// Rescale to the full data: the decimated copies cover everything while the
// axes rescale, then they are cut back to the visible range
void SimPlot::rescaleFull()
{
    lodUpdating = true;
    for (auto it = lodFull.begin(); it != lodFull.end(); ++it)
        if (qcp->hasPlottable(it.key()))
            fillLod(it.key(), it.value()->constBegin(), it.value()->constEnd());
    qcp->rescaleAxes(true);
    lodUpdating = false;
    onXRangeChanged(qcp->xAxis->range());
}

void SimPlot::onXRangeChanged(const QCPRange &range)
{
    if (lodUpdating) return;
    for (auto it = lodFull.begin(); it != lodFull.end(); ++it)
        if (qcp->hasPlottable(it.key()))
            fillLod(it.key(), it.value()->findBegin(range.lower), it.value()->findEnd(range.upper));
}
