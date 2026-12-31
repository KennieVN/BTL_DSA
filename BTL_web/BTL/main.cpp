// Menu console - TV1
#ifdef _WIN32
#include <windows.h>
#endif
#include <iostream>
#include <cctype>
#include "common.h"
#include "hash.h"
#include "timduong.h"
#include "trie_avl.h"
#include "tv5.h"
using namespace std;

// Hỏi mã trạm tới khi đúng. Gõ 0 để quay lại (trả về -1)
static int nhapTram(const DoThi& g, const string& loiNhac) {
    string ma;
    while (true) {
        cout << loiNhac;
        if (!(cin >> ma) || ma == "0") return -1;
        for (char& ch : ma) ch = toupper((unsigned char)ch);   // t01 -> T01
        auto it = g.idx.find(ma);
        if (it != g.idx.end()) return it->second;
        cout << "Ma tram khong ton tai (go 0 de quay lai)\n";
    }
}

static void inKetQua(const DoThi& g, const string& tenTT, const KetQua& kq) {
    cout << tenTT << ": ";
    if (!kq.co) { cout << "khong co duong di\n\n"; return; }
    cout << kq.soChang << " chang, " << kq.phut
         << " phut, da duyet " << kq.duyet << " tram\n  ";
    for (size_t i = 0; i < kq.duong.size(); i++) {
        if (i) cout << " -> ";
        cout << g.tram[kq.duong[i]].ten;
    }
    cout << "\n\n";
}

static void menuTimDuong(const DoThi& g) {
    int bd = nhapTram(g, "Ma tram di : ");
    if (bd < 0) return;
    int dich = nhapTram(g, "Ma tram den: ");
    if (dich < 0) return;
    cout << "\n";
    inKetQua(g, "BFS (it chang nhat)", bfs(g, bd, dich));
    inKetQua(g, "Dijkstra (nhanh nhat)", dijkstra(g, bd, dich));
    inKetQua(g, "A* (nhanh nhat, co dinh huong)", astar(g, bd, dich));
    inKetQua(g, "Duong du phong", duongThu2(g, bd, dich));
}

static void inDanhSach(const DoThi& g) {
    for (const Tram& t : g.tram) cout << "  " << t.ma << "  " << t.ten << "\n";
}

