#include <QtOpenGL>
#include <QFileDialog>
#include <QDir>
#include <QDebug>
#include "SimPlot.h"

#define BUTTONS_SIZE 30

// Graphs with more points than this are decimated for drawing
#define LOD_THRESHOLD   20000
// Number of min/max buckets used for a decimated graph
#define LOD_BUCKETS     2000

SimPlot::SimPlot(int mw, int mh, bool aEnableTracking, QWidget *parent, bool aEnableLegend)
    : QWidget{parent}
{
    this->setParent(parent);
    setAutoFillBackground(true);

    // ── QCustomPlot ───────────────────────────────────────────────────────
    plot = new QCustomPlot();
    plot->setMinimumSize(mw, mh);
    plot->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    plot->setAntialiasedElements(QCP::aeAll);
    plot->setPlottingHint(QCP::phFastPolylines, true);   // much faster for thick solid lines

    plot->addGraph();
    QPen defaultPen(QColor(40, 110, 255));
    defaultPen.setWidth(PLOT_LINE_WIDTH);
    plot->graph(0)->setPen(defaultPen);

    plot->setInteraction(QCP::iSelectPlottables, true);
    plot->setInteraction(QCP::iRangeDrag, true);
    plot->setInteraction(QCP::iRangeZoom, true);

    // ── Buttons ────────────────────────────────────────────────────────────
    zoomIn    = new QPushButton();
    zoomOut   = new QPushButton();
    zoomExpand= new QPushButton();
    zoomArea  = new QPushButton();
    moveGraph = new QPushButton();
    trackGraph= new QPushButton();
    saveGraph = new QPushButton();

    auto setupBtn = [](QPushButton *btn, const QString &iconPath,
                       const QString &tip, int size = BUTTONS_SIZE) {
        QPixmap px(iconPath);
        if (!px.isNull()) {
            btn->setIcon(QIcon(px));
            btn->setIconSize(QSize(15, 15));
        }
        btn->setToolTip(tip);
        btn->setFixedSize(size, size);
    };

    setupBtn(zoomIn,    ":/images/Simulator/plot/zoom_in.png",       "Zoom in");
    setupBtn(zoomOut,   ":/images/Simulator/plot/zoom_out.png",      "Zoom out");
    setupBtn(zoomExpand,":/images/Simulator/plot/expand.png",        "Fit to full data");
    setupBtn(zoomArea,  ":/images/Simulator/plot/zoom_area.png",     "Zoom area");
    setupBtn(moveGraph, ":/images/Simulator/plot/moveGraph.png",     "Move graph");
    setupBtn(trackGraph,":/images/Simulator/plot/tracking_graph.png","Enable graph tracking");
    setupBtn(saveGraph, ":/images/Simulator/plot/save.png",          "Save graph as image");

    // ── Layout ────────────────────────────────────────────────────────────
    QVBoxLayout *buttonsLayout = new QVBoxLayout();
    buttonsLayout->addWidget(zoomIn);
    buttonsLayout->addWidget(zoomOut);
    buttonsLayout->addWidget(zoomExpand);
    buttonsLayout->addWidget(zoomArea);
    buttonsLayout->addWidget(moveGraph);
    buttonsLayout->addWidget(trackGraph);
    buttonsLayout->addWidget(saveGraph);
    buttonsLayout->setAlignment(Qt::AlignCenter);

    QHBoxLayout *plotLayout = new QHBoxLayout(this);
    plotLayout->addLayout(buttonsLayout);
    plotLayout->addWidget(plot);
    plotLayout->setAlignment(Qt::AlignLeft);
    plotLayout->setSpacing(3);

    // ── SimPlot title ────────────────────────────────────────────────────
    plot->plotLayout()->insertRow(0);
    title = new QCPTextElement(plot, "NN", PLOT_TITLE_FONT);
    plot->plotLayout()->addElement(0, 0, title);

    // ── Axes ───────────────────────────────────────────────────────────────
    QPen axisPen(Qt::black, PLOT_AXIS_WIDTH);
    QPen subTickPen(Qt::black, PLOT_AXIS_WIDTH - 1);

    plot->xAxis->setBasePen(axisPen);
    plot->yAxis->setBasePen(axisPen);
    plot->xAxis->setTickPen(axisPen);
    plot->yAxis->setTickPen(axisPen);
    plot->xAxis->setSubTickPen(subTickPen);
    plot->yAxis->setSubTickPen(subTickPen);
    plot->xAxis->setTickLength(PLOT_AXIS_TICK_LENGTH);
    plot->yAxis->setTickLength(PLOT_AXIS_TICK_LENGTH);

    // Top and right axes visible, without labels
    plot->xAxis2->setVisible(true);
    plot->yAxis2->setVisible(true);
    plot->xAxis2->setBasePen(axisPen);
    plot->yAxis2->setBasePen(axisPen);
    plot->xAxis2->setTickPen(axisPen);
    plot->yAxis2->setTickPen(axisPen);
    plot->xAxis2->setTickLabels(false);
    plot->yAxis2->setTickLabels(false);

    // ── Axis fonts ───────────────────────────────────────────────────────
    plot->xAxis->setTickLabelFont(PLOT_TICK_LABEL_FONT);   // numbers: 0, 500...
    plot->yAxis->setTickLabelFont(PLOT_TICK_LABEL_FONT);
    plot->xAxis->setLabelFont(PLOT_AXIS_TITLE_FONT);       // name: [s], [V]
    plot->yAxis->setLabelFont(PLOT_AXIS_TITLE_FONT);

    // ── Legend ───────────────────────────────────────────────────────────
    plot->legend->setFont(LEGEND_FONT);
    plot->legend->setIconSize(LEGEND_ICON_SIZE, LEGEND_ICON_SIZE);
    plot->legend->setIconTextPadding(LEGEND_ICON_TEXT_PADDING);
    plot->legend->setBorderPen(QPen(Qt::gray, 1));
    plot->legend->setBrush(QBrush(QColor(255, 255, 255, 220)));
    plot->legend->setFillOrder(QCPLegend::foRowsFirst);

    // ── Legend position — bottom left ──────────────────────────────────────────
    plot->axisRect()->insetLayout()->setInsetAlignment(0, Qt::AlignBottom | Qt::AlignLeft);

    // ── Init flags ────────────────────────────────────────────────────────
    enableTracking    = aEnableTracking;
    replotActive      = true;
    scatterGraphAdded = false;
    plot2Enabled      = false;

    scatterFont = new QFont("Times", 14);
    scatterFont->setBold(true);

    if (aEnableLegend) {
        plot2Enabled = true;
        plot->legend->setVisible(true);
    }

    // ── Connections ───────────────────────────────────────────────────────
    connect(zoomIn,    SIGNAL(pressed()), this, SLOT(onZoomIn()));
    connect(zoomOut,   SIGNAL(pressed()), this, SLOT(onZoomOut()));
    connect(zoomExpand,SIGNAL(pressed()), this, SLOT(onZoomExpand()));
    connect(zoomArea,  SIGNAL(pressed()), this, SLOT(onZoomArea()));
    connect(moveGraph, SIGNAL(pressed()), this, SLOT(onMoveGraph()));
    connect(trackGraph,SIGNAL(pressed()), this, SLOT(onTrackGraph()));
    connect(saveGraph, SIGNAL(pressed()), this, SLOT(onSaveGraph()));

    connect(plot->xAxis, SIGNAL(rangeChanged(QCPRange)), this, SLOT(onXRangeChanged(QCPRange)));

    setButtonStyle();
}

