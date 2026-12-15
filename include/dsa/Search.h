#pragma once
#include <string>
#include <vector>
#include <stdexcept>
#include "dsa/EditDistance.h"

// binary search: in a sorted list, look at the middle item. if it's the one, done.
// if what we want comes before it, only the left half can have it, otherwise only the right half.
// every look throws away half of what's left, so a list of n items takes about log2(n) looks: O(log n).
// it only works because the list is sorted, which is why the names come from the BST's in-order walk.
//
// the functions that aren't templates are inline because this header is included in more than
// one .cpp file, and without inline the linker would find the same function twice

const int DID_YOU_MEAN_EDITS=2;   // "did you mean" only suggests names at most 2 edits away

// the plain one: index of target in items, which must be sorted smallest first, or -1. O(log n).
// items is a reference so the list doesn't get copied, which would take O(n) on its own
template <typename T>
int binarySearch(std::vector<T>& items,T target) {
    int low=0;
    int high=(int)items.size()-1;
    while (low<=high) {
        int mid=(low+high)/2;
        if (items[mid]==target) {
            return mid;
        }
        if (target<items[mid]) {
            high=mid-1;   // it can only be in the left half
        }
        else {
            low=mid+1;    // it can only be in the right half
        }
    }
    return -1;
}

// what one name search found
struct NameSearch {
    std::vector<int> catIds;          // cats whose name starts with what was typed, A to Z
    std::string didYouMean;           // when nothing matched: the closest name within 2 edits, or ""
    std::vector<std::string> steps;   // the names binary search looked at, for the under the hood panel
};

// the name search's binary search. names must be A to Z. gives the index of the first name that's
// the same as key or comes after it, or names.size() if every name comes before key.
// every name it looks at goes into steps. O(log n)
inline int firstAtLeast(std::vector<std::string>& names,std::string key,std::vector<std::string>& steps) {
    int low=0;
    int high=(int)names.size();   // the answer is somewhere from low to high
    while (low<high) {
        int mid=(low+high)/2;
        steps.push_back(names[mid]);
        if (names[mid]<key) {
            low=mid+1;    // mid comes before key, so the answer is after mid
        }
        else {
            high=mid;     // mid could be the answer, or something before it
        }
    }
    return low;
}

// lowercase, and the spaces off both ends, so " BIS " searches for "bis"
inline std::string cleanQuery(std::string typed) {
    int start=0;
    int end=(int)typed.size()-1;
    while (start<=end&&typed[start]==' ') {
        start++;
    }
    while (end>=start&&typed[end]==' ') {
        end--;
    }
    std::string query="";
    for (int i=start; i<=end; i++) {
        char c=typed[i];
        if (c>='A'&&c<='Z') {
            c=c-'A'+'a';
        }
        query=query+c;
    }
    return query;
}

inline bool startsWith(std::string name,std::string start) {
    if (start.size()>name.size()) {
        return false;
    }
    for (int i=0; i<(int)start.size(); i++) {
        if (name[i]!=start[i]) {
            return false;
        }
    }
    return true;
}

// finds every cat whose name starts with what was typed: "bis" finds biscuit.
// names and ids come from the cats module, namesAZ() and catsAZ(), lowercase and in the same A to Z order.
//   1. binary search for the first name that's >= what was typed
//   2. walk forward while the names still start with it. they're all together, because the list is sorted
//   3. nothing found? closest() from EditDistance.h picks a "did you mean"
// O(log n + matches). throws if nothing's left after cleaning up what was typed
inline NameSearch searchNames(std::vector<std::string>& names,std::vector<int>& ids,std::string typed) {
    if (names.size()!=ids.size()) {
        throw std::runtime_error("names and ids have to be the same length");
    }
    std::string query=cleanQuery(typed);
    if (query=="") {
        throw std::runtime_error("type a name to search for");
    }
    NameSearch result;
    int i=firstAtLeast(names,query,result.steps);
    while (i<(int)names.size()&&startsWith(names[i],query)) {
        result.catIds.push_back(ids[i]);
        i++;
    }
    if (result.catIds.empty()) {
        result.didYouMean=closest(query,names,DID_YOU_MEAN_EDITS);
    }
    return result;
}
