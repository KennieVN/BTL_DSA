#include "hash.h"
#include <iostream>
#include <cctype>
using namespace std;

// ---- Chuan hoa ten (bo dau tieng Viet) ----
// Giai ma UTF-8 -> ma Unicode, doi chu co dau ve chu cai goc, chu thuong.
// Dung ma so thay vi go truc tiep chu co dau de file nguon khong phu thuoc encoding.
static char boDauMotKyTu(unsigned int cp) {
    if (cp < 128) {
        return static_cast<char>(tolower(static_cast<int>(cp)));
    }
    // Chu "d" gach ngang: U+0110 (hoa), U+0111 (thuong), U+00D0
    if (cp == 0x0110 || cp == 0x0111 || cp == 0x00D0 || cp == 0x00F0) return 'd';
    // a: A-grave..A-tilde, a-grave..a-tilde, A-breve/a-breve, U+1EA0..U+1EB7
    if ((cp >= 0xC0 && cp <= 0xC3) || (cp >= 0xE0 && cp <= 0xE3)) return 'a';
    if (cp == 0x0102 || cp == 0x0103) return 'a';
    if (cp >= 0x1EA0 && cp <= 0x1EB7) return 'a';
    // e
    if ((cp >= 0xC8 && cp <= 0xCA) || (cp >= 0xE8 && cp <= 0xEA)) return 'e';
    if (cp >= 0x1EB8 && cp <= 0x1EC7) return 'e';
    // i
    if (cp == 0xCC || cp == 0xCD || cp == 0xEC || cp == 0xED) return 'i';
    if (cp == 0x0128 || cp == 0x0129) return 'i';
    if (cp >= 0x1EC8 && cp <= 0x1ECB) return 'i';
    // o (co ca o, o mu o, o rau)
    if ((cp >= 0xD2 && cp <= 0xD5) || (cp >= 0xF2 && cp <= 0xF5)) return 'o';
    if (cp == 0x01A0 || cp == 0x01A1) return 'o';
    if (cp >= 0x1ECC && cp <= 0x1EE3) return 'o';
    // u (co u, u rau)
    if (cp == 0xD9 || cp == 0xDA || cp == 0xF9 || cp == 0xFA) return 'u';
    if (cp == 0x0168 || cp == 0x0169 || cp == 0x01AF || cp == 0x01B0) return 'u';
    if (cp >= 0x1EE4 && cp <= 0x1EF1) return 'u';
    // y
    if (cp == 0xDD || cp == 0xFD) return 'y';
    if (cp >= 0x1EF2 && cp <= 0x1EF9) return 'y';
    return 0; // ky tu khac: giu nguyen (xu ly o ham goi)
}

string chuanHoaTen(const string& s) {
    string kq;
    bool cachTruoc = true; // true o dau chuoi -> bo khoang trang dau
    size_t i = 0;
    while (i < s.size()) {
        unsigned char b = static_cast<unsigned char>(s[i]);
        unsigned int cp = b;
        size_t len = 1;
        if (b >= 0xF0 && i + 3 < s.size()) {
            cp = ((b & 0x07u) << 18) | ((static_cast<unsigned char>(s[i + 1]) & 0x3Fu) << 12) |
                 ((static_cast<unsigned char>(s[i + 2]) & 0x3Fu) << 6) |
                 (static_cast<unsigned char>(s[i + 3]) & 0x3Fu);
            len = 4;
        } else if (b >= 0xE0 && b < 0xF0 && i + 2 < s.size()) {
            cp = ((b & 0x0Fu) << 12) | ((static_cast<unsigned char>(s[i + 1]) & 0x3Fu) << 6) |
                 (static_cast<unsigned char>(s[i + 2]) & 0x3Fu);
            len = 3;
        } else if (b >= 0xC0 && b < 0xE0 && i + 1 < s.size()) {
            cp = ((b & 0x1Fu) << 6) | (static_cast<unsigned char>(s[i + 1]) & 0x3Fu);
            len = 2;
        }

        if (cp >= 0x0300 && cp <= 0x036F) { // dau roi (go dang to hop NFD): bo qua
            i += len;
            continue;
        }

        char c = boDauMotKyTu(cp);
        if (c == 0) {
            // Ky tu la khong phai chu tieng Viet: giu nguyen cac byte goc
            kq.append(s, i, len);
            cachTruoc = false;
        } else if (isspace(static_cast<unsigned char>(c))) {
            if (!cachTruoc) {
                kq.push_back(' ');
                cachTruoc = true;
            }
        } else {
            kq.push_back(c);
            cachTruoc = false;
        }
        i += len;
    }
    if (!kq.empty() && kq.back() == ' ') {
        kq.pop_back();
    }
    return kq;
}