// ── Level of detail ───────────────────────────────────────────────────────
// Drawing millions of points on every replot (resize, docking, zoom) is slow.
// For big graphs the full data is kept in lodFull and the graph only gets the
// min and max point of each bucket, which looks identical at screen resolution.

void SimPlot::fillLod(QCPGraph *g, QCPGraphDataContainer::const_iterator begin,
                   QCPGraphDataContainer::const_iterator end)
{
    QVector<QCPGraphData> out;
    const int count = int(end - begin);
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
            if (bStart != minIt && bStart != maxIt) out.append(*bStart);   // keep first key of bucket
            if (minIt < maxIt) { out.append(*minIt); out.append(*maxIt); }
            else if (maxIt < minIt) { out.append(*maxIt); out.append(*minIt); }
            else out.append(*minIt);
        }
        if (out.last().key != (end - 1)->key) out.append(*(end - 1));     // keep last point
    }
    g->data()->set(out, true);
}

void SimPlot::setGraphLod(QCPGraph *g, const QVector<double> &keys, const QVector<double> &values)
{
    const int n = qMin(keys.size(), values.size());
    if (n <= LOD_THRESHOLD) {
        lodFull.remove(g);
        g->setData(keys, values, true);
        return;
    }
    QVector<QCPGraphData> v(n);
    for (int i = 0; i < n; i++) { v[i].key = keys[i]; v[i].value = values[i]; }
    auto full = QSharedPointer<QCPGraphDataContainer>::create();
    full->set(v, true);
    lodFull[g] = full;
    const QCPRange r = plot->xAxis->range();
    fillLod(g, full->findBegin(r.lower), full->findEnd(r.upper));
}

