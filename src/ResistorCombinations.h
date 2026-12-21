#ifndef RESISTOR_COMBINATIONS_H
#define RESISTOR_COMBINATIONS_H

#include <cmath>
#include <cstddef>
#include <limits>
#include <cstdint>
#include <cstring>

namespace resistor {

// Existing enum values unchanged; additional four-part canonical shapes.
enum class ComboType : std::uint8_t {
    Single, Series, Parallel, SeriesParallel, ParallelSeries,
    SeriesParallelPair, ParallelSeriesPair,
    SeriesParallelPairs, ParallelSeriesPairs,
    SeriesParallelTriple, ParallelSeriesTriple,
    SeriesParallelSeries, ParallelSeriesParallel
};

inline const char* typeToString(ComboType type) {
    switch (type) {
        case ComboType::Single: return "Single";
        case ComboType::Series: return "Series";
        case ComboType::Parallel: return "Parallel";
        case ComboType::SeriesParallel: return "SeriesParallel";
        case ComboType::ParallelSeries: return "ParallelSeries";
        case ComboType::SeriesParallelPair: return "SeriesParallelPair";
        case ComboType::ParallelSeriesPair: return "ParallelSeriesPair";
        case ComboType::SeriesParallelPairs: return "SeriesParallelPairs";
        case ComboType::ParallelSeriesPairs: return "ParallelSeriesPairs";
        case ComboType::SeriesParallelTriple: return "SeriesParallelTriple";
        case ComboType::ParallelSeriesTriple: return "ParallelSeriesTriple";
        case ComboType::SeriesParallelSeries: return "SeriesParallelSeries";
        case ComboType::ParallelSeriesParallel: return "ParallelSeriesParallel";
    }
    return "?";
}

// Compact prefix expression: low nibble first; 1..4=leaf R1..R4,
// 5=series, 6=parallel, 0=end. Each operator has two children.
// Four leaves require at most seven nibbles.
constexpr std::uint32_t treeCode(unsigned a, unsigned b=0, unsigned c=0,
                                 unsigned d=0, unsigned e=0, unsigned f=0,
                                 unsigned g=0) {
    return std::uint32_t(a) | (std::uint32_t(b)<<4) | (std::uint32_t(c)<<8) |
           (std::uint32_t(d)<<12) | (std::uint32_t(e)<<16) |
           (std::uint32_t(f)<<20) | (std::uint32_t(g)<<24);
}

inline std::uint32_t topologyCode(ComboType t, std::size_t n) {
    if (t == ComboType::Single && n == 1) return treeCode(1);
    if (t == ComboType::Series || t == ComboType::Parallel) {
        const unsigned op = t == ComboType::Series ? 5 : 6;
        if (n == 2) return treeCode(op,1,2);
        if (n == 3) return treeCode(op,op,1,2,3);
        if (n == 4) return treeCode(op,op,op,1,2,3,4);
        return 0;
    }
    if (n == 3) {
        if (t == ComboType::SeriesParallel) return treeCode(5,1,6,2,3);
        if (t == ComboType::ParallelSeries) return treeCode(6,1,5,2,3);
        return 0;
    }
    if (n != 4) return 0;
    switch (t) {
        case ComboType::SeriesParallelPair:  return treeCode(5,5,1,2,6,3,4);
        case ComboType::ParallelSeriesPair:  return treeCode(6,6,1,2,5,3,4);
        case ComboType::SeriesParallelPairs: return treeCode(5,6,1,2,6,3,4);
        case ComboType::ParallelSeriesPairs: return treeCode(6,5,1,2,5,3,4);
        case ComboType::SeriesParallelTriple:return treeCode(5,1,6,6,2,3,4);
        case ComboType::ParallelSeriesTriple:return treeCode(6,1,5,5,2,3,4);
        case ComboType::SeriesParallelSeries:return treeCode(5,1,6,2,5,3,4);
        case ComboType::ParallelSeriesParallel:return treeCode(6,1,5,2,6,3,4);
        default: return 0;
    }
}

inline const char* formulaToString(ComboType t, std::size_t n) {
    switch (t) {
        case ComboType::Single: return "R1";
        case ComboType::Series: return n==2 ? "R1+R2" : n==3 ? "R1+R2+R3" : "R1+R2+R3+R4";
        case ComboType::Parallel: return n==2 ? "R1||R2" : n==3 ? "R1||R2||R3" : "R1||R2||R3||R4";
        case ComboType::SeriesParallel: return "R1+(R2||R3)";
        case ComboType::ParallelSeries: return "R1||(R2+R3)";
        case ComboType::SeriesParallelPair: return "R1+R2+(R3||R4)";
        case ComboType::ParallelSeriesPair: return "R1||R2||(R3+R4)";
        case ComboType::SeriesParallelPairs: return "(R1||R2)+(R3||R4)";
        case ComboType::ParallelSeriesPairs: return "(R1+R2)||(R3+R4)";
        case ComboType::SeriesParallelTriple: return "R1+(R2||R3||R4)";
        case ComboType::ParallelSeriesTriple: return "R1||(R2+R3+R4)";
        case ComboType::SeriesParallelSeries: return "R1+(R2||(R3+R4))";
        case ComboType::ParallelSeriesParallel: return "R1||(R2+(R3||R4))";
    }
    return "?";
}

struct Resistor {
    // Named sentinel; all other quantities are literal available stock.
    enum : std::size_t { Unlimited = (std::numeric_limits<std::size_t>::max)() };
    double value;       // ohm
    double tolPercent;  // percent, e.g. 0.1 = 0.1%
    double tempcoPPM;   // signed ppm/K, e.g. 15 = 15 ppm/K
    double powerW;      // usable continuous dissipation; NaN = unspecified
    std::size_t quantity; // 0 = unavailable; Unlimited = no stock limit

