#ifndef CALCFFT_H
#define CALCFFT_H

#include "param.h"
#include "Sample.hpp"
#include "SampleComplex.hpp"

class CalcFFT {
public:
    CalcFFT() = default;
    ~CalcFFT() = default;

    /// Апертура в oFunc_p, модуль спектра (после сдвига и нормировки) в oRes_p
    void Calc(const Param& oParam_p, Sample<double>& oFunc_p, Sample<double>& oRes_p);

private:
    void CreateFunction(const Param& oParam_p, Sample<double>& oFunction_p);
    /// Двумерное ДПФ: сдвиг до и после, нормировка на Nx·Ny
    void CalcFourier(SampleComplex& oSample_p);
    void ShiftSample(SampleComplex& oSample_p);
};

#endif
