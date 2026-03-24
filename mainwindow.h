#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include "param.h"
#include "calcfft.h"

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class QButtonGroup;
class QCPColorMap;
class QCPColorScale;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

private slots:
    void onSourceParamChanged(int index);
    void onRecalculateClicked();
    void onCalculateClicked();
    void onResetAllClicked();
    void onRedrawClicked();
    void syncUiFromParam();
    void syncParamFromUiBasic();

private:
    void updateStepFieldsAvailability();
    void setupPlots();
    void updatePlotsFromSpectrum();

    Ui::MainWindow* ui;
    Param m_param;
    CalcFFT m_calc;
    QButtonGroup* m_groupShape = nullptr;
    QButtonGroup* m_groupAxisUnits = nullptr;

    Sample<double> m_aperture;
    Sample<double> m_spectrum;
    bool m_hasSpectrum = false;

    QCPColorMap* m_colorMap = nullptr;
    QCPColorScale* m_colorScale = nullptr;
};

#endif
