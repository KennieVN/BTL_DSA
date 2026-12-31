# Kết quả thử nghiệm trên dữ liệu xe buýt Hà Nội thật (OpenStreetMap)

Toàn bộ dữ liệu và hình minh họa trong thư mục này được lấy trực tiếp từ **OpenStreetMap (Overpass API)**, chuẩn hóa sang đúng định dạng 3 tệp CSV của nhóm (`tram.csv`, `canh.csv`, `tuyen.csv`), và kiểm chứng trực tiếp bằng mã nguồn C++17 trong `BTL_web\BTL\`.

---

## 1. Nguồn dữ liệu thật (11 tuyến xe buýt Hà Nội)

Truy vấn từ Overpass API (`https://overpass-api.de/api/interpreter`) thông qua script `tai_du_lieu_osm.py`:

| Mã tuyến | OSM Relation ID | Tên tuyến thực tế | Số trạm sau chuẩn hóa | Vận tốc áp dụng | Ghi chú phạm vi |
|---|---|---|---:|---:|---|
| `01` | `12846900` | Bến xe Gia Lâm – Bến xe Yên Nghĩa | 38 | 18 km/h | Đủ tuyến |
| `02` | `12851968` | Bác Cổ – Bến xe Yên Nghĩa | 40 | 18 km/h | Đủ tuyến |
| `05` | `12744117` | Bến xe Yên Sở – ĐH Tài nguyên & Môi trường HN | 36 | 18 km/h | Đủ tuyến (cập nhật 25/12/2026) |
| `16` | `12822101` | Bến xe Mỹ Đình – Bến xe Yên Sở | 30 | 18 km/h | Đủ tuyến (cập nhật 01/11/2026) |
| `22B` | `13009894` | Bến xe Giáp Bát – Đô Nghĩa (Hà Đông) | 32 | 18 km/h | **Dừng cổng ĐH Thăng Long (`T001`)** |
| `24` | `12849886` | Long Biên – Ngã Tư Sở – Cầu Giấy | 29 | 18 km/h | Đủ tuyến |
| `29` | `12928807` | Bến xe Giáp Bát – Tân Lập | 36 | 18 km/h | **Dừng cổng `T001`**; cắt bbox nội đô (đến Nhổn) |
| `60A` | `12864936` | KĐT Pháp Vân, Tứ Hiệp – CV Nước Hồ Tây | 36 | 18 km/h | **Dừng cổng `T001`**; cắt bbox (đến `527 Phạm Văn Đồng`) |
| `60B` | `12834879` | Bến xe Nước Ngầm – ĐH Tài chính - Ngân hàng HN | 30 | 18 km/h | Cắt bbox (đến `527 Phạm Văn Đồng`) |
| `104` | `12853752` | Hoàng Liệt – Mỹ Đình | 33 | 18 km/h | Đủ tuyến |
| `BRT01` | `12031903` | Bến xe Yên Nghĩa – Bến xe Kim Mã | 23 | 20 km/h | Đủ tuyến |

> **Phân nhóm tuyến theo ĐH Thăng Long (`T001` — đường Nghiêm Xuân Yêm):**
> - **3 tuyến dừng trực tiếp cổng ĐH Thăng Long (`T001`):** `22B`, `29`, `60A`.
> - **3 tuyến lân cận khu vực Kim Giang – Định Công Thượng (`T002`):** `05`, `60B`, `104`.
> - **5 tuyến trục chính nội đô giao cắt:** `01`, `02`, `16`, `24`, `BRT01`.

