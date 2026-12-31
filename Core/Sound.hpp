#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace pointly {
// Short mono sound effects, prepared once by each host. Off is represented
// by an empty buffer. All amplitudes are relative to the current system volume.
inline std::vector<unsigned char> sound(int effect, double volume) {
    if (effect < 0 || effect > 12 || volume <= 0) return {};
    constexpr int rate = 44100;
    constexpr double tau = 6.283185307179586;
    // The wand has a dedicated, pre-mastered recording. Do not peak-normalize
    // this sample or layer the synthesized impact or noise generators on it.
    static constexpr int16_t magic[] = {
#include "MagicSamples.hpp"
    };
    constexpr double duration[]{.12,.075,.36,.15,.17,.18,.24,.218,.27,.24,.19,.27};
    const int count = effect==12 ? int(sizeof magic / sizeof *magic) : int(duration[effect] * rate);
    std::vector<unsigned char> wav;
    wav.reserve(44 + count * 2);
    auto bytes = [&](uint32_t v,int n=4) {
        for(int i=0;i<n;++i) wav.push_back((v >> (8*i)) & 255);
    };
    auto tag = [&](const char *s){for(int i=0;i<4;i++) wav.push_back(s[i]);};
    tag("RIFF"); bytes(36 + count*2); tag("WAVE"); tag("fmt "); bytes(16);
    bytes(1,2); bytes(1,2); bytes(rate); bytes(rate*2);
    bytes(2,2); bytes(16,2); tag("data"); bytes(count*2);

    if(effect==12) {
        const double gain=std::min(1.,volume);
        for(int i=0;i<count;++i) bytes(uint16_t(int(gain*magic[i])),2);
        return wav;
    }

    uint32_t rng = 1239873;
    double low = 0, mid = 0, high = 0, phase = 0, peak = .001;
    std::vector<double> samples(count);
    for (int i=0;i<count;++i) {
        double t=double(i)/rate, u=double(i)/count;
        rng = 1664525u*rng+1013904223u;
        double noise=(rng>>8)/8388608.0-1;
        low += .045*(noise-low);
        mid += .19*(noise-mid);
        high += .66*(noise-high);
        auto tone=[&](double hz,double decay){ return std::sin(tau*hz*t)*std::exp(-decay*t); };
        double a=0;
        switch(effect) {
            case 0: a=tone(352,62)+.4*tone(613,90)+.7*mid*exp(-100*t); break;
            case 1: a=(high-mid)*exp(-150*t)+.4*tone(1850,165); break;
            case 2: a=tone(1342,16)+.45*tone(2114,25)+.24*tone(3033,36); break;
            case 3: a=std::sin(tau*(760*t-3000*t*t))*exp(-42*t)+.2*tone(414,46); break;
            case 4: a=(high-low)*exp(-39*t)+.25*tone(252,35)+.13*tone(641,38); break;
            case 5: a=std::sin(tau*(88*t+1.45*(1-exp(-129*t))))*exp(-35*t)
                        +1.6*mid*exp(-55*t)+.4*(high-mid)*exp(-250*t); break;
            case 6: case 9: {
                double f=effect==6?u:1-u, p=8*f+2*f*f, v=p-std::floor(p);
                a=(.7*std::sin(tau*34*v)+high)*exp(-12*v)*sin(3.14159*u); break;
            }
            case 7: case 10: {
                double f=effect==7?u:1-u, w=(f-.51)/.29;
                phase+=tau*(95+117*(1-f))/rate;
                a=exp(-w*w)*(2.8*low+.46*(mid-low)+.36*sin(phase))
                    + .28*tone(145,34);
                break;
            }
            default: {
                double f=effect==8?u:1-u;
                phase+=tau*(554+749*f*f)/rate;
                a=sin(phase)*std::pow(sin(3.14159*u),2)+.2*mid*sin(3.14159*u);
            }
        }
        double fade=std::min({1.,i/20.,(count-1-i)/285.});
        samples[i]=a*fade;
        peak=std::max(peak,std::abs(samples[i]));
    }
    for(double v:samples) bytes(uint16_t(int(29500*std::min(volume,1.)*v/peak)),2);
    return wav;
}
}
