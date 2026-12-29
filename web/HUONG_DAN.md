# Demo web tìm đường xe buýt (WebAssembly)

## Mở ngay (không cần cài gì)
Mở `web/index.html` bằng Chrome/Edge/Firefox (bấm đúp). File `timduong.js` đã chứa sẵn code C++ biên dịch
và 3 file CSV, nên chạy được cả khi không có mạng (chỉ font chữ cần mạng).

## Cấu trúc
- `BTL/` : code của nhóm, GIỮ NGUYÊN, không sửa dòng nào. App console vẫn build như cũ.
- `web/web_bridge.cpp` : file cầu nối duy nhất mới thêm. Chỉ gọi lại các hàm có sẵn
  (docDoThi, bfs, dijkstra, astar, duongThu2, traCuuTheoMa/Ten, traCuuTuyenQuaTram,
  goiYTheoTienTo, duyetTheoTenAZ, inThongKeBangBam) rồi đổi kết quả sang JSON.
  Hàm nào in ra cout thì cầu nối "bắt" chữ in ra, không sửa hàm đó.
- `web/ghi_heap.h` : chỉ dùng cho bản web, chèn vào lúc biên dịch bằng cờ `-include`. Nó "bọc" HeapNho để ghi lại
  mỗi lần push/pop, nhờ vậy trang web vẽ lại đúng thứ tự Dijkstra và A* của nhóm đã duyệt. heap.h không bị sửa.
  Thứ tự của BFS lấy từ chính hàm bfs: gọi bfs(đi, v) thì kq.duyet cho biết v được lấy ra ở lượt thứ mấy.
- `web/index.html` : giao diện (3 bản đồ BFS / Dijkstra / A* chạy từng bước, tra cứu bảng băm, Trie, AVL,
  tab "Danh sách trạm" (sắp xếp + tìm nhị phân) và tab "Thực nghiệm" (biểu đồ, kiểm thử hàng loạt) của TV5).
- `web/timduong.js` : kết quả biên dịch (tự sinh ra, không sửa tay).
- `web/build.sh` : lệnh biên dịch lại.

## Phần TV5 (file mới: BTL/tv5.h, BTL/tv5.cpp)
- Merge sort, Quick sort, Heap sort tự cài (có đếm số lần so sánh); sắp trạm, tuyến, các đường đi tìm được.
- Tìm kiếm nhị phân theo mã / tên, so số bước với bảng băm của TV3.
- Thực nghiệm trên dữ liệu sinh ngẫu nhiên lớn dần: sắp xếp, BFS/Dijkstra/A*, tìm tuần tự/nhị phân/bảng băm.
  Bản console ghi thêm bảng ra thucnghiem_*.csv để dán vào báo cáo.
- Kiểm thử hàng loạt: mọi cặp trạm, 300 mảng thử sắp xếp, tra mọi trạm (hiện đạt 9043/9043).
- main.cpp chỉ đổi 2 dòng: thêm `#include "tv5.h"` và menu 5 gọi `menuTV5(g);`.
- Build console: g++ -std=c++17 -o app.exe main.cpp common.cpp hash.cpp BFS.cpp DIJKSTRA.cpp Astar.cpp DuongThu2.cpp trie_avl.cpp tv5.cpp

## Khi nhóm sửa code C++ hoặc CSV thì build lại
1. Cài Emscripten một lần: https://emscripten.org/docs/getting_started/downloads.html
   (git clone https://github.com/emscripten-core/emsdk.git; cd emsdk; ./emsdk install latest; ./emsdk activate latest)
2. Mở terminal emsdk (Windows: chạy `emsdk_env.bat`, Linux/Mac: `source ./emsdk_env.sh`).
3. Vào thư mục `web/` và chạy `./build.sh` (Windows: chạy câu lệnh em++ trong build.sh, thay `$CORE` bằng `../BTL`).
4. Mở lại `index.html`.

Lưu ý: main.cpp (menu console) không được đưa vào bản web vì web có giao diện riêng; nó vẫn dùng bình thường cho bản console.
Nếu nhóm đổi tên/tham số các hàm trong timduong.h, hash.h, trie_avl.h thì mới cần sửa web_bridge.cpp.
Muốn thử dữ liệu khác mà không build lại: tab "Nạp CSV khác" trên trang.
