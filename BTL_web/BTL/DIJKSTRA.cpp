#include "timduong.h"
#include <queue>
#include <algorithm>
using namespace std;
#include "heap.h"

//          Đề BTL yêu cầu cấu trúc dữ liệu tự cài
// nên priority_queue ở đây chỉ để hiểu Dijkstra trước. Khi chạy đúng, ta sẽ thay bằng heap tự viết.

KetQua dijkstra(const DoThi& g, int bd, int dich) {
    KetQua kq;
    const double VO_CUC = 1e18;                 // "rất lớn" = chưa biết đường tới
    vector<double> d(g.n, VO_CUC);              // d[v] = số phút ngắn nhất đã biết từ bd tới v
    vector<int> prev(g.n, -1);                  // prev[v] = đến v từ trạm nào

    // Hàng đợi ưu tiên: mỗi phần tử là (số phút, trạm), phần tử NHỎ NHẤT ra trước

            // typedef pair<double, int> P;
            //priority_queue<P, vector<P>, greater<P>> pq;
            
    typedef pair<double, int> P;
    HeapNho pq;                         // heap tự viết thay cho priority_queue

    d[bd] = 0;                                  // từ điểm đi đến chính nó mất 0 phút
    pq.push({0, bd});

    while (!pq.empty()) {
        P top = pq.top();                       // lấy trạm có tổng thời gian nhỏ nhất
        pq.pop();
        double t = top.first;
        int u = top.second;

        if (t > d[u]) continue;                 // bản ghi cũ (đã có đường tốt hơn), bỏ qua
        kq.duyet++;                             // đếm số trạm thật sự được xét
        if (u == dich) break;                   // lấy ra đích là đã chắc chắn nhanh nhất

        for (const Canh& c : g.adj[u]) {        // xét từng đoạn đường đi ra từ u
            double moi = d[u] + c.phut;         // đi tới c.den qua u mất bao lâu
            if (moi < d[c.den]) {               // nhanh hơn đường đã biết?-chỉ cập nhật khi tìm được đường nhanh hơn
                d[c.den] = moi;                 // cập nhật
                prev[c.den] = u;                // ghi nhớ: đến c.den từ u
                pq.push({moi, c.den});          // xếp vào hàng đợi
            }
        }
    }

    if (d[dich] >= VO_CUC) return kq;           // không tới được

    for (int v = dich; v != -1; v = prev[v]) kq.duong.push_back(v);
    reverse(kq.duong.begin(), kq.duong.end());
    kq.co = true;
    kq.soChang = kq.duong.size() - 1;           // số trạm trừ 1 = số chặng
    kq.phut = d[dich];
    return kq;
} 