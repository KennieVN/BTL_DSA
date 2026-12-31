// Phần của TV5: sắp xếp, tìm kiếm nhị phân, thực nghiệm, kiểm thử hàng loạt.
// Chỉ GỌI LẠI hàm có sẵn của nhóm (docDoThi, bfs, dijkstra, astar, duongThu2, tinhPhut,
// chuanHoaTen, khoiTaoBangBam, traCuuTheoMa, traCuuTheoTen), không sửa file nào khác.
#ifdef _WIN32
#include <windows.h>
#endif
#include "tv5.h"
#include "timduong.h"
#include "hash.h"
#include <iostream>
#include <iomanip>
#include <fstream>
#include <sstream>
#include <chrono>
#include <random>
#include <cmath>
#include <cctype>
#include <algorithm>
using namespace std;

typedef chrono::steady_clock DongHo;
static double msTu(DongHo::time_point t0) {
    return chrono::duration<double, milli>(DongHo::now() - t0).count();
}

const char* tenThuatToanSapXep(int tt) {
    static const char* ten[] = {"Merge sort", "Quick sort", "Heap sort"};
    return ten[tt < 0 || tt > 2 ? 0 : tt];
}
const char* tenTieuChiTram(int tc) {
    static const char* ten[] = {"ma tram", "ten tram (A-Z)", "so tuyen di qua", "so tram ke"};
    return ten[tc < 0 || tc > 3 ? 0 : tc];
}
const char* tenTieuChiTuyen(int tc) {
    static const char* ten[] = {"so tram", "tong so phut"};
    return ten[tc < 0 || tc > 1 ? 0 : tc];
}

// ==================== SẮP XẾP DỮ LIỆU CỦA ĐỀ TÀI ====================
int soTuyenQuaTram(const DoThi& g, int v) {
    int dem = 0;
    for (const Tuyen& t : g.tuyen)
        for (int x : t.tram) if (x == v) { dem++; break; }
    return dem;
}

vector<int> sapXepTram(const DoThi& g, int tieuChi, int tt, long long& soSoSanh) {
    vector<int> a(g.n);
    for (int i = 0; i < g.n; i++) a[i] = i;
    // tính trước khóa của từng trạm để mỗi lần so sánh chỉ là so 2 giá trị
    vector<string> khoaChu(g.n);
    vector<int> khoaSo(g.n, 0);
    for (int i = 0; i < g.n; i++) {
        if (tieuChi == 0) khoaChu[i] = g.tram[i].ma;
        else if (tieuChi == 1) khoaChu[i] = chuanHoaTen(g.tram[i].ten);
        else if (tieuChi == 2) khoaSo[i] = soTuyenQuaTram(g, i);
        else khoaSo[i] = g.adj[i].size();
    }
    soSoSanh = 0;
    if (tieuChi <= 1)
        sapXep(a, tt, [&](int x, int y) { return khoaChu[x] < khoaChu[y]; }, soSoSanh);
    else   // nhiều trước; bằng nhau thì theo mã cho dễ đọc
        sapXep(a, tt, [&](int x, int y) {
            if (khoaSo[x] != khoaSo[y]) return khoaSo[x] > khoaSo[y];
            return g.tram[x].ma < g.tram[y].ma; }, soSoSanh);
    return a;
}

double phutCuaTuyen(const DoThi& g, const Tuyen& t) {
    return tinhPhut(g, t.tram);              // hàm của TV1: cộng số phút các chặng liên tiếp
}

vector<int> sapXepTuyen(const DoThi& g, int tieuChi, int tt, long long& soSoSanh) {
    int m = g.tuyen.size();
    vector<int> a(m);
    vector<double> khoa(m);
    for (int i = 0; i < m; i++) {
        a[i] = i;
        khoa[i] = tieuChi == 0 ? g.tuyen[i].tram.size() : phutCuaTuyen(g, g.tuyen[i]);
    }
    soSoSanh = 0;
    sapXep(a, tt, [&](int x, int y) {
        if (khoa[x] != khoa[y]) return khoa[x] > khoa[y];
        return g.tuyen[x].ma < g.tuyen[y].ma; }, soSoSanh);
    return a;
}

