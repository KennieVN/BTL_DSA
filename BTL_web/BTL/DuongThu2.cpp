#include "timduong.h"
#include "heap.h"
#include <algorithm>
using namespace std;

// Dijkstra có thêm một đoạn đường bị cấm: không được đi giữa trạm camA và camB (cả hai chiều)
static KetQua dijkstraCam(const DoThi& g, int bd, int dich, int camA, int camB) {
    KetQua kq;
    const double VO_CUC = 1e18;
    vector<double> d(g.n, VO_CUC);
    vector<int> prev(g.n, -1);
    typedef pair<double, int> P;
    HeapNho pq;

    d[bd] = 0;
    pq.push({0, bd});
    while (!pq.empty()) {
        P top = pq.top();
        pq.pop();
        int u = top.second;
        if (top.first > d[u]) continue;
        kq.duyet++;
        if (u == dich) break;
        for (const Canh& c : g.adj[u]) {
            // đoạn u-c.den đang bị cấm thì bỏ qua, như thể nó không tồn tại
            if ((u == camA && c.den == camB) || (u == camB && c.den == camA)) continue;
            double moi = d[u] + c.phut;
            if (moi < d[c.den]) {
                d[c.den] = moi;
                prev[c.den] = u;
                pq.push({moi, c.den});
            }
        }
    }

    if (d[dich] >= VO_CUC) return kq;
    for (int v = dich; v != -1; v = prev[v]) kq.duong.push_back(v);
    reverse(kq.duong.begin(), kq.duong.end());
    kq.co = true;
    kq.soChang = kq.duong.size() - 1;
    kq.phut = d[dich];
    return kq;
}

KetQua duongThu2(const DoThi& g, int bd, int dich) {
    KetQua chinh = dijkstra(g, bd, dich);       // đường nhanh nhất
    KetQua tot;                                  // đường ngắn thứ 2, mặc định là "không có"
    if (!chinh.co) return tot;

    for (size_t i = 0; i + 1 < chinh.duong.size(); i++) {
        // cấm đoạn thứ i của đường chính rồi tìm lại đường nhanh nhất
        KetQua thu = dijkstraCam(g, bd, dich, chinh.duong[i], chinh.duong[i + 1]);
        tot.duyet += thu.duyet;                  // cộng dồn số trạm đã duyệt
        if (thu.co && (!tot.co || thu.phut < tot.phut)) {
            int duyetCu = tot.duyet;
            tot = thu;                           // tìm được đường nhanh hơn, lấy nó
            tot.duyet = duyetCu;
        }
    }
    return tot;
}