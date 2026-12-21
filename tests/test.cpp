#include <ResistorCombinations.h>
#include <vector>
#include <algorithm>
#include <cassert>
#include <iostream>
#include <set>
#include <sstream>

using namespace resistor;

static bool near(double a, double b, double eps = 1e-9) {
    return std::abs(a - b) <= eps * std::max(1.0, std::abs(b));
}

// Independent direct formula used for numerical sensitivity verification.
static double nominal(ComboType t, std::size_t count, const double* r) {
    const double a = r[0], b = r[1], c = r[2];
    if (count == 1) return a;
    if (count == 2)
        return t == ComboType::Series ? a + b : 1.0 / (1.0/a + 1.0/b);
    switch (t) {
        case ComboType::Series: return a + b + c;
        case ComboType::Parallel: return 1.0 / (1.0/a + 1.0/b + 1.0/c);
        case ComboType::SeriesParallel: return a + 1.0 / (1.0/b + 1.0/c);
        case ComboType::ParallelSeries: return 1.0 / (1.0/a + 1.0/(b+c));
        default: assert(false); return 0;
    }
}

static void verify(const std::vector<Combo>& combos) {
    std::set<std::string> seen;
    for (const auto& c : combos) {
        std::ostringstream key;
        key << static_cast<int>(c.type) << ':' << c.count << ':'
            << c.r1.value << ':' << c.r2.value << ':' << c.r3.value;
        assert(seen.insert(key.str()).second);

        const Resistor parts[] = {c.r1, c.r2, c.r3};
        double r[] = {c.r1.value, c.r2.value, c.r3.value};
        const double base = nominal(c.type, c.count, r);
        assert(near(c.result, base));
        double variance = 0, tcr = 0;
        for (std::size_t i=0; i<c.count; ++i) {
            const double ri = r[i];
            const double h = 1e-5 * ri;
            r[i] = ri+h;
            const double plus = nominal(c.type,c.count,r);
            r[i] = ri-h;
            const double minus = nominal(c.type,c.count,r);
            r[i] = ri;
            const double w = (plus-minus)/(2*h)*ri/base;
            variance += std::pow(w*parts[i].tolPercent,2);
            tcr += w*parts[i].tempcoPPM;
        }
        assert(near(c.tolPercent, std::sqrt(variance), 1e-8));
        assert(near(c.tempcoPPM, tcr, 1e-7));
    }
}

static bool same(const Combo& a, const Combo& b) {
    return a.type == b.type && a.count == b.count &&
           a.r1.value == b.r1.value && a.r2.value == b.r2.value &&
           a.r3.value == b.r3.value && a.result == b.result &&
           a.tolPercent == b.tolPercent && a.tempcoPPM == b.tempcoPPM;
}

static std::vector<Combo> collect(const ResistorCombinations& g,
                                 double min = 0, double max = 1e9,
                                 std::size_t n = 3, bool repeat = true) {
    std::vector<Combo> out;
    const auto status = g.forEach([&](const Combo& c){out.push_back(c);},
                                  min,max,n,repeat);
    assert(status && status.count == out.size());
    return out;
}

static void checkSort(const ResistorCombinations& g, bool repeat,
                      double lo = 0, double hi = 1e9) {
    auto reference = collect(g,lo,hi,3,repeat);
    std::stable_sort(reference.begin(),reference.end());
    std::vector<ResistorCombinations::SortEntry> buffer(reference.size());
    std::size_t i = 0;
    const auto status = g.forEachSorted(buffer.data(), buffer.size(),
        [&](const Combo& c) {
            assert(i < reference.size());
            assert(same(c,reference[i++]));
        },lo,hi,3,repeat);
    assert(status && status.count == i && i == reference.size());
    assert(std::is_sorted(buffer.begin(),buffer.end(),
        [](const ResistorCombinations::SortEntry& a,
           const ResistorCombinations::SortEntry& b) {
            return a.resistance < b.resistance;
        }));
    if (reference.size()) {
        i = 0;
        const auto small = g.forEachSorted(buffer.data(),buffer.size()-1,
            [&](const Combo&) {++i;},lo,hi,3,repeat);
        assert(small.status == Status::BufferTooSmall);
        assert(small.count == reference.size() && i == 0);
    }
}

template<std::size_t N>
static void checkClosest(const ResistorCombinations& g, double target,
                         std::size_t maxParts = 3, bool repeat = true) {
    auto reference = collect(g, 0,
        std::numeric_limits<double>::infinity(), maxParts, repeat);
    std::stable_sort(reference.begin(), reference.end(),
        [target](const Combo& a, const Combo& b) {
            const double ea = std::fabs(a.result - target);
            const double eb = std::fabs(b.result - target);
            if (ea != eb) return ea < eb;
            return a.count < b.count;
        });
    const std::size_t expected = reference.size() < N ? reference.size() : N;
    std::size_t i = 0;
    const auto result = g.findClosest<N>(target, [&](const Combo& c) {
        assert(i < expected);
        assert(same(c, reference[i++]));
    }, maxParts, repeat);
    assert(result && result.count == expected && i == expected);
}

