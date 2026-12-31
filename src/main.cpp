#include <iostream>
#include <stdexcept>
#include "../include/StaticArray.h"
#include "../include/DynamicArray.h"
#include "../include/VectorAdapter.h"
#include "../include/SinglyLinkedList.h"

template <typename Array>
void runCommonTests(const char* name, Array& arr) {
    std::cout << "\n=== " << name << " ===\n";
    std::cout << "Them 10, 20, 40: ";
    arr.pushBack(10);
    arr.pushBack(20);
    arr.pushBack(40);
    arr.display();

    std::cout << "\nChen 30 vao vi tri 2: ";
    std::cout << (arr.insert(2, 30) ? "OK " : "FAIL ");
    arr.display();

    std::cout << "\nChen 5 vao dau: ";
    std::cout << (arr.insert(0, 5) ? "OK " : "FAIL ");
    arr.display();

    std::cout << "\nChen 50 vao cuoi: ";
    std::cout << (arr.insert(arr.size(), 50) ? "OK " : "FAIL ");
    arr.display();

    std::cout << "\nXoa phan tu dau: ";
    std::cout << (arr.erase(0) ? "OK " : "FAIL ");
    arr.display();

    std::cout << "\nXoa phan tu giua (vi tri 1): ";
    std::cout << (arr.erase(1) ? "OK " : "FAIL ");
    arr.display();

    std::cout << "\nXoa phan tu cuoi: ";
    std::cout << (arr.popBack() ? "OK " : "FAIL ");
    arr.display();

    std::cout << "\nTim 30: " << arr.search(30);
    std::cout << "\nTim 999: " << arr.search(999);
    if (arr.size() > 0) {
        std::cout << "\nTruy cap arr.at(0): " << arr.at(0) << "\n";
        std::cout << "Truy cap arr[0]: " << arr[0] << "\n";
    }
    std::cout << "Size hien tai: " << arr.size()
              << ", capacity: " << arr.capacity() << "\n";
}

