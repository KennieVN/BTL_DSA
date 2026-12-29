#include "common.h"
#include <fstream>
#include <sstream>

// Tach mot dong thanh cac cot
vector<string> tach(string dong, char dau) {
    if (!dong.empty() && dong.back() == '\r') dong.pop_back();

    vector<string> cot;
    stringstream ss(dong);
    string x;

    while (getline(ss, x, dau)) {
        cot.push_back(x);
    }

    return cot;
}
// Doc du lieu do thi tu 3 file
bool docDoThi(DoThi& g, const string& fTram,
              const string& fCanh, const string& fTuyen) {
    ifstream f1(fTram);
    ifstream f2(fCanh);
    ifstream f3(fTuyen);

    if (!f1.is_open() || !f2.is_open() || !f3.is_open()) {
        return false;
    }

    string dong;

    // 1. Doc danh sach tram
    getline(f1, dong); 

    while (getline(f1, dong)) {
        if (dong.empty() || dong == "\r") continue; // Bo qua dong trong

        vector<string> c = tach(dong, ',');

        string ma = c[0];

        g.idx[ma] = g.tram.size();

        Tram t = {c[0], c[1], stod(c[2]), stod(c[3])};
        g.tram.push_back(t);
    }

    g.n = g.tram.size();
    g.adj.resize(g.n);

    // 2. Doc danh sach canh
    getline(f2, dong);

    while (getline(f2, dong)) {
        if (dong.empty() || dong == "\r") continue;

        vector<string> c = tach(dong, ',');

        int u = g.idx[c[0]];
        int v = g.idx[c[1]];

        double km = stod(c[3]);
        double phut = stod(c[5]);

        Canh a = {v, km, phut, c[2]};
        Canh b = {u, km, phut, c[2]};

        g.adj[u].push_back(a);
        g.adj[v].push_back(b);
    }

    // 3. Doc danh sach tuyen
    getline(f3, dong);

    while (getline(f3, dong)) {
        if (dong.empty() || dong == "\r") continue;

        vector<string> c = tach(dong, ',');

        Tuyen t;
        t.ma = c[0];

        vector<string> dsTram = tach(c[1], '|');

        for (string ma : dsTram) {
            t.tram.push_back(g.idx[ma]);
        }

        g.tuyen.push_back(t);
    }

    return true;
}

// Tinh tong thoi gian di chuyen
double tinhPhut(const DoThi& g, const vector<int>& duong) {
    double tong = 0;

    for (int i = 1; i < (int)duong.size(); i++) {
        int u = duong[i - 1];
        int v = duong[i];

        for (Canh c : g.adj[u]) {
            if (c.den == v) {
                tong += c.phut;
                break;
            }
        }
    }

    return tong;
}