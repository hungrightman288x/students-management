#pragma once
#include <vector>
using namespace std;

// Min heap tren mang, dung cho moi kieu phan tu T.
// Less(a, b) tra ve true neu a "nho hon" b; phan tu nho nhat nam o a[0].
// Vi du: GetTopK dung Less so diem tong ket cua dang ky,
// hoc bong dung Less so diem trung binh cua sinh vien.

template <typename T>
void exchange(T& a, T& b){
    T temp = a;
    a = b;
    b = temp;
}

// Vun dong tai nut i trong mang a co n phan tu.
template <typename T>
void MinHeapify(T a[], int n, int i, bool (*Less)(const T&, const T&)){
    int smallest = i;
    int LeftChild = 2 * i + 1;
    int RightChild = 2 * i + 2;

    if(LeftChild < n && Less(a[LeftChild], a[smallest])){
        smallest = LeftChild;
    }
    if(RightChild < n && Less(a[RightChild], a[smallest])){
        smallest = RightChild;
    }

    if(smallest != i){
        exchange(a[smallest], a[i]);
        MinHeapify(a, n, smallest, Less);
    }
}

// Xay min heap tu mang a co n phan tu.
template <typename T>
void MinHeap(T a[], int n, bool (*Less)(const T&, const T&)){
    for(int i = -1 + n/2; i >= 0; i--){
        MinHeapify(a, n, i, Less);
    }
}

// Dua x vao heap chi giu K phan tu lon nhat da gap.
// heap[0] la phan tu nho nhat trong K phan tu do, nen gap phan tu lon hon thi thay heap[0].
template <typename T>
void PushTopK(vector<T>& heap, int K, const T& x, bool (*Less)(const T&, const T&)){
    int n = static_cast<int>(heap.size());

    if(n < K){
        heap.push_back(x);
        if(n + 1 == K){
            MinHeap(heap.data(), K, Less);   // du K phan tu thi xay heap mot lan
        }
    }
    else if(Less(heap[0], x)){
        heap[0] = x;
        MinHeapify(heap.data(), K, 0, Less);
    }
}

// Sap xep cac phan tu da giu tu cao xuong thap (heap sort voi min heap):
// moi luot dua phan tu nho nhat ve cuoi mang.
template <typename T>
void SortDescending(vector<T>& heap, bool (*Less)(const T&, const T&)){
    int n = static_cast<int>(heap.size());

    MinHeap(heap.data(), n, Less);   // phong khi chua du K phan tu nen heap chua duoc xay

    for(int last = n - 1; last > 0; last--){
        exchange(heap[0], heap[last]);
        MinHeapify(heap.data(), last, 0, Less);
    }
}