    constexpr Resistor(double value_=0.0, double tolPercent_=0.0,
                       double tempcoPPM_=0.0,
                       double powerW_=std::numeric_limits<double>::quiet_NaN(),
                       std::size_t quantity_=Unlimited)
        : value(value_), tolPercent(tolPercent_), tempcoPPM(tempcoPPM_),
          powerW(powerW_), quantity(quantity_) {}
};

struct Combo {
    ComboType type = ComboType::Single;
    std::size_t count = 0;
    Resistor r1, r2, r3, r4;
    std::uint32_t topology = 0; // prefix expression, see topologyCode()
    double result = 0.0;
    double tolPercent = 0.0;
    double tempcoPPM = 0.0;
    double maxPowerW = std::numeric_limits<double>::quiet_NaN();
    double maxCurrentA = std::numeric_limits<double>::quiet_NaN();
    double maxVoltageV = std::numeric_limits<double>::quiet_NaN();

    bool hasPowerRating() const { return std::isfinite(maxPowerW); }
    bool operator<(const Combo& other) const { return result < other.result; }
};

struct SearchOptions {
    double targetResistance = 0.0;
    double minPowerW = 0.0; // zero disables power filtering
    std::size_t maxResistors = 3; // backwards-compatible default
    bool allowRepeated = true;
    double rMin = 0.0;
    double rMax = std::numeric_limits<double>::infinity();
};

enum class Status : std::uint8_t {
    Ok, InvalidCatalogue, InvalidOptions, BufferTooSmall, NumericError, CountOverflow
};

inline const char* statusToString(Status s) {
    switch (s) {
        case Status::Ok: return "Ok";
        case Status::InvalidCatalogue: return "InvalidCatalogue";
        case Status::InvalidOptions: return "InvalidOptions";
        case Status::BufferTooSmall: return "BufferTooSmall";
        case Status::NumericError: return "NumericError";
        case Status::CountOverflow: return "CountOverflow";
    }
    return "?";
}

struct ScanResult {
    Status status;
    std::size_t count; // matching count, or delivered count for findClosest
    explicit operator bool() const { return status == Status::Ok; }
};

class ResistorCombinations {
public:
    ResistorCombinations(const Resistor* resistors, std::size_t count)
        : resistors_(resistors), count_(count) {}
    template<std::size_t N>
    explicit ResistorCombinations(const Resistor (&resistors)[N])
        : resistors_(resistors), count_(N) {}

