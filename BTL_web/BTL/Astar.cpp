#include "timduong.h"
#include <queue>
#include <algorithm>
#include <cmath>
#include "heap.h"
using namespace std;

// Khoảng cách chim bay (km) giữa hai điểm theo tọa độ (công thức haversine)
static double chimBay(double vi1, double kd1, double vi2, double kd2) {
    const double PI = 3.14159265358979323846;       
    const double R = 6371.0;                        // bán kính Trái Đất (km)
    double dp = (vi2 - vi1) * PI / 180.0;           // đổi độ sang radian
    double dl = (kd2 - kd1) * PI / 180.0;
    double a = sin(dp / 2) * sin(dp / 2) +
               cos(vi1 * PI / 180.0) * cos(vi2 * PI / 180.0) *
               sin(dl / 2) * sin(dl / 2);
    return 2 * R * asin(sqrt(a));
}

// h(v) = số phút ước lượng còn lại từ trạm v tới đích
static double uocLuong(const DoThi& g, int v, int dich) {
    return 1.5 * chimBay(g.tram[v].vido, g.tram[v].kinhdo, g.tram[dich].vido, g.tram[dich].kinhdo);
}

KetQua astar(const DoThi& g, int bd, int dich) {
    KetQua kq;
    const double VO_CUC = 1e18;
    vector<double> d(g.n, VO_CUC);      // d[v] = số phút thật đã đi từ bd tới v
    vector<int> prev(g.n, -1);

    // Phần tử: (d + h, trạm). Ưu tiên trạm có d + h NHỎ NHẤT

            // typedef pair<double, int> P;
            // priority_queue<P, vector<P>, greater<P>> pq;

    typedef pair<double, int> P;
    HeapNho pq;

    d[bd] = 0;
    pq.push({uocLuong(g, bd, dich), bd});

    while (!pq.empty()) {
        P top = pq.top();
        pq.pop();
        int u = top.second;

        // bản ghi cũ: điểm ưu tiên ghi lúc xếp hàng lớn hơn điểm hiện tại của u
        if (top.first > d[u] + uocLuong(g, u, dich) + 1e-9) continue;
        kq.duyet++;
        if (u == dich) break;

        for (const Canh& c : g.adj[u]) {
            double moi = d[u] + c.phut;             // số phút thật tới c.den qua u
            if (moi < d[c.den]) {
                d[c.den] = moi;
                prev[c.den] = u;
                pq.push({moi + uocLuong(g, c.den, dich), c.den});   // d + h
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