#ifdef _WIN32
// Đọc một dòng từ console Windows bằng UTF-16 (ReadConsoleW) rồi đổi sang UTF-8.
// cin/ReadFile hỏng với chữ có dấu (ra "D?m"), nên nhập tên trạm phải đi đường này.
// Trả về false nếu stdin không phải console (chạy bằng pipe/file) -> dùng getline như cũ.
static bool docDongConsole(string& out) {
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

static string docDong(const string& loiNhac) {
    string s;
    cout << loiNhac << flush;
#ifdef _WIN32
    while (docDongConsole(s)) {                     // console Windows: nhận được chữ có dấu
        while (!s.empty() && isspace((unsigned char)s.back())) s.pop_back();
        size_t d = 0;
        while (d < s.size() && isspace((unsigned char)s[d])) d++;
        s.erase(0, d);
        if (!s.empty()) return s;                   // dòng trống thì hỏi lại như getline(cin >> ws)
    }
#endif
    getline(cin >> ws, s);                          // ws bỏ ký tự xuống dòng còn sót, getline đọc cả dấu cách
    while (!s.empty() && isspace((unsigned char)s.back())) s.pop_back();
    return s;
}

static string vietHoa(string s) {                   // t01 -> T01 (bảng băm so khớp chính xác)
    for (char& ch : s) ch = toupper((unsigned char)ch);
    return s;
}

static void menuTraCuuTram(const BangBamTram& bb,
                           const vector<string>& dsMaTuyen,
                           const vector<vector<string>>& dsTramTuyen) {
    cout << "\n--- TRA CUU TRAM ---\n"
         << "1. Theo ma tram\n2. Theo ten tram (day du, co dau hoac khong dau deu duoc)\n3. Cac tuyen di qua mot tram\n0. Quay lai\nChon: ";
    string chon;
    cin >> chon;
    BanGhiTram r;
    int buoc;
    if (chon == "1") {
        string ma = vietHoa(docDong("Nhap ma tram: "));
        if (traCuuTheoMa(bb, ma, r, buoc)) cout << "Ma: " << r.maTram << " | Ten: " << r.tenTram << "\n";
        else cout << "Khong tim thay tram co ma \"" << ma << "\"\n";
    } else if (chon == "2") {
        string ten = docDong("Nhap ten tram (co dau / khong dau): ");
        if (traCuuTheoTen(bb, ten, r, buoc)) cout << "Ma: " << r.maTram << " | Ten: " << r.tenTram << "\n";
        else cout << "Khong tim thay tram co ten \"" << ten << "\"\n";
    } else if (chon == "3") {
        string nhap = docDong("Nhap ma hoac ten tram (co dau / khong dau): ");
        // tên được chuẩn hóa (bỏ dấu, không phân biệt hoa thường) trong traCuuTheoTen; đổi về mã chuẩn trước; nếu cả mã lẫn tên đều không có thì báo "không tìm thấy trạm"
        // (khác với "trạm có nhưng không có tuyến" do traCuuTuyenQuaTram báo)
        if (traCuuTheoMa(bb, vietHoa(nhap), r, buoc) || traCuuTheoTen(bb, nhap, r, buoc)) {
            cout << "Tram " << r.maTram << " - " << r.tenTram << ":\n";
            traCuuTuyenQuaTram(bb, r.maTram, dsMaTuyen, dsTramTuyen);
        } else {
            cout << "Khong tim thay tram \"" << nhap << "\"\n";
        }
    }
}
static void menuGoiYVaDuyetTen(const CayTrie& trie, const CayAVL& avl, const DoThi& g) {
    cout << "\n--- GOI Y & DUYET THEO TEN ---\n"
         << "1. Goi y ten tram (Trie - go tien to bat ky)\n"
         << "2. In danh sach tram sap xep A -> Z (AVL)\n"
         << "0. Quay lai\nChon: ";
    string chon;
    cin >> chon;
    if (chon == "1") {
        string tuKhoa = docDong("Nhap tu khoa ten tram: ");
        vector<int> ds = goiYTheoTienTo(trie, tuKhoa);
        if (ds.empty()) {
            cout << "Khong co tram nao phu hop voi \"" << tuKhoa << "\"\n";
        } else {
            cout << "Tim thay " << ds.size() << " tram goi y:\n";
            for (int idx : ds) {
                cout << "  " << g.tram[idx].ma << " - " << g.tram[idx].ten << "\n";
            }
        }
    } else if (chon == "2") {
        cout << "\nDanh sach tram theo thu tu A -> Z:\n";
        duyetTheoTenAZ(avl, g);
    }
}



int main() {
#ifdef _WIN32
    SetConsoleOutputCP(65001);          // in được tiếng Việt có dấu
#endif
    DoThi g;
    if (!docDoThi(g, "tram.csv", "canh.csv", "tuyen.csv")) return 1;
    
    vector<string> dsMaTram, dsTenTram, dsMaTuyen;
    vector<vector<string>> dsTramTuyen;
    for (const Tram& t : g.tram) { dsMaTram.push_back(t.ma); dsTenTram.push_back(t.ten); }
    for (const Tuyen& t : g.tuyen) {
        dsMaTuyen.push_back(t.ma);
        vector<string> cacTram;
        for (int v : t.tram) cacTram.push_back(g.tram[v].ma);   // đổi số thứ tự về mã trạm
        dsTramTuyen.push_back(cacTram);
    }
    BangBamTram bb;
    khoiTaoBangBam(bb, dsMaTram, dsTenTram);

    CayTrie trie;
    CayAVL avl;
    khoiTaoTrieVaAVL(trie, avl, g);
    

    while (true) {
        cout << "\n===== TIM DUONG XE BUYT =====\n"
             << "1. Danh sach tram\n"
             << "2. Tim duong\n"
             << "3. Tra cuu tram\n"
             << "4. Goi y ten / duyet theo ten\n"
             << "5. Sap xep va thuc nghiem\n"
             << "0. Thoat\n"
             << "Chon: ";
        string chon;
        if (!(cin >> chon) || chon == "0") break;
        if (chon == "1") inDanhSach(g);
        else if (chon == "2") menuTimDuong(g);
        else if (chon == "3") menuTraCuuTram(bb, dsMaTuyen, dsTramTuyen);
        else if (chon == "4") menuGoiYVaDuyetTen(trie, avl, g);
        else if (chon == "5") menuTV5(g);
        else cout << "Lua chon khong hop le\n";
    }
    giaiPhongAVL(avl.goc); 
    giaiPhongTrie(trie.goc);
    return 0;
}