### Quy trình chuẩn hóa (`tai_du_lieu_osm.py`)
1. Chiếu 100% node trạm lên hình học các `way` đường phố thật của từng relation (sai số chiếu tối đa ≤ 18 m), sắp xếp lại theo thứ tự cung đường `arc_km` và **xoay vòng tuyến `29`** để loại bước nhảy giả `13,65 km` giữa Nhổn và BX Giáp Bát (`missing tuyen→canh = 0`, `missing canh→tuyen = 0`).
2. Lọc vùng nội đô Hà Nội (`20,945 ≤ vĩ độ ≤ 21,060`; `105,735 ≤ kinh độ ≤ 105,890`).
3. Hiệu chỉnh tọa độ gốc ĐH Thăng Long thành **`20,97623; 105,81579`** → **`T001 = "Trường Đại học Thăng Long"`** (cách cổng `111,6 m`, `km_den_DH_Thang_Long = 0,0`). Trạm `45 - Ngõ 2 Định Công Thượng` trở về **`T002`** và bỏ hậu tố `(ĐH Thăng Long)`.
4. Gom cụm **complete-linkage bán kính `R = 125 m`** (gom trước cùng `osm_id` thành cột dừng vật lý) và **cấm gộp 2 trạm cùng tuyến (`ref`)**: đường kính cụm lớn nhất **`123,6 m`** (`≤ 150 m`), **`0` lần tự gộp cùng tuyến** → **`225` trạm**, **`249` cạnh vô hướng**, **`11` tuyến**, **`1` thành phần liên thông duy nhất**.
5. **190 / 249 cạnh (`76,3%`)** đo trực tiếp chiều dài cung đường trên `way` thật của OSM; phần còn lại dùng fallback `1,25 × Haversine` (kẹp sàn `0,15 km` cho 2 cạnh rất ngắn: `T037–T040` nội bến BX Giáp Bát và `T214–T216`).
6. Chuẩn hóa vận tốc nhất quán: **`18 km/h`** (buýt thường, `227` cạnh) và **`20 km/h`** (`BRT01`, `22` cạnh — gồm cả `2` cạnh dùng chung `T127–T135` và `T143–T152`).
7. Kiểm tra điều kiện nhất quán heuristic của `Astar.cpp` (`h(v) = 1,5 × D`): tỷ số `phút / km chim bay` trên toàn bộ **249 cạnh** nằm trong **`[3,056 ; 12,199]`** (trung bình **`3,996`**), **100% lớn hơn ngưỡng `1,500`**.

---

## 2. Kết quả kiểm chứng trên mã nguồn C++17 (`app.exe` và mô-đun lõi)