void SimPlot::appendGraphLod(QCPGraph *g, const QVector<double> &keys, const QVector<double> &values,
                          bool refill)
{
    if (!lodFull.contains(g)) {
        g->addData(keys, values, true);
        if (g->dataCount() <= LOD_THRESHOLD) return;
        auto full = QSharedPointer<QCPGraphDataContainer>::create();
        full->set(*g->data());
        lodFull[g] = full;
    } else {
        const int n = qMin(keys.size(), values.size());
        QVector<QCPGraphData> v(n);
        for (int i = 0; i < n; i++) { v[i].key = keys[i]; v[i].value = values[i]; }
        lodFull[g]->add(v, true);
    }
    if (!refill) return;   // decimated copy is refreshed later (refreshLive)
    const QCPRange r = plot->xAxis->range();
    fillLod(g, lodFull[g]->findBegin(r.lower), lodFull[g]->findEnd(r.upper));
}

// Called before rescaling: the decimated copy must cover the whole data so the
// axes rescale to the full extent, not only to the currently visible part.
void SimPlot::lodShowFullRange()
{
    lodUpdating = true;
    for (auto it = lodFull.begin(); it != lodFull.end(); ++it)
        fillLod(it.key(), it.value()->constBegin(), it.value()->constEnd());
}

void SimPlot::lodRescaleDone()
{
    lodUpdating = false;
    onXRangeChanged(plot->xAxis->range());
}

void SimPlot::onXRangeChanged(const QCPRange &range)
{
    if (lodUpdating) return;
    for (auto it = lodFull.begin(); it != lodFull.end(); ++it)
        if (plot->hasPlottable(it.key()))
            fillLod(it.key(), it.value()->findBegin(range.lower), it.value()->findEnd(range.upper));
}

// ── Scatter ───────────────────────────────────────────────────────────────

void SimPlot::scatterAddGraph()
{
    scatterGraphAdded = true;
    plot->addGraph();
    plot->graph(1)->setLineStyle(QCPGraph::lsNone);
    plot->graph(1)->setScatterStyle(
        QCPScatterStyle(QCPScatterStyle::ssCircle, Qt::red, 10));
}

void SimPlot::scatterAddData(QVector<double> data, QVector<double> keys)
{
    plot->graph(1)->setData(keys, data);
    for (int i = 0; i < data.size(); i++) {
        QCPItemText *lbl = new QCPItemText(plot);
        lbl->setPositionAlignment(Qt::AlignHCenter | Qt::AlignBottom);
        lbl->position->setType(QCPItemPosition::ptPlotCoords);
        lbl->position->setCoords(keys[i], data[i] + 0.5);
        lbl->setText(QString::number(i));
        lbl->setFont(QFont("Times", 14));
        lbl->setColor(Qt::red);
    }
    plot->replot();
}