    // No full result buffer for streaming mode.
    template<class Callback>
    ScanResult forEach(Callback&& callback, double rMin=0.0,
                       double rMax=std::numeric_limits<double>::infinity(),
                       std::size_t maxResistors=3, bool allowRepeated=true,
                       double minPowerW=0.0) const {
        auto sink = [&](const std::size_t*, const Combo& c) { callback(c); };
        return scan(sink, rMin, rMax, maxResistors, allowRepeated, minPowerW);
    }

    // Four 14-bit catalogue indices + 4 bits type + 2 bits count-1.
    // Maintains the old 16-byte key size on normal ESP32/desktop ABIs.
    struct SortEntry {
        double resistance;
        std::uint64_t packed;
        std::size_t index(std::size_t i) const {
            return i < 4 ? std::size_t((packed >> (14*i)) & 0x3FFFu) : 0;
        }
        ComboType type() const { return static_cast<ComboType>((packed >> 56) & 0xFu); }
        std::size_t count() const { return std::size_t((packed >> 60) & 3u) + 1; }
    };

    template<class Callback>
    ScanResult forEachSorted(SortEntry* workspace, std::size_t capacity,
                             Callback&& callback, double rMin=0.0,
                             double rMax=std::numeric_limits<double>::infinity(),
                             std::size_t maxResistors=3, bool allowRepeated=true,
                             double minPowerW=0.0) const {
        if (!workspace && capacity != 0) return {Status::InvalidOptions,0};
        if (count_ > 16384UL) return {Status::InvalidCatalogue,0};
        std::size_t used = 0;
        auto sink = [&](const std::size_t* indices, const Combo& c) {
            if (used == capacity) return;
            const SortEntry entry = makeEntry(indices,c);
            std::size_t lo=0, hi=used;
            while (lo<hi) {
                const std::size_t mid=lo+(hi-lo)/2;
                if (entry.resistance < workspace[mid].resistance) hi=mid;
                else lo=mid+1;
            }
            if (lo<used)
                std::memmove(workspace+lo+1,workspace+lo,(used-lo)*sizeof(SortEntry));
            workspace[lo]=entry;
            ++used;
        };
        const ScanResult result=scan(sink,rMin,rMax,maxResistors,allowRepeated,minPowerW);
        if (!result) return result;
        if (result.count>capacity) return {Status::BufferTooSmall,result.count};
        for (std::size_t i=0;i<used;++i) {
            Combo c;
            if (!makeCombo(workspace[i],c)) return {Status::NumericError,i};
            callback(c);
        }
        return result;
    }

    template<std::size_t N, class Callback>
    ScanResult forEachSorted(SortEntry (&workspace)[N], Callback&& callback,
                             double rMin=0.0,
                             double rMax=std::numeric_limits<double>::infinity(),
                             std::size_t maxResistors=3,bool allowRepeated=true,
                             double minPowerW=0.0) const {
        return forEachSorted(workspace,N,callback,rMin,rMax,maxResistors,allowRepeated,minPowerW);
    }

    // Backwards-compatible positional nearest-value API.
    template<std::size_t N=10,class Callback>
    ScanResult findClosest(double target,Callback&& callback,
                           std::size_t maxResistors=3,bool allowRepeated=true) const {
        SearchOptions options;
        options.targetResistance=target;
        options.maxResistors=maxResistors;
        options.allowRepeated=allowRepeated;
        return findClosest<N>(options,callback);
    }