int main() {
    StaticArray<int, 5> fixed;
    runCommonTests("STATIC ARRAY", fixed);

    fixed.pushBack(70);
    fixed.pushBack(80);
    fixed.pushBack(90);
    std::cout << "StaticArray them khi day: "
              << (fixed.pushBack(100) ? "OK" : "Tu choi - mang day") << "\n";
    fixed.clear();
    std::cout << "StaticArray sau clear(): size=" << fixed.size()
              << ", empty=" << (fixed.empty() ? "Yes" : "No") << "\n";

    DynamicArray<int> dynamic(2);
    runCommonTests("DYNAMIC ARRAY", dynamic);

    DynamicArray<int> growing(2);
    std::cout << "\n=== KIEM TRA MO RONG CAPACITY - DYNAMIC ARRAY ===\n";
    for (int value : {1, 2, 3, 4, 5}) {
        const auto oldCapacity = growing.capacity();
        growing.pushBack(value);
        std::cout << "Them " << value << ": size=" << growing.size()
                  << ", capacity=" << growing.capacity();
        if (growing.capacity() != oldCapacity) std::cout << " (capacity da tang)";
        std::cout << "\n";
    }
    growing.display();
    std::cout << "\n";

    std::cout << "\n=== KIEM TRA TRUONG HOP BIEN - STATIC & DYNAMIC ARRAY ===\n";
    StaticArray<int, 5> emptyStatic;
    std::cout << "Xoa mang tinh rong: "
              << (emptyStatic.erase(0) ? "OK" : "Tu choi") << "\n";
    std::cout << "PopBack mang tinh rong: "
              << (emptyStatic.popBack() ? "OK" : "Tu choi") << "\n";
    try {
        (void)emptyStatic.at(0);
    } catch (const std::out_of_range& e) {
        std::cout << "at(0) tren StaticArray rong: " << e.what() << "\n";
    }

    DynamicArray<int> emptyDynamic;
    std::cout << "Chen sai vi tri mang dong: "
              << (emptyDynamic.insert(1, 9) ? "OK" : "Tu choi") << "\n";
    std::cout << "PopBack mang dong rong: "
              << (emptyDynamic.popBack() ? "OK" : "Tu choi") << "\n";
    try {
        (void)emptyDynamic.at(0);
    } catch (const std::out_of_range& e) {
        std::cout << "Truy cap ngoai pham vi: " << e.what() << "\n";
    }

    DynamicArray<int> copyDynamic = growing;
    copyDynamic[0] = 999;
    std::cout << "Mang goc sau khi sua ban sao: ";
    growing.display();
    std::cout << "\nBan sao: ";
    copyDynamic.display();
    std::cout << "\n";
    dynamic.clear();
    std::cout << "DynamicArray sau clear(): size=" << dynamic.size()
              << ", capacity=" << dynamic.capacity() << "\n";

    VectorAdapter<int> vec;
    runCommonTests("STD VECTOR", vec);

    VectorAdapter<int> vectorGrowing;
    std::cout << "\n=== KIEM TRA MO RONG CAPACITY - STD VECTOR ===\n";
    for (int value : {1, 2, 3, 4, 5, 6, 7, 8, 9, 10}) {
        const auto oldCapacity = vectorGrowing.capacity();
        vectorGrowing.pushBack(value);
        std::cout << "Them " << value << ": size=" << vectorGrowing.size()
                  << ", capacity=" << vectorGrowing.capacity();
        if (vectorGrowing.capacity() != oldCapacity)
            std::cout << " (capacity da thay doi)";
        std::cout << "\n";
    }

    std::cout << "\n=== KIEM TRA TRUONG HOP BIEN - STD VECTOR ===\n";
    VectorAdapter<int> emptyVector;
    std::cout << "Xoa tren Vector rong: "
              << (emptyVector.erase(0) ? "OK" : "Tu choi") << "\n";
    std::cout << "Chen sai vi tri: "
              << (emptyVector.insert(1, 9) ? "OK" : "Tu choi") << "\n";
    std::cout << "Pop_back tren Vector rong: "
              << (emptyVector.popBack() ? "OK" : "Tu choi") << "\n";
    try {
        (void)emptyVector.at(0);
    } catch (const std::out_of_range& e) {
        std::cout << "at(0) tren Vector rong: " << e.what() << "\n";
    }
    vec.clear();
    std::cout << "Sau clear(): size=" << vec.size()
              << ", capacity=" << vec.capacity() << "\n";

    std::cout << "\n=== SINGLY LINKED LIST ===\n";
    SinglyLinkedList<int> list;
    std::cout << "sizeof(Node): " << SinglyLinkedList<int>::nodeSize() << " bytes\n";
    std::cout << "Danh sach rong: " << (list.empty() ? "Yes" : "No") << "\n";
    std::cout << "Xoa dau tren danh sach rong: " << (list.popFront() ? "OK" : "Tu choi") << "\n";
    list.pushBack(10);
    list.pushBack(20);
    list.pushBack(40);
    std::cout << "Them cuoi 10, 20, 40: "; list.display(); std::cout << "\n";
    list.pushFront(5);
    std::cout << "Them dau 5: "; list.display(); std::cout << "\n";
    list.insertAt(2, 15);
    std::cout << "Chen 15 vao vi tri 2: "; list.display(); std::cout << "\n";
    list.insertAt(list.size(), 50);
    std::cout << "Chen 50 vao cuoi: "; list.display(); std::cout << "\n";
    list.eraseAt(0);
    std::cout << "Xoa dau: "; list.display(); std::cout << "\n";
    list.eraseAt(2);
    std::cout << "Xoa vi tri 2: "; list.display(); std::cout << "\n";
    list.popBack();
    std::cout << "Xoa cuoi: "; list.display(); std::cout << "\n";

    auto* prev = list.nodeAt(0);
    list.insertAfter(prev, 12);
    std::cout << "insertAfter(nodeAt(0), 12): "; list.display(); std::cout << "\n";
    list.eraseAfter(prev);
    std::cout << "eraseAfter(nodeAt(0)): "; list.display(); std::cout << "\n";
    auto* last = list.nodeAt(list.size() - 1);
    list.insertAfter(last, 60);
    std::cout << "insertAfter(tail, 60): "; list.display(); std::cout << "\n";
    list.eraseAfter(last);
    std::cout << "eraseAfter(node truoc tail): "; list.display(); std::cout << "\n";

    std::cout << "Tim 15: " << list.search(15) << ", tim 999: " << list.search(999) << "\n";
    std::cout << "getAt(0): " << list.getAt(0) << "\n";
    try {
        (void)list.getAt(list.size());
    } catch (const std::out_of_range& e) {
        std::cout << "Truy cap ngoai pham vi: " << e.what() << "\n";
    }
    list.clear();
    std::cout << "Sau clear(): size=" << list.size()
              << ", empty=" << (list.isEmpty() ? "Yes" : "No") << "\n";
    list.pushBack(99);
    std::cout << "Them lai sau clear(): "; list.display(); std::cout << "\n";
    return 0;
}
