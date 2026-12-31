// Phần của TV5: sắp xếp, tìm kiếm nhị phân, thực nghiệm và kiểm thử hàng loạt.
// File mới, không sửa file nào của các thành viên khác (chỉ gọi lại hàm có sẵn).
#pragma once
#include <vector>
#include <string>
#include <utility>
#include "common.h"
using namespace std;

// ==================== 3 THUẬT TOÁN SẮP XẾP (tự cài) ====================
// Dùng chung cho mọi kiểu dữ liệu: truyền vào hàm so sánh "nhoHon(a, b)" (a đứng trước b?).
// soSoSanh: đếm số lần so sánh, để đưa vào bảng thực nghiệm.
// soGan: đếm số phép gán / di chuyển phần tử (một lần đổi chỗ = 3 phép gán). Hàm sapXep tự đặt lại về 0.
inline long long soGan = 0;
template <class T> inline void doiChoDem(T& x, T& y) { swap(x, y); soGan += 3; }

// --- Merge sort: chia đôi, sắp từng nửa, trộn lại. Luôn O(n log n), ổn định ---
template <class T, class Cmp>
void tronHaiNua(vector<T>& a, vector<T>& tam, int l, int m, int r, Cmp nhoHon, long long& soSoSanh) {
    int i = l, j = m, k = l;
    while (i < m && j < r) {
        soSoSanh++;
        if (nhoHon(a[j], a[i])) tam[k++] = a[j++];   // chỉ lấy bên phải khi NHỎ HƠN hẳn -> ổn định
        else tam[k++] = a[i++];
    }
    while (i < m) tam[k++] = a[i++];
    while (j < r) tam[k++] = a[j++];
    for (int x = l; x < r; x++) a[x] = tam[x];
    soGan += 2 * (r - l);                        // ghi vào mảng phụ rồi chép trở lại
}
template <class T, class Cmp>
void mergeSortDeQuy(vector<T>& a, vector<T>& tam, int l, int r, Cmp nhoHon, long long& soSoSanh) {
    if (r - l < 2) return;                       // đoạn [l, r) có 0 hoặc 1 phần tử: đã sắp
    int m = (l + r) / 2;
    mergeSortDeQuy(a, tam, l, m, nhoHon, soSoSanh);
    mergeSortDeQuy(a, tam, m, r, nhoHon, soSoSanh);
    tronHaiNua(a, tam, l, m, r, nhoHon, soSoSanh);
}
template <class T, class Cmp>
void mergeSort(vector<T>& a, Cmp nhoHon, long long& soSoSanh) {
    vector<T> tam(a.size());
    mergeSortDeQuy(a, tam, 0, (int)a.size(), nhoHon, soSoSanh);
}

// --- Quick sort: chọn chốt (trung vị của 3), chia 2 phía, sắp từng phía. TB O(n log n) ---
template <class T, class Cmp>
void quickSortDeQuy(vector<T>& a, int l, int r, Cmp nhoHon, long long& soSoSanh) {
    while (r - l > 1) {                          // sắp đoạn [l, r]
        int m = (l + r) / 2;                     // trung vị của a[l], a[m], a[r] làm chốt
        soSoSanh += 3;
        if (nhoHon(a[m], a[l])) doiChoDem(a[m], a[l]);
        if (nhoHon(a[r], a[l])) doiChoDem(a[r], a[l]);
        if (nhoHon(a[r], a[m])) doiChoDem(a[r], a[m]);
        T chot = a[m];
        soGan++;
        int i = l, j = r;
        while (i <= j) {                         // phân hoạch Hoare
            while (soSoSanh++, nhoHon(a[i], chot)) i++;
            while (soSoSanh++, nhoHon(chot, a[j])) j--;
            if (i <= j) { doiChoDem(a[i], a[j]); i++; j--; }
        }
        // đệ quy phía NGẮN hơn, phía dài lặp tiếp -> độ sâu đệ quy chỉ O(log n)
        if (j - l < r - i) { quickSortDeQuy(a, l, j, nhoHon, soSoSanh); l = i; }
        else { quickSortDeQuy(a, i, r, nhoHon, soSoSanh); r = j; }
    }
    if (r - l == 1) { soSoSanh++; if (nhoHon(a[r], a[l])) doiChoDem(a[l], a[r]); }
}
template <class T, class Cmp>
void quickSort(vector<T>& a, Cmp nhoHon, long long& soSoSanh) {
    if (!a.empty()) quickSortDeQuy(a, 0, (int)a.size() - 1, nhoHon, soSoSanh);
}

