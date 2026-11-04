#pragma once
#include <cmath>
#include <cstdint>
#include <cstdlib>
class ThunderEngine {
public:
    ThunderEngine() {
        fpdL=1; while(fpdL<16386) fpdL=std::rand()*UINT32_MAX;
        fpdR=1; while(fpdR<16386) fpdR=std::rand()*UINT32_MAX;
    }
    void reset(double rate) { *this=ThunderEngine{}; sampleRate=rate; }
    void parameters(float thunder, float output) { A=thunder; B=output; }
    void processReplacing(float**,float**,int);
    void processDoubleReplacing(double**,double**,int);
private:
    friend struct ThunderTestAccess;
    double getSampleRate() const { return sampleRate; }
    double sampleRate=44100;
    double muVary=1, muAttack=0, muNewSpeed=0, muSpeedA=10000, muSpeedB=10000;
    double muCoefficientA=1, muCoefficientB=1, gateL=0, gateR=0;
    double iirSampleAL=0, iirSampleBL=0, iirSampleAR=0, iirSampleBR=0;
    double iirSampleAM=0, iirSampleBM=0, iirSampleCM=0;
    uint32_t fpdL=1, fpdR=1;
    bool flip=false;
    float A=0, B=1;
};
