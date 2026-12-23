#pragma once
#include <string>
#include <vector>

// Du lieu mau dung ten khong dau. Nhom 26 luon nam cuoi.
inline int InitialGroup(const std::string& name, bool descending) {
    size_t i = name.find_first_not_of(" \t");
    if (i == std::string::npos) return 26;
    char c = name[i];
    if (c >= 'a' && c <= 'z') c = c - 'a' + 'A';
    if (c < 'A' || c > 'Z') return 26;
    return descending ? 'Z' - c : c - 'A';
}

// Dem, tim vi tri dau cua moi nhom, roi chen theo thu tu ban dau.
template <typename T>
void CountingSort(std::vector<T>& a, bool descending, std::string (*nameOf)(const T&)) {
    int count[27] = {};
    int next[27] = {};
    for (const T& item : a) {
        int group = InitialGroup(nameOf(item), descending);
        ++count[group];
    }
    for (int i = 1; i < 27; ++i) next[i] = next[i - 1] + count[i - 1];

    std::vector<T> result(a.size());
    for (const T& item : a) {
        int group = InitialGroup(nameOf(item), descending);
        result[next[group]] = item;
        ++next[group];
    }
    a.swap(result);
}
