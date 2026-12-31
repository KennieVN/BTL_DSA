// web_bridge.cpp - CẦU NỐI cho bản demo web (WebAssembly).
// File này KHÔNG sửa code của nhóm: chỉ gọi lại các hàm có sẵn trong
// common.cpp, hash.cpp, BFS.cpp, DIJKSTRA.cpp, Astar.cpp, DuongThu2.cpp, trie_avl.cpp, tv5.cpp
// rồi đổi kết quả sang chuỗi JSON để giao diện HTML/JS hiển thị.
// main.cpp (menu console) không được biên dịch vào bản web, nên vẫn dùng như cũ.
#include <sstream>
#include <iostream>
#include <string>
#include "common.h"
#include "hash.h"
#include "timduong.h"
#include "trie_avl.h"
#include "tv5.h"
#include "ghi_heap.h"
#include <algorithm>
using namespace std;

static DoThi g;
static BangBamTram bb;
static CayTrie trie;
static CayAVL avl;
static vector<string> dsMaTuyen;
static vector<vector<string>> dsTramTuyen;
static string out;                       // chuỗi trả về cho JS (giữ sống tới lần gọi sau)

// ---- tiện ích JSON ----
static string q(const string& s) {
    string r = "\"";
    for (unsigned char c : s) {
        if (c == '"' || c == '\\') { r += '\\'; r += c; }
        else if (c == '\n') r += "\\n";
        else if (c == '\r') {}
        else if (c < 0x20) r += ' ';
        else r += c;
    }
    return r + "\"";
}
static string so(double x) { ostringstream o; o << x; return o.str(); }

// Các hàm của nhóm in thẳng ra cout -> gom lại thành chuỗi
struct BatCout {
    ostringstream buf; streambuf* cu;
    BatCout() { cu = cout.rdbuf(buf.rdbuf()); }
    ~BatCout() { cout.rdbuf(cu); }
    string lay() { return buf.str(); }
};

static string ketQuaJSON(const string& ten, const KetQua& kq) {
    string r = "{\"ten\":" + q(ten) + ",\"co\":" + (kq.co ? "true" : "false") +
               ",\"soChang\":" + to_string(kq.soChang) + ",\"phut\":" + so(kq.phut) +
               ",\"duyet\":" + to_string(kq.duyet) + ",\"duong\":[";
    for (size_t i = 0; i < kq.duong.size(); i++) r += (i ? "," : "") + to_string(kq.duong[i]);
    return r + "]}";
}

static string banGhiJSON(bool co, const BanGhiTram& r, int buoc) {
    if (!co) return "{\"timThay\":false,\"buoc\":" + to_string(buoc) + "}";
    int idx = g.idx.count(r.maTram) ? g.idx.at(r.maTram) : -1;
    return "{\"timThay\":true,\"ma\":" + q(r.maTram) + ",\"ten\":" + q(r.tenTram) +
           ",\"idx\":" + to_string(idx) + ",\"buoc\":" + to_string(buoc) + "}";
}

static string vietHoa(string s) { for (char& c : s) c = toupper((unsigned char)c); return s; }