void SimPlot::scatterAddAllDataWithName(QVector<QPair<QString, int>> data)
{
    for (int i = 0; i < data.size(); i++) {
        if (data[i].second >= xData.size()) break;
        plot->graph(1)->addData(xData[data[i].second], yData[data[i].second]);
        QCPItemText *lbl = new QCPItemText(plot);
        lbl->setPositionAlignment(Qt::AlignHCenter | Qt::AlignBottom);
        lbl->position->setType(QCPItemPosition::ptPlotCoords);
        lbl->position->setCoords(xData[data[i].second], yData[data[i].second]);
        lbl->setText(data[i].first);
        lbl->setFont(*scatterFont);
        lbl->setColor(Qt::black);
        textData.push_back(lbl);
    }
    plot->replot();
}

void SimPlot::scatterAddDataWithName(double /*value*/, double keys, QString name)
{
    if (keys >= xData.size() || keys >= yData.size()) {
        qDebug() << "Corresponding data not arrived";
        epDataKey.append(keys);
        epDataName.append(name);
        return;
    }
    plot->graph(1)->addData(xData[keys], yData[keys]);
    QCPItemText *lbl = new QCPItemText(plot);
    lbl->setPositionAlignment(Qt::AlignHCenter | Qt::AlignBottom);
    lbl->position->setType(QCPItemPosition::ptPlotCoords);
    lbl->position->setCoords(xData[keys], yData[keys]);
    lbl->setText(name);
    lbl->setFont(QFont("Times", 14));
    lbl->setColor(Qt::red);
    textData.push_back(lbl);
    lodShowFullRange();
    plot->yAxis->rescale(true);
    lodRescaleDone();
    plot->replot();
}

void SimPlot::scatterReplotDataWithName()
{
    for (int i = 0; i < epDataKey.size(); i++) {
        if (epDataKey[i] > xData.size() || epDataKey[i] > yData.size()) break;
        int key = epDataKey[i];
        plot->graph(1)->addData(xData[key], yData[key]);
        QCPItemText *lbl = new QCPItemText(plot);
        lbl->setPositionAlignment(Qt::AlignHCenter | Qt::AlignBottom);
        lbl->position->setType(QCPItemPosition::ptPlotCoords);
        lbl->position->setCoords(xData[key], yData[key]);
        lbl->setText(epDataName[i]);
        lbl->setFont(*scatterFont);
        lbl->setColor(Qt::red);
        textData.push_back(lbl);
        lodShowFullRange();
        plot->yAxis->rescale(true);
        lodRescaleDone();
        plot->replot();
        epDataKey.removeAt(i);
        epDataName.removeAt(i);
    }
}

// ── Data setters ──────────────────────────────────────────────────────────

void SimPlot::setData(QVector<double> data, QVector<double> keys)
{
    xData = keys;
    yData = data;
    if (replotActive) {
        setGraphLod(plot->graph(0), xData, yData);
        lodShowFullRange();
        plot->rescaleAxes(true);
        lodRescaleDone();
        plot->replot();
    }
}

void SimPlot::appendData(QVector<double> data, QVector<double> keys)
{
    xData.append(keys);
    yData.append(data);
    plotXData.append(keys);
    plotYData.append(data);
    if (plotXData.at(plotXData.size() - 1) > 10000) {
        plotXData.remove(0, data.size());
        plotYData.remove(0, data.size());
    }
    if (replotActive) {
        setGraphLod(plot->graph(0), plotXData, plotYData);
        lodShowFullRange();
        plot->yAxis->rescale(true);
        plot->xAxis->rescale(true);
        lodRescaleDone();
        plot->replot();
        scatterReplotDataWithName();
    }
}

void SimPlot::setSecondGraphData(QVector<double> data, QVector<double> keys)
{
    if (plot->graphCount() < 2) return;
    xData2 = keys;
    yData2 = data;
    setGraphLod(plot->graph(1), keys, data);
}

void SimPlot::appendData2(QVector<double> data, QVector<double> keys)
{
    if (plot->graphCount() < 2) return;
    xData2.append(keys);
    yData2.append(data);
    appendGraphLod(plot->graph(1), keys, data);
    lodShowFullRange();
    plot->yAxis->rescale(true);
    plot->xAxis->rescale(true);
    lodRescaleDone();
    plot->replot();
}

