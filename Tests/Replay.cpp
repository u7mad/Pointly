// From Pointly/: c++ -std=c++17 Tests/Replay.cpp -o replay && ./replay
// An optional first argument overrides the location of the CSV fixture.
#include "../Core/Pointer.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <string>
#include <vector>

namespace {
bool replay(const std::string &path) {
    // Clip 2 recorded a 1796×1169 pt display at 2×. Four continuous runs
    // keep the original timestamps, including uneven frame pacing. Fit the
    // white glove's principal axis and use the stationary stick as a 0.49°
    // calibration. Infer its tip from the centroid, 52.2 pt along the glove.
    std::ifstream input(path);
    std::string line;
    std::getline(input,line);
    if (!line.empty() && line.back()=='\r') line.pop_back();
    if (line!="segment,time_s,x_pt,y_pt,angle_deg") {
        std::fprintf(stderr,"Cannot read motion reference: %s\n",path.c_str());
        return false;
    }
    pointly::Motion m;
    int segment=0;
    double start=0, prev=-1, sum=0, weight=0;
    std::vector<double> errors;
    while (std::getline(input,line)) {
        int id;
        double t,x,y,expected;
        if (std::sscanf(line.c_str(),"%d,%lf,%lf,%lf,%lf",&id,&t,&x,&y,&expected)!=5 ||
            !(t>prev) || id<1 || id<segment || id>segment+1) return false;
        if (id!=segment) {
            segment=id;
            start=t;
            m=pointly::Motion{};
            m.show(true,t);
        }
        m.step(t,x,y,1796,1169,false);
        const double error=std::abs(m.angle*57.29577951308232-expected);
        if (!std::isfinite(error)) return false;
        // The grip location before the segment is unknown. Let that initial
        // condition decay for 250 ms, then weight each sample by its duration.
        if (t-start>=.25) {
            sum+=(t-prev)*error;
            weight+=t-prev;
            errors.push_back(error);
        }
        prev=t;
    }
    if (segment!=4 || errors.size()<250 || weight<=0) return false;
    std::sort(errors.begin(),errors.end());
    const double mean=sum/weight, p95=errors[errors.size()*95/100];
    std::printf("Clip 2: %zu samples, time-weighted mean %.3f deg, p95 %.3f deg\n",
                errors.size(),mean,p95);
    return mean<.65 && p95<1.75;
}

bool visibility() {
    // Clip 3, stationary cursor. Infer opacity from blue-channel differences
    // on the white glove vs the uncovered wood. Estimate entrance displacement
    // from its centroid. The stationary centroid is 26.7,52.15 pt from
    // the tip. With a 2.5% size change, project its measured offset onto
    // (12−.025×26.7, 8−.025×52.15) pt to get the residual fraction.
    // The exact input event falls between video frames.
    struct Sample { double t,alpha,residual; };
    const Sample reveal[]={
        {.027,.534,.669}, {.044,.765,.519}, {.061,.923,.383}, {.077,.994,.268},
        {.094,.994,.184}, {.111,.994,.097}, {.127,.994,.044}, {.152,.994,.006},
        {.170,.994,0}, {.190,.994,-.038}, {.320,1,0}
    };
    const Sample hide[]={
        {.004,.926,0}, {.0207,.610,0}, {.0373,.360,0}, {.054,.159,0},
        {.0707,.045,0}, {.105,0,0}
    };
    pointly::Motion m;
    double alphaError=0,offsetError=0;
    auto check=[&](double start,const Sample &s) {
        m.step(start+s.t,600,400,1796,1169,false);
        if(!std::isfinite(m.alpha) || !std::isfinite(m.enter) || m.alpha<0 || m.alpha>1) return false;
        alphaError=std::max(alphaError,std::abs(m.alpha-s.alpha));
        offsetError=std::max(offsetError,std::abs(m.enter-s.residual));
        return true;
    };
    m.show(true,0);
    for(auto s:reveal) if (!check(0,s)) return false;
    m.show(false,1);
    for(auto s:hide) if (!check(1,s)) return false;
    std::printf("Clip 3: max opacity error %.3f, max normalized entrance error %.3f\n",
                alphaError,offsetError);
    return alphaError<.06 && offsetError<.08 && m.alpha==0;
}
}

int main(int argc,char **argv) {
    std::string file=__FILE__;
    auto folder=file.substr(0,file.find_last_of("/\\")+1);
    bool movement=replay(argc>1?argv[1]:folder+"reference.csv");
    bool transitions=visibility();
    return movement && transitions ? 0 : 1;
}
