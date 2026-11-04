#include "ThunderEngine.h"
#include <iostream>
int main() {
    ThunderEngine e;
    double l[512],r[512]; double* data[]={l,r};
    // Original amount zero is unity; output is an original linear gain.
    for(float gain:{0.f,.25f,1.f}) {
        e.reset(48000); e.parameters(0,gain);
        for(int i=0;i<512;++i) { l[i]=.2; r[i]=-.1; }
        e.processDoubleReplacing(data,data,512);
        for(int i=0;i<512;++i)
            if(std::abs(l[i]-.2*gain)>1.e-12 || std::abs(r[i]+.1*gain)>1.e-12) return 1;
    }
    std::cout<<"Original neutral and linear output behavior passed\n";
}
