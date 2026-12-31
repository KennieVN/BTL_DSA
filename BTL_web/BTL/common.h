// KIỂU DỮ LIỆU DÙNG CHUNG CỦA CẢ NHÓM - muốn sửa thì báo TV1
#pragma once
#include <string>
#include <vector>
#include <map>
using namespace std;

struct Tram {
    string ma, ten;
    double vido, kinhdo;            // tọa độ (A* dùng)
};

struct Canh {
    int den;                        // số thứ tự trạm ở đầu bên kia
    double km, phut;
    string tuyen;                   // "8", hoặc "3-9" nếu nhiều tuyến đi chung
};

struct Tuyen {
    string ma;
    vector<int> tram;               // số thứ tự các trạm theo thứ tự đi qua
};

struct DoThi {
    int n = 0;                      // số trạm
    vector<Tram> tram;
    map<string, int> idx;           // mã trạm -> số thứ tự
    vector<vector<Canh>> adj;       // danh sách kề (đường hai chiều)
    vector<Tuyen> tuyen;
};

// Kết quả chung cho BFS, Dijkstra, A*
struct KetQua {
    bool co = false;                // có đường đi hay không
    vector<int> duong;              // các trạm từ điểm đi đến đích
    int soChang = 0;
    double phut = 0;
    int duyet = 0;                  // số trạm đã duyệt
};

bool docDoThi(DoThi& g, const string& fTram, const string& fCanh, const string& fTuyen);
double tinhPhut(const DoThi& g, const vector<int>& duong);