    // Bounded top-N search. Exact nominal error ties prefer fewer parts.
    template<std::size_t N=10,class Callback>
    ScanResult findClosest(const SearchOptions& options,Callback&& callback) const {
        static_assert(N>0,"findClosest requires at least one result");
        if (!std::isfinite(options.targetResistance) || options.targetResistance<=0.0)
            return {Status::InvalidOptions,0};
        if (count_>16384UL) return {Status::InvalidCatalogue,0};
        const double target=options.targetResistance;
        SortEntry best[N];
        std::size_t used=0;
        auto sink=[&](const std::size_t* indices,const Combo& c) {
            const double error=std::fabs(c.result-target);
            std::size_t lo=0,hi=used;
            while(lo<hi) {
                const std::size_t mid=lo+(hi-lo)/2;
                const double other=std::fabs(best[mid].resistance-target);
                if(error<other || (error==other && c.count<best[mid].count())) hi=mid;
                else lo=mid+1;
            }
            if(lo==N) return;
            const std::size_t end=used<N ? used : N-1;
            if(lo<end) std::memmove(best+lo+1,best+lo,(end-lo)*sizeof(SortEntry));
            best[lo]=makeEntry(indices,c);
            if(used<N) ++used;
        };
        const ScanResult result=scan(sink,options.rMin,options.rMax,options.maxResistors,
                                     options.allowRepeated,options.minPowerW);
        if(!result) return {result.status,0};
        for(std::size_t i=0;i<used;++i) {
            Combo c;
            if(!makeCombo(best[i],c)) return {Status::NumericError,i};
            callback(c);
        }
        return {Status::Ok,used};
    }

private:
    struct Equivalent {
        double resistance;
        double rss; // percent
        double tcr; // ppm/K
        double power;
    };
    static double unknown() { return std::numeric_limits<double>::quiet_NaN(); }
    static Equivalent invalidEquivalent() { return {unknown(),0,0,unknown()}; }
    static Equivalent leaf(const Resistor& r) { return {r.value,r.tolPercent,r.tempcoPPM,r.powerW}; }
    static bool valid(const Equivalent& e) {
        return std::isfinite(e.resistance) && e.resistance>0 &&
               std::isfinite(e.rss) && std::isfinite(e.tcr) &&
               (std::isnan(e.power) || (std::isfinite(e.power) && e.power>=0));
    }
    static double scaledLimit(double power,double fraction) {
        if(power==0) return 0;
        if(fraction==0) return std::numeric_limits<double>::infinity();
        return power/fraction;
    }
    static Equivalent combine(const Equivalent& a,const Equivalent& b,bool series) {
        if(!valid(a)||!valid(b)) return invalidEquivalent();
        const double scale=a.resistance>b.resistance?a.resistance:b.resistance;
        const double x=a.resistance/scale,y=b.resistance/scale;
        const double wa=(series?x:y)/(x+y),wb=(series?y:x)/(x+y);
        const double small=a.resistance<b.resistance?a.resistance:b.resistance;
        const double r=series?a.resistance+b.resistance:small/(1+(x<y?x:y));
        if(!std::isfinite(r)||r<=0) return invalidEquivalent();
        double power=unknown();
        if(!std::isnan(a.power)&&!std::isnan(b.power)) {
            const double pa=scaledLimit(a.power,wa),pb=scaledLimit(b.power,wb);
            power=pa<pb?pa:pb;
        }
        return {r,std::hypot(wa*a.rss,wb*b.rss),wa*a.tcr+wb*b.tcr,power};
    }

    // Generic binary expression evaluator, independent of topology type.
    // Recursion depth is bounded by the maximum of four leaves.
    static Equivalent evaluateNode(std::uint32_t& tree,const Resistor* const* parts) {
        const unsigned token=tree&0xFu;
        tree>>=4;
        if(token>=1 && token<=4) return leaf(*parts[token-1]);
        if(token!=5 && token!=6) return invalidEquivalent();
        const Equivalent a=evaluateNode(tree,parts);
        const Equivalent b=evaluateNode(tree,parts);
        return combine(a,b,token==5);
    }