int main() {
    // Deliberately unsorted catalogue. Signed TCRs and unequal tolerances.
    const Resistor parts[] = {{470,.4,50},{100,.1,15},
                             {220,.2,-25}};
    const ResistorCombinations g(parts);
    auto distinct = collect(g,0,10000,3,false);
    auto repeated = collect(g);
    assert(distinct.size() == 17 && repeated.size() == 71);
    verify(distinct); verify(repeated);
    checkSort(g,false); checkSort(g,true);
    checkClosest<10>(g, 100.0);
    checkClosest<10>(g, 1.0, 3, false);
    checkClosest<10>(g, 10000.0, 3, false);
    checkClosest<1>(g, 220.0);
    checkClosest<100>(g, 325.0);
    checkClosest<10>(g, 100.0, 1, false);
    checkClosest<10>(g, 100.0, 2, false);
    checkSort(g,true, 100, 320);
    checkSort(g,true, 10000, 20000);
    assert(collect(g,0,10000,2,false).size() == 9);
    assert(collect(g,0,10000,2,true).size() == 15);
    assert(collect(g,0,10000,1).size() == 3);
    assert(collect(g,100,320,3,false).size() == 8);
    assert(collect(g,100,100,1,false).size() == 1);

    const Resistor equalParts[] = {{100,.1,15}};
    const ResistorCombinations single(equalParts);
    const auto equal = collect(single);
    assert(equal.size() == 7); verify(equal); checkSort(single,true);
    for (const auto& c : equal) {
        assert(near(c.tempcoPPM,15));
        if (c.count == 3 && c.type == ComboType::Series)
            assert(near(c.tolPercent,.1/std::sqrt(3.0)));
    }
    assert(collect(single,0,10000,3,false).size() == 1);

    const ResistorCombinations empty(nullptr,0);
    assert(collect(empty).empty()); checkSort(empty,true);
    checkClosest<10>(empty, 100.0);
    const Resistor ties[] = {{50}, {100}, {200}};
    const ResistorCombinations t(ties);
    checkClosest<10>(t,100.0);
    std::size_t tiesCount = 0;
    assert(t.findClosest(100, [&](const Combo& c) {
        if (tiesCount++ == 0) assert(c.type == ComboType::Single && c.result == 100);
    }).count == 10 && tiesCount == 10);
    const auto noOp = [](const Combo&) {};
    assert(g.forEach(noOp,0,10000,5).status == Status::InvalidOptions);
    assert(g.findClosest(0,noOp).status == Status::InvalidOptions);
    assert(g.findClosest(-1,noOp).status == Status::InvalidOptions);
    assert(g.findClosest(std::numeric_limits<double>::quiet_NaN(),noOp).status == Status::InvalidOptions);
    assert(g.findClosest(std::numeric_limits<double>::infinity(),noOp).status == Status::InvalidOptions);
    assert(g.findClosest(100,noOp,5).status == Status::InvalidOptions);
    const Resistor badParts[] = {{0,.1,15}};
    const ResistorCombinations invalid(badParts);
    assert(invalid.forEach(noOp).status == Status::InvalidCatalogue);
    const ResistorCombinations nullCatalogue(nullptr,1);
    assert(nullCatalogue.forEach(noOp).status == Status::InvalidCatalogue);
    assert(g.forEachSorted(nullptr,0,noOp).status == Status::BufferTooSmall);
    assert(g.forEachSorted(nullptr,1,noOp).status == Status::InvalidOptions);
    const Resistor big[] = {{1e308,.1,15}};
    assert(ResistorCombinations(big).forEach(noOp).status == Status::NumericError);

    Resistor many[27];
    for (int i=0;i<27;++i) many[i] = {double(i+1),.1,15};
    const ResistorCombinations m(many);
    const auto all = collect(m);
    assert(all.size() == 28503); verify(all);
    assert(collect(m,0,10000,3,false).size() == 24129);
    // Exact equality and stable ordering, including many ties.
    checkSort(m,true,0,25);

    // Example catalogue regression.
    const Resistor catalogue[] = {
        {10}, {51.1}, {90.9}, {100}, {121}, {150}, {200}, {220}, {249},
        {499}, {590}, {1500}, {2000}, {2210}, {2490}, {3010}, {3320},
        {5110}, {7500}, {10000}, {10200}, {12100}, {14000}, {24900},
        {100000}, {150000}, {511000}
    };
    const ResistorCombinations actual(catalogue);
    const auto range = collect(actual,7400,12000);
    assert(range.size() == 2274);
    std::size_t counts[4] = {};
    for(const auto& c : range) ++counts[c.count];
    assert(counts[1] == 3 && counts[2] == 57 && counts[3] == 2214);
    checkSort(actual,true,7400,12000);
    checkClosest<10>(actual,9500.0);
    checkClosest<10>(actual,123456.78);
    checkClosest<20>(actual,9500.0,3,false);

    std::size_t rank = 0;
    const auto targetResult = actual.findClosest(9500.0, [&](const Combo& c) {
        if (rank == 0) assert(c.result == 9500.0 && c.count == 2);
        ++rank;
    });
    assert(targetResult && targetResult.count == 10 && rank == 10);
    std::cout << "All tests passed. SortEntry size: "
              << sizeof(ResistorCombinations::SortEntry) << " bytes.\n";
}
