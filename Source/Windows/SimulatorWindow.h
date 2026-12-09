#ifndef SIMULATORWND_H
#define SIMULATORWND_H

#include <QWidget>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include "Windows/Plot/plot.h"

class SimulatorWnd : public QWidget
{
    Q_OBJECT

public:
    explicit SimulatorWnd(QWidget *parent = nullptr);

private slots:
    void onPlayClicked();   // called when Play is clicked
    void onStopClicked();   // called when Stop is clicked
    void onPauseClicked();  // called when Pause is clicked
    void onLoadClicked();   // called when Load file is clicked

signals:
    void sigPlay();   // tells MainWindow that Play was clicked
    void sigStop();   // tells MainWindow that Stop was clicked
    void sigPause();  // tells MainWindow that Pause was clicked

private:
    // Buttons
    QPushButton *mPlayBtn;
    QPushButton *mStopBtn;
    QPushButton *mPauseBtn;
    QPushButton *mLoadBtn;

    // Plots
    Plot *mCurrentPlot;   // current plot
    Plot *mVoltagePlot;   // voltage plot
};

#endif