vector<DuongDaTim> sapXepDuongDi(const DoThi& g, int bd, int tieuChi, int tt, long long& soSoSanh) {
    vector<DuongDaTim> ds;
    for (int v = 0; v < g.n; v++) {
        if (v == bd) continue;
        KetQua kq = dijkstra(g, bd, v);
        if (kq.co) ds.push_back({v, kq});
    }
    soSoSanh = 0;
    if (tieuChi == 0)
        sapXep(ds, tt, [](const DuongDaTim& x, const DuongDaTim& y) { return x.kq.phut < y.kq.phut; }, soSoSanh);
    else
        sapXep(ds, tt, [](const DuongDaTim& x, const DuongDaTim& y) {
            if (x.kq.soChang != y.kq.soChang) return x.kq.soChang < y.kq.soChang;
            return x.kq.phut < y.kq.phut; }, soSoSanh);
    return ds;
}

// ==================== TÌM KIẾM NHỊ PHÂN ====================
void taoBangNhiPhan(const DoThi& g, BangNhiPhan& b) {
    long long ss;
    b.khoaTen.assign(g.n, "");
    for (int i = 0; i < g.n; i++) b.khoaTen[i] = chuanHoaTen(g.tram[i].ten);
    b.theoMa = sapXepTram(g, 0, 0, ss);      // merge sort theo mã
    b.theoTen = sapXepTram(g, 1, 0, ss);     // merge sort theo tên chuẩn hóa
}

// Tìm trên mảng chỉ số đã sắp; layKhoa(v) trả về khóa của trạm v
template <class F>
static int timNhiPhan(const vector<int>& a, const string& khoa, F layKhoa, int& soBuoc) {
    int l = 0, r = (int)a.size() - 1;
    soBuoc = 0;
    while (l <= r) {
        int m = l + (r - l) / 2;
        soBuoc++;
        const string& k = layKhoa(a[m]);
        if (k == khoa) return a[m];
        if (k < khoa) l = m + 1; else r = m - 1;
    }
    return -1;
}

int timNhiPhanTheoMa(const DoThi& g, const BangNhiPhan& b, const string& ma, int& soBuoc) {
    string M = ma;
    for (char& c : M) c = toupper((unsigned char)c);
    return timNhiPhan(b.theoMa, M, [&](int v) -> const string& { return g.tram[v].ma; }, soBuoc);
}
int timNhiPhanTheoTen(const DoThi& g, const BangNhiPhan& b, const string& ten, int& soBuoc) {
    (void)g;
    return timNhiPhan(b.theoTen, chuanHoaTen(ten), [&](int v) -> const string& { return b.khoaTen[v]; }, soBuoc);
}

// ==================== THỰC NGHIỆM ====================
static double kmChimBay(double vi1, double kd1, double vi2, double kd2) {
    const double PI = 3.14159265358979323846, R = 6371.0;
    double dp = (vi2 - vi1) * PI / 180, dl = (kd2 - kd1) * PI / 180;
    double a = sin(dp / 2) * sin(dp / 2) + cos(vi1 * PI / 180) * cos(vi2 * PI / 180) * sin(dl / 2) * sin(dl / 2);
    return 2 * R * asin(sqrt(a));
}

// Lưới cot x hang trạm cách nhau ~0,6 km, mỗi trạm lệch ngẫu nhiên một chút.
// Nối trạm với bên phải và bên dưới (nên luôn liên thông), thêm đường chéo ngẫu nhiên.
// km đường = chim bay x (1,1..1,4) vì đường phố quanh co; vận tốc 20..40 km/h
// -> số phút >= 1,5 x km chim bay, nên hàm ước lượng của A* (1,5 phút/km) không đánh giá quá cao.
DoThi taoDoThiNgauNhien(int n, unsigned seed) {
    mt19937 rd(seed);
    uniform_real_distribution<double> u01(0, 1);
    DoThi g;
    int cot = max(1, (int)ceil(sqrt((double)n)));
    const double buocVi = 0.0054, buocKinh = 0.0058;
    for (int i = 0; i < n; i++) {
        Tram t;
        char ma[16];
        snprintf(ma, sizeof ma, "N%06d", i + 1);
        t.ma = ma;
        t.ten = "Tram so " + to_string(i + 1);
        t.vido = 20.95 + (i / cot + (u01(rd) - 0.5) * 0.5) * buocVi;
        t.kinhdo = 105.75 + (i % cot + (u01(rd) - 0.5) * 0.5) * buocKinh;
        g.idx[t.ma] = i;
        g.tram.push_back(t);
    }
    g.n = n;
    g.adj.resize(n);
    auto noi = [&](int u, int v) {
        double km = kmChimBay(g.tram[u].vido, g.tram[u].kinhdo, g.tram[v].vido, g.tram[v].kinhdo) * (1.1 + 0.3 * u01(rd));
        double vt = 20 + 20 * u01(rd);
        double phut = km / vt * 60;
        g.adj[u].push_back({v, km, phut, "X"});
        g.adj[v].push_back({u, km, phut, "X"});
    };
    for (int i = 0; i < n; i++) {
        int h = i / cot, c = i % cot;
        if (c + 1 < cot && i + 1 < n) noi(i, i + 1);
        if (i + cot < n) noi(i, i + cot);
        if (c + 1 < cot && i + cot + 1 < n && u01(rd) < 0.25) noi(i, i + cot + 1);
        (void)h;
    }
    return g;
}

