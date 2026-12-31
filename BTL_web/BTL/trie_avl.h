#ifndef TRIE_AVL_H
#define TRIE_AVL_H

#include <string>
#include <vector>
#include <unordered_map>
#include "common.h"
#include "hash.h"

using namespace std;

// ==================== CÂY AVL (DUYỆT THEO TÊN A-Z) ====================
struct NodeAVL {
    int chiSoTram;          // Chỉ số trong g.tram
    string khoaTen;         // Tên chuẩn hóa để so sánh sắp xếp
    NodeAVL* trai;
    NodeAVL* phai;
    int chieuCao;

    NodeAVL(int idx, const string& khoa)
        : chiSoTram(idx), khoaTen(khoa), trai(nullptr), phai(nullptr), chieuCao(1) {}
};

struct CayAVL {
    NodeAVL* goc = nullptr;

    CayAVL() = default;
    ~CayAVL();
    CayAVL(const CayAVL&) = delete;
    CayAVL& operator=(const CayAVL&) = delete;
};

// ==================== CÂY TRIE (GỢI Ý TÊN THEO TIỀN TỐ) ====================
struct NodeTrie {
    unordered_map<char, NodeTrie*> con;
    bool ketThuc = false;
    vector<int> dsChiSoTram; // Lưu danh sách chỉ số trạm khớp
};

struct CayTrie {
    NodeTrie* goc = new NodeTrie();

    CayTrie() = default;
    ~CayTrie();
    CayTrie(const CayTrie&) = delete;
    CayTrie& operator=(const CayTrie&) = delete;
};

// Khởi tạo cả 2 cây từ DoThi g
void khoiTaoTrieVaAVL(CayTrie& trie, CayAVL& avl, const DoThi& g);

// Các thao tác trên AVL
void chenAVL(CayAVL& avl, int chiSoTram, const string& tenGoc, const string& maTram);
void duyetTheoTenAZ(const CayAVL& avl, const DoThi& g);

// Các thao tác trên Trie
void chenTrie(CayTrie& trie, int chiSoTram, const string& tenGoc);
vector<int> goiYTheoTienTo(const CayTrie& trie, const string& tuKhoa);

// Giải phóng bộ nhớ
void giaiPhongAVL(NodeAVL*& node);
void giaiPhongTrie(NodeTrie*& node);

#endif