void SimPlot::setGraphData(int graphIndex, QVector<double> data, QVector<double> keys)
{
    if (graphIndex >= plot->graphCount()) return;
    setGraphLod(plot->graph(graphIndex), keys, data);
    lodShowFullRange();
    plot->rescaleAxes(true);
    lodRescaleDone();
    plot->replot();
}

// ── Axis / title setters ──────────────────────────────────────────────────

void SimPlot::setYRange(double min, double max) { plot->yAxis->setRange(min, max); plot->replot(); }
void SimPlot::setYLabel(QString label)          { plot->yAxis->setLabel(label);    plot->replot(); }
void SimPlot::setXRange(double min, double max) { plot->xAxis->setRange(min, max); plot->replot(); }
void SimPlot::setXLabel(QString label)          { plot->xAxis->setLabel(label);    plot->replot(); }

void SimPlot::setTitle(QString aTitle)
{
    title->setText(aTitle);
    plot->replot();
}

void SimPlot::setGraphName(int graphIndex, QString name)
{
    if (graphIndex < plot->graphCount())
        plot->graph(graphIndex)->setName(name);
}

// ── Font setters (runtime) ────────────────────────────────────────────────

void SimPlot::setAxisLabelFont(const QFont &font)
{
    plot->xAxis->setTickLabelFont(font);
    plot->yAxis->setTickLabelFont(font);
    plot->replot();
}

void SimPlot::setAxisTitleFont(const QFont &font)
{
    plot->xAxis->setLabelFont(font);
    plot->yAxis->setLabelFont(font);
    plot->replot();
}

void SimPlot::setTitleFont(const QFont &font)
{
    title->setFont(font);
    plot->replot();
}

void SimPlot::setLegendFont(const QFont &font)
{
    plot->legend->setFont(font);
    plot->replot();
}

// ── Graph style ───────────────────────────────────────────────────────────

void SimPlot::addLineGraph(QColor color, QString name)
{
    plot->addGraph();
    int idx = plot->graphCount() - 1;
    QPen pen(color);
    pen.setWidth(PLOT_LINE_WIDTH);
    plot->graph(idx)->setPen(pen);
    if (!name.isEmpty())
        plot->graph(idx)->setName(name);
    plot->legend->setFont(LEGEND_FONT);
}

void SimPlot::addLineGraphWithStyle(QColor color, QString name, Qt::PenStyle style, int width)
{
    plot->addGraph();
    int idx = plot->graphCount() - 1;
    QPen pen(color);
    pen.setStyle(style);
    pen.setWidth(width > 0 ? width : PLOT_LINE_WIDTH);
    plot->graph(idx)->setPen(pen);
    if (!name.isEmpty())
        plot->graph(idx)->setName(name);
    if (plot->legend) {
        plot->legend->setVisible(true);
        plot->legend->setFont(LEGEND_FONT);
    }
}

void SimPlot::setGraphLineStyle(int graphIndex, Qt::PenStyle style, QColor color, const QString &name)
{
    if (graphIndex >= plot->graphCount()) return;
    QPen pen(color);
    pen.setStyle(style);
    pen.setWidth(PLOT_LINE_WIDTH);
    plot->graph(graphIndex)->setPen(pen);
    if (!name.isEmpty())
        plot->graph(graphIndex)->setName(name);
    plot->legend->setFont(LEGEND_FONT);
}

void SimPlot::setGraphLineWidth(int graphIndex, int width)
{
    if (graphIndex >= plot->graphCount()) return;
    QPen pen = plot->graph(graphIndex)->pen();
    pen.setWidth(width);
    plot->graph(graphIndex)->setPen(pen);
}