vector<DongSapXep> thucNghiemSapXep(const vector<int>& cacN, int kieuDuLieu) {
    vector<DongSapXep> kq;
    mt19937 rd(2024);
    for (int n : cacN) {
        vector<double> goc(n);
        for (double& x : goc) x = uniform_real_distribution<double>(0, 1e6)(rd);
        if (kieuDuLieu == 1) sort(goc.begin(), goc.end());
        if (kieuDuLieu == 2) sort(goc.rbegin(), goc.rend());
        vector<double> chuan = goc;
        sort(chuan.begin(), chuan.end());                 // đáp án đúng để đối chiếu
        DongSapXep d{};
        d.n = n;
        for (int tt = 0; tt < 3; tt++) {
            int lap = n <= 2000 ? 20 : n <= 20000 ? 5 : 1;    // mảng nhỏ chạy nhiều lần lấy trung bình
            double tong = 0;
            vector<double> a;
            for (int k = 0; k < lap; k++) {
                a = goc;
                long long ss = 0;
                auto t0 = DongHo::now();
                sapXep(a, tt, [](double x, double y) { return x < y; }, ss);
                tong += msTu(t0);
                d.soSoSanh[tt] = ss;
                d.soGan[tt] = soGan;
            }
            d.ms[tt] = tong / lap;
            d.dung[tt] = (a == chuan);
        }
        kq.push_back(d);
    }
    return kq;
}

vector<DongTimDuong> thucNghiemTimDuong(const vector<int>& cacN, int soTruyVan) {
    vector<DongTimDuong> kq;
    for (int n : cacN) {
        DoThi g = taoDoThiNgauNhien(n, 7 + n);
        mt19937 rd(99 + n);
        vector<pair<int, int>> tv;
        for (int i = 0; i < soTruyVan; i++) tv.push_back({(int)(rd() % n), (int)(rd() % n)});
        DongTimDuong d{};
        d.n = n; d.soTruyVan = soTruyVan;
        for (int u = 0; u < n; u++) d.soCanh += g.adj[u].size();
        d.soCanh /= 2;
        vector<double> phutD(soTruyVan);
        for (int a = 0; a < 3; a++) {
            long long tongDuyet = 0;
            double totNhat = 1e18;
            for (int lap = 0; lap < 3; lap++) {          // chạy 3 lượt, lấy lượt nhanh nhất cho đỡ nhiễu
                auto t0 = DongHo::now();
                for (int i = 0; i < soTruyVan; i++) {
                    KetQua k = a == 0 ? bfs(g, tv[i].first, tv[i].second)
                             : a == 1 ? dijkstra(g, tv[i].first, tv[i].second)
                                      : astar(g, tv[i].first, tv[i].second);
                    if (lap > 0) continue;
                    tongDuyet += k.duyet;
                    if (a == 1) phutD[i] = k.phut;
                    if (a == 2 && fabs(k.phut - phutD[i]) > 1e-6) d.saiPhut++;
                }
                totNhat = min(totNhat, msTu(t0));
            }
            d.us[a] = totNhat * 1000 / soTruyVan;
            d.duyet[a] = (double)tongDuyet / soTruyVan;
        }
        kq.push_back(d);
    }
    return kq;
}