    bool makeCombo(ComboType type,std::size_t count,const std::size_t* index,Combo& c) const {
        c.type=type;c.count=count;
        c.r1=resistors_[index[0]];
        c.r2=count>=2?resistors_[index[1]]:Resistor();
        c.r3=count>=3?resistors_[index[2]]:Resistor();
        c.r4=count>=4?resistors_[index[3]]:Resistor();
        c.topology=topologyCode(type,count);
        const Resistor* parts[]={&c.r1,&c.r2,&c.r3,&c.r4};
        std::uint32_t tree=c.topology;
        const Equivalent e=evaluateNode(tree,parts);
        if(tree!=0 || !valid(e)) return false;
        c.result=e.resistance;c.tolPercent=e.rss;c.tempcoPPM=e.tcr;
        c.maxPowerW=e.power;
        if(std::isfinite(e.power)) {
            // Factor square roots to avoid unnecessary product overflow.
            const double sp=std::sqrt(e.power),sr=std::sqrt(e.resistance);
            c.maxCurrentA=sp/sr;
            c.maxVoltageV=sp*sr;
            if(!std::isfinite(c.maxCurrentA)||!std::isfinite(c.maxVoltageV)) return false;
        } else {
            c.maxCurrentA=unknown(); c.maxVoltageV=unknown();
        }
        return true;
    }
    bool makeCombo(const SortEntry& e,Combo& c) const {
        const std::size_t index[]={e.index(0),e.index(1),e.index(2),e.index(3)};
        return makeCombo(e.type(),e.count(),index,c);
    }
    static SortEntry makeEntry(const std::size_t* indices,const Combo& c) {
        std::uint64_t code=0;
        for(std::size_t i=0;i<c.count;++i)
            code|=std::uint64_t(indices[i])<<(14*i);
        code|=std::uint64_t(c.type)<<56;
        code|=std::uint64_t(c.count-1)<<60;
        return {c.result,code};
    }

    Status validate(double rMin,double rMax,std::size_t maxParts,double minPower) const {
        if(!std::isfinite(rMin)||std::isnan(rMax)||rMin<0||rMax<rMin||
           maxParts<1||maxParts>4||!std::isfinite(minPower)||minPower<0)
            return Status::InvalidOptions;
        if(!resistors_&&count_!=0) return Status::InvalidCatalogue;
        for(std::size_t i=0;i<count_;++i) {
            const Resistor& r=resistors_[i];
            if(!std::isfinite(r.value)||r.value<=0||!std::isfinite(r.tolPercent)||
               r.tolPercent<0||r.tolPercent>=100||!std::isfinite(r.tempcoPPM)||
               (!std::isnan(r.powerW)&&(!std::isfinite(r.powerW)||r.powerW<0)))
                return Status::InvalidCatalogue;
        }
        return Status::Ok;
    }

    // Unique lexicographic permutations of a four-element multiset.
    static bool nextPermutation(std::size_t* a) {
        int i=2;
        while(i>=0 && a[i]>=a[i+1]) --i;
        if(i<0) return false;
        int j=3;
        while(a[j]<=a[i]) --j;
        const std::size_t tmp=a[i];a[i]=a[j];a[j]=tmp;
        for(int l=i+1,r=3;l<r;++l,--r) {
            const std::size_t v=a[l];a[l]=a[r];a[r]=v;
        }
        return true;
    }