void SimPlot::setAllGraphsInteractable(bool enable)
{
    plot->legend->setVisible(true);
    for (int i = 0; i < plot->graphCount(); i++)
        plot->graph(i)->setSelectable(QCP::stWhole);

    if (enable) {
        disconnect(plot, &QCustomPlot::legendClick, nullptr, nullptr);
        connect(plot, &QCustomPlot::legendClick, this,
                [=](QCPLegend *, QCPAbstractLegendItem *item, QMouseEvent *) {
                    QCPPlottableLegendItem *pItem =
                        qobject_cast<QCPPlottableLegendItem *>(item);
                    if (pItem) {
                        pItem->plottable()->setVisible(!pItem->plottable()->visible());
                        pItem->setTextColor(pItem->plottable()->visible()
                                                ? QColor(0, 0, 0)
                                                : QColor(180, 180, 180));
                        plot->replot();
                    }
                });
    }
}

// ── Legend ────────────────────────────────────────────────────────────────

void SimPlot::enableLegend(bool enable)
{
    plot->legend->setVisible(enable);
    plot2Enabled = enable;
    plot->replot();
}

// ── Replot ────────────────────────────────────────────────────────────────

void SimPlot::replotAll()
{
    if (!xData.isEmpty())
        setGraphLod(plot->graph(0), xData, yData);
    lodShowFullRange();
    plot->rescaleAxes(true);
    lodRescaleDone();
    plot->replot();
}

void SimPlot::setGraphDataOnly(int graphIndex, QVector<double> data, QVector<double> keys)
{
    if (graphIndex >= plot->graphCount()) return;
    setGraphLod(plot->graph(graphIndex), keys, data);
    // no rescale, no replot
}

void SimPlot::appendGraphDataOnly(int graphIndex, const QVector<double> &data, const QVector<double> &keys)
{
    if (graphIndex >= plot->graphCount()) return;
    appendGraphLod(plot->graph(graphIndex), keys, data, false);
}

void SimPlot::refreshLive()
{
    if (!replotActive) return;
    lodShowFullRange();
    plot->rescaleAxes(true);
    lodRescaleDone();
    plot->replot(QCustomPlot::rpQueuedReplot);
}

void SimPlot::replotOnly()
{
    lodShowFullRange();
    plot->rescaleAxes(true);
    lodRescaleDone();
    plot->replot();
}

void SimPlot::clearAllGraphs()
{
    lodFull.clear();
    while (plot->graphCount() > 0)
        plot->removeGraph(0);

    plot->addGraph();
    QPen defaultPen(QColor(40, 110, 255));
    defaultPen.setWidth(PLOT_LINE_WIDTH);
    plot->graph(0)->setPen(defaultPen);

    xData.clear();  yData.clear();
    xData2.clear(); yData2.clear();
    plot->replot();
}

void SimPlot::clear()
{
    if (plot->graphCount() > 0) {
        lodFull.remove(plot->graph(0));
        plot->graph(0)->data()->clear();
    }
    if (plot->graphCount() > 1)
        lodFull.remove(plot->graph(1));

    if (plot2Enabled && plot->graphCount() > 1) {
        plot->graph(1)->data()->clear();
        for (int i = 0; i < textData.size(); i++)
            plot->removeItem(textData[i]);
        textData.clear();
    }

    xData.clear();    yData.clear();
    xData2.clear();   yData2.clear();
    epDataKey.clear(); epDataName.clear();
    plotXData.clear(); plotYData.clear();

    plot->xAxis->setRange(0, 1000);
    plot->replot();
}

void SimPlot::setReplotActive(bool active)
{
    replotActive = active;
}

// ── Zoom / interaction slots ──────────────────────────────────────────────

void SimPlot::onZoomIn()
{
    plot->setInteraction(QCP::iRangeDrag, true);
    plot->setInteraction(QCP::iRangeZoom, true);
    plot->xAxis->scaleRange(.85, plot->xAxis->range().center());
    plot->yAxis->scaleRange(.85, plot->yAxis->range().center());
    plot->replot();
    setButtonStyle();
}

void SimPlot::onZoomOut()
{
    plot->setInteraction(QCP::iRangeDrag, true);
    plot->setInteraction(QCP::iRangeZoom, true);
    plot->xAxis->scaleRange(1.25, plot->xAxis->range().center());
    plot->yAxis->scaleRange(1.25, plot->yAxis->range().center());
    plot->replot();
    setButtonStyle();
}

