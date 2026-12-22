#ifndef RESISTOR_E_SERIES_H
#define RESISTOR_E_SERIES_H

#include <cstddef>
#include <cstdint>
#include <cmath>
#include <limits>
#if defined(__AVR__)
#include <avr/pgmspace.h>
#endif

namespace resistor {

enum class ESeries : std::uint16_t { E6=6, E12=12, E24=24, E48=48, E96=96, E192=192 };

// Exact preferred numbers (IEC 60063); E6/E12 are subsets of E24,
// E48/E96 are subsets of E192. The historical E24 rounding is intentional.
// Source: Vishay document 28372, https://www.vishay.com/docs/28372/e-series.pdf
class ESeriesRange {
public:
    ESeriesRange(ESeries series,double minimum,double maximum)
        : series_(series), first_(0), count_(0), valid_(false) {
        const std::size_t n=perDecade(series);
        if (!n || !std::isfinite(minimum)||!std::isfinite(maximum) ||
            minimum<1e-6 || maximum>1e12 || maximum<minimum) return;
        const std::size_t total=18*n+1; // 1e-6 through 1e12, inclusive
        first_=bound(0,total,minimum,false);
        const std::size_t end=bound(first_,total,maximum,true);
        count_=end-first_;
        valid_=true;
    }

    bool valid() const {return valid_;}
    std::size_t size() const {return count_;}
    double value(std::size_t i) const {
        return i<count_?absoluteValue(first_+i):0.0;
    }
    std::size_t lowerBound(double v) const {return bound(first_,first_+count_,v,false)-first_;}
    std::size_t upperBound(double v) const {return bound(first_,first_+count_,v,true)-first_;}
    double nearest(double target) const {
        if(!count_||std::isnan(target))return std::numeric_limits<double>::quiet_NaN();
        const std::size_t i=lowerBound(target);
        if(i==0)return value(0);
        if(i==count_)return value(count_-1);
        const double a=value(i-1),b=value(i);
        return target-a<=b-target?a:b;
    }

    static std::size_t perDecade(ESeries series) {
        switch(series) {
            case ESeries::E6: return 6;
            case ESeries::E12: return 12;
            case ESeries::E24: return 24;
            case ESeries::E48: return 48;
            case ESeries::E96: return 96;
            case ESeries::E192: return 192;
        }
        return 0;
    }

private:
    static unsigned mantissa(ESeries series,std::size_t index) {
#if defined(__AVR__)
        static const std::uint16_t e24[] PROGMEM = {
#else
        static const std::uint16_t e24[] = {
#endif
            100,110,120,130,150,160,180,200,220,240,270,300,
            330,360,390,430,470,510,560,620,680,750,820,910
        };
#if defined(__AVR__)
        static const std::uint16_t e192[] PROGMEM = {
#else
        static const std::uint16_t e192[] = {
#endif
            100,101,102,104,105,106,107,109,110,111,113,114,
            115,117,118,120,121,123,124,126,127,129,130,132,
            133,135,137,138,140,142,143,145,147,149,150,152,
            154,156,158,160,162,164,165,167,169,172,174,176,
            178,180,182,184,187,189,191,193,196,198,200,203,
            205,208,210,213,215,218,221,223,226,229,232,234,
            237,240,243,246,249,252,255,258,261,264,267,271,
            274,277,280,284,287,291,294,298,301,305,309,312,
            316,320,324,328,332,336,340,344,348,352,357,361,
            365,370,374,379,383,388,392,397,402,407,412,417,
            422,427,432,437,442,448,453,459,464,470,475,481,
            487,493,499,505,511,517,523,530,536,542,549,556,
            562,569,576,583,590,597,604,612,619,626,634,642,
            649,657,665,673,681,690,698,706,715,723,732,741,
            750,759,768,777,787,796,806,816,825,835,845,856,
            866,876,887,898,909,920,931,942,953,965,976,988
        };
        const std::size_t n=perDecade(series);
        const std::uint16_t* p=n<=24? e24+index*(24/n):e192+index*(192/n);
#if defined(__AVR__)
        return pgm_read_word(p);
#else
        return *p;
#endif
    }

    double absoluteValue(std::size_t i) const {
#if defined(__AVR__)
        static const double scales[] PROGMEM = {
#else
        static const double scales[] = {
#endif
            1e8,1e7,1e6,1e5,1e4,1e3,1e2,1e1,1.0,
            1e1,1e2,1e3,1e4,1e5,1e6,1e7,1e8,1e9,1e10
        };
        const std::size_t n=perDecade(series_);
        const unsigned m=mantissa(series_,i%n);
#if defined(__AVR__)
        // avr-libc pgm_read_float is correct for classic AVR double==float.
        // memcpy_P also supports compilers configured for 64-bit double.
        double scale;
        memcpy_P(&scale,scales+i/n,sizeof scale);
#else
        const double scale=scales[i/n];
#endif
        // Explicit endpoints avoid an off-by-one due to decimal roundoff.
        if (i==0) return 1e-6;
        if (i==18*n) return 1e12;
        return i/n<8?m/scale:m*scale;
    }

    std::size_t bound(std::size_t lo,std::size_t hi,double target,bool upper) const {
        while (lo<hi) {
            const std::size_t mid=lo+(hi-lo)/2;
            const double v=absoluteValue(mid);
            if(v<target || (upper && v==target)) lo=mid+1;
            else hi=mid;
        }
        return lo;
    }

    ESeries series_;
    std::size_t first_,count_;
    bool valid_;
};

} // namespace resistor
#endif