// Ham bam da thuc (polynomial rolling hash) cho chuoi khoa.
// Nhan co so nguyen to 131 va lay mod kichThuocBang o moi buoc de tranh tran so.
int hamBamChuoi(const string& khoa, int kichThuocBang) {
    if (kichThuocBang <= 0 || khoa.empty()) {
        return 0;
    }

    unsigned long long hashVal = 0;
    const unsigned long long coSo = 131ULL;
    const unsigned long long modVal = static_cast<unsigned long long>(kichThuocBang);

    for (size_t i = 0; i < khoa.size(); ++i) {
        unsigned char ch = static_cast<unsigned char>(khoa[i]);
        hashVal = (hashVal * coSo + static_cast<unsigned long long>(ch)) % modVal;
    }

    return static_cast<int>(hashVal);
}

void khoiTaoBangBam(BangBamTram& bangBam,
                     const vector<string>& danhSachMaTram,
                     const vector<string>& danhSachTenTram,
                     int kichThuocMa,
                     int kichThuocTen) {
    bangBam.kichThuocMa = (kichThuocMa > 0) ? kichThuocMa : 61;
    bangBam.kichThuocTen = (kichThuocTen > 0) ? kichThuocTen : 61;
    bangBam.soLuongPhanTu = 0;

    bangBam.bangTheoMa.assign(bangBam.kichThuocMa, vector<BanGhiTram>());
    bangBam.bangTheoTen.assign(bangBam.kichThuocTen, vector<BanGhiTram>());

    size_t soLuong = danhSachMaTram.size();
    if (danhSachTenTram.size() < soLuong) {
        soLuong = danhSachTenTram.size();
    }

    for (size_t i = 0; i < soLuong; ++i) {
        chenTramVaoBangBam(bangBam, danhSachMaTram[i], danhSachTenTram[i]);
    }
}

void chenTramVaoBangBam(BangBamTram& bangBam,
                        const string& maTram,
                        const string& tenTram) {
    if (maTram.empty() && tenTram.empty()) {
        return;
    }

    BanGhiTram banGhi;
    banGhi.maTram = maTram;
    banGhi.tenTram = tenTram;
    banGhi.tenChuanHoa = chuanHoaTen(tenTram);

    // Chen vao bucket theo ma tram (Separate Chaining bang vector)
    int chiSoMa = hamBamChuoi(maTram, bangBam.kichThuocMa);
    bool daCoMa = false;
    for (size_t i = 0; i < bangBam.bangTheoMa[chiSoMa].size(); ++i) {
        if (bangBam.bangTheoMa[chiSoMa][i].maTram == maTram) {
            bangBam.bangTheoMa[chiSoMa][i].tenTram = tenTram;
            daCoMa = true;
            break;
        }
    }
    if (!daCoMa) {
        bangBam.bangTheoMa[chiSoMa].push_back(banGhi);
        bangBam.soLuongPhanTu++;
    }

    // Chen vao bucket theo ten tram (Separate Chaining bang vector)
    // Bam theo ten CHUAN HOA (khong dau, chu thuong) de go co dau/khong dau deu tim ra
    int chiSoTen = hamBamChuoi(banGhi.tenChuanHoa, bangBam.kichThuocTen);
    bool daCoTen = false;
    for (size_t i = 0; i < bangBam.bangTheoTen[chiSoTen].size(); ++i) {
        if (bangBam.bangTheoTen[chiSoTen][i].tenChuanHoa == banGhi.tenChuanHoa) {
            bangBam.bangTheoTen[chiSoTen][i].maTram = maTram;
            bangBam.bangTheoTen[chiSoTen][i].tenTram = tenTram;
            daCoTen = true;
            break;
        }
    }
    if (!daCoTen) {
        bangBam.bangTheoTen[chiSoTen].push_back(banGhi);
    }
}

bool traCuuTheoMa(const BangBamTram& bangBam,
                  const string& maTram,
                  BanGhiTram& ketQua,
                  int& soBuocDuyetChuoi) {
    soBuocDuyetChuoi = 0;
    if (bangBam.kichThuocMa <= 0 || bangBam.bangTheoMa.empty() || maTram.empty()) {
        return false;
    }

    int chiSo = hamBamChuoi(maTram, bangBam.kichThuocMa);
    const vector<BanGhiTram>& bucket = bangBam.bangTheoMa[chiSo];

    // Duyet tuan tu trong chuoi tai bucket chiSo de xu ly va cham
    for (size_t i = 0; i < bucket.size(); ++i) {
        soBuocDuyetChuoi++;
        if (bucket[i].maTram == maTram) {
            ketQua = bucket[i];
            return true;
        }
    }

    return false;
}

