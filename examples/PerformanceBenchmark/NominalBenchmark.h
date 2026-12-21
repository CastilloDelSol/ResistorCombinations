#ifndef RESISTOR_NOMINAL_BENCHMARK_H
#define RESISTOR_NOMINAL_BENCHMARK_H
#include "Catalogue.h"

template<typename T>
static T benchmarkParallel(T a,T b) {
    const T small=a<b?a:b,large=a<b?b:a;
    return small/(T(1)+small/large);
}

// Representative arithmetic microbenchmark, not a complete float version
// of the library: all four ingredients vary, using mixed series/parallel.
// Volatile inputs and the returned checksum prevent constant folding.
template<typename T>
static T nominalKernelBenchmark(unsigned iterations) {
    const unsigned n=sizeof(benchmarkParts)/sizeof(benchmarkParts[0]);
    volatile T values[n];
    for(unsigned i=0;i<n;++i) values[i]=T(benchmarkParts[i].value);
    T checksum=0;
    unsigned i=0,j=1,k=2,l=3;
    for(unsigned it=0;it<iterations;++it) {
        const T a=values[i],b=values[j],c=values[k],d=values[l];
        checksum+=benchmarkParallel(a+b,benchmarkParallel(c,d));
        if(++i==n)i=0;
        j+=3;if(j>=n)j-=n;
        k+=5;if(k>=n)k-=n;
        l+=7;if(l>=n)l-=n;
    }
    return checksum;
}
#endif
