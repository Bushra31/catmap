#pragma once
#include <vector>

// two ways to sort a list. both take the list and a function that says whether a should come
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

// ---------- quick sort ----------
// pick a pivot (here the last item), move everything that comes before it to its left,
// and the pivot lands in its final spot. then sort the left side and the right side the same way.
// O(n log n) usually, and it needs no second array.
// but on a list that's already in order the last item is the biggest, so every split puts
// everything on one side and nothing on the other, and it slows down to O(n^2)

// puts the pivot (the last item) in its final spot and gives back where that is
template <typename T>
int quickPartition(std::vector<T>& items,int left,int right,bool (*comesFirst)(T,T)) {
    T pivot=items[right];
    int before=left;   // items[left..before-1] all come before the pivot
    for (int i=left; i<right; i++) {
        if (comesFirst(items[i],pivot)) {
            T temp=items[i];
            items[i]=items[before];
            items[before]=temp;
            before++;
        }
    }
    T temp=items[right];   // the pivot goes right after the ones that come before it
    items[right]=items[before];
    items[before]=temp;
    return before;
}

// sorts items[left..right]. it only calls itself for the smaller side, and the while loop
// carries on with the bigger side. that keeps the recursion about log n deep at most,
// even on a list that's in order, where plain recursion would go n calls deep and could crash
template <typename T>
void quickSortPart(std::vector<T>& items,int left,int right,bool (*comesFirst)(T,T)) {
    while (left<right) {
        int p=quickPartition(items,left,right,comesFirst);
        if (p-left<right-p) {
            quickSortPart(items,left,p-1,comesFirst);    // left side is smaller
            left=p+1;
        }
        else {
            quickSortPart(items,p+1,right,comesFirst);   // right side is smaller
            right=p-1;
        }
    }
}

template <typename T>
void quickSort(std::vector<T>& items,bool (*comesFirst)(T,T)) {
    quickSortPart(items,0,(int)items.size()-1,comesFirst);
}