bool traCuuTheoTen(const BangBamTram& bangBam,
                   const string& tenTram,
                   BanGhiTram& ketQua,
                   int& soBuocDuyetChuoi) {
    soBuocDuyetChuoi = 0;
    if (bangBam.kichThuocTen <= 0 || bangBam.bangTheoTen.empty() || tenTram.empty()) {
        return false;
    }

    // Chuan hoa tu khoa: bo dau, doi chu thuong, bo khoang trang thua
    string khoa = chuanHoaTen(tenTram);
    if (khoa.empty()) {
        return false;
    }

    int chiSo = hamBamChuoi(khoa, bangBam.kichThuocTen);
    const vector<BanGhiTram>& bucket = bangBam.bangTheoTen[chiSo];

    // Duyet tuan tu trong chuoi tai bucket chiSo de xu ly va cham
    for (size_t i = 0; i < bucket.size(); ++i) {
        soBuocDuyetChuoi++;
        if (bucket[i].tenChuanHoa == khoa) {
            ketQua = bucket[i];
            return true;
        }
    }

    return false;
}

void traCuuTuyenQuaTram(const BangBamTram& bangBam,
                        const string& tuKhoaMaHoacTen,
                        const vector<string>& danhSachMaTuyen,
                        const vector<vector<string>>& danhSachTramCuaTungTuyen) {
    if (tuKhoaMaHoacTen.empty()) {
        cout << "[Thong bao] Tu khoa tra cuu tram rong.\n";
        return;
    }

    // Xac dinh ma tram chuan neu nguoi dung nhap ma hoac ten day du
    string maTramCanTim = tuKhoaMaHoacTen;
    BanGhiTram tramTimThay;
    int buoc = 0;

    if (traCuuTheoMa(bangBam, tuKhoaMaHoacTen, tramTimThay, buoc)) {
        maTramCanTim = tramTimThay.maTram;
    } else if (traCuuTheoTen(bangBam, tuKhoaMaHoacTen, tramTimThay, buoc)) {
        maTramCanTim = tramTimThay.maTram;
    }

    size_t soTuyen = danhSachMaTuyen.size();
    if (danhSachTramCuaTungTuyen.size() < soTuyen) {
        soTuyen = danhSachTramCuaTungTuyen.size();
    }

    // Mang danh dau dam bao moi tuyen chi hien thi toi da 1 lan
    vector<bool> daHienThiTuyen(soTuyen, false);
    int soTuyenTimThay = 0;

    for (size_t i = 0; i < soTuyen; ++i) {
        if (daHienThiTuyen[i]) {
            continue;
        }

        bool coDiQua = false;
        for (size_t j = 0; j < danhSachTramCuaTungTuyen[i].size(); ++j) {
            if (danhSachTramCuaTungTuyen[i][j] == maTramCanTim ||
                danhSachTramCuaTungTuyen[i][j] == tuKhoaMaHoacTen) {
                coDiQua = true;
                break;
            }
        }

        if (coDiQua) {
            daHienThiTuyen[i] = true;
            soTuyenTimThay++;

            cout << "- Tuyen: " << danhSachMaTuyen[i] << " | Cac tram thuoc tuyen: ";
            for (size_t j = 0; j < danhSachTramCuaTungTuyen[i].size(); ++j) {
                cout << danhSachTramCuaTungTuyen[i][j];
                if (j + 1 < danhSachTramCuaTungTuyen[i].size()) {
                    cout << " -> ";
                }
            }
            cout << "\n";
        }
    }

    if (soTuyenTimThay == 0) {
        cout << "[Thong bao] Khong co tuyen nao di qua tram \"" << tuKhoaMaHoacTen << "\".\n";
    }
}

void inThongKeBangBam(const BangBamTram& bangBam) {
    int bucketCoPhanTuMa = 0;
    size_t chuoiDaiNhatMa = 0;
    int soVaChamMa = 0;

    for (int i = 0; i < bangBam.kichThuocMa; ++i) {
        size_t sz = bangBam.bangTheoMa[i].size();
        if (sz > 0) {
            bucketCoPhanTuMa++;
            if (sz > 1) {
                soVaChamMa += static_cast<int>(sz - 1);
            }
            if (sz > chuoiDaiNhatMa) {
                chuoiDaiNhatMa = sz;
            }
        }
    }

    cout << "=== THONG KE BANG BAM NOI CHUOI (THEO MA TRAM) ===\n";
    cout << "Tong so tram da luu: " << bangBam.soLuongPhanTu << "\n";
    cout << "Kich thuoc bang: " << bangBam.kichThuocMa << "\n";
    cout << "So bucket co phan tu: " << bucketCoPhanTuMa << "\n";
    cout << "So lan va cham (tong phan tu vuot qua 1/bucket): " << soVaChamMa << "\n";
    cout << "Do dai chuoi noi dai nhat: " << chuoiDaiNhatMa << "\n";
}