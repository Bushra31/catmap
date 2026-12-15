#pragma once
#include <string>
#include <vector>

// edit distance: the fewest one-letter edits (put a letter in, take one out, or change one)
// that turn one word into another. "biskit" to "biscuit" is 2: change the k to a c, put in a u.
// the name search uses it to ask "did you mean biscuit?" when nobody's called biskit.
//
// d(i,j) = edits to turn the first i letters of a into the first j letters of b
//   i is 0: j, put in all j letters          j is 0: i, take out all i letters
//   the last letters match: d(i-1,j-1), nothing to do for them
//   otherwise 1 + the smallest of d(i-1,j) (take one out), d(i,j-1) (put one in), d(i-1,j-1) (change one)
// plain recursion would work out the same d(i,j) again and again, so each answer goes in a memo
// table the first time and gets looked up after that. every (i,j) is worked out once: O(len(a)*len(b))
//
// these functions are inline because this header is included in more than one .cpp file,
// and without inline the linker would find the same function twice

const int NOT_WORKED_OUT=-1;   // a memo slot that hasn't been filled yet

inline int smallestOfThree(int a,int b,int c) {
    int smallest=a;
    if (b<smallest) {
        smallest=b;
    }
    if (c<smallest) {
        smallest=c;
    }
    return smallest;
}

// a memo table with rows x cols slots, all empty
inline std::vector<std::vector<int>> newMemo(int rows,int cols) {
    std::vector<std::vector<int>> memo;
    for (int i=0; i<rows; i++) {
        std::vector<int> row;
        for (int j=0; j<cols; j++) {
            row.push_back(NOT_WORKED_OUT);
        }
        memo.push_back(row);
    }
    return memo;
}

// d(i,j) from the comment at the top. a, b and memo are references so the recursion doesn't copy them
inline int editStep(std::string& a,std::string& b,int i,int j,std::vector<std::vector<int>>& memo) {
    if (memo[i][j]!=NOT_WORKED_OUT) {
        return memo[i][j];   // worked out already
    }
    int answer=0;
    if (i==0) {
        answer=j;
    }
    else if (j==0) {
        answer=i;
    }
    else if (a[i-1]==b[j-1]) {
        answer=editStep(a,b,i-1,j-1,memo);
    }
    else {
        int takeOut=editStep(a,b,i-1,j,memo);
        int putIn=editStep(a,b,i,j-1,memo);
        int change=editStep(a,b,i-1,j-1,memo);
        answer=1+smallestOfThree(takeOut,putIn,change);
    }
    memo[i][j]=answer;
    return answer;
}

// letters are compared exactly, so lowercase both words first
inline int editDistance(std::string a,std::string b) {
    std::vector<std::vector<int>> memo=newMemo((int)a.size()+1,(int)b.size()+1);
    return editStep(a,b,(int)a.size(),(int)b.size(),memo);
}

// the whole memo table, for the under the hood panel. table[i][j] = d(i,j)
inline std::vector<std::vector<int>> editTable(std::string a,std::string b) {
    std::vector<std::vector<int>> memo=newMemo((int)a.size()+1,(int)b.size()+1);
    for (int i=0; i<=(int)a.size(); i++) {
        for (int j=0; j<=(int)b.size(); j++) {
            editStep(a,b,i,j,memo);
        }
    }
    return memo;
}

// the word in words that's closest to word, if it's at most maxDistance edits away, otherwise "".
// on a tie the earlier word wins. two words whose lengths differ by more than maxDistance
// can't be close enough (each extra letter is an edit), so those get skipped without working anything out
inline std::string closest(std::string word,std::vector<std::string> words,int maxDistance) {
    std::string best="";
    int bestDistance=maxDistance+1;
    for (int i=0; i<(int)words.size(); i++) {
        int lengthGap=(int)words[i].size()-(int)word.size();
        if (lengthGap<0) {
            lengthGap=-lengthGap;
        }
        if (lengthGap>maxDistance) {
            continue;
        }
        int d=editDistance(word,words[i]);
        if (d<bestDistance) {
            best=words[i];
            bestDistance=d;
        }
    }
    return best;
}
