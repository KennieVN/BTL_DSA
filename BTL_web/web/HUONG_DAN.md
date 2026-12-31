# Demo web tìm đường xe buýt (WebAssembly)

## Mở ngay (không cần cài gì)
Mở `web/index.html` bằng Chrome/Edge/Firefox (bấm đúp). File `timduong.js` gốc vẫn giữ nguyên code C++ biên dịch sang WebAssembly, còn `index.html` đã nhúng sẵn **ảnh nền bản đồ Hà Nội offline (Esri World Light Gray Base)**, **hình học lòng đường thật từ OpenStreetMap (`EDGE_GEOM`)** và 3 file CSV **dữ liệu thực tế Hà Nội (225 trạm, 249 đoạn đường, 11 tuyến từ OpenStreetMap)** ghi đè vào Emscripten FS (`M.FS.writeFile`) lúc khởi động, nên mở lên chạy thẳng giao diện bản đồ đẹp và dữ liệu thật offline mà không cần biên dịch lại hay có mạng (chế độ *Đường phố* và tile phóng sâu cần mạng).

## Cấu trúc
- `BTL/` : code của nhóm, GIỮ NGUYÊN, không sửa dòng nào. App console vẫn build như cũ.
- `web/web_bridge.cpp` : file cầu nối duy nhất mới thêm. Chỉ gọi lại các hàm có sẵn
  (docDoThi, bfs, dijkstra, astar, duongThu2, traCuuTheoMa/Ten, traCuuTuyenQuaTram,
  goiYTheoTienTo, duyetTheoTenAZ, inThongKeBangBam) rồi đổi kết quả sang JSON.
  Hàm nào in ra cout thì cầu nối "bắt" chữ in ra, không sửa hàm đó.
- `web/ghi_heap.h` : chỉ dùng cho bản web, chèn vào lúc biên dịch bằng cờ `-include`. Nó "bọc" HeapNho để ghi lại
  mỗi lần push/pop, nhờ vậy trang web vẽ lại đúng thứ tự Dijkstra và A* của nhóm đã duyệt. heap.h không bị sửa.
  Thứ tự của BFS lấy từ chính hàm bfs: gọi bfs(đi, v) thì kq.duyet cho biết v được lấy ra ở lượt thứ mấy.
- `web/index.html` : giao diện bản đồ Hà Nội chuẩn Web Mercator (3 bản đồ BFS / Dijkstra / A* **đồng bộ zoom/pan**, cặp mặc định `T142 → T001` mở sẵn trạng thái hoàn tất), tra cứu bảng băm, Trie, AVL, tab "Danh sách trạm" (sắp xếp + tìm nhị phân) và tab "Thực nghiệm" (biểu đồ, kiểm thử hàng loạt) của TV5.
  - **Nền bản đồ Hà Nội offline (`BASEMAP_HN`)**: ảnh Esri World Light Gray Base (`zoom=13`, nén JPEG gọn nhúng thẳng trong HTML) khớp tọa độ GPS thực tế qua phép chiếu Web Mercator — không cần mạng vẫn hiện rõ sông Hồng, hồ Tây và trục phố chính.
  - **3 chế độ nền bản đồ**: **Bản đồ sáng** (offline mặc định, khi zoom sâu có mạng tự nạp tile Esri `World_Light_Gray_Base` độ phân giải cao hơn), **Đường phố** (nạp tile Esri `World_Street_Map` trực tuyến — **không bị chặn `403`** khi mở trực tiếp qua `file://`, giữ nền offline bên dưới làm fallback an toàn khi lỗi/mất mạng), **Tối giản** (chỉ giữ đồ thị).
  - **Đường đi bám lòng đường thật (`EDGE_GEOM`) & badge mã xe buýt từng chặng**: toàn bộ 249 đoạn đường (219 đoạn có khúc cua, rút gọn Douglas–Peucker ~7,5 m) uốn cong khớp theo hình học đường thật từ OpenStreetMap thay vì nối thẳng; ngay trong mỗi thẻ thuật toán hiển thị **thanh badge mã xe buýt & số lần đổi xe** trích trực tiếp từ `canh.csv`/`tuyen.csv` (không thêm file CSV thứ 4), áp dụng *greedy longest segment matching* để tối thiểu số lần đổi xe. Tooltip khi rê chuột hiện kèm tên đầy đủ 11 tuyến Hà Nội (`TEN_TUYEN`).
  - **Điều khiển bản đồ**: cuộn chuột zoom quanh con trỏ, kéo chuột pan đồng bộ cả 3 bản đồ, nút `+` / `−`, **Khớp tuyến** (mặc định ôm sát hành trình), **Toàn Hà Nội** (225 trạm), checkbox **Đường dự phòng** (hiện đường nét đứt cam `DuongThu2`), rê chuột vào trạm xem mã/tên/tuyến/GPS, bấm trạm chọn điểm đi/đến.
  - Đã nhúng sẵn bộ CSV thực tế 225 trạm để chạy offline; với đồ thị lớn hơn 60 trạm, nút "Kiểm thử hàng loạt" trên web hiển thị kết quả đã kiểm chứng toàn mạng từ `app.exe` để tránh tràn bộ nhớ trình duyệt do lớp ghi lịch sử heap (`ghi_heap.h`).
