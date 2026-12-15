#pragma once
#include <vector>

// sorting a list. it takes the list and a function that says whether a should come
// before b, so the same sort can put things in any order. smallest first looks like this:
//   bool smallerFirst(int a,int b) { return a<b; }
//   mergeSort(numbers,smallerFirst);
// and a function that returns a>b instead would sort biggest first

// ---------- merge sort ----------
// split the list in half, sort each half, then merge the two sorted halves into one.
// always O(n log n), even on a list that's already in order.
// it's stable: two items that tie stay in the order they came in. the badges need that,
// so traits with the same number of agreements stay in the order they were defined.
// merging needs a second array, so it uses O(n) extra memory

// merges items[left..mid] and items[mid+1..right], which are each sorted already
template <typename T>
void mergeHalves(std::vector<T>& items,int left,int mid,int right,bool (*comesFirst)(T,T)) {
    std::vector<T> merged;
    int i=left;      // next item in the left half
    int j=mid+1;     // next item in the right half
    while (i<=mid&&j<=right) {
        // the right one only goes first if it really comes first. on a tie the left one goes,
        // which is what keeps the sort stable
        if (comesFirst(items[j],items[i])) {
            merged.push_back(items[j]);
            j++;
        }
        else {
            merged.push_back(items[i]);
            i++;
        }
    }
    while (i<=mid) {
        merged.push_back(items[i]);   // whatever's left in the left half
        i++;
    }
    while (j<=right) {
        merged.push_back(items[j]);   // or in the right half
        j++;
    }
    for (int k=0; k<(int)merged.size(); k++) {
        items[left+k]=merged[k];
    }
}

// recursion: sorts items[left..right] by sorting each half and merging them
template <typename T>
void mergeSortPart(std::vector<T>& items,int left,int right,bool (*comesFirst)(T,T)) {
    if (left>=right) {
        return;   // 0 or 1 items, already sorted
    }
    int mid=(left+right)/2;
    mergeSortPart(items,left,mid,comesFirst);
    mergeSortPart(items,mid+1,right,comesFirst);
    mergeHalves(items,left,mid,right,comesFirst);
}

template <typename T>
void mergeSort(std::vector<T>& items,bool (*comesFirst)(T,T)) {
    mergeSortPart(items,0,(int)items.size()-1,comesFirst);
}
