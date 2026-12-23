#pragma once
#include <vector>

// Sap xep doan [left, right). Khi bang nhau, lay ben trai truoc.
template <typename T>
void MergeRange(std::vector<T>& a, std::vector<T>& temp, int left, int right,
                bool (*before)(const T&, const T&)) {
    if (right - left < 2) return;
    int mid = left + (right - left) / 2;
    MergeRange(a, temp, left, mid, before);
    MergeRange(a, temp, mid, right, before);

    int i = left, j = mid;
    for (int k = left; k < right; ++k) {
        if (i == mid || (j < right && before(a[j], a[i]))) {
            temp[k] = a[j++];
        } else {
            temp[k] = a[i++];
        }
    }
    for (int k = left; k < right; ++k) a[k] = temp[k];
}

template <typename T> void MergeSort(std::vector<T>& a, bool (*before)(const T&, const T&)) {
    std::vector<T> temp(a.size());
    MergeRange(a, temp, 0, static_cast<int>(a.size()), before);
}
