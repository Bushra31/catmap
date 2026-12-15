#include "doctest.h"
#include "dsa/Sorting.h"
#include <string>
#include <vector>
#include <utility>

bool sortTestSmallerFirst(int a,int b) {
    return a<b;
}

bool sortTestBiggerFirst(int a,int b) {
    return a>b;
}

bool sortTestAZ(std::string a,std::string b) {
    return a<b;
}

// only looks at the first number, so pairs with the same first number tie
bool sortTestFirstOnly(std::pair<int,int> a,std::pair<int,int> b) {
    return a.first<b.first;
}

// n numbers from our own little random number formula, the same ones every run
std::vector<int> sortTestRandom(int n,unsigned int seed) {
    std::vector<int> numbers;
    unsigned int x=seed;
    for (int i=0; i<n; i++) {
        x=x*1103515245+12345;
        numbers.push_back((int)((x/65536)%1000));
    }
    return numbers;
}

bool sortTestInOrder(std::vector<int> numbers) {
    for (int i=1; i<(int)numbers.size(); i++) {
        if (numbers[i-1]>numbers[i]) {
            return false;
        }
    }
    return true;
}

// how many times value shows up, so we can check sorting didn't lose or add anything
int sortTestCount(std::vector<int> numbers,int value) {
    int count=0;
    for (int i=0; i<(int)numbers.size(); i++) {
        if (numbers[i]==value) {
            count++;
        }
    }
    return count;
}

TEST_CASE("merge sort: empty and one-item lists") {
    std::vector<int> none;
    mergeSort(none,sortTestSmallerFirst);
    CHECK(none.empty());
    std::vector<int> one={7};
    mergeSort(one,sortTestSmallerFirst);
    CHECK(one==std::vector<int>{7});
}

TEST_CASE("merge sort: a small list") {
    std::vector<int> numbers={5,2,9,1,5,6};
    mergeSort(numbers,sortTestSmallerFirst);
    CHECK(numbers==std::vector<int>{1,2,5,5,6,9});
}

TEST_CASE("merge sort: random numbers come out sorted with nothing lost") {
    std::vector<int> numbers=sortTestRandom(1000,1);
    std::vector<int> original=numbers;
    mergeSort(numbers,sortTestSmallerFirst);
    CHECK(sortTestInOrder(numbers));
    CHECK(numbers.size()==original.size());
    CHECK(sortTestCount(numbers,original[0])==sortTestCount(original,original[0]));
    CHECK(sortTestCount(numbers,original[500])==sortTestCount(original,original[500]));
}

TEST_CASE("merge sort: lists already in order and backwards") {
    std::vector<int> up;
    std::vector<int> down;
    for (int i=0; i<500; i++) {
        up.push_back(i);
        down.push_back(499-i);
    }
    mergeSort(up,sortTestSmallerFirst);
    mergeSort(down,sortTestSmallerFirst);
    CHECK(up==down);
    CHECK(sortTestInOrder(up));
}

TEST_CASE("merge sort is stable: ties stay in the order they came in") {
    // sorted by the first number only. the second number says where each one started
    std::vector<std::pair<int,int>> items={{3,0},{1,1},{3,2},{2,3},{1,4},{3,5}};
    mergeSort(items,sortTestFirstOnly);
    std::vector<std::pair<int,int>> expected={{1,1},{1,4},{2,3},{3,0},{3,2},{3,5}};
    CHECK(items==expected);
}

TEST_CASE("merge sort: a different function sorts a different way") {
    std::vector<int> numbers={3,8,1,9,4};
    mergeSort(numbers,sortTestBiggerFirst);
    CHECK(numbers==std::vector<int>{9,8,4,3,1});
    std::vector<std::string> names={"mano","biscuit","tom","chai"};
    mergeSort(names,sortTestAZ);
    CHECK(names==std::vector<std::string>{"biscuit","chai","mano","tom"});
}

TEST_CASE("quick sort: empty and one-item lists") {
    std::vector<int> none;
    quickSort(none,sortTestSmallerFirst);
    CHECK(none.empty());
    std::vector<int> one={7};
    quickSort(one,sortTestSmallerFirst);
    CHECK(one==std::vector<int>{7});
}

TEST_CASE("quick sort: a small list") {
    std::vector<int> numbers={5,2,9,1,5,6};
    quickSort(numbers,sortTestSmallerFirst);
    CHECK(numbers==std::vector<int>{1,2,5,5,6,9});
}

TEST_CASE("quick sort gives the same answer as merge sort on random numbers") {
    for (unsigned int seed=1; seed<=20; seed++) {
        std::vector<int> a=sortTestRandom(300,seed);
        std::vector<int> b=a;
        quickSort(a,sortTestSmallerFirst);
        mergeSort(b,sortTestSmallerFirst);
        CHECK(a==b);
    }
}

TEST_CASE("quick sort: lists already in order, backwards, and all the same") {
    // in order is quick sort's worst case with the last item as the pivot. it's slow but still right,
    // and the recursion stays shallow, so even 5000 of them don't crash it
    std::vector<int> up;
    std::vector<int> down;
    std::vector<int> same;
    for (int i=0; i<5000; i++) {
        up.push_back(i);
        down.push_back(4999-i);
        same.push_back(7);
    }
    quickSort(up,sortTestSmallerFirst);
    quickSort(down,sortTestSmallerFirst);
    quickSort(same,sortTestSmallerFirst);
    CHECK(sortTestInOrder(up));
    CHECK(up==down);
    CHECK(sortTestCount(same,7)==5000);
}

TEST_CASE("quick sort: a different function sorts a different way") {
    std::vector<int> numbers={3,8,1,9,4};
    quickSort(numbers,sortTestBiggerFirst);
    CHECK(numbers==std::vector<int>{9,8,4,3,1});
    std::vector<std::string> names={"mano","biscuit","tom","chai","biscuit"};
    quickSort(names,sortTestAZ);
    CHECK(names==std::vector<std::string>{"biscuit","biscuit","chai","mano","tom"});
}
