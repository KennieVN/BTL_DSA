#include "timduong.h"
#include <queue>
#include <algorithm>
using namespace std;

KetQua bfs(const DoThi& g, int bd, int dich) {
    KetQua kq;                              // mặc định: co = false, duyet = 0
    vector<int> dist(g.n, -1), prev(g.n, -1);
    queue<int> q;
    dist[bd] = 0;
    q.push(bd);

    while (!q.empty()) {
        int u = q.front();
        q.pop();
        kq.duyet++;                         // đếm số trạm đã lấy ra xét
        if (u == dich) break;               // tới đích thì dừng luôn
        for (const Canh& c : g.adj[u]) {    // duyệt các đoạn đường đi ra từ u
            if (dist[c.den] == -1) {        // trạm bên kia chưa thăm
                dist[c.den] = dist[u] + 1;
                prev[c.den] = u;            // ghi nhớ: đến c.den từ u
                q.push(c.den);
            }
        }
    }

    if (dist[dich] == -1) return kq;        // không tới được, kq.co vẫn là false

    for (int v = dich; v != -1; v = prev[v]) kq.duong.push_back(v);
    reverse(kq.duong.begin(), kq.duong.end());   // đảo thành điểm đi -> đích
    kq.co = true;
    kq.soChang = dist[dich];
    kq.phut = tinhPhut(g, kq.duong);        // BFS chỉ đếm chặng, nên tính thêm số phút
    return kq;
}