    template<class Emit>
    static bool emitFour(Emit& emit,std::size_t i,std::size_t j,std::size_t k,std::size_t l) {
        if(!emit(ComboType::Series,4,i,j,k,l)||!emit(ComboType::Parallel,4,i,j,k,l))
            return false;
        std::size_t p[]={i,j,k,l};
        do {
            const std::size_t a=p[0],b=p[1],c=p[2],d=p[3];
            if(a<=b && c<=d) {
                // Two interchangeable singles and an interchangeable inner pair.
                if(!emit(ComboType::SeriesParallelPair,4,a,b,c,d)||
                   !emit(ComboType::ParallelSeriesPair,4,a,b,c,d)) return false;
                // Two interchangeable pairs, each unordered internally.
                if(a<c || (a==c && b<=d)) {
                    if(!emit(ComboType::SeriesParallelPairs,4,a,b,c,d)||
                       !emit(ComboType::ParallelSeriesPairs,4,a,b,c,d)) return false;
                }
            }
            if(b<=c && c<=d) {
                // Outer singleton and unordered inner triple.
                if(!emit(ComboType::SeriesParallelTriple,4,a,b,c,d)||
                   !emit(ComboType::ParallelSeriesTriple,4,a,b,c,d)) return false;
            }
            if(c<=d) {
                // Two distinguished singleton positions and unordered inner pair.
                if(!emit(ComboType::SeriesParallelSeries,4,a,b,c,d)||
                   !emit(ComboType::ParallelSeriesParallel,4,a,b,c,d)) return false;
            }
        } while(nextPermutation(p));
        return true;
    }

    template<class Sink>
    ScanResult scan(Sink& sink,double rMin,double rMax,std::size_t maxParts,
                    bool allowRepeated,double minPower) const {
        const Status initial=validate(rMin,rMax,maxParts,minPower);
        if(initial!=Status::Ok) return {initial,0};
        ScanResult result={Status::Ok,0};
        auto emit=[&](ComboType type,std::size_t count,std::size_t i,
                      std::size_t j,std::size_t k,std::size_t l)->bool {
            const std::size_t index[]={i,j,k,l};
            Combo c;
            if(!makeCombo(type,count,index,c)) {result.status=Status::NumericError;return false;}
            if(c.result>=rMin && c.result<=rMax &&
               (minPower==0 || (c.hasPowerRating() && c.maxPowerW>=minPower))) {
                if(result.count==(std::numeric_limits<std::size_t>::max)()) {
                    result.status=Status::CountOverflow;return false;
                }
                sink(index,c);++result.count;
            }
            return true;
        };
        const auto mixed=[&](std::size_t i,std::size_t j,std::size_t k) {
            return emit(ComboType::SeriesParallel,3,i,j,k,0)&&
                   emit(ComboType::ParallelSeries,3,i,j,k,0);
        };
        const std::size_t step=allowRepeated?0:1;
        for(std::size_t i=0;i<count_;++i) {
            if(resistors_[i].quantity==0) continue;
            if(!emit(ComboType::Single,1,i,0,0,0)) return result;
            if(maxParts<2) continue;
            for(std::size_t j=i+step;j<count_;++j) {
                const std::size_t needJ=1+std::size_t(j==i);
                if(resistors_[j].quantity<needJ) continue;
                if(!emit(ComboType::Series,2,i,j,0,0)||!emit(ComboType::Parallel,2,i,j,0,0)) return result;
                if(maxParts<3) continue;
                for(std::size_t k=j+step;k<count_;++k) {
                    const std::size_t needK=1+std::size_t(k==i)+std::size_t(k==j);
                    if(resistors_[k].quantity<needK) continue;
                    if(!emit(ComboType::Series,3,i,j,k,0)||!emit(ComboType::Parallel,3,i,j,k,0)||
                       !mixed(i,j,k)) return result;
                    if(j!=i&&!mixed(j,i,k)) return result;
                    if(k!=j&&!mixed(k,i,j)) return result;
                    if(maxParts<4) continue;
                    for(std::size_t l=k+step;l<count_;++l) {
                        const std::size_t needL=1+std::size_t(l==i)+
                            std::size_t(l==j)+std::size_t(l==k);
                        if(resistors_[l].quantity<needL) continue;
                        if(!emitFour(emit,i,j,k,l)) return result;
                    }
                }
            }
        }
        return result;
    }

    const Resistor* resistors_;
    std::size_t count_;
};

} // namespace resistor
#endif