extern "C" {

// Nạp lại toàn bộ dữ liệu từ tram.csv, canh.csv, tuyen.csv (giống đầu hàm main)
int web_napDuLieu() {
    g = DoThi();
    if (!docDoThi(g, "tram.csv", "canh.csv", "tuyen.csv")) return 0;
    vector<string> dsMaTram, dsTenTram;
    dsMaTuyen.clear(); dsTramTuyen.clear();
    for (const Tram& t : g.tram) { dsMaTram.push_back(t.ma); dsTenTram.push_back(t.ten); }
    for (const Tuyen& t : g.tuyen) {
        dsMaTuyen.push_back(t.ma);
        vector<string> cacTram;
        for (int v : t.tram) cacTram.push_back(g.tram[v].ma);
        dsTramTuyen.push_back(cacTram);
    }
    bb = BangBamTram();
    khoiTaoBangBam(bb, dsMaTram, dsTenTram);
    giaiPhongAVL(avl.goc);
    giaiPhongTrie(trie.goc);
    trie.goc = new NodeTrie();
    khoiTaoTrieVaAVL(trie, avl, g);
    return 1;
}

// Toàn bộ đồ thị: trạm, cạnh, tuyến
const char* web_doThi() {
    string r = "{\"tram\":[";
    for (int i = 0; i < g.n; i++) {
        const Tram& t = g.tram[i];
        r += (i ? "," : "") + string("{\"ma\":") + q(t.ma) + ",\"ten\":" + q(t.ten) +
             ",\"vido\":" + so(t.vido) + ",\"kinhdo\":" + so(t.kinhdo) + "}";
    }
    r += "],\"canh\":[";
    bool dau = true;
    for (int u = 0; u < g.n; u++)
        for (const Canh& c : g.adj[u]) {
            if (c.den < u) continue;                 // đường hai chiều: chỉ lấy một lần
            r += (dau ? "" : ",") + string("{\"u\":") + to_string(u) + ",\"v\":" + to_string(c.den) +
                 ",\"km\":" + so(c.km) + ",\"phut\":" + so(c.phut) + ",\"tuyen\":" + q(c.tuyen) + "}";
            dau = false;
        }
    r += "],\"tuyen\":[";
    for (size_t i = 0; i < g.tuyen.size(); i++) {
        r += (i ? "," : "") + string("{\"ma\":") + q(g.tuyen[i].ma) + ",\"tram\":[";
        for (size_t j = 0; j < g.tuyen[i].tram.size(); j++) r += (j ? "," : "") + to_string(g.tuyen[i].tram[j]);
        r += "]}";
    }
    out = r + "]}";
    return out.c_str();
}

// Menu 2: chạy cả 4 thuật toán giống menuTimDuong
const char* web_timDuong(int bd, int dich) {
    if (bd < 0 || dich < 0 || bd >= g.n || dich >= g.n) { out = "[]"; return out.c_str(); }
    out = "[" + ketQuaJSON("BFS (it chang nhat)", bfs(g, bd, dich)) + "," +
          ketQuaJSON("Dijkstra (nhanh nhat)", dijkstra(g, bd, dich)) + "," +
          ketQuaJSON("A* (nhanh nhat, co dinh huong)", astar(g, bd, dich)) + "," +
          ketQuaJSON("Duong du phong", duongThu2(g, bd, dich)) + "]";
    return out.c_str();
}

// Menu 3: kieu 1 = theo mã, 2 = theo tên, 3 = các tuyến đi qua trạm
const char* web_traCuu(int kieu, const char* nhapC) {
    string nhap = nhapC;
    BanGhiTram r; int buoc = 0; bool co = false;
    if (kieu == 1) co = traCuuTheoMa(bb, vietHoa(nhap), r, buoc);
    else if (kieu == 2) co = traCuuTheoTen(bb, nhap, r, buoc);
    else {
        co = traCuuTheoMa(bb, vietHoa(nhap), r, buoc) || traCuuTheoTen(bb, nhap, r, buoc);
        string vanBan;
        if (co) { BatCout bat; traCuuTuyenQuaTram(bb, r.maTram, dsMaTuyen, dsTramTuyen); vanBan = bat.lay(); }
        string j = banGhiJSON(co, r, buoc);
        j.pop_back();
        out = j + ",\"vanBan\":" + q(vanBan) + "}";
        return out.c_str();
    }
    out = banGhiJSON(co, r, buoc);
    return out.c_str();
}

// Menu 4.1: gợi ý tên trạm bằng Trie
const char* web_goiY(const char* tuKhoa) {
    vector<int> ds = goiYTheoTienTo(trie, tuKhoa);
    out = "[";
    for (size_t i = 0; i < ds.size(); i++) out += (i ? "," : "") + to_string(ds[i]);
    out += "]";
    return out.c_str();
}

// Menu 4.2: danh sách A -> Z bằng AVL (bắt chữ in ra rồi đổi mã trạm -> số thứ tự)
const char* web_dsAZ() {
    string s;
    { BatCout bat; duyetTheoTenAZ(avl, g); s = bat.lay(); }
    istringstream in(s); string dong, ma;
    out = "["; bool dau = true;
    while (getline(in, dong)) {
        istringstream d(dong);
        if (!(d >> ma) || !g.idx.count(ma)) continue;
        out += (dau ? "" : ",") + to_string(g.idx[ma]); dau = false;
    }
    out += "]";
    return out.c_str();
}

// Thống kê bảng băm (in ra cout -> trả về chữ)
const char* web_thongKeBam() {
    BatCout bat; inThongKeBangBam(bb); out = bat.lay();
    return out.c_str();
}

}

