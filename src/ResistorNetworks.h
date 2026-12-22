#ifndef RESISTOR_NETWORKS_H
#define RESISTOR_NETWORKS_H

#include "VoltageDivider.h"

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

class ResistorNetworks {
public:
    ResistorNetworks(const Resistor* resistors, std::size_t count)
        : resistors_(resistors), count_(count) {}
    template<std::size_t N>
    explicit ResistorNetworks(const Resistor (&resistors)[N])
        : resistors_(resistors), count_(N) {}

    // No full result buffer for streaming mode.
    template<class Callback>
    ScanResult forEach(Callback&& callback, double rMin=0.0,
                       double rMax=std::numeric_limits<double>::infinity(),
                       std::size_t maxResistors=3, bool allowRepeated=true,
                       double minPowerW=0.0) const {
        auto sink = [&](const std::size_t* indices, ComboType type,
                        std::size_t count, double) -> CandidateResult {
            const CandidateResult eligible=checkPower(indices,type,count,minPowerW);
            if (eligible!=CandidateResult::Accept) return eligible;
            Combo c;
            if (!makeCombo(type,count,indices,c)) return CandidateResult::NumericError;
            callback(c);
            return CandidateResult::Accept;
        };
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
        auto sink = [&](const std::size_t* indices, ComboType type,
                        std::size_t count, double resistance) -> CandidateResult {
            const CandidateResult eligible=checkPower(indices,type,count,minPowerW);
            if (eligible!=CandidateResult::Accept) return eligible;
            // Keep counting after the workspace fills, without insertion sorting.
            if (used<capacity) workspace[used++]=makeEntry(indices,type,count,resistance);
            return CandidateResult::Accept;
        };
        const ScanResult result=scan(sink,rMin,rMax,maxResistors,allowRepeated,minPowerW);
        if (!result) return result;
        if (result.count>capacity) return {Status::BufferTooSmall,result.count};
        sortEntries(workspace,used);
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
        auto sink=[&](const std::size_t* indices, ComboType type,
                      std::size_t count, double resistance) -> CandidateResult {
            const double error=std::fabs(resistance-target);
            // Fast path: reject noncompetitive candidates before binary search
            // and before doing any power/uncertainty/temperature calculations.
            if (used==N) {
                const double worst=std::fabs(best[N-1].resistance-target);
                if (error>worst || (error==worst && count>=best[N-1].count()))
                    return CandidateResult::Skip;
            }
            const CandidateResult eligible=checkPower(indices,type,count,options.minPowerW);
            if (eligible!=CandidateResult::Accept) return eligible;
            std::size_t lo=0,hi=used;
            while(lo<hi) {
                const std::size_t mid=lo+(hi-lo)/2;
                const double other=std::fabs(best[mid].resistance-target);
                if(error<other || (error==other && count<best[mid].count())) hi=mid;
                else lo=mid+1;
            }
            if(lo==N) return CandidateResult::Skip;
            const std::size_t end=used<N ? used : N-1;
            if(lo<end) std::memmove(best+lo+1,best+lo,(end-lo)*sizeof(SortEntry));
            best[lo]=makeEntry(indices,type,count,resistance);
            if(used<N) ++used;
            return CandidateResult::Accept;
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
    enum class CandidateResult : std::uint8_t { Skip, Accept, NumericError };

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
    static SortEntry makeEntry(const std::size_t* indices,ComboType type,
                               std::size_t count,double resistance) {
        std::uint64_t code=0;
        for(std::size_t i=0;i<count;++i)
            code|=std::uint64_t(indices[i])<<(14*i);
        code|=std::uint64_t(type)<<56;
        code|=std::uint64_t(count-1)<<60;
        return {resistance,code};
    }

    // Nominal-only arithmetic. Same association and parallel formula as the
    // full evaluator; no divisions for series branches. Check parallel inputs
    // so a series overflow inside a parallel branch cannot be masked.
    static double parallelNominal(double a,double b) {
        if (!std::isfinite(a)||!std::isfinite(b)||a<=0||b<=0) return unknown();
        const double small=a<b?a:b,large=a<b?b:a;
        const double r=small/(1+small/large);
        return r>0?r:unknown();
    }
    double nominal(ComboType type,std::size_t count,const std::size_t* index) const {
        const double a=resistors_[index[0]].value;
        if (count==1) return a;
        const double b=resistors_[index[1]].value;
        const double c=count>=3?resistors_[index[2]].value:0;
        const double d=count>=4?resistors_[index[3]].value:0;
        switch(type) {
            case ComboType::Series: return count==2?a+b:count==3?(a+b)+c:((a+b)+c)+d;
            case ComboType::Parallel: {
                const double ab=parallelNominal(a,b);
                if(count==2) return ab;
                const double abc=parallelNominal(ab,c);
                return count==3?abc:parallelNominal(abc,d);
            }
            case ComboType::SeriesParallel: return a+parallelNominal(b,c);
            case ComboType::ParallelSeries: return parallelNominal(a,b+c);
            case ComboType::SeriesParallelPair: return (a+b)+parallelNominal(c,d);
            case ComboType::ParallelSeriesPair: return parallelNominal(parallelNominal(a,b),c+d);
            case ComboType::SeriesParallelPairs: return parallelNominal(a,b)+parallelNominal(c,d);
            case ComboType::ParallelSeriesPairs: return parallelNominal(a+b,c+d);
            case ComboType::SeriesParallelTriple: return a+parallelNominal(parallelNominal(b,c),d);
            case ComboType::ParallelSeriesTriple: return parallelNominal(a,(b+c)+d);
            case ComboType::SeriesParallelSeries: return a+parallelNominal(b,c+d);
            case ComboType::ParallelSeriesParallel: return parallelNominal(a,b+parallelNominal(c,d));
            default: return unknown();
        }
    }

    // Rating-only evaluator: needed only for a positive minimum-power filter.
    // Preserve the full evaluator's power fractions and rounding, without
    // hypot(), temperature coefficients, copied Combo objects or sqrt().
    struct PowerEquivalent { double resistance; double power; };
    static bool validPower(const PowerEquivalent& e) {
        return std::isfinite(e.resistance)&&e.resistance>0&&
               (std::isnan(e.power)||(std::isfinite(e.power)&&e.power>=0));
    }
    PowerEquivalent powerNode(std::uint32_t& tree,const std::size_t* index) const {
        const unsigned token=tree&0xFu;
        tree>>=4;
        if(token>=1 && token<=4) {
            const Resistor& r=resistors_[index[token-1]];
            return {r.value,r.powerW};
        }
        if(token!=5 && token!=6) return {unknown(),unknown()};
        const PowerEquivalent a=powerNode(tree,index);
        const PowerEquivalent b=powerNode(tree,index);
        if(!validPower(a)||!validPower(b)) return {unknown(),unknown()};
        const bool series=token==5;
        const double scale=a.resistance>b.resistance?a.resistance:b.resistance;
        const double x=a.resistance/scale,y=b.resistance/scale;
        const double wa=(series?x:y)/(x+y),wb=(series?y:x)/(x+y);
        const double small=a.resistance<b.resistance?a.resistance:b.resistance;
        const double r=series?a.resistance+b.resistance:small/(1+(x<y?x:y));
        if(!std::isfinite(r)||r<=0) return {unknown(),unknown()};
        if(std::isnan(a.power)||std::isnan(b.power)) return {r,unknown()};
        const double pa=scaledLimit(a.power,wa),pb=scaledLimit(b.power,wb);
        return {r,pa<pb?pa:pb};
    }
    CandidateResult checkPower(const std::size_t* indices,ComboType type,
                               std::size_t count,double minPower) const {
        if(minPower==0) return CandidateResult::Accept;
        std::uint32_t tree=topologyCode(type,count);
        const PowerEquivalent e=powerNode(tree,indices);
        if(tree!=0 || !validPower(e)) return CandidateResult::NumericError;
        return std::isfinite(e.power)&&e.power>=minPower
               ?CandidateResult::Accept:CandidateResult::Skip;
    }

    // A compact key also determines its original enumeration position.
    // Reconstruct that order only for exact R ties, so heapsort stays stable
    // relative to generation without storing an extra ordinal per entry.
    static void sortSmall(std::size_t* a,std::size_t n) {
        for(std::size_t i=1;i<n;++i) {
            const std::size_t value=a[i];
            std::size_t j=i;
            while(j>0 && a[j-1]>value) {a[j]=a[j-1];--j;}
            a[j]=value;
        }
    }
    static bool entryLess(const SortEntry& a,const SortEntry& b) {
        if(a.resistance!=b.resistance) return a.resistance<b.resistance;
        const std::size_t an=a.count(),bn=b.count();
        std::size_t aa[4]={},bb[4]={};
        for(std::size_t i=0;i<an;++i) aa[i]=a.index(i);
        for(std::size_t i=0;i<bn;++i) bb[i]=b.index(i);
        sortSmall(aa,an);sortSmall(bb,bn);
        const std::size_t common=an<bn?an:bn;
        for(std::size_t i=0;i<common;++i)
            if(aa[i]!=bb[i]) return aa[i]<bb[i];
        if(an!=bn) return an<bn;
        const ComboType at=a.type(),bt=b.type();
        const bool aPure=at==ComboType::Single||at==ComboType::Series||at==ComboType::Parallel;
        const bool bPure=bt==ComboType::Single||bt==ComboType::Series||bt==ComboType::Parallel;
        if(aPure!=bPure) return aPure;
        if(!aPure) {
            for(std::size_t i=0;i<an;++i)
                if(a.index(i)!=b.index(i)) return a.index(i)<b.index(i);
        }
        return static_cast<unsigned>(at)<static_cast<unsigned>(bt);
    }
    // Iterative, allocation-free heapsort: O(k log k) worst case and O(1)
    // extra storage. Exact ties use the original generation order above.
    static void siftDown(SortEntry* entries,std::size_t root,std::size_t n) {
        while(root<n/2) {
            std::size_t child=2*root+1;
            if(child+1<n && entryLess(entries[child],entries[child+1])) ++child;
            if(!entryLess(entries[root],entries[child])) return;
            const SortEntry tmp=entries[root];entries[root]=entries[child];entries[child]=tmp;
            root=child;
        }
    }
    static void sortEntries(SortEntry* entries,std::size_t n) {
        for(std::size_t i=n/2;i>0;--i) siftDown(entries,i-1,n);
        for(std::size_t i=n;i>1;--i) {
            const SortEntry tmp=entries[0];entries[0]=entries[i-1];entries[i-1]=tmp;
            siftDown(entries,0,i-1);
        }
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
            const double r=nominal(type,count,index);
            if(!std::isfinite(r)||r<=0) {result.status=Status::NumericError;return false;}
            if(r>=rMin && r<=rMax) {
                const CandidateResult decision=sink(index,type,count,r);
                if(decision==CandidateResult::NumericError) {
                    result.status=Status::NumericError;return false;
                }
                if(decision==CandidateResult::Accept) {
                    if(result.count==(std::numeric_limits<std::size_t>::max)()) {
                        result.status=Status::CountOverflow;return false;
                    }
                    ++result.count;
                }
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