Chạy trực tiếp trên các tệp lõi C++17 trong `BTL_web\BTL\` (`common.cpp`, `BFS.cpp`, `DIJKSTRA.cpp`, `Astar.cpp`, `DuongThu2.cpp`, `hash.cpp`, `trie_avl.cpp`, `tv5.cpp`, biên dịch sạch `0` cảnh báo bằng `g++ 13.2.0 -std=c++17 -O2 -Wall -Wextra -Wpedantic -Wshadow`) kết hợp kiểm chứng độc lập bằng Floyd-Warshall, Bellman-Ford, Yen $K=2$ và vét cạn nhánh-cận DFS.

### 2.1. Tìm đường trên toàn bộ `225 × 224 = 50.400` cặp trạm
| Chỉ số | Kết quả |
|---|---|
| Số cặp không liên thông | `0` |
| Lỗi tính hợp lệ BFS / Dijkstra / A* | `0 / 0 / 0` |
| Sai lệch chi phí giữa A* và Dijkstra | **`0 / 50.400`** |
| Số cặp BFS chậm hơn Dijkstra | **`19.265` cặp (`38,2%`)** |
| Số chặng TB (BFS / Dijkstra) | `16,24` / `16,45` chặng |
| Thời gian TB (BFS / Dijkstra) | `32,01` / `31,55` phút |
| Chênh lệch lớn nhất `BFS − Dijkstra` | **`13,48` phút** (`T129 160 Tôn Đức Thắng → T075 Tập thể A10 - 128C Đại La`) |
| Số trạm duyệt TB (BFS / Dijkstra / A*) | `113,50` / `113,50` / **`80,48`** (**A* giảm `29,1%`**) |

### 2.2. Hành trình tiêu biểu: Cầu Giấy (`T142`) → ĐH Thăng Long (`T001`)
| Thuật toán | Số chặng | Thời gian (phút) | Số trạm duyệt | Ghi chú |
|---|---:|---:|---:|---|
| **BFS** | 17 | `34,32` | 138 / 225 | Cùng 17 chặng nhưng **chậm hơn `+2,08` phút** |
| **Dijkstra** | 17 | **`32,24`** | 121 / 225 | Chuẩn tối ưu thời gian (rẽ tây qua Vũ Phạm Hàm – Trung Kính – Nguyễn Tuân) |
| **A\*** | 17 | **`32,24`** | **84 / 225** | Khớp 100% tối ưu, **giảm `30,6%` trạm duyệt** |
| **Dự phòng (`DuongThu2`)** | 17 | `34,32` | 2.087 (cộng dồn) | Rẽ đông qua Nguyễn Khang – Giáp Nhất – Vũ Tông Phan (`+2,08` phút; **trùng lộ trình BFS**) |

*Đoạn tách nhánh giữa đường tối ưu và đường dự phòng trải dài từ **`T108` (`794 Đường Láng`)** đến **`T023` (`386 Nguyễn Trãi - Cục Sở hữu Trí tuệ`)**.*

### 2.3. Kiểm thử hàng loạt trên `app.exe` (Menu 5 → 8: `kiemThuHangLoat`)
Kết quả thực thi trực tiếp từ **`BTL_web\BTL\app.exe`** (Menu 5 → 8) sau khi thay 3 tệp CSV 225 trạm thật:
> **`Ket qua: DAT 454635 / 454635 ca kiem thu (0 loi; 0/50400 cap A* lech chi phi voi Dijkstra)`**

| Nhóm kiểm thử | Cách tính | Số ca kiểm thử | Kết quả |
|---|---|---:|---|
| Tìm đường chính (BFS / Dijkstra / A\*) | `50.400 × 7` (50.400/50.400 cặp liên thông) | **`352.800`** | Đạt 100% |
| Đường dự phòng (`DuongThu2`) | `50.092 × 2` (`308` cặp không có đường dự phòng) | **`100.184`** | Đạt 100% |
| Thuật toán sắp xếp (Merge / Quick / Heap) | `300 × 4` | **`1.200`** | Đạt 100% |
| Đối chiếu Tìm nhị phân vs Bảng băm | `225 + 225 + 1` | **`451`** | Đạt 100% |
| **Tổng cộng** | | **`454.635`** | **Đạt 100% (0 lỗi)** |

### 2.4. Kiểm chứng CTDL trên dữ liệu thật (225 trạm)
- **Bảng băm (mặc định 61 bucket, `α = 3,69`):**
  - Theo mã: đủ `61` trên `61` bucket có dữ liệu (`100%`), `164` va chạm, chuỗi dài nhất `5`, TB **`2,41` bước**.
  - Theo tên: `59` trên `61` bucket có dữ liệu, `166` va chạm, chuỗi dài nhất `8`, TB **`2,88` bước**.
  - *(Nhận xét: giữ nguyên 61 bucket khi nâng lên 225 trạm làm hệ số tải `α = 3,69`, số bước tăng so với 30 trạm nhưng vẫn nhanh hơn tìm kiếm nhị phân gần 2,4–2,9 lần; nên nâng lên ~`457` bucket để đạt `α < 0,5`.)*
- **Tìm kiếm nhị phân:** khớp **225 / 225** cả mã và tên với bảng băm, TB **`6,90` bước**.
- **Cây AVL (`khoiTaoTrieVaAVL`):** đủ **`225`** nút, chiều cao **`9`** (tối thiểu lý thuyết `8`, cận trên chặt Fibonacci = **`10`** vì $N(10)=143 \le 225 < 232=N(11)$), đúng thứ tự A–Z; kiểm chứng độc lập xác nhận `107` lần cân bằng lại (`29 LL, 22 RR, 31 LR, 25 RL`, tương đương `163` phép xoay đơn cơ sở).
- **Trie gợi ý tên (`khoiTaoTrieVaAVL`):** **`1.603`** lượt chèn `chenMotChuoiVaoTrie` (`225` tên đầy đủ + `1.378` hậu tố đầu từ) / **`1.382`** chuỗi duy nhất (`225` tên đầy đủ duy nhất, `1.159` hậu tố duy nhất; `2` chuỗi trùng giữa tên và hậu tố); tổng cộng **`25.295` nút tính cả gốc (`25.294` nút không tính nút gốc)**, độ sâu tối đa **`91`**, tổng ký tự chèn **`33.787`**, dung lượng `2,12 MB` riêng struct (`sizeof(NodeTrie) = 88 B`), `5,09 MB` payload heap và `5,86 MB` RAM tiến trình OS (`PrivateUsage`, 0 rò rỉ khi giải phóng).
  - Kết quả gợi ý thực tế: `"my dinh"` → `6` trạm, `"giap bat"` → `3`, `"yen nghia"` → `1`, `"thang long"` → `2`, `"cau giay"` → `4`, `"kim ma"` → `1`.

---

## 3. So sánh toàn diện: Bản cũ gốc (30 trạm giả lập) vs Bản mới thật (225 trạm OSM)

| Tiêu chí | Bản cũ gốc (30 trạm giả lập) | Bản mới thật (225 trạm OSM) | Ý nghĩa / Nhận xét |
|---|---:|---:|---|
| Nguồn dữ liệu | Tự thiết kế / giả lập | **OpenStreetMap (Overpass API, 11 Relation ID)** | Sát địa lý, tên trạm và lộ trình thật |
| Số trạm (`n`) / Số cạnh (`m`) / Số tuyến | `30` / `38` / `11` | **`225` / `249` / `11`** | Quy mô đỉnh ×7,5; cạnh ×6,6 |
| Tổng số cặp trạm có thứ tự `n(n−1)` | `870` | **`50.400`** | Quy mô kiểm thử đường đi ×57,9 |
| Lỗi định dạng Excel ở `canh.csv` | `3` ô (`9-Mar`, `5-Mar`, `5-Jan`) | **`0` (UTF-8 thuần)** | Loại bỏ hoàn toàn lỗi ngày tháng Excel |
| Chiều dài cạnh `km` (TB `[min; max]`) | `3,54` `[0,37; 23,28]` | **`0,60` `[0,15; 2,93]`** | Mật độ trạm dừng sát thực tế nội đô |
| Vận tốc khai báo (`km/h`) | `45,4–50,0` (lý tưởng cao) | **`18,0` (buýt thường) / `20,0` (`BRT01`)** | Gần tốc độ vận hành Hà Nội hơn |
| Độ vòng `km / Haversine` (`detour`) | `[1,297; 1,307]` (TB `1,300`) | **`[1,019; 3,660]`** (TB `1,209`) | `190/249` (`76,3%`) cạnh đo trực tiếp trên `way` OSM |
| Tỷ số `phút / Haversine` (ngưỡng `1,500`) | `[1,534; 1,761]` (TB `1,640`) | **`[3,056; 12,199]`** (TB `3,996`) | Biên an toàn heuristic A\* rộng hơn rõ rệt |
| Cặp BFS chậm hơn Dijkstra | `205 / 870` (`23,6%`) | **`19.265 / 50.400` (`38,2%`)** | Chênh lệch thời gian xảy ra thường xuyên hơn |
| Chênh lệch lớn nhất `BFS − Dijkstra` | `9,70` phút | **`13,48` phút** (`T129 → T075`) | Tối ưu theo trọng số thời gian càng giá trị |
| Mức giảm trạm duyệt TB của A\* vs Dijkstra | **`50,4%`** | **`29,1%`** (`80,48` vs `113,50`) | Vẫn cắt gần 1/3 không gian tìm kiếm |
| Cặp không có đường dự phòng (`co = false`) | `24 / 870` (`2,76%`) | **`308 / 50.400` (`0,61%`)** | Ít nhánh cụt cô lập hơn theo tỷ lệ |
| Hành trình tiêu biểu | `T21 → T01` (3 vs 4 chặng; `17,3 vs 15,3 p`; A\* `8/15 = -46,7%`) | **`T142 → T001`** (17 chặng; `34,32 vs 32,24 p`; A\* `84/121 = -30,6%`) | Đúng cổng ĐH Thăng Long (`T001`, cách `111,6 m`) |
| Kiểm thử hàng loạt `app.exe` (Menu 5) | `9.043 / 9.043` | **`454.635 / 454.635`** (0 lỗi; `0/50.400` lệch A\*) | Quy mô kiểm thử ×50,3 |
| Bảng băm (`61` bucket cố định) | `α = 0,49`; mã `3` / tên `5` va chạm; TB `1,10 / 1,17` bước | **`α = 3,69`**; mã `164` / tên `166` va chạm; TB **`2,41 / 2,88`** bước | Nút thắt lộ rõ khi `n = 225` (nên tăng ~`457` bucket) |
| Tìm kiếm nhị phân (bước TB) | — (kiểm chứng `30/30`) | **`6,90` bước** (`225/225` khớp bảng băm) | Tăng nhẹ theo `log₂(n)` |
| Cây AVL (số nút / chiều cao) | `30` / `6` | **`225` / `9`** (đúng A–Z) | Duy trì chiều cao `O(log n)` tốt |
| Trie gợi ý tên | `588` nút (`30` tên + `62` hậu tố) | **`25.295` nút** (`1.603` lượt chèn / `1.382` chuỗi duy nhất) | Bộ nhớ tăng nhanh theo độ dài tên đường VN |

### 3.1. Đối chiếu nhanh Bản OSM chuẩn hóa (R = 125 m, 225 trạm) vs Bản thử nghiệm đầu (R = 220 m, 203 trạm)

| Hạng mục | Bản thử nghiệm (`R = 220 m`) | Bản chuẩn hóa (`R = 125 m`) | Thay đổi / Lỗi đã khắc phục |
|---|---:|---:|---|
| Số trạm (`n`) / Số cạnh (`m`) | `203` / `229` | **`225` / `249`** | Giảm bán kính gom cụm tránh gộp sai hai phố song song |
| Thuật toán gom cụm | `R = 220 m` (max `260,4 m`, 11 cụm tự gộp cùng tuyến) | **Complete-linkage `R = 125 m` (max `123,6 m`, `0` tự gộp)** | Sửa lỗi phình cụm và gộp 2 trạm cùng tuyến |
| Cạnh đo trực tiếp trên OSM way | `168 / 229` (`73,4%`) | **`190 / 249` (`76,3%`)** | Tăng tỷ lệ đo thực tế |
| Lỗi `tuyen.csv → canh.csv` | `1` (tuyến `29`: `T203→T030`, `13,65 km`) | **`0`** | Đã xoay vòng tuyến `29`, khớp 2 chiều tuyệt đối |
| Gốc `T001` ĐH Thăng Long | Sai: `T001 = 45 Ngõ 2 Định Công Thượng` (`T003` mới là trường) | **Đúng: `T001 = Trường Đại học Thăng Long`** | Sửa `TLU_LAT, TLU_LON` về cổng Nghiêm Xuân Yêm |
| Vận tốc buýt thường / `BRT01` | `20` / `25 km/h` (1 cạnh chung `20 km/h`) | **`18` / `20 km/h` (2/2 cạnh chung `20 km/h`)** | Gần thực tế hơn, nhất quán cạnh dùng chung |
| Tổng cặp kiểm chứng / Sai lệch A* | `41.006` / `0` | **`50.400` / `0`** | Không có sai lệch tối ưu |
| Tỷ lệ BFS chậm hơn Dijkstra | `17.196` (`41,9%`) | **`19.265` (`38,2%`)** | Giảm nhẹ tỷ lệ nhưng chênh lệch tối đa tăng |
| Chênh lệch lớn nhất `BFS − Dij` | `9,30` phút (`T015 → T154`) | **`13,48` phút (`T129 → T075`)** | Mạng ít lối tắt giả hơn |
| Trạm duyệt TB (BFS / Dij / A*) | `102,5 / 102,5 / 69,4` (**`-32,3%`**) | **`113,5 / 113,5 / 80,5` (`-29,1%`)** | A* vẫn tiết kiệm ~29% không gian duyệt |
| Tỷ số `phút / km chim bay` | `[2,443 ; 8,382]`, TB `3,534` | **`[3,056 ; 12,199]`, TB `3,996`** | `Max` tăng do cạnh nội bến `T037–T040` (`hav = 0,041 km`) kẹp sàn `0,15 km` |
| Hành trình tiêu biểu | `T123 → T003` (`16/17` chặng; `31,95 vs 29,33` p; A* `74/112` = `-33,9%`) | **`T142 → T001` (`17/17` chặng; `34,32 vs 32,24` p; A* `84/121` = `-30,6%`)** | Đồng bộ đúng `T001` là đích đến |
| Đường dự phòng (`DuongThu2`) | `18` chặng, `31,38` p (`+2,05` p, vòng `T018–T024–T016`) | **`17` chặng, `34,32` p (`+2,08` p, trùng BFS, nhánh `T108–T023`)** | Thay đổi cấu trúc nhánh tránh thực tế |
| Hash (61 bucket) — `α` / bước mã / bước tên | `3,33` / `2,27` / `2,68` | **`3,69` / `2,41` / `2,88`** | Tăng nhẹ theo `n = 203 → 225` |
| Tìm kiếm nhị phân (bước TB) | `6,78` | **`6,90`** | Tăng nhẹ theo `log₂(n)` |
| Trie (`my dinh / giap bat / yen nghia / thang long / cau giay / kim ma`) | `5 / 2 / 1 / 3 / 3 / 1` | **`6 / 3 / 1 / 2 / 4 / 1`** | `thang long` giảm từ 3 → 2 do bỏ hậu tố sai ở `T002` |

---

## 4. Giả định mô hình và giới hạn thực tế

- **Cắt ranh giới nội đô (`bbox`):** Ba tuyến đi ngoại thành gồm **`29`** (đến Nhổn), **`60A`** (dừng tại `527 Phạm Văn Đồng`, bến cuối thật là CV Nước Hồ Tây), và **`60B`** (dừng tại `527 Phạm Văn Đồng`, bến cuối thật là ĐH Tài chính – Ngân hàng CS1 Mê Linh) được cắt theo khung nội đô Hà Nội.
- **Vận tốc kịch bản thoáng đường:** Dữ liệu áp dụng vận tốc danh định **`18 km/h`** cho buýt thường và **`20 km/h`** cho `BRT01`. Theo các số liệu tham chiếu vận hành giao thông công cộng nội đô Hà Nội (Transerco / Sở GTVT Hà Nội), tốc độ khai thác buýt thường thực tế thường dao động quanh **`~15–18 km/h`** (giờ cao điểm có thể giảm **`≤ 10 km/h`**) và tuyến `BRT01` khoảng **`~19,6 km/h`**. Do đó, thời gian hiển thị là thời gian chạy xe lý tưởng khi đường thông thoáng.
- **Đồ thị vô hướng, chưa cộng phí đổi tuyến:** Mô hình C++ gốc chưa tính thời gian dừng đón khách tại từng trạm và chưa cộng phạt chờ chuyển tuyến (ngoài đời ~5–10 phút/lần đổi xe), nên một số hành trình tối ưu thuần thời gian chạy xe có thể đổi tuyến nhiều lần hơn lựa chọn thực tế của hành khách.
- **Kẹp sàn cạnh rất ngắn:** Hai cạnh có khoảng cách ngắn hơn `150 m` (`T037–T040` nội bến BX Giáp Bát `hav = 0,041 km` và `T214–T216` `hav = 0,120 km`) được kẹp tối thiểu `0,15 km` (`0,50` phút), khiến tỷ số `phút/hav` cực đại vọt lên `12,199`.

---

## 5. Bộ hình minh họa 300 DPI (`hinh_minh_hoa\`)

1. **`01_mang_luoi_xe_buyt_ha_noi_that.png`**: Bản đồ 11 tuyến xe buýt Hà Nội thật theo đúng hình học đường phố OpenStreetMap trên nền Esri World Light Gray. Legend 11 tuyến và hộp thống kê đặt ở **cột bên phải ngoài khung bản đồ** nên hiển thị rõ 100% các đầu mút (**`BX Gia Lâm`**, **`BX Yên Nghĩa`**, **`ĐH Thăng Long (T001)`** và toàn bộ các bến xe/điểm trung chuyển).
2. **`02_so_sanh_BFS_Dijkstra_Astar_du_lieu_that.png`**: So sánh vùng loang trực quan của **BFS | Dijkstra | A\*** cho hành trình **Cầu Giấy (`T142`) → ĐH Thăng Long (`T001`)** (thứ tự duyệt ghi trực tiếp từ `HeapNho` / `ghi_heap.h`; cạnh vẽ đoạn thẳng theo mô hình đồ thị C++).
3. **`03_kiem_chung_du_lieu_that.png`**:
   - Khung A: Đường tối ưu (Dijkstra/A*) so với đường dự phòng (`DuongThu2`) kèm ô phóng to tự động vùng tách nhánh **`T108 → T023`**.
   - Khung B: Biểu đồ tỷ số `phút / km chim bay` của toàn bộ **249 cạnh thật**, chứng minh 100% đạt điều kiện nhất quán `h/D > 1,500` (Min `3,056`, Max `12,199` tại cạnh nội bến `T037–T040`).

---

## 6. Trạng thái đồng bộ hóa toàn bộ sản phẩm đề tài

Toàn bộ các thành phần trong dự án đã được cập nhật đồng bộ sang bộ dữ liệu xe buýt Hà Nội thật (**225 trạm, 249 cạnh, 11 tuyến OSM**):
- **`BTL_web\BTL\tram.csv`, `canh.csv`, `tuyen.csv` và mã nguồn C++17:** 3 tệp dữ liệu thật OSM, biên dịch sạch `0` cảnh báo với `-Wall -Wextra -Wpedantic -Wshadow`; bộ kiểm thử hàng loạt trên `app.exe` (Menu 5 → 8) đạt **`454.635 / 454.635`** ca (`0` lỗi).
- **`BTL_web\web\index.html` và `HUONG_DAN.md`:** nhúng sẵn offline 3 tệp CSV thật, hỗ trợ nền bản đồ Hà Nội Esri (`Bản đồ sáng` offline và `Đường phố` trực tuyến), uốn cong `249/249` cạnh bám theo đường phố OSM (`EDGE_GEOM`), đồng bộ zoom/pan 3 bản đồ, hiển thị badge mã tuyến từng chặng, mặc định `T142 → T001`, và cơ chế bảo vệ kiểm thử WASM khi `n > 60`.
- **`Slide PPT DSA_02.pptx` và `Bao_cao_DSA02.pdf`:** đồng bộ đầy đủ số liệu 225 trạm / 249 cạnh / `454.635` ca kiểm thử, kết quả kiểm chứng độc lập (Floyd-Warshall, Bellman-Ford, Yen $K=2$, vét cạn DFS), hai thực nghiệm phụ (Quick Sort mảng tăng/giảm và A* cache `h[v]`), cùng bộ ảnh minh họa 300 DPI.

> *Ghi chú khi nạp CSV tùy chỉnh khác trong tab `Nạp CSV khác`: chỉ nên chạy kiểm thử hàng loạt trực tiếp trên trình duyệt WASM với đồ thị nhỏ (`n ≤ 60`). Với mạng lớn (`n = 225`), sử dụng bản native `app.exe` (Menu 5 → 8).*
