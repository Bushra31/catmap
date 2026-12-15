#include "doctest.h"
#include "dsa/Sorting.h"
#include "dsa/Search.h"
#include "dsa/MinHeap.h"
#include <chrono>
#include <vector>

// these time our algorithms and print how long each took, in milliseconds.
// the times change from laptop to laptop and run to run, so the tests only CHECK that the answers
// are right, never how fast they were. what matters is how the times compare.
// a Release build gives the clearest numbers

bool speedTestSmallerFirst(int a,int b) {
    return a<b;
}

// n random numbers from our own formula: x=x*1103515245+12345, the same numbers every run
std::vector<int> speedTestRandom(int n) {
    std::vector<int> numbers;
    unsigned int x=12345;
    for (int i=0; i<n; i++) {
        x=x*1103515245+12345;
        numbers.push_back((int)(x/65536));
    }
    return numbers;
}

std::vector<int> speedTestInOrder(int n) {
    std::vector<int> numbers;
    for (int i=0; i<n; i++) {
        numbers.push_back(i);
    }
    return numbers;
}

bool speedTestSorted(std::vector<int> numbers) {
    for (int i=1; i<(int)numbers.size(); i++) {
        if (numbers[i-1]>numbers[i]) {
            return false;
        }
    }
    return true;
}

// milliseconds since start
double speedTestMs(std::chrono::steady_clock::time_point start) {
    std::chrono::duration<double,std::milli> took=std::chrono::steady_clock::now()-start;
    return took.count();
}

TEST_CASE("speed: quick sort and merge sort on 10000 random numbers") {
    // both O(n log n) here. quick sort is usually a bit quicker, it sorts in place without a second array
    std::vector<int> a=speedTestRandom(10000);
    std::vector<int> b=a;
    std::chrono::steady_clock::time_point start=std::chrono::steady_clock::now();
    quickSort(a,speedTestSmallerFirst);
    double quickMs=speedTestMs(start);
    start=std::chrono::steady_clock::now();
    mergeSort(b,speedTestSmallerFirst);
    double mergeMs=speedTestMs(start);
    MESSAGE("10000 random numbers: quick sort "<<quickMs<<" ms, merge sort "<<mergeMs<<" ms");
    CHECK(speedTestSorted(a));
    CHECK(a==b);
}

TEST_CASE("speed: numbers already in order, quick sort's worst case") {
    // with the last item as the pivot, a list in order splits into everything and nothing every time,
    // so quick sort does about n*n/2 comparisons: O(n^2). doubling n makes it about 4 times slower.
    // merge sort always splits in half, so doubling n only makes it about 2 times slower
    std::vector<int> small1=speedTestInOrder(2000);
    std::vector<int> small2=small1;
    std::vector<int> big1=speedTestInOrder(4000);
    std::vector<int> big2=big1;
    std::chrono::steady_clock::time_point start=std::chrono::steady_clock::now();
    quickSort(small1,speedTestSmallerFirst);
    double quickSmall=speedTestMs(start);
    start=std::chrono::steady_clock::now();
    quickSort(big1,speedTestSmallerFirst);
    double quickBig=speedTestMs(start);
    start=std::chrono::steady_clock::now();
    mergeSort(small2,speedTestSmallerFirst);
    double mergeSmall=speedTestMs(start);
    start=std::chrono::steady_clock::now();
    mergeSort(big2,speedTestSmallerFirst);
    double mergeBig=speedTestMs(start);
    MESSAGE("in order, quick sort: 2000 took "<<quickSmall<<" ms, 4000 took "<<quickBig<<" ms");
    MESSAGE("in order, merge sort: 2000 took "<<mergeSmall<<" ms, 4000 took "<<mergeBig<<" ms");
    CHECK(speedTestSorted(big1));
    CHECK(big1==big2);
    CHECK(small1==small2);
}

TEST_CASE("speed: the 10 smallest out of 2000, min-heap against sorting everything") {
    // the hungry list only needs the top few. building the heap is O(n) and each pop is O(log n),
    // so 10 pops cost about n + 10 log n. sorting everything costs n log n, then we throw most of it away
    std::vector<int> numbers=speedTestRandom(2000);
    std::vector<long long> keys;
    for (int i=0; i<(int)numbers.size(); i++) {
        keys.push_back(numbers[i]);
    }
    std::chrono::steady_clock::time_point start=std::chrono::steady_clock::now();
    MinHeap<int> heap;
    heap.buildFrom(numbers,keys);
    std::vector<int> fromHeap;
    for (int i=0; i<10; i++) {
        fromHeap.push_back(heap.pop());
    }
    double heapMs=speedTestMs(start);
    start=std::chrono::steady_clock::now();
    std::vector<int> sorted=numbers;
    mergeSort(sorted,speedTestSmallerFirst);
    std::vector<int> fromSort;
    for (int i=0; i<10; i++) {
        fromSort.push_back(sorted[i]);
    }
    double sortMs=speedTestMs(start);
    MESSAGE("10 smallest of 2000: min-heap "<<heapMs<<" ms, merge sort then the first 10 "<<sortMs<<" ms");
    CHECK(fromHeap==fromSort);
}

TEST_CASE("speed: binary search against checking the list one by one") {
    // one by one is O(n): on average it looks at half the list. binary search is O(log n):
    // for 20000 numbers that's at most about 15 looks
    std::vector<int> numbers;
    for (int i=0; i<20000; i++) {
        numbers.push_back(i*3);   // sorted, and only every third number is in it
    }
    std::vector<int> lookFor=speedTestRandom(500);
    for (int i=0; i<(int)lookFor.size(); i++) {
        lookFor[i]=lookFor[i]%60000;
    }
    std::vector<int> foundOneByOne;
    std::chrono::steady_clock::time_point start=std::chrono::steady_clock::now();
    for (int i=0; i<(int)lookFor.size(); i++) {
        int at=-1;
        for (int j=0; j<(int)numbers.size(); j++) {
            if (numbers[j]==lookFor[i]) {
                at=j;
                break;
            }
        }
        foundOneByOne.push_back(at);
    }
    double linearMs=speedTestMs(start);
    std::vector<int> foundBinary;
    start=std::chrono::steady_clock::now();
    for (int i=0; i<(int)lookFor.size(); i++) {
        foundBinary.push_back(binarySearch(numbers,lookFor[i]));
    }
    double binaryMs=speedTestMs(start);
    MESSAGE("500 lookups in 20000 numbers: one by one "<<linearMs<<" ms, binary search "<<binaryMs<<" ms");
    CHECK(foundBinary==foundOneByOne);
}
