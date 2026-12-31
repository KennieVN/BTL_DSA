#pragma once
#include <vector>
#include <utility>

// Heap nhỏ nhất: mỗi phần tử là (điểm ưu tiên, số thứ tự trạm)
class HeapNho {
    std::vector<std::pair<double, int>> a;        // mảng lưu cây heap

public:
    bool empty() const { return a.empty(); }

    std::pair<double, int> top() const { return a[0]; }      // phần tử nhỏ nhất luôn ở vị trí 0

    void push(std::pair<double, int> x) {
        a.push_back(x);                 // bỏ vào cuối mảng
        int i = a.size() - 1;
        while (i > 0) {                 // cho nổi lên
            int cha = (i - 1) / 2;
            if (a[cha] <= a[i]) break;  // cha đã nhỏ hơn thì dừng
            std::swap(a[cha], a[i]);    // ngược lại đổi chỗ với cha
            i = cha;
        }
    }

    void pop() {
        if (a.empty()) return;          // tránh Undefined Behavior khi heap rỗng
        a[0] = a.back();                // đưa phần tử cuối lên gốc
        a.pop_back();
        int i = 0, n = a.size();
        while (true) {                  // cho chìm xuống
            int trai = 2 * i + 1, phai = 2 * i + 2, nho = i;
            if (trai < n && a[trai] < a[nho]) nho = trai;   // con trái nhỏ hơn?
            if (phai < n && a[phai] < a[nho]) nho = phai;   // con phải còn nhỏ hơn nữa?
            if (nho == i) break;        // cả hai con đều lớn hơn: xong
            std::swap(a[nho], a[i]);
            i = nho;
        }
    }
};