// ---- Xem thuật toán chạy từng bước ----
// Mỗi bước: trạm được lấy ra xét (u) và các trạm được đưa thêm vào hàng đợi ngay sau đó (them)
static string buocJSON(const vector<pair<int, vector<int>>>& buoc) {
    string r = "[";
    for (size_t i = 0; i < buoc.size(); i++) {
        r += (i ? "," : "") + string("{\"u\":") + to_string(buoc[i].first) + ",\"them\":[";
        for (size_t j = 0; j < buoc[i].second.size(); j++) r += (j ? "," : "") + to_string(buoc[i].second[j]);
        r += "]}";
    }
    return r + "]";
}

// Dijkstra, A*: đọc nhật ký push/pop của chính HeapNho trong lúc hàm của nhóm chạy.
// Bản ghi pop cũ (core bỏ qua bằng "continue") được nhận ra vì điểm ưu tiên khác lần push mới nhất của trạm đó.
static vector<pair<int, vector<int>>> buocTuHeap(int bd, int& batDau) {
    vector<pair<int, vector<int>>> buoc;
    map<int, double> moiNhat;
    batDau = bd;
    for (const SuKienHeap& e : nhatKyHeap) {
        if (e.loai == '+') {
            moiNhat[e.tram] = e.uuTien;
            if (!buoc.empty()) buoc.back().second.push_back(e.tram);
        } else if (moiNhat.count(e.tram) && moiNhat[e.tram] == e.uuTien) {
            buoc.push_back({e.tram, {}});
        }                                           // còn lại: pop bản ghi cũ, core bỏ qua nên ta cũng bỏ
    }
    return buoc;
}

// BFS (queue của thư viện): thứ tự lấy ra lấy từ chính hàm bfs của nhóm.
// bfs(bd, v) dừng đúng lúc lấy v ra, nên kq.duyet chính là thứ tự của v trong lần chạy.
static vector<pair<int, vector<int>>> buocBFS(int bd, int dich, int soDuyet) {
    vector<pair<int, int>> thuTu;
    for (int v = 0; v < g.n; v++) {
        KetQua k = bfs(g, bd, v);
        if (k.co && k.duyet <= soDuyet) thuTu.push_back({k.duyet, v});
    }
    sort(thuTu.begin(), thuTu.end());
    vector<char> daThay(g.n, 0);
    daThay[bd] = 1;
    vector<pair<int, vector<int>>> buoc;
    for (auto& p : thuTu) {
        int u = p.second;
        vector<int> them;
        if (u != dich)
            for (const Canh& c : g.adj[u]) if (!daThay[c.den]) { daThay[c.den] = 1; them.push_back(c.den); }
        buoc.push_back({u, them});
    }
    return buoc;
}

