#ifndef HASH_H
#define HASH_H

#include <string>
#include <vector>
using namespace std;
// Ban ghi thong tin tram luu trong bang bam noi chuoi cua TV3
struct BanGhiTram {
    string maTram;
    string tenTram;        // ten goc (co dau) de hien thi
    string tenChuanHoa;    // ten da bo dau + chu thuong, dung de bam va so khop
    // Co the mo rong them thong tin neu can, khong sua struct goc trong common.h
};

// Cau truc bang bam noi chuoi (Separate Chaining) cho ma tram va ten tram
struct BangBamTram {
    int kichThuocMa;
    int kichThuocTen;
    int soLuongPhanTu;
    vector<vector<BanGhiTram>> bangTheoMa;
    vector<vector<BanGhiTram>> bangTheoTen;
};

// Chuan hoa ten de tim kiem: doi chu tieng Viet co dau (UTF-8) -> khong dau,
// chu thuong, bo khoang trang thua. Go co dau hay khong dau deu ra cung mot khoa
// (VD: "Linh Dam", "linh dam", "LINH ĐÀM" -> "linh dam"). TV4 co the dung lai cho Trie.
string chuanHoaTen(const string& s);

// Ham bam tu cai dat cho chuoi khoa (khong dung thu vien hash co san)
int hamBamChuoi(const string& khoa, int kichThuocBang);

// Khoi tao bang bam tu danh sach ma tram va ten tram
void khoiTaoBangBam(BangBamTram& bangBam,
    const vector<string>& danhSachMaTram,
    const vector<string>& danhSachTenTram,
    int kichThuocMa = 61,
    int kichThuocTen = 61);

// Chen mot tram vao bang bam (xu ly va cham bang noi chuoi)
void chenTramVaoBangBam(BangBamTram& bangBam,
    const string& maTram,
    const string& tenTram);

// Tra cuu tram theo ma tram (tra ve true neu tim thay)
bool traCuuTheoMa(const BangBamTram& bangBam,
    const string& maTram,
    BanGhiTram& ketQua,
    int& soBuocDuyetChuoi);

// Tra cuu tram theo ten day du (tra ve true neu tim thay)
// Cho phep go co dau, khong dau, hoa/thuong deu duoc
bool traCuuTheoTen(const BangBamTram& bangBam,
    const string& tenTram,
    BanGhiTram& ketQua,
    int& soBuocDuyetChuoi);

// Tra cuu cac tuyen di qua mot tram (nhap ma tram hoac ten tram, ten co dau/khong dau deu duoc)
// danhSachTramCuaTungTuyen[i] la danh sach ma tram thuoc tuyen i
void traCuuTuyenQuaTram(const BangBamTram& bangBam,
    const string& tuKhoaMaHoacTen,
    const vector<string>& danhSachMaTuyen,
    const vector<vector<string>>& danhSachTramCuaTungTuyen);

// In thong tin thong ke va va cham cua bang bam de phuc vu kiem thu
void inThongKeBangBam(const BangBamTram& bangBam);

#endif // HASH_H