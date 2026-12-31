#include "trie_avl.h"
#include <iostream>
#include <sstream>
#include <algorithm>

using namespace std;

// ==================== CÁC HÀM BỔ TRỢ AVL ====================
static int layChieuCao(NodeAVL* n) {
    return n ? n->chieuCao : 0;
}

static int layHeSoCanBang(NodeAVL* n) {
    return n ? layChieuCao(n->trai) - layChieuCao(n->phai) : 0;
}

static void capNhatChieuCao(NodeAVL* n) {
    if (n) {
        n->chieuCao = 1 + max(layChieuCao(n->trai), layChieuCao(n->phai));
    }
}

static NodeAVL* xoayPhai(NodeAVL* y) {
    NodeAVL* x = y->trai;
    NodeAVL* T2 = x->phai;

    x->phai = y;
    y->trai = T2;

    capNhatChieuCao(y);
    capNhatChieuCao(x);
    return x;
}

static NodeAVL* xoayTrai(NodeAVL* x) {
    NodeAVL* y = x->phai;
    NodeAVL* T2 = y->trai;

    y->trai = x;
    x->phai = T2;

    capNhatChieuCao(x);
    capNhatChieuCao(y);
    return y;
}

static NodeAVL* chenNodeAVL(NodeAVL* node, int chiSoTram, const string& khoa) {
    if (!node) return new NodeAVL(chiSoTram, khoa);

    if (khoa < node->khoaTen) {
        node->trai = chenNodeAVL(node->trai, chiSoTram, khoa);
    } else if (khoa > node->khoaTen) {
        node->phai = chenNodeAVL(node->phai, chiSoTram, khoa);
    } else {
        return node; // Tránh trùng lặp
    }

    capNhatChieuCao(node);
    int cb = layHeSoCanBang(node);

    // Mất cân bằng Trái - Trái
    if (cb > 1 && khoa < node->trai->khoaTen)
        return xoayPhai(node);

    // Mất cân bằng Phải - Phải
    if (cb < -1 && khoa > node->phai->khoaTen)
        return xoayTrai(node);

    // Mất cân bằng Trái - Phải
    if (cb > 1 && khoa > node->trai->khoaTen) {
        node->trai = xoayTrai(node->trai);
        return xoayPhai(node);
    }

    // Mất cân bằng Phải - Trái
    if (cb < -1 && khoa < node->phai->khoaTen) {
        node->phai = xoayPhai(node->phai);
        return xoayTrai(node);
    }

    return node;
}

void chenAVL(CayAVL& avl, int chiSoTram, const string& tenGoc, const string& maTram) {
    // Ghép thêm mã trạm vào sau khóa để 2 trạm cùng tên vẫn đứng cạnh nhau thay vì bị ghi đè
    string khoa = chuanHoaTen(tenGoc) + "_" + maTram;
    avl.goc = chenNodeAVL(avl.goc, chiSoTram, khoa);
}

static void inOrderAVL(NodeAVL* node, const DoThi& g) {
    if (!node) return;
    inOrderAVL(node->trai, g);
    const Tram& t = g.tram[node->chiSoTram];
    cout << "  " << t.ma << " - " << t.ten << "\n";
    inOrderAVL(node->phai, g);
}

void duyetTheoTenAZ(const CayAVL& avl, const DoThi& g) {
    if (!avl.goc) {
        cout << "Danh sach tram rong.\n";
        return;
    }
    inOrderAVL(avl.goc, g);
}

// ==================== CÁC HÀM BỔ TRỢ TRIE ====================
static void chenMotChuoiVaoTrie(NodeTrie* goc, const string& chuoi, int chiSoTram) {
    if (chuoi.empty()) return;
    NodeTrie* cur = goc;
    for (char c : chuoi) {
        if (cur->con.find(c) == cur->con.end()) {
            cur->con[c] = new NodeTrie();
        }
        cur = cur->con[c];
    }
    cur->ketThuc = true;
    // Chỉ thêm nếu chỉ số trạm chưa có trong node này
    if (find(cur->dsChiSoTram.begin(), cur->dsChiSoTram.end(), chiSoTram) == cur->dsChiSoTram.end()) {
        cur->dsChiSoTram.push_back(chiSoTram);
    }
}

void chenTrie(CayTrie& trie, int chiSoTram, const string& tenGoc) {
    if (!trie.goc) trie.goc = new NodeTrie();
    string tenChuan = chuanHoaTen(tenGoc);
    // 1. Chèn toàn bộ cụm tên (VD: "ben xe my dinh")
    chenMotChuoiVaoTrie(trie.goc, tenChuan, chiSoTram);

    // 2. Chèn từng hậu tố từ mỗi từ (VD: "xe my dinh", "my dinh", "dinh")
    // Giúp gõ "my dinh" vẫn gợi ý ra "Ben xe My Dinh"
    for (size_t i = 0; i < tenChuan.size(); ++i) {
        if (tenChuan[i] == ' ' && i + 1 < tenChuan.size()) {
            chenMotChuoiVaoTrie(trie.goc, tenChuan.substr(i + 1), chiSoTram);
        }
    }
}

static void gomKetQuaDFS(NodeTrie* node, vector<int>& ketQua) {
    if (!node) return;
    if (node->ketThuc) {
        for (int idx : node->dsChiSoTram) {
            if (find(ketQua.begin(), ketQua.end(), idx) == ketQua.end()) {
                ketQua.push_back(idx);
            }
        }
    }
    for (auto& kv : node->con) {
        gomKetQuaDFS(kv.second, ketQua);
    }
}

vector<int> goiYTheoTienTo(const CayTrie& trie, const string& tuKhoa) {
    vector<int> ketQua;
    string khoa = chuanHoaTen(tuKhoa);
    if (khoa.empty() || !trie.goc) return ketQua;

    NodeTrie* cur = trie.goc;
    for (char c : khoa) {
        auto it = cur->con.find(c);
        if (it == cur->con.end()) {
            return ketQua; // Không khớp tiền tố
        }
        cur = it->second;
    }

    gomKetQuaDFS(cur, ketQua);
    return ketQua;
}

// ==================== KHỞI TẠO & DỌN DẸP ====================
void khoiTaoTrieVaAVL(CayTrie& trie, CayAVL& avl, const DoThi& g) {
    for (int i = 0; i < (int)g.tram.size(); ++i) {
        chenAVL(avl, i, g.tram[i].ten, g.tram[i].ma);
        chenTrie(trie, i, g.tram[i].ten);
    }
}

void giaiPhongAVL(NodeAVL*& node) {
    if (!node) return;
    giaiPhongAVL(node->trai);
    giaiPhongAVL(node->phai);
    delete node;
    node = nullptr;
}

void giaiPhongTrie(NodeTrie*& node) {
    if (!node) return;
    for (auto& kv : node->con) {
        giaiPhongTrie(kv.second);
    }
    delete node;
    node = nullptr;
}

CayAVL::~CayAVL() {
    giaiPhongAVL(goc);
}

CayTrie::~CayTrie() {
    giaiPhongTrie(goc);
}
