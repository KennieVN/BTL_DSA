// Phần của TV2: các thuật toán tìm đường
#pragma once
#include "common.h"

KetQua bfs(const DoThi& g, int bd, int dich);
KetQua dijkstra(const DoThi& g, int bd, int dich);
KetQua astar(const DoThi& g, int bd, int dich);
KetQua duongThu2(const DoThi& g, int bd, int dich);