vector<DongTimKiem> thucNghiemTimKiem(const vector<int>& cacN) {
    vector<DongTimKiem> kq;
    for (int n : cacN) {
        DoThi g;                                          // chỉ cần danh sách trạm
        vector<string> dsMa, dsTen;
        for (int i = 0; i < n; i++) {
            char ma[16];
            snprintf(ma, sizeof ma, "N%06d", (int)((i * 7919LL) % 1000003));   // mã không theo thứ tự
            g.tram.push_back({ma, "Tram so " + to_string(i + 1), 0, 0});
            dsMa.push_back(ma); dsTen.push_back(g.tram.back().ten);
        }
        g.n = n;
        g.adj.resize(n);
        BangNhiPhan b;
        long long ss;
        b.theoMa = sapXepTram(g, 0, 0, ss);
        BangBamTram bb;
        int kt = n | 1;                                   // bảng băm cỡ ~ n (hệ số tải ~1)
        khoiTaoBangBam(bb, dsMa, dsTen, kt, kt);

        int soTim = min(n, 2000);
        mt19937 rd(5 + n);
        vector<string> can(soTim);
        for (string& s : can) s = dsMa[rd() % n];
        DongTimKiem d{};
        d.n = n;
        int lap = max(1, 200000 / (soTim * max(1, n / 50)));   // tuần tự chậm: n lớn thì lặp ít
        for (int cach = 0; cach < 3; cach++) {
            int L = cach == 0 ? lap : 20;
            long long tongBuoc = 0;
            volatile int chong = 0;                       // để trình biên dịch không bỏ vòng lặp
            auto t0 = DongHo::now();
            for (int k = 0; k < L; k++)
                for (const string& s : can) {
                    int buoc = 0, v = -1;
                    if (cach == 0) {                      // tìm tuần tự
                        for (int i = 0; i < n; i++) { buoc++; if (g.tram[i].ma == s) { v = i; break; } }
                    } else if (cach == 1) {
                        v = timNhiPhanTheoMa(g, b, s, buoc);
                    } else {
                        BanGhiTram r;
                        v = traCuuTheoMa(bb, s, r, buoc) ? 1 : -1;
                    }
                    chong = chong + v;
                    if (k == 0) tongBuoc += buoc;
                }
            d.ns[cach] = msTu(t0) * 1e6 / ((double)L * soTim);
            d.buoc[cach] = (double)tongBuoc / soTim;
        }
        kq.push_back(d);
    }
    return kq;
}

// ==================== KIỂM THỬ HÀNG LOẠT ====================
static bool duongHopLe(const DoThi& g, const KetQua& k, int bd, int dich, string& ly) {
    if (k.duong.empty() || k.duong.front() != bd || k.duong.back() != dich) { ly = "khong bat dau/ket thuc dung tram"; return false; }
    if (k.soChang != (int)k.duong.size() - 1) { ly = "soChang khac so doan"; return false; }
    for (size_t i = 1; i < k.duong.size(); i++) {
        bool ke = false;
        for (const Canh& c : g.adj[k.duong[i - 1]]) if (c.den == k.duong[i]) ke = true;
        if (!ke) { ly = "hai tram lien tiep khong noi voi nhau"; return false; }
    }
    if (fabs(tinhPhut(g, k.duong) - k.phut) > 1e-6) { ly = "so phut khong khop tong cac chang"; return false; }
    return true;
}