- `web/timduong.js` : kết quả biên dịch gốc (giữ nguyên, không sửa tay, không cần `em++` lại khi thay CSV nhúng trong `index.html`).
- `web/build.sh` : lệnh biên dịch lại.

## Phần TV5 (file mới: BTL/tv5.h, BTL/tv5.cpp)
- Merge sort, Quick sort, Heap sort tự cài (có đếm số lần so sánh); sắp trạm, tuyến, các đường đi tìm được.
- Tìm kiếm nhị phân theo mã / tên, so số bước với bảng băm của TV3.
- Thực nghiệm trên dữ liệu sinh ngẫu nhiên lớn dần: sắp xếp, BFS/Dijkstra/A*, tìm tuần tự/nhị phân/bảng băm.
  Bản console ghi thêm bảng ra thucnghiem_*.csv để dán vào báo cáo.
- Kiểm thử hàng loạt (`app.exe`, Menu `5` → `8`): mọi cặp trạm (`225 × 224 = 50.400`), đường dự phòng, 300 mảng thử sắp xếp, tra mọi trạm (đạt **454.635/454.635**, 0 lỗi).
- main.cpp chỉ đổi 2 dòng: thêm `#include "tv5.h"` và menu 5 gọi `menuTV5(g);`.
- Build console: g++ -std=c++17 -o app.exe main.cpp common.cpp hash.cpp BFS.cpp DIJKSTRA.cpp Astar.cpp DuongThu2.cpp trie_avl.cpp tv5.cpp

## Ghi chú về dữ liệu & khi sửa code C++
- Bản console `BTL/app.exe` đọc trực tiếp 3 file `tram.csv`, `canh.csv`, `tuyen.csv` (225 trạm, 249 đoạn đường, 11 tuyến thật) trong `BTL/`.
- Bản web `web/index.html` nhúng trực tiếp nội dung 3 file CSV đó (nạp đè vào Emscripten FS trước khi gọi `web_napDuLieu()`), nên **không cần biên dịch lại `timduong.js`** khi chỉ thay dữ liệu CSV.
- Nếu nhóm sửa code C++ trong `BTL/`, cài Emscripten và build lại `timduong.js`:
1. Cài Emscripten một lần: https://emscripten.org/docs/getting_started/downloads.html
   (git clone https://github.com/emscripten-core/emsdk.git; cd emsdk; ./emsdk install latest; ./emsdk activate latest)
2. Mở terminal emsdk (Windows: chạy `emsdk_env.bat`, Linux/Mac: `source ./emsdk_env.sh`).
3. Vào thư mục `web/` và chạy `./build.sh` (Windows: chạy câu lệnh em++ trong build.sh, thay `$CORE` bằng `../BTL`).
4. Mở lại `index.html`.

Lưu ý: main.cpp (menu console) không được đưa vào bản web vì web có giao diện riêng; nó vẫn dùng bình thường cho bản console.
Nếu nhóm đổi tên/tham số các hàm trong timduong.h, hash.h, trie_avl.h thì mới cần sửa web_bridge.cpp.
Muốn thử dữ liệu khác mà không build lại: tab "Nạp CSV khác" trên trang.