void SimPlot::onZoomExpand()
{
    setGraphLod(plot->graph(0), xData, yData);
    plot->setInteraction(QCP::iRangeDrag, false);
    plot->setInteraction(QCP::iRangeZoom, false);
    lodShowFullRange();
    plot->rescaleAxes(true);
    lodRescaleDone();
    plot->setSelectionRectMode(QCP::srmZoom);
    plot->replot();
    setButtonStyle();
}

void SimPlot::onZoomArea()
{
    plot->setInteraction(QCP::iRangeDrag, true);
    plot->setInteraction(QCP::iRangeZoom, true);
    plot->axisRect()->setRangeDrag(Qt::Horizontal | Qt::Vertical);
    plot->axisRect()->setRangeZoom(Qt::Horizontal | Qt::Vertical);
    plot->setSelectionRectMode(QCP::srmZoom);
    plot->replot();
    setButtonStyle();
}

void SimPlot::onMoveGraph()
{
    plot->setInteraction(QCP::iRangeDrag, true);
    plot->setInteraction(QCP::iRangeZoom, false);
    plot->setInteraction(QCP::iSelectPlottables, true);
    plot->setSelectionRectMode(QCP::srmNone);
    plot->replot();
    setButtonStyle();
}

void SimPlot::onTrackGraph()
{
    enableTracking = !enableTracking;
    replotActive   = enableTracking;
    setButtonStyle();
}

void SimPlot::setButtonStyle()
{
    if (enableTracking) {
        trackGraph->setStyleSheet("background-color: rgb(255,197,172);");
        zoomIn->setEnabled(false);
        zoomOut->setEnabled(false);
        moveGraph->setEnabled(false);
        zoomExpand->setEnabled(false);
        zoomArea->setEnabled(false);
    } else {
        trackGraph->setStyleSheet("background-color: rgb(255,255,255);");
        zoomIn->setEnabled(true);
        zoomOut->setEnabled(true);
        moveGraph->setEnabled(true);
        zoomExpand->setEnabled(true);
        zoomArea->setEnabled(true);
    }
}

// ── Save ──────────────────────────────────────────────────────────────────

void SimPlot::onSaveGraph()
{
    QString filePath = QFileDialog::getSaveFileName(
        this,
        "Save Graph",
        QDir::homePath() + "/graph.pdf",
        "PDF Document (*.pdf);;PNG Image (*.png);;JPEG Image (*.jpg)");

    if (filePath.isEmpty()) return;

    // Thicker axes for export
    QPen thickPen(Qt::black, PLOT_AXIS_WIDTH);
    QPen oldXBase = plot->xAxis->basePen();
    QPen oldYBase = plot->yAxis->basePen();
    QPen oldXTick = plot->xAxis->tickPen();
    QPen oldYTick = plot->yAxis->tickPen();

    plot->xAxis->setBasePen(thickPen);
    plot->yAxis->setBasePen(thickPen);
    plot->xAxis->setTickPen(thickPen);
    plot->yAxis->setTickPen(thickPen);
    plot->replot();

    if (filePath.endsWith(".pdf", Qt::CaseInsensitive)) {
        plot->savePdf(filePath, 600, 400, QCP::epNoCosmetic, "OpenEPT", title->text());
    } else if (filePath.endsWith(".jpg", Qt::CaseInsensitive) ||
               filePath.endsWith(".jpeg", Qt::CaseInsensitive)) {
        plot->saveJpg(filePath, 960, 540, 1.0, 90);
    } else {
        if (!filePath.endsWith(".png", Qt::CaseInsensitive))
            filePath += ".png";
        plot->savePng(filePath, 1920, 1080, 1.0, -1);
    }

    // Restore the original pens
    plot->xAxis->setBasePen(oldXBase);
    plot->yAxis->setBasePen(oldYBase);
    plot->xAxis->setTickPen(oldXTick);
    plot->yAxis->setTickPen(oldYTick);
    plot->replot();
}