KetQuaKiemThu kiemThuHangLoat(const DoThi& g) {
    KetQuaKiemThu kq;
    auto ghi = [&](bool dat, const string& moTa) {
        kq.soCa++;
        if (dat) kq.dat++;
        else if (kq.loi.size() < 30) kq.loi.push_back(moTa);
    };
    auto ten = [&](int v) { return g.tram[v].ma; };

    // 1. Tìm đường: mọi cặp trạm đi - đến
    for (int u = 0; u < g.n; u++)
        for (int v = 0; v < g.n; v++) {
            if (u == v) continue;
            string cap = ten(u) + "->" + ten(v) + ": ", ly;
            KetQua b = bfs(g, u, v), d = dijkstra(g, u, v), a = astar(g, u, v), k2 = duongThu2(g, u, v);
            ghi(b.co == d.co && d.co == a.co, cap + "BFS/Dijkstra/A* khong thong nhat co duong hay khong");
            if (!d.co) continue;
            ghi(duongHopLe(g, b, u, v, ly), cap + "BFS " + ly);
            ghi(duongHopLe(g, d, u, v, ly), cap + "Dijkstra " + ly);
            ghi(duongHopLe(g, a, u, v, ly), cap + "A* " + ly);
            ghi(b.soChang <= d.soChang && b.soChang <= a.soChang, cap + "BFS khong phai it chang nhat");
            ghi(d.phut <= b.phut + 1e-9, cap + "Dijkstra cham hon BFS");
            {
                ostringstream o; o << cap << "A* ra " << a.phut << " phut, Dijkstra ra " << d.phut << " phut";
                ghi(fabs(a.phut - d.phut) < 1e-6, o.str());
            }
            if (k2.co) {
                ghi(duongHopLe(g, k2, u, v, ly), cap + "Duong du phong " + ly);
                ghi(k2.phut >= d.phut - 1e-9 && k2.duong != d.duong, cap + "Duong du phong nhanh hon hoac trung duong nhanh nhat");
            }
        }

    // 2. Sắp xếp: so với std::sort trên nhiều mảng ngẫu nhiên, có cả phần tử trùng
    mt19937 rd(1);
    for (int lan = 0; lan < 300; lan++) {
        int n = lan < 10 ? lan : rd() % 500;
        vector<int> goc(n);
        for (int& x : goc) x = rd() % (lan % 2 ? 20 : 100000);
        vector<int> chuan = goc;
        sort(chuan.begin(), chuan.end());
        for (int tt = 0; tt < 3; tt++) {
            vector<int> a = goc;
            long long ss = 0;
            sapXep(a, tt, [](int x, int y) { return x < y; }, ss);
            ghi(a == chuan, string(tenThuatToanSapXep(tt)) + " sai voi mang " + to_string(n) + " phan tu");
        }
        // merge sort phải ổn định: sắp cặp (khóa, vị trí) chỉ theo khóa, vị trí phải còn tăng dần
        vector<pair<int, int>> p(n);
        for (int i = 0; i < n; i++) p[i] = {goc[i], i};
        long long ss = 0;
        mergeSort(p, [](const pair<int, int>& x, const pair<int, int>& y) { return x.first < y.first; }, ss);
        bool onDinh = true;
        for (int i = 1; i < n; i++) if (p[i - 1].first == p[i].first && p[i - 1].second > p[i].second) onDinh = false;
        ghi(onDinh, "Merge sort khong on dinh");
    }

    // 3. Tìm kiếm nhị phân: mọi trạm phải tìm được theo mã và theo tên, và khớp với bảng băm của TV3
    BangNhiPhan b;
    taoBangNhiPhan(g, b);
    vector<string> dsMa, dsTen;
    for (const Tram& t : g.tram) { dsMa.push_back(t.ma); dsTen.push_back(t.ten); }
    BangBamTram bb;
    khoiTaoBangBam(bb, dsMa, dsTen);
    for (int v = 0; v < g.n; v++) {
        int buoc;
        BanGhiTram r;
        ghi(timNhiPhanTheoMa(g, b, g.tram[v].ma, buoc) == v, "Nhi phan khong tim thay ma " + g.tram[v].ma);
        int w = timNhiPhanTheoTen(g, b, g.tram[v].ten, buoc);
        bool bam = traCuuTheoTen(bb, g.tram[v].ten, r, buoc);
        ghi(w >= 0 && bam && g.tram[w].ma == r.maTram, "Nhi phan va bang bam khac nhau voi ten " + g.tram[v].ten);
    }
    int buoc;
    ghi(timNhiPhanTheoMa(g, b, "KHONGCO", buoc) == -1, "Nhi phan tim thay ma khong ton tai");
    return kq;
}

