# TV05 – Sắp xếp, tìm kiếm và thực nghiệm

## Phạm vi thực hiện
- Tự cài **Merge Sort, Quick Sort, Heap Sort** (`tv5.h`), dùng chung cho mọi kiểu dữ liệu. Mỗi lần sắp đều đếm **số lần so sánh** và **số phép gán** (Merge tính cả ghi vào mảng phụ và chép trở lại; Quick/Heap tính 3 phép gán cho mỗi lần đổi chỗ).
- Sắp xếp trên **chỉ số**, dữ liệu `DoThi` gốc không bị thay đổi:
  - Trạm: theo mã, theo tên A-Z (tên đã chuẩn hóa bằng `chuanHoaTen()` của TV3), theo số tuyến đi qua, theo số trạm kề.
  - Tuyến: theo số trạm, theo tổng số phút.
  - Các đường đã tìm (Dijkstra của nhóm) từ một trạm tới mọi trạm: theo số phút hoặc số chặng.
- **Tìm kiếm nhị phân** theo mã hoặc tên (có dấu / không dấu), so số bước với bảng băm của TV3.
- **Thực nghiệm** trên dữ liệu sinh ngẫu nhiên, lớn dần (seed cố định, tái lập được):
  - 3 thuật toán sắp xếp, n = 1.000 → 200.000, dữ liệu ngẫu nhiên / đã sắp / sắp ngược, đối chiếu với `std::sort`.
  - BFS, Dijkstra, A* trên mạng 100 → 10.000 trạm (lưới, luôn liên thông), 200 cặp đi - đến mỗi cỡ.
  - Tìm tuần tự / nhị phân / bảng băm, n = 100 → 100.000.
  - Bản console ghi mỗi bảng ra `thucnghiem_*.csv` để vẽ biểu đồ hoặc dán vào báo cáo.
- **Kiểm thử hàng loạt**: mọi cặp trạm qua BFS, Dijkstra, A*, đường dự phòng (đường hợp lệ, số phút khớp, BFS ít chặng nhất, A* bằng Dijkstra); 300 mảng thử cho 3 thuật toán sắp xếp (có phần tử trùng, kiểm tra Merge sort ổn định); tra mọi trạm bằng nhị phân so với bảng băm. Kết quả hiện tại: **đạt 9043/9043 ca**.

## Tệp
- `tv5.h`: 3 thuật toán sắp xếp (template) và khai báo các hàm.
- `tv5.cpp`: sắp xếp dữ liệu đề tài, tìm nhị phân, thực nghiệm, kiểm thử, menu 5.
- `main.cpp`: chỉ thêm `#include "tv5.h"` và cho lựa chọn 5 gọi `menuTV5(g)`.
- Web: tab "Danh sách trạm" và "Thực nghiệm" (gọi lại đúng các hàm trên qua `web/web_bridge.cpp`).

## Độ phức tạp
| Thuật toán | Tốt nhất | Trung bình | Xấu nhất | Bộ nhớ phụ |
|---|---:|---:|---:|---:|
| Merge Sort | O(n log n) | O(n log n) | O(n log n) | O(n) |
| Quick Sort | O(n log n) | O(n log n) | O(n²) | O(log n) |
| Heap Sort | O(n log n) | O(n log n) | O(n log n) | O(1) |
| Binary Search | O(1) | O(log n) | O(log n) | O(1) |

Quick Sort chọn chốt là trung vị của 3 phần tử (đầu, giữa, cuối) và đệ quy phía ngắn trước, nên dữ liệu đã sắp / sắp ngược không rơi vào O(n²) và độ sâu đệ quy chỉ O(log n).
Binary Search cần danh sách đã sắp theo cùng khóa; thời gian tìm không tính thời gian sắp.

## Một số kết quả (máy thử, dữ liệu ngẫu nhiên)
| n | Merge (ms) | Quick (ms) | Heap (ms) | So sánh Merge | So sánh Quick | So sánh Heap | Gán Merge | Gán Quick | Gán Heap |
|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 10.000 | 0,66 | 0,61 | 0,80 | 120.495 | 172.893 | 235.190 | 267.232 | 114.257 | 372.387 |
| 100.000 | 9,6 | 8,9 | 11,5 | 1.536.017 | 2.021.067 | 3.019.149 | 3.337.856 | 1.398.777 | 4.723.473 |
| 200.000 | 18,8 | 15,9 | 23,2 | 3.272.370 | 4.374.706 | 6.439.707 | 7.075.712 | 2.914.180 | 10.051.758 |

Nhận xét: Quick Sort nhanh nhất vì ít phép gán nhất; Merge Sort so sánh ít nhất nhưng gán nhiều (mảng phụ); Heap Sort nhiều cả so sánh lẫn gán nên chậm nhất, bù lại không tốn bộ nhớ phụ.
Tìm đường: A* duyệt khoảng một nửa số trạm so với Dijkstra nhưng mỗi bước tốn thêm phép tính khoảng cách, nên thời gian chỉ nhỉnh hơn ít. Tìm kiếm: tuần tự tăng theo n, nhị phân theo log n (~15 bước ở 50.000), bảng băm gần như không đổi (~1,5 bước).

## Biên dịch và chạy
Đứng trong thư mục `BTL`:

```bash
g++ -std=c++17 -O2 main.cpp common.cpp hash.cpp BFS.cpp DIJKSTRA.cpp Astar.cpp DuongThu2.cpp trie_avl.cpp tv5.cpp -o app.exe
```

Chọn `5` ở menu chính.

## Lưu ý khi đọc kết quả
- Thời gian phụ thuộc máy và tải máy; mảng nhỏ được chạy nhiều lần lấy trung bình, tìm đường chạy 3 lượt lấy lượt nhanh nhất. Số lần so sánh, số phép gán, số trạm duyệt thì không phụ thuộc máy.
- Với 30 trạm thật, thời gian chỉ vài micro giây và dao động mạnh, nên phần so sánh tốc độ dùng dữ liệu sinh lớn dần.
