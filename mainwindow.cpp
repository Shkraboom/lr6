#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "qcustomplot.h"
#include <QButtonGroup>
#include <QMessageBox>
#include <cmath>
#include <vector>

namespace {
constexpr int kSourceStepFunction = 0;
constexpr int kSourceStepSpectr = 1;

double axisCoord1D(int index, int n, bool pixels, double dNu) {
    if (pixels) {
        return static_cast<double>(index);
    }
    return (static_cast<double>(index) - 0.5 * static_cast<double>(n)) * dNu;
}
} // namespace

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow) {
    ui->setupUi(this);

    m_groupShape = new QButtonGroup(this);
    m_groupShape->addButton(ui->radioCircle);
    m_groupShape->addButton(ui->radioSquare);
    m_groupShape->setExclusive(true);

    m_groupAxisUnits = new QButtonGroup(this);
    m_groupAxisUnits->addButton(ui->radioAxisMicrometers);
    m_groupAxisUnits->addButton(ui->radioAxisPixels);
    m_groupAxisUnits->setExclusive(true);

    updateStepFieldsAvailability();
    setupPlots();

    connect(ui->comboSourceParam, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &MainWindow::onSourceParamChanged);
    connect(ui->btnRecalculate, &QPushButton::clicked, this, &MainWindow::onRecalculateClicked);
    connect(ui->btnCalculate, &QPushButton::clicked, this, &MainWindow::onCalculateClicked);
    connect(ui->btnResetAll, &QPushButton::clicked, this, &MainWindow::onResetAllClicked);
    connect(ui->btnRedraw, &QPushButton::clicked, this, &MainWindow::onRedrawClicked);

    syncUiFromParam();
}

MainWindow::~MainWindow() {
    delete ui;
}

void MainWindow::setupPlots() {
    ui->plot2d->axisRect()->setupFullAxesBox(true);
    m_colorMap = new QCPColorMap(ui->plot2d->xAxis, ui->plot2d->yAxis);
    m_colorScale = new QCPColorScale(ui->plot2d);
    ui->plot2d->plotLayout()->addElement(0, 1, m_colorScale);
    m_colorScale->setType(QCPAxis::atRight);
    m_colorMap->setColorScale(m_colorScale);
    m_colorMap->setInterpolate(true);
    m_colorMap->setGradient(QCPColorGradient::gpThermal);

    ui->plot2d->xAxis->setLabel(QStringLiteral("ν_x"));
    ui->plot2d->yAxis->setLabel(QStringLiteral("ν_y"));
    ui->plot2d->setInteractions(QCP::iRangeDrag | QCP::iRangeZoom);

    ui->plotSliceX->addGraph();
    ui->plotSliceY->addGraph();
    ui->plotSliceX->xAxis->setLabel(QStringLiteral("ν_x"));
    ui->plotSliceX->yAxis->setLabel(QStringLiteral("|F|"));
    ui->plotSliceY->xAxis->setLabel(QStringLiteral("ν_y"));
    ui->plotSliceY->yAxis->setLabel(QStringLiteral("|F|"));
    ui->plotSliceX->setInteractions(QCP::iRangeDrag | QCP::iRangeZoom);
    ui->plotSliceY->setInteractions(QCP::iRangeDrag | QCP::iRangeZoom);
}

void MainWindow::updatePlotsFromSpectrum() {
    if (!m_hasSpectrum) {
        return;
    }
    const int n = m_spectrum.GetSizeX();
    const bool pixels = ui->radioAxisPixels->isChecked();
    const double dNu = m_param.stepSpectr();

    const double u0 = axisCoord1D(0, n, pixels, dNu);
    const double u1 = axisCoord1D(n - 1, n, pixels, dNu);
    const double loU = std::min(u0, u1);
    const double hiU = std::max(u0, u1);

    m_colorMap->data()->setSize(n, n);
    m_colorMap->data()->setRange(QCPRange(loU, hiU), QCPRange(loU, hiU));
    for (int j = 0; j < n; ++j) {
        for (int i = 0; i < n; ++i) {
            m_colorMap->data()->setCell(i, j, m_spectrum(i, j));
        }
    }
    m_colorMap->rescaleDataRange(true);

    if (pixels) {
        ui->plot2d->xAxis->setLabel(QStringLiteral("i"));
        ui->plot2d->yAxis->setLabel(QStringLiteral("j"));
    } else {
        ui->plot2d->xAxis->setLabel(QStringLiteral("ν_x, 1/мм"));
        ui->plot2d->yAxis->setLabel(QStringLiteral("ν_y, 1/мм"));
    }

    const int jc = n / 2;
    const int ic = n / 2;

    QVector<double> xSlice(n), ySlice(n), magX(n), magY(n);
    for (int i = 0; i < n; ++i) {
        xSlice[i] = axisCoord1D(i, n, pixels, dNu);
        magX[i] = m_spectrum(i, jc);
    }
    for (int j = 0; j < n; ++j) {
        ySlice[j] = axisCoord1D(j, n, pixels, dNu);
        magY[j] = m_spectrum(ic, j);
    }

    ui->plotSliceX->graph(0)->setData(xSlice, magX);
    ui->plotSliceY->graph(0)->setData(ySlice, magY);

    if (pixels) {
        ui->plotSliceX->xAxis->setLabel(QStringLiteral("i (сечение по j = N/2)"));
        ui->plotSliceY->xAxis->setLabel(QStringLiteral("j (сечение по i = N/2)"));
    } else {
        ui->plotSliceX->xAxis->setLabel(QStringLiteral("ν_x, 1/мм"));
        ui->plotSliceY->xAxis->setLabel(QStringLiteral("ν_y, 1/мм"));
    }

    ui->plot2d->rescaleAxes();
    ui->plotSliceX->rescaleAxes();
    ui->plotSliceY->rescaleAxes();
    ui->plot2d->replot();
    ui->plotSliceX->replot();
    ui->plotSliceY->replot();
}