// ==================== MENU 5 (console) ====================
#ifdef _WIN32
// Giống main.cpp: đọc dòng từ console Windows bằng UTF-16 để nhận được chữ có dấu
static bool docDongConsole5(string& out) {
    HANDLE h = GetStdHandle(STD_INPUT_HANDLE);
    DWORD mode;
    if (h == INVALID_HANDLE_VALUE || !GetConsoleMode(h, &mode)) return false;
    wchar_t buf[1024];
    DWORD n = 0;
    if (!ReadConsoleW(h, buf, 1023, &n, NULL)) return false;
    while (n > 0 && (buf[n - 1] == L'\n' || buf[n - 1] == L'\r')) n--;
    int len = WideCharToMultiByte(CP_UTF8, 0, buf, (int)n, NULL, 0, NULL, NULL);
    out.assign(len > 0 ? len : 0, '\0');
    if (len > 0) WideCharToMultiByte(CP_UTF8, 0, buf, (int)n, &out[0], len, NULL, NULL);
    return true;
}
#endif
static string docDong5(const string& loiNhac) {
    string s;
    cout << loiNhac << flush;
#ifdef _WIN32
    while (docDongConsole5(s)) {
        while (!s.empty() && isspace((unsigned char)s.back())) s.pop_back();
        size_t d = 0;
        while (d < s.size() && isspace((unsigned char)s[d])) d++;
        s.erase(0, d);
        if (!s.empty()) return s;
    }
#endif
    getline(cin >> ws, s);
    while (!s.empty() && isspace((unsigned char)s.back())) s.pop_back();
    return s;
}

static int chonSo(const string& loiNhac, int lo, int hi) {
    while (true) {
        cout << loiNhac;
        string s;
        if (!(cin >> s)) return lo;
        bool so = !s.empty() && all_of(s.begin(), s.end(), [](char c) { return isdigit((unsigned char)c); });
        if (so && stoi(s) >= lo && stoi(s) <= hi) return stoi(s);
        cout << "Nhap so tu " << lo << " den " << hi << "\n";
    }
}
static int chonThuatToan() { return chonSo("Thuat toan (0 Merge, 1 Quick, 2 Heap): ", 0, 2); }

static void inBangSapXep(const vector<DongSapXep>& ds, ostream& o, bool csv) {
    if (csv) {
        o << "n,merge_ms,quick_ms,heap_ms,merge_sosanh,quick_sosanh,heap_sosanh,merge_gan,quick_gan,heap_gan\n";
        for (auto& d : ds) o << d.n << "," << d.ms[0] << "," << d.ms[1] << "," << d.ms[2] << ","
                             << d.soSoSanh[0] << "," << d.soSoSanh[1] << "," << d.soSoSanh[2] << ","
                             << d.soGan[0] << "," << d.soGan[1] << "," << d.soGan[2] << "\n";
        return;
    }
    o << fixed << setprecision(3)
      << setw(9) << "n" << setw(12) << "Merge(ms)" << setw(12) << "Quick(ms)" << setw(12) << "Heap(ms)"
      << setw(14) << "SoSanh Merge" << setw(14) << "SoSanh Quick" << setw(14) << "SoSanh Heap"
      << setw(12) << "Gan Merge" << setw(12) << "Gan Quick" << setw(12) << "Gan Heap" << "  Dung?\n";
    for (auto& d : ds)
        o << setw(9) << d.n << setw(12) << d.ms[0] << setw(12) << d.ms[1] << setw(12) << d.ms[2]
          << setw(14) << d.soSoSanh[0] << setw(14) << d.soSoSanh[1] << setw(14) << d.soSoSanh[2]
          << setw(12) << d.soGan[0] << setw(12) << d.soGan[1] << setw(12) << d.soGan[2]
          << "  " << (d.dung[0] && d.dung[1] && d.dung[2] ? "dung" : "SAI") << "\n";
    o.unsetf(ios::fixed);
}

static void inBangTimDuong(const vector<DongTimDuong>& ds, ostream& o, bool csv) {
    if (csv) {
        o << "n,so_canh,bfs_us,dijkstra_us,astar_us,bfs_duyet,dijkstra_duyet,astar_duyet,astar_khac_dijkstra\n";
        for (auto& d : ds) o << d.n << "," << d.soCanh << "," << d.us[0] << "," << d.us[1] << "," << d.us[2] << ","
                             << d.duyet[0] << "," << d.duyet[1] << "," << d.duyet[2] << "," << d.saiPhut << "\n";
        return;
    }
    o << fixed << setprecision(1)
      << setw(8) << "n" << setw(8) << "canh" << setw(10) << "BFS(us)" << setw(10) << "Dij(us)" << setw(10) << "A*(us)"
      << setw(11) << "Duyet BFS" << setw(11) << "Duyet Dij" << setw(11) << "Duyet A*" << "  A* sai\n";
    for (auto& d : ds)
        o << setw(8) << d.n << setw(8) << d.soCanh << setw(10) << d.us[0] << setw(10) << d.us[1] << setw(10) << d.us[2]
          << setw(11) << d.duyet[0] << setw(11) << d.duyet[1] << setw(11) << d.duyet[2] << setw(8) << d.saiPhut << "\n";
    o.unsetf(ios::fixed);
}