// --- Heap sort: dựng max-heap ngay trên mảng, lần lượt đưa phần tử lớn nhất về cuối. O(n log n) ---
// (cùng ý tưởng vun đống/chìm xuống như HeapNho trong heap.h của nhóm, nhưng là max-heap và sắp tại chỗ)
template <class T, class Cmp>
void chimXuong(vector<T>& a, int i, int n, Cmp nhoHon, long long& soSoSanh) {
    while (true) {
        int trai = 2 * i + 1, phai = 2 * i + 2, lon = i;
        if (trai < n && (soSoSanh++, nhoHon(a[lon], a[trai]))) lon = trai;
        if (phai < n && (soSoSanh++, nhoHon(a[lon], a[phai]))) lon = phai;
        if (lon == i) break;
        doiChoDem(a[i], a[lon]);
        i = lon;
    }
}
template <class T, class Cmp>
void heapSort(vector<T>& a, Cmp nhoHon, long long& soSoSanh) {
    int n = a.size();
    for (int i = n / 2 - 1; i >= 0; i--) chimXuong(a, i, n, nhoHon, soSoSanh);   // vun đống
    for (int cuoi = n - 1; cuoi > 0; cuoi--) {
        doiChoDem(a[0], a[cuoi]);                // lớn nhất về cuối
        chimXuong(a, 0, cuoi, nhoHon, soSoSanh);
    }
}

// Chọn thuật toán theo số: 0 = Merge, 1 = Quick, 2 = Heap
const char* tenThuatToanSapXep(int tt);
template <class T, class Cmp>
void sapXep(vector<T>& a, int tt, Cmp nhoHon, long long& soSoSanh) {
    soGan = 0;
    if (tt == 0) mergeSort(a, nhoHon, soSoSanh);
    else if (tt == 1) quickSort(a, nhoHon, soSoSanh);
    else heapSort(a, nhoHon, soSoSanh);
}

// ==================== SẮP XẾP DỮ LIỆU CỦA ĐỀ TÀI ====================
// Trạm, tiêu chí: 0 = mã, 1 = tên (A-Z, bỏ dấu), 2 = số tuyến đi qua (nhiều trước), 3 = số trạm kề (nhiều trước)
const char* tenTieuChiTram(int tc);
int soTuyenQuaTram(const DoThi& g, int v);
vector<int> sapXepTram(const DoThi& g, int tieuChi, int tt, long long& soSoSanh);

// Tuyến, tiêu chí: 0 = số trạm (nhiều trước), 1 = tổng số phút đi hết tuyến (lâu trước)
const char* tenTieuChiTuyen(int tc);
double phutCuaTuyen(const DoThi& g, const Tuyen& t);
vector<int> sapXepTuyen(const DoThi& g, int tieuChi, int tt, long long& soSoSanh);

// Đường đã tìm: từ một trạm đi, tìm đường nhanh nhất (Dijkstra của nhóm) tới mọi trạm còn lại,
// rồi sắp theo tiêu chí: 0 = số phút (ít trước), 1 = số chặng (ít trước, bằng nhau thì ít phút trước)
struct DuongDaTim { int den; KetQua kq; };
vector<DuongDaTim> sapXepDuongDi(const DoThi& g, int bd, int tieuChi, int tt, long long& soSoSanh);

// ==================== TÌM KIẾM NHỊ PHÂN ====================
// Trên mảng chỉ số trạm đã sắp theo mã / theo tên chuẩn hóa. Trả về chỉ số trạm hoặc -1.
// soBuoc = số lần so sánh (để đối chiếu với số bước duyệt chuỗi của bảng băm TV3).
struct BangNhiPhan {
    vector<int> theoMa, theoTen;     // chỉ số trạm, đã sắp
    vector<string> khoaTen;          // khoaTen[v] = chuanHoaTen(tên trạm v)
};
void taoBangNhiPhan(const DoThi& g, BangNhiPhan& b);
int timNhiPhanTheoMa(const DoThi& g, const BangNhiPhan& b, const string& ma, int& soBuoc);
int timNhiPhanTheoTen(const DoThi& g, const BangNhiPhan& b, const string& ten, int& soBuoc);

// ==================== THỰC NGHIỆM ====================
// Sinh đồ thị ngẫu nhiên n trạm (dạng lưới có xáo trộn quanh Hà Nội, luôn liên thông)
DoThi taoDoThiNgauNhien(int n, unsigned seed);

struct DongSapXep { int n; double ms[3]; long long soSoSanh[3], soGan[3]; bool dung[3]; };
vector<DongSapXep> thucNghiemSapXep(const vector<int>& cacN, int kieuDuLieu);   // 0 ngẫu nhiên, 1 đã sắp, 2 sắp ngược

struct DongTimDuong { int n, soCanh, soTruyVan; double us[3]; double duyet[3]; int saiPhut; };
vector<DongTimDuong> thucNghiemTimDuong(const vector<int>& cacN, int soTruyVan);   // 0 BFS, 1 Dijkstra, 2 A*

struct DongTimKiem { int n; double ns[3]; double buoc[3]; };                       // 0 tuần tự, 1 nhị phân, 2 bảng băm
vector<DongTimKiem> thucNghiemTimKiem(const vector<int>& cacN);

// ==================== KIỂM THỬ HÀNG LOẠT ====================
struct KetQuaKiemThu { int soCa = 0, dat = 0; vector<string> loi; };
KetQuaKiemThu kiemThuHangLoat(const DoThi& g);

// Menu 5 của chương trình console
void menuTV5(const DoThi& g);
