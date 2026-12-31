#!/bin/sh
# Biên dịch code C++ của nhóm + web_bridge.cpp sang WebAssembly.
# Chạy trong thư mục web/, với thư mục BTL gốc nằm ở ../BTL (không sửa file nào trong đó).
CORE=${CORE:-../BTL}
# -include ghi_heap.h: bọc HeapNho để ghi thứ tự push/pop (xem ghi_heap.h), không sửa file nào của nhóm
em++ -std=c++17 -O2 -I. -I"$CORE" -include ghi_heap.h web_bridge.cpp \
  "$CORE/common.cpp" "$CORE/hash.cpp" "$CORE/BFS.cpp" "$CORE/DIJKSTRA.cpp" \
  "$CORE/Astar.cpp" "$CORE/DuongThu2.cpp" "$CORE/trie_avl.cpp" "$CORE/tv5.cpp" \
  --embed-file "$CORE/tram.csv@tram.csv" --embed-file "$CORE/canh.csv@canh.csv" --embed-file "$CORE/tuyen.csv@tuyen.csv" \
  -sMODULARIZE=1 -sEXPORT_NAME=TaoModule -sSINGLE_FILE=1 -sALLOW_MEMORY_GROWTH=1 -sENVIRONMENT=web,node \
  -sEXPORTED_FUNCTIONS=_web_napDuLieu,_web_doThi,_web_timDuong,_web_traCuu,_web_goiY,_web_dsAZ,_web_thongKeBam,_web_buoc,_web_tv5SapTram,_web_tv5SapTuyen,_web_tv5SapDuong,_web_tv5Tim,_web_tv5TNSapXep,_web_tv5TNTimDuong,_web_tv5TNTimKiem,_web_tv5KiemThu \
  -sEXPORTED_RUNTIME_METHODS=cwrap,FS,UTF8ToString \
  -o timduong.js