static void inBangTimKiem(const vector<DongTimKiem>& ds, ostream& o, bool csv) {
    if (csv) {
        o << "n,tuantu_ns,nhiphan_ns,bangbam_ns,tuantu_buoc,nhiphan_buoc,bangbam_buoc\n";
        for (auto& d : ds) o << d.n << "," << d.ns[0] << "," << d.ns[1] << "," << d.ns[2] << ","
                             << d.buoc[0] << "," << d.buoc[1] << "," << d.buoc[2] << "\n";
        return;
    }
    o << fixed << setprecision(1)
      << setw(9) << "n" << setw(13) << "TuanTu(ns)" << setw(13) << "NhiPhan(ns)" << setw(13) << "BangBam(ns)"
      << setw(13) << "Buoc TT" << setw(13) << "Buoc NP" << setw(13) << "Buoc Bam" << "\n";
    for (auto& d : ds)
        o << setw(9) << d.n << setw(13) << d.ns[0] << setw(13) << d.ns[1] << setw(13) << d.ns[2]
          << setw(13) << d.buoc[0] << setw(13) << d.buoc[1] << setw(13) << d.buoc[2] << "\n";
    o.unsetf(ios::fixed);
}

template <class D, class F>
static void inVaGhiFile(const vector<D>& ds, F in, const string& tenFile) {
    in(ds, cout, false);
    ofstream f(tenFile);
    if (f) { in(ds, f, true); cout << "(Da ghi bang vao " << tenFile << " de ve bieu do / dua vao bao cao)\n"; }
}

