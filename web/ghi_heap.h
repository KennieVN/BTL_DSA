// ghi_heap.h - CHỈ dùng cho bản web, được chèn khi biên dịch bằng cờ "-include ghi_heap.h".
// Không sửa heap.h hay file .cpp nào của nhóm: chỉ "bọc" HeapNho để ghi lại mỗi lần push/pop,
// nhờ đó trang web biết chính xác Dijkstra và A* của nhóm đã lấy trạm nào ra theo thứ tự nào.
// Hành vi của heap giữ nguyên 100% (gọi lại đúng hàm push/pop gốc).
#pragma once
#include <vector>
#include <utility>
#include "heap.h"

struct SuKienHeap { char loai; double uuTien; int tram; };   // loai: '+' = push, '-' = pop
inline std::vector<SuKienHeap> nhatKyHeap;

class HeapNhoGhi : public HeapNho {
public:
    void push(std::pair<double, int> x) { nhatKyHeap.push_back({'+', x.first, x.second}); HeapNho::push(x); }
    void pop() { auto t = top(); nhatKyHeap.push_back({'-', t.first, t.second}); HeapNho::pop(); }
};
#define HeapNho HeapNhoGhi