extern "C" const char* web_buoc(int bd, int dich) {
    if (bd < 0 || dich < 0 || bd >= g.n || dich >= g.n) { out = "{}"; return out.c_str(); }
    int x;
    KetQua kb = bfs(g, bd, dich);
    string r = "{\"bfs\":{\"kq\":" + ketQuaJSON("BFS", kb) + ",\"buoc\":" + buocJSON(buocBFS(bd, dich, kb.duyet)) + "}";
    nhatKyHeap.clear();
    KetQua kd = dijkstra(g, bd, dich);
    r += ",\"dijkstra\":{\"kq\":" + ketQuaJSON("Dijkstra", kd) + ",\"buoc\":" + buocJSON(buocTuHeap(bd, x)) + "}";
    nhatKyHeap.clear();
    KetQua ka = astar(g, bd, dich);
    r += ",\"astar\":{\"kq\":" + ketQuaJSON("A*", ka) + ",\"buoc\":" + buocJSON(buocTuHeap(bd, x)) + "}";
    nhatKyHeap.clear();
    KetQua k2 = duongThu2(g, bd, dich);
    nhatKyHeap.clear();
    out = r + ",\"duPhong\":" + ketQuaJSON("Duong du phong", k2) + "}";
    return out.c_str();
}

// ==================== PHẦN TV5 (tv5.cpp): sắp xếp, tìm nhị phân, thực nghiệm ====================
extern "C" {

// Danh sách trạm đã sắp: tt = 0 Merge, 1 Quick, 2 Heap
const char* web_tv5SapTram(int tieuChi, int tt) {
    long long ss = 0;
    vector<int> a = sapXepTram(g, tieuChi, tt, ss);
    out = "{\"ss\":" + to_string(ss) + ",\"gan\":" + to_string(soGan) + ",\"ds\":[";
    for (size_t i = 0; i < a.size(); i++)
        out += (i ? "," : "") + string("{\"i\":") + to_string(a[i]) + ",\"soTuyen\":" + to_string(soTuyenQuaTram(g, a[i])) +
               ",\"soKe\":" + to_string(g.adj[a[i]].size()) + "}";
    out += "]}";
    return out.c_str();
}

const char* web_tv5SapTuyen(int tieuChi, int tt) {
    long long ss = 0;
    vector<int> a = sapXepTuyen(g, tieuChi, tt, ss);
    out = "{\"ss\":" + to_string(ss) + ",\"gan\":" + to_string(soGan) + ",\"ds\":[";
    for (size_t i = 0; i < a.size(); i++) {
        const Tuyen& t = g.tuyen[a[i]];
        out += (i ? "," : "") + string("{\"ma\":") + q(t.ma) + ",\"soTram\":" + to_string(t.tram.size()) +
               ",\"phut\":" + so(phutCuaTuyen(g, t)) + ",\"tram\":[";
        for (size_t j = 0; j < t.tram.size(); j++) out += (j ? "," : "") + to_string(t.tram[j]);
        out += "]}";
    }
    out += "]}";
    return out.c_str();
}

const char* web_tv5SapDuong(int bd, int tieuChi, int tt) {
    if (bd < 0 || bd >= g.n) { out = "{\"ss\":0,\"ds\":[]}"; return out.c_str(); }
    long long ss = 0;
    vector<DuongDaTim> ds = sapXepDuongDi(g, bd, tieuChi, tt, ss);
    out = "{\"ss\":" + to_string(ss) + ",\"gan\":" + to_string(soGan) + ",\"ds\":[";
    for (size_t i = 0; i < ds.size(); i++)
        out += (i ? "," : "") + string("{\"den\":") + to_string(ds[i].den) + ",\"phut\":" + so(ds[i].kq.phut) +
               ",\"soChang\":" + to_string(ds[i].kq.soChang) + "}";
    out += "]}";
    return out.c_str();
}

// Tìm một trạm (mã hoặc tên) bằng nhị phân và bằng bảng băm của TV3, trả về số bước của mỗi cách
const char* web_tv5Tim(const char* nhapC) {
    string nhap = nhapC;
    BangNhiPhan b;
    taoBangNhiPhan(g, b);
    int b1 = 0, b2 = 0, h1 = 0, h2 = 0;
    int v = timNhiPhanTheoMa(g, b, nhap, b1);
    if (v < 0) v = timNhiPhanTheoTen(g, b, nhap, b2);
    BanGhiTram r;
    bool co = traCuuTheoMa(bb, vietHoa(nhap), r, h1);
    if (!co) co = traCuuTheoTen(bb, nhap, r, h2);
    int w = co && g.idx.count(r.maTram) ? g.idx.at(r.maTram) : -1;
    out = "{\"np\":{\"i\":" + to_string(v) + ",\"buoc\":" + to_string(b1 + b2) + "},\"bam\":{\"i\":" + to_string(w) +
          ",\"buoc\":" + to_string(h1 + h2) + "},\"n\":" + to_string(g.n) + "}";
    return out.c_str();
}

const char* web_tv5TNSapXep(int kieu) {
    vector<DongSapXep> ds = thucNghiemSapXep({1000, 5000, 10000, 25000, 50000, 100000}, kieu);
    out = "[";
    for (size_t i = 0; i < ds.size(); i++) {
        const DongSapXep& d = ds[i];
        out += (i ? "," : "") + string("{\"n\":") + to_string(d.n) + ",\"y\":[" + so(d.ms[0]) + "," + so(d.ms[1]) + "," + so(d.ms[2]) +
               "],\"ss\":[" + to_string(d.soSoSanh[0]) + "," + to_string(d.soSoSanh[1]) + "," + to_string(d.soSoSanh[2]) +
               "],\"gan\":[" + to_string(d.soGan[0]) + "," + to_string(d.soGan[1]) + "," + to_string(d.soGan[2]) + "],\"dung\":" + (d.dung[0] && d.dung[1] && d.dung[2] ? "true" : "false") + "}";
    }
    out += "]";
    return out.c_str();
}

const char* web_tv5TNTimDuong() {
    vector<DongTimDuong> ds = thucNghiemTimDuong({100, 500, 1000, 2000, 3500, 5000}, 200);
    out = "[";
    for (size_t i = 0; i < ds.size(); i++) {
        const DongTimDuong& d = ds[i];
        out += (i ? "," : "") + string("{\"n\":") + to_string(d.n) + ",\"canh\":" + to_string(d.soCanh) +
               ",\"y\":[" + so(d.us[0]) + "," + so(d.us[1]) + "," + so(d.us[2]) + "],\"duyet\":[" +
               so(d.duyet[0]) + "," + so(d.duyet[1]) + "," + so(d.duyet[2]) + "],\"sai\":" + to_string(d.saiPhut) + "}";
    }
    out += "]";
    return out.c_str();
}

const char* web_tv5TNTimKiem() {
    vector<DongTimKiem> ds = thucNghiemTimKiem({100, 1000, 5000, 10000, 25000, 50000});
    out = "[";
    for (size_t i = 0; i < ds.size(); i++) {
        const DongTimKiem& d = ds[i];
        out += (i ? "," : "") + string("{\"n\":") + to_string(d.n) + ",\"y\":[" + so(d.ns[0]) + "," + so(d.ns[1]) + "," + so(d.ns[2]) +
               "],\"buoc\":[" + so(d.buoc[0]) + "," + so(d.buoc[1]) + "," + so(d.buoc[2]) + "]}";
    }
    out += "]";
    return out.c_str();
}

const char* web_tv5KiemThu() {
    KetQuaKiemThu k = kiemThuHangLoat(g);
    out = "{\"soCa\":" + to_string(k.soCa) + ",\"dat\":" + to_string(k.dat) + ",\"loi\":[";
    for (size_t i = 0; i < k.loi.size(); i++) out += (i ? "," : "") + q(k.loi[i]);
    out += "]}";
    return out.c_str();
}

}