void menuTV5(const DoThi& g) {
    while (true) {
        cout << "\n--- SAP XEP VA THUC NGHIEM (TV5) ---\n"
             << "1. Sap xep danh sach tram\n"
             << "2. Sap xep danh sach tuyen\n"
             << "3. Sap xep cac duong di tu mot tram (theo phut / so chang)\n"
             << "4. Tim tram bang tim kiem nhi phan (so voi bang bam)\n"
             << "5. Thuc nghiem: thoi gian 3 thuat toan sap xep\n"
             << "6. Thuc nghiem: BFS / Dijkstra / A* tren do thi lon dan\n"
             << "7. Thuc nghiem: tim tuan tu / nhi phan / bang bam\n"
             << "8. Kiem thu hang loat\n"
             << "0. Quay lai\nChon: ";
        string chon;
        if (!(cin >> chon) || chon == "0") return;
        long long ss = 0;
        if (chon == "1") {
            int tc = chonSo("Tieu chi (0 ma, 1 ten A-Z, 2 so tuyen di qua, 3 so tram ke): ", 0, 3);
            int tt = chonThuatToan();
            vector<int> a = sapXepTram(g, tc, tt, ss);
            cout << "\nTram sap theo " << tenTieuChiTram(tc) << " (" << tenThuatToanSapXep(tt) << ", " << ss << " lan so sanh, " << soGan << " phep gan):\n";
            for (int v : a) {
                cout << "  " << g.tram[v].ma << "  " << g.tram[v].ten;
                if (tc == 2) cout << "  (" << soTuyenQuaTram(g, v) << " tuyen)";
                if (tc == 3) cout << "  (" << g.adj[v].size() << " tram ke)";
                cout << "\n";
            }
        } else if (chon == "2") {
            int tc = chonSo("Tieu chi (0 so tram, 1 tong so phut): ", 0, 1);
            int tt = chonThuatToan();
            vector<int> a = sapXepTuyen(g, tc, tt, ss);
            cout << "\nTuyen sap theo " << tenTieuChiTuyen(tc) << " (" << tenThuatToanSapXep(tt) << ", " << ss << " lan so sanh, " << soGan << " phep gan):\n";
            for (int i : a)
                cout << "  Tuyen " << setw(3) << g.tuyen[i].ma << ": " << setw(2) << g.tuyen[i].tram.size()
                     << " tram, " << phutCuaTuyen(g, g.tuyen[i]) << " phut\n";
        } else if (chon == "3") {
            string ma = docDong5("Ma tram di: ");
            for (char& c : ma) c = toupper((unsigned char)c);
            auto it = g.idx.find(ma);
            if (it == g.idx.end()) { cout << "Ma tram khong ton tai\n"; continue; }
            int tc = chonSo("Sap theo (0 so phut, 1 so chang): ", 0, 1);
            int tt = chonThuatToan();
            vector<DuongDaTim> ds = sapXepDuongDi(g, it->second, tc, tt, ss);
            cout << "\nDuong nhanh nhat tu " << g.tram[it->second].ten << " toi cac tram ("
                 << tenThuatToanSapXep(tt) << ", " << ss << " lan so sanh, " << soGan << " phep gan):\n";
            for (auto& d : ds)
                cout << "  " << setw(6) << d.kq.phut << " phut, " << setw(2) << d.kq.soChang << " chang -> "
                     << g.tram[d.den].ma << " " << g.tram[d.den].ten << "\n";
        } else if (chon == "4") {
            BangNhiPhan b;
            taoBangNhiPhan(g, b);
            vector<string> dsMa, dsTen;
            for (const Tram& t : g.tram) { dsMa.push_back(t.ma); dsTen.push_back(t.ten); }
            BangBamTram bb;
            khoiTaoBangBam(bb, dsMa, dsTen);
            string nhap = docDong5("Nhap ma hoac ten tram (co dau / khong dau): ");
            int buocNP = 0, buocBam = 0;
            int v = timNhiPhanTheoMa(g, b, nhap, buocNP);
            int buoc2 = 0;
            if (v < 0) { v = timNhiPhanTheoTen(g, b, nhap, buoc2); buocNP += buoc2; }
            BanGhiTram r;
            string hoa = nhap;
            for (char& c : hoa) c = toupper((unsigned char)c);
            bool bam = traCuuTheoMa(bb, hoa, r, buocBam);
            if (!bam) { bam = traCuuTheoTen(bb, nhap, r, buoc2); buocBam += buoc2; }
            if (v >= 0) cout << "Nhi phan: " << g.tram[v].ma << " - " << g.tram[v].ten << " (" << buocNP << " lan so sanh)\n";
            else cout << "Nhi phan: khong tim thay (" << buocNP << " lan so sanh)\n";
            cout << "Bang bam: " << (bam ? r.maTram + " - " + r.tenTram : string("khong tim thay"))
                 << " (" << buocBam << " buoc duyet chuoi)\n"
                 << "Nhi phan can khoang log2(" << g.n << ") = " << fixed << setprecision(1) << log2((double)max(1, g.n))
                 << " lan so sanh moi khoa; bang bam trung binh ~1 buoc.\n";
            cout.unsetf(ios::fixed);
        } else if (chon == "5") {
            int k = chonSo("Du lieu (0 ngau nhien, 1 da sap, 2 sap nguoc): ", 0, 2);
            cout << "Dang chay...\n";
            inVaGhiFile(thucNghiemSapXep({1000, 5000, 10000, 50000, 100000, 200000}, k), inBangSapXep, "thucnghiem_sapxep.csv");
        } else if (chon == "6") {
            cout << "Dang chay (do thi sinh ngau nhien, 200 cap di-den moi co)...\n";
            inVaGhiFile(thucNghiemTimDuong({100, 500, 1000, 2000, 5000, 10000}, 200), inBangTimDuong, "thucnghiem_timduong.csv");
            cout << "us = micro giay moi lan tim. 'A* sai' = so lan A* ra so phut khac Dijkstra.\n";
        } else if (chon == "7") {
            cout << "Dang chay...\n";
            inVaGhiFile(thucNghiemTimKiem({100, 1000, 5000, 10000, 50000, 100000}), inBangTimKiem, "thucnghiem_timkiem.csv");
        } else if (chon == "8") {
            cout << "Dang kiem thu...\n";
            KetQuaKiemThu kq = kiemThuHangLoat(g);
            cout << "Dat " << kq.dat << "/" << kq.soCa << " ca kiem thu.\n";
            for (const string& s : kq.loi) cout << "  KHONG DAT: " << s << "\n";
            if (kq.dat < kq.soCa && kq.loi.size() == 30) cout << "  (chi in 30 loi dau tien)\n";
        } else {
            cout << "Lua chon khong hop le\n";
        }
    }
}