void MainWindow::updateStepFieldsAvailability() {
    const bool stepFunctionIsSource = (ui->comboSourceParam->currentIndex() == kSourceStepFunction);
    ui->spinStepFunction->setEnabled(stepFunctionIsSource);
    ui->spinStepFunction->setReadOnly(!stepFunctionIsSource);
    ui->spinStepSpectr->setEnabled(!stepFunctionIsSource);
    ui->spinStepSpectr->setReadOnly(stepFunctionIsSource);
}

void MainWindow::onSourceParamChanged(int /*index*/) {
    updateStepFieldsAvailability();
}

void MainWindow::syncParamFromUiBasic() {
    const int n = ui->comboSampleSize->currentText().toInt();
    m_param.setSampleSize(n > 0 ? n : 512);
    m_param.m_dFunctionSize = ui->spinDiameterMm->value();
    m_param.m_bIsCircle = ui->radioCircle->isChecked();
    m_param.setStepFunction(ui->spinStepFunction->value());
    m_param.setStepSpectr(ui->spinStepSpectr->value());
}

void MainWindow::syncUiFromParam() {
    if (m_param.m_bIsCircle) {
        ui->radioCircle->setChecked(true);
    } else {
        ui->radioSquare->setChecked(true);
    }
    ui->spinDiameterMm->setValue(m_param.m_dFunctionSize);
    const int n = m_param.sampleSize();
    const QString nStr = QString::number(n);
    const int idx = ui->comboSampleSize->findText(nStr);
    if (idx >= 0) {
        ui->comboSampleSize->setCurrentIndex(idx);
    }
    ui->spinStepFunction->setValue(m_param.stepFunction());
    ui->spinStepSpectr->setValue(m_param.stepSpectr());
}

void MainWindow::onRecalculateClicked() {
    const int n = ui->comboSampleSize->currentText().toInt();
    if (n <= 0) {
        ui->statusbar->showMessage(tr("Задайте размер выборки N > 0."));
        return;
    }
    const double N = static_cast<double>(n);
    if (ui->comboSourceParam->currentIndex() == kSourceStepFunction) {
        const double dx = ui->spinStepFunction->value();
        if (dx <= 0) {
            ui->statusbar->showMessage(tr("Задайте шаг по функции > 0."));
            return;
        }
        const double dnu = 1.0 / (N * dx);
        ui->spinStepSpectr->setValue(dnu);
        m_param.setStepFunction(dx);
        m_param.setStepSpectr(dnu);
    } else {
        const double dnu = ui->spinStepSpectr->value();
        if (dnu <= 0) {
            ui->statusbar->showMessage(tr("Задайте шаг по спектру > 0."));
            return;
        }
        const double dx = 1.0 / (N * dnu);
        ui->spinStepFunction->setValue(dx);
        m_param.setStepFunction(dx);
        m_param.setStepSpectr(dnu);
    }
    m_param.setSampleSize(n);
    ui->statusbar->showMessage(tr("Шаги пересчитаны (Δx·Δν·N = 1)."));
}

void MainWindow::onCalculateClicked() {
    syncParamFromUiBasic();
    try {
        m_calc.Calc(m_param, m_aperture, m_spectrum);
        m_hasSpectrum = true;
        updatePlotsFromSpectrum();
        ui->statusbar->showMessage(tr("ДПФ вычислено (FFTW, сдвиг и нормировка на N²)."));
    } catch (const std::exception& e) {
        m_hasSpectrum = false;
        QMessageBox::warning(this, tr("Ошибка"), QString::fromStdString(e.what()));
        ui->statusbar->showMessage(tr("Ошибка вычисления."));
    }
}

void MainWindow::onResetAllClicked() {
    m_param.Reset();
    syncUiFromParam();
    ui->comboSourceParam->setCurrentIndex(kSourceStepFunction);
    ui->comboSampleSize->setCurrentText(QStringLiteral("512"));
    ui->spinStepFunction->setValue(0.1);
    ui->spinStepSpectr->setValue(1.0 / (512.0 * 0.1));
    ui->radioAxisMicrometers->setChecked(true);
    updateStepFieldsAvailability();
    m_hasSpectrum = false;
    ui->statusbar->showMessage(tr("Все параметры сброшены."));
}

void MainWindow::onRedrawClicked() {
    syncParamFromUiBasic();
    const bool micrometers = ui->radioAxisMicrometers->isChecked();
    if (m_hasSpectrum) {
        updatePlotsFromSpectrum();
    }
    if (micrometers) {
        ui->statusbar->showMessage(
            tr("Оси спектра: ν в 1/мм (Δν = %1).").arg(m_param.stepSpectr(), 0, 'f', 6));
    } else {
        ui->statusbar->showMessage(tr("Оси спектра: индексы отсчётов 0…N−1."));
    }
}
