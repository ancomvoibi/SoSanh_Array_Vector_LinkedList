# So sánh Array, Vector và Linked List (C++17)

Đề tài 3 — Project 1 (Đại học Bách khoa Hà Nội, SOICT): đánh giá hiệu năng truy cập, duyệt tuần tự, tìm kiếm, chèn/xóa (tách chi phí tìm vị trí và thao tác khi đã biết vị trí) và bộ nhớ sử dụng giữa bốn cấu trúc dữ liệu: `StaticArray`, `DynamicArray`, `std::vector` (`VectorAdapter`) và `SinglyLinkedList`.

## Cấu trúc thư mục

```text
SoSanh_Array_Vector_LinkedList/
├── include/
│   ├── StaticArray.h
│   ├── DynamicArray.h
│   ├── VectorAdapter.h
│   ├── SinglyLinkedList.h
│   └── Benchmark.h
├── src/
│   ├── main.cpp
│   ├── Benchmark.cpp
│   └── benchmark_main.cpp
├── results/
│   └── .gitkeep
└── README.md
```

## Biên dịch và chạy (Windows PowerShell, MinGW-w64 / GCC hỗ trợ C++17)

```powershell
# 1. Kiểm thử chức năng 4 cấu trúc dữ liệu
g++ -std=c++17 -O2 -Wall -Wextra -Iinclude src/main.cpp -o src/main.exe
.\src\main.exe | Tee-Object -FilePath test_output.txt

# 2. Chạy benchmark (1.000, 10.000, 100.000, 500.000 phần tử)
g++ -std=c++17 -O2 -Wall -Wextra -Iinclude src/Benchmark.cpp src/benchmark_main.cpp -o src/benchmark.exe
.\src\benchmark.exe
```

## Kết quả đầu ra

Sau khi chạy `src/benchmark.exe`, chương trình sẽ in 6 bảng thống kê **Median** ra terminal (chèn, xóa, truy cập ngẫu nhiên & duyệt tuần tự, tìm kiếm, tách chi phí tìm vị trí/thao tác tại `N/2`, bộ nhớ cấu trúc & số lần tái cấp phát) và tự động xuất:

- `results/benchmark_summary.csv`: đầy đủ Mean, Median, bộ nhớ (`payload_bytes`, `object_bytes`, `heap_bytes`, `total_bytes`, `overhead_bytes`, `overhead_percent`, `capacity_elements`, `reallocation_count`).
- `results/benchmark_raw.csv`: dữ liệu thô của toàn bộ 15 lượt đo cho từng cấu trúc, kích thước và thao tác.

Ghi chú: Số liệu bộ nhớ là kích thước của đối tượng và vùng đệm/Node theo `sizeof` và `capacity()`, chưa bao gồm metadata cấp phát nội bộ của heap allocator cho từng lần `new Node`.
