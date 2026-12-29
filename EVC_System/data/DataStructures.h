#pragma once
#include <string>
#include <iostream>
#include <cstdio>
#include <stdexcept>

using namespace std;

// =====================================================================
// TẦNG DỮ LIỆU (DATA LAYER) - CẤU TRÚC DỮ LIỆU & THUẬT TOÁN TỰ CÀI ĐẶT
// Bao gồm: MyVector<T>, MyHashMap<V>, MyQueue<T>, IndexedStore<T>,
//          thuật toán MergeSort/InsertionSort và tìm kiếm tiếng Việt.
// =====================================================================

/**
 * @class MyVector
 * @brief Chức năng: Lớp mẫu mảng động tự cài đặt thay thế std::vector.
 *        Nhiệm vụ: Lưu trữ liên tiếp các phần tử kiểu T, tự động nhân đôi dung lượng khi đầy,
 *        hỗ trợ truy cập O(1), kiểm tra biên ném ngoại lệ std::out_of_range và sắp xếp ổn định
 *        O(n log n) bằng MergeSort kết hợp InsertionSort.
 */
template <typename T>
class MyVector {
private:
    T* data;        // Con trỏ vùng nhớ động lưu trữ các phần tử
    size_t count;   // Số lượng phần tử hiện có trong mảng
    size_t cap;     // Dung lượng vùng nhớ đã cấp phát

    /**
     * @brief Chức năng: Mở rộng dung lượng vùng nhớ của mảng động.
     *        Nhiệm vụ: Cấp phát mảng mới kích thước newCap, sao chép toàn bộ phần tử cũ
     *        sang mảng mới và giải phóng vùng nhớ cũ.
     */
    void reserve(size_t newCap) {
        if (newCap <= cap) return;
        T* newData = new T[newCap];
        for (size_t i = 0; i < count; ++i) {
            newData[i] = data[i];
        }
        if (data) delete[] data;
        data = newData;
        cap = newCap;
    }

    /**
     * @brief Chức năng: Sắp xếp chèn (InsertionSort) trên một đoạn mảng nhỏ.
     *        Nhiệm vụ: Sắp xếp ổn định đoạn [left, right] theo bộ so sánh comp khi số phần tử <= 16
     *        để giảm chi phí đệ quy và không tốn thêm bộ nhớ phụ.
     */
    template <typename Compare>
    void insertionSort(size_t left, size_t right, Compare comp) {
        for (size_t i = left + 1; i <= right; ++i) {
            T key = data[i];
            size_t j = i;
            while (j > left && comp(key, data[j - 1])) {
                data[j] = data[j - 1];
                --j;
            }
            data[j] = key;
        }
    }

    /**
     * @brief Chức năng: Sắp xếp trộn (MergeSort) chia để trị trên đoạn [left, right].
     *        Nhiệm vụ: Chia đôi mảng, đệ quy sắp xếp hai nửa (chuyển sang InsertionSort nếu đoạn <= 16)
     *        và trộn ổn định hai nửa đã sắp xếp qua mảng phụ aux trong O(n log n).
     */
    template <typename Compare>
    void mergeSort(size_t left, size_t right, T* aux, Compare comp) {
        if (left >= right) return;
        if (right - left <= 16) {
            insertionSort(left, right, comp);
            return;
        }
        size_t mid = left + (right - left) / 2;
        mergeSort(left, mid, aux, comp);
        mergeSort(mid + 1, right, aux, comp);

        size_t i = left, j = mid + 1, k = left;
        while (i <= mid && j <= right) {
            if (!comp(data[j], data[i])) {
                aux[k++] = data[i++];
            } else {
                aux[k++] = data[j++];
            }
        }
        while (i <= mid) aux[k++] = data[i++];
        while (j <= right) aux[k++] = data[j++];
        for (size_t idx = left; idx <= right; ++idx) {
            data[idx] = aux[idx];
        }
    }

public:
    /**
     * @brief Chức năng: Hàm khởi tạo mặc định mảng động rỗng.
     *        Nhiệm vụ: Đặt con trỏ dữ liệu về nullptr, số phần tử và dung lượng về 0.
     */
    MyVector() : data(nullptr), count(0), cap(0) {}

    /**
     * @brief Chức năng: Hàm khởi tạo sao chép sâu (Deep Copy Constructor).
     *        Nhiệm vụ: Cấp phát vùng nhớ mới độc lập và sao chép toàn bộ phần tử từ mảng other.
     */
    MyVector(const MyVector<T>& other) : data(nullptr), count(0), cap(0) {
        if (other.count > 0) {
            reserve(other.count);
            for (size_t i = 0; i < other.count; ++i) {
                data[i] = other.data[i];
            }
            count = other.count;
        }
    }

    /**
     * @brief Chức năng: Toán tử gán sao chép sâu cho MyVector.
     *        Nhiệm vụ: Giải phóng dữ liệu hiện tại, kiểm tra tự gán và sao chép toàn bộ phần tử từ other.
     */
    MyVector<T>& operator=(const MyVector<T>& other) {
        if (this != &other) {
            clear();
            if (other.count > 0) {
                reserve(other.count);
                for (size_t i = 0; i < other.count; ++i) {
                    data[i] = other.data[i];
                }
                count = other.count;
            }
        }
        return *this;
    }

    /**
     * @brief Chức năng: Hàm hủy (Destructor) giải phóng bộ nhớ mảng động.
     *        Nhiệm vụ: Thu hồi vùng nhớ heap của data để tránh rò rỉ bộ nhớ (Memory Leak).
     */
    ~MyVector() {
        if (data) {
            delete[] data;
            data = nullptr;
        }
        count = 0;
        cap = 0;
    }

    /**
     * @brief Chức năng: Thêm một phần tử vào cuối mảng động.
     *        Nhiệm vụ: Nhân đôi dung lượng nếu mảng đầy và gán phần tử mới vào vị trí cuối (O(1) amortized).
     */
    void push_back(const T& item) {
        if (count >= cap) {
            size_t nextCap = (cap == 0) ? 8 : (cap * 2);
            reserve(nextCap);
        }
        data[count++] = item;
    }

    /**
     * @brief Chức năng: Xóa phần tử tại vị trí con trỏ iterator pos.
     *        Nhiệm vụ: Dồn trái các phần tử phía sau vị trí pos, giảm count và trả về con trỏ kế tiếp.
     */
    T* erase(T* pos) {
        if (!data || pos < data || pos >= data + count) return end();
        size_t idx = (size_t)(pos - data);
        for (size_t i = idx; i + 1 < count; ++i) {
            data[i] = data[i + 1];
        }
        count--;
        return data + idx;
    }

    /**
     * @brief Chức năng: Xóa phần tử tại chỉ số index.
     *        Nhiệm vụ: Kiểm tra hợp lệ chỉ số, dịch trái các phần tử sau index và giảm số lượng phần tử.
     */
    void removeAt(size_t index) {
        if (index >= count) return;
        for (size_t i = index; i + 1 < count; ++i) {
            data[i] = data[i + 1];
        }
        count--;
    }

    /**
     * @brief Chức năng: Xóa toàn bộ phần tử và giải phóng vùng nhớ hiện tại.
     *        Nhiệm vụ: Đưa mảng về trạng thái rỗng ban đầu (count = 0, cap = 0).
     */
    void clear() {
        if (data) {
            delete[] data;
            data = nullptr;
        }
        count = 0;
        cap = 0;
    }

    /**
     * @brief Chức năng: Lấy số lượng phần tử hiện đang lưu trong mảng.
     *        Nhiệm vụ: Trả về giá trị biến count trong O(1).
     */
    size_t size() const { return count; }

    /**
     * @brief Chức năng: Kiểm tra mảng có rỗng hay không.
     *        Nhiệm vụ: Trả về true nếu count == 0, ngược lại trả về false.
     */
    bool empty() const { return count == 0; }

    /**
     * @brief Chức năng: Toán tử truy cập phần tử theo chỉ số (có thể ghi).
     *        Nhiệm vụ: Trả về tham chiếu trực tiếp tới phần tử thứ index trong O(1).
     */
    T& operator[](size_t index) { return data[index]; }

    /**
     * @brief Chức năng: Toán tử truy cập phần tử theo chỉ số (chỉ đọc).
     *        Nhiệm vụ: Trả về tham chiếu hằng tới phần tử thứ index trong O(1).
     */
    const T& operator[](size_t index) const { return data[index]; }

    /**
     * @brief Chức năng: Truy cập phần tử có kiểm tra biên (có thể ghi).
     *        Nhiệm vụ: Ném ngoại lệ std::out_of_range nếu index >= count, ngược lại trả về tham chiếu phần tử.
     */
    T& at(size_t index) {
        if (index >= count) throw out_of_range("MyVector::at() vượt quá chỉ số hợp lệ");
        return data[index];
    }

    /**
     * @brief Chức năng: Truy cập phần tử có kiểm tra biên (chỉ đọc).
     *        Nhiệm vụ: Ném ngoại lệ std::out_of_range nếu index >= count, ngược lại trả về tham chiếu hằng.
     */
    const T& at(size_t index) const {
        if (index >= count) throw out_of_range("MyVector::at() vượt quá chỉ số hợp lệ");
        return data[index];
    }

    /**
     * @brief Chức năng: Lấy con trỏ iterator tới phần tử đầu tiên (có thể ghi).
     *        Nhiệm vụ: Hỗ trợ vòng lặp range-based for và duyệt tuần tự mảng.
     */
    T* begin() { return data; }

    /**
     * @brief Chức năng: Lấy con trỏ iterator tới sau phần tử cuối cùng (có thể ghi).
     *        Nhiệm vụ: Xác định điểm dừng cho vòng lặp duyệt mảng.
     */
    T* end() { return data + count; }

    /**
     * @brief Chức năng: Lấy con trỏ iterator tới phần tử đầu tiên (chỉ đọc).
     *        Nhiệm vụ: Hỗ trợ duyệt mảng trên đối tượng hằng const.
     */
    const T* begin() const { return data; }

    /**
     * @brief Chức năng: Lấy con trỏ iterator tới sau phần tử cuối cùng (chỉ đọc).
     *        Nhiệm vụ: Xác định điểm dừng khi duyệt trên đối tượng hằng const.
     */
    const T* end() const { return data + count; }

    /**
     * @brief Chức năng: Sắp xếp mảng tăng dần ổn định O(n log n).
     *        Nhiệm vụ: Gọi hàm sort với bộ so sánh sử dụng toán tử > của kiểu T.
     */
    void sortAscending() {
        sort([](const T& a, const T& b) { return b > a; });
    }

    /**
     * @brief Chức năng: Sắp xếp mảng giảm dần ổn định O(n log n).
     *        Nhiệm vụ: Gọi hàm sort với bộ so sánh sử dụng toán tử < của kiểu T.
     */
    void sortDescending() {
        sort([](const T& a, const T& b) { return b < a; });
    }

    /**
     * @brief Chức năng: Sắp xếp mảng theo tiêu chí tùy chọn comp.
     *        Nhiệm vụ: Dùng InsertionSort nếu <= 16 phần tử, ngược lại cấp phát mảng phụ aux
     *        và thực thi MergeSort O(n log n) ổn định.
     */
    template <typename Compare>
    void sort(Compare comp) {
        if (count < 2) return;
        if (count <= 16) {
            insertionSort(0, count - 1, comp);
            return;
        }
        T* aux = new T[count];
        mergeSort(0, count - 1, aux, comp);
        delete[] aux;
    }
};

/**
 * @class MyHashMap
 * @brief Chức năng: Bảng băm nối kết (Hash Table với Separate Chaining bằng danh sách liên kết đơn).
 *        Nhiệm vụ: Ánh xạ khóa chuỗi (string) sang giá trị kiểu V với độ phức tạp trung bình O(1)
 *        cho các thao tác thêm, tìm kiếm và xóa; tự động băm lại (Rehash) khi hệ số tải > 0.75.
 */
template <typename V>
class MyHashMap {
private:
    /**
     * @struct HashNode
     * @brief Chức năng: Nút của danh sách liên kết đơn trong mỗi bucket của bảng băm.
     *        Nhiệm vụ: Lưu cặp (key, value) và con trỏ next xử lý đụng độ băm.
     */
    struct HashNode {
        string key;
        V value;
        HashNode* next;

        /**
         * @brief Chức năng: Khởi tạo một nút bảng băm mới.
         *        Nhiệm vụ: Gán khóa k, giá trị v và liên kết nút kế tiếp n.
         */
        HashNode(const string& k, const V& v, HashNode* n = nullptr)
            : key(k), value(v), next(n) {}
    };

    HashNode** buckets;     // Mảng động các con trỏ đầu danh sách liên kết
    size_t bucketCount;     // Số lượng bucket hiện tại
    size_t itemCount;       // Số lượng cặp khóa-giá trị hiện đang lưu

    /**
     * @brief Chức năng: Tính mã băm FNV-1a 32-bit cho một chuỗi khóa.
     *        Nhiệm vụ: Phân tán đều chuỗi khóa thành số nguyên 32-bit giảm thiểu đụng độ.
     */
    static unsigned int fnv1aHash(const string& key) {
        unsigned int h = 2166136261u;
        for (size_t i = 0; i < key.size(); ++i) {
            h ^= (unsigned char)key[i];
            h *= 16777619u;
        }
        return h;
    }

    /**
     * @brief Chức năng: Quy đổi khóa chuỗi sang chỉ số bucket hợp lệ.
     *        Nhiệm vụ: Lấy phần dư của mã băm FNV-1a chia cho bucketCount.
     */
    size_t hashFunc(const string& key) const {
        return (size_t)(fnv1aHash(key) % bucketCount);
    }

    /**
     * @brief Chức năng: Mở rộng và băm lại toàn bộ bảng băm (Rehash).
     *        Nhiệm vụ: Cấp phát mảng bucket lớn hơn và phân phối lại tất cả HashNode hiện có
     *        để duy trì độ phức tạp tra cứu trung bình O(1).
     */
    void rehash(size_t newBucketCount) {
        HashNode** newBuckets = new HashNode*[newBucketCount];
        for (size_t i = 0; i < newBucketCount; ++i) newBuckets[i] = nullptr;

        for (size_t i = 0; i < bucketCount; ++i) {
            HashNode* cur = buckets[i];
            while (cur) {
                HashNode* nxt = cur->next;
                size_t idx = (size_t)(fnv1aHash(cur->key) % newBucketCount);
                cur->next = newBuckets[idx];
                newBuckets[idx] = cur;
                cur = nxt;
            }
        }
        delete[] buckets;
        buckets = newBuckets;
        bucketCount = newBucketCount;
    }

public:
    /**
     * @brief Chức năng: Khởi tạo bảng băm với số lượng bucket ban đầu.
     *        Nhiệm vụ: Đảm bảo tối thiểu 8 bucket và khởi gán toàn bộ con trỏ về nullptr.
     */
    MyHashMap(size_t initBuckets = 32) : bucketCount(initBuckets), itemCount(0) {
        if (bucketCount < 8) bucketCount = 8;
        buckets = new HashNode*[bucketCount];
        for (size_t i = 0; i < bucketCount; ++i) buckets[i] = nullptr;
    }

    /**
     * @brief Chức năng: Hàm khởi tạo sao chép sâu bảng băm.
     *        Nhiệm vụ: Tạo mảng bucket mới và chèn lại toàn bộ cặp (key, value) từ bảng băm other.
     */
    MyHashMap(const MyHashMap<V>& other) : bucketCount(other.bucketCount), itemCount(0) {
        buckets = new HashNode*[bucketCount];
        for (size_t i = 0; i < bucketCount; ++i) buckets[i] = nullptr;
        for (size_t i = 0; i < other.bucketCount; ++i) {
            for (HashNode* cur = other.buckets[i]; cur != nullptr; cur = cur->next) {
                put(cur->key, cur->value);
            }
        }
    }

    /**
     * @brief Chức năng: Toán tử gán sao chép sâu cho MyHashMap.
     *        Nhiệm vụ: Xóa dữ liệu hiện tại và sao chép toàn bộ phần tử từ bảng băm other.
     */
    MyHashMap<V>& operator=(const MyHashMap<V>& other) {
        if (this != &other) {
            clear();
            for (size_t i = 0; i < other.bucketCount; ++i) {
                for (HashNode* cur = other.buckets[i]; cur != nullptr; cur = cur->next) {
                    put(cur->key, cur->value);
                }
            }
        }
        return *this;
    }

    /**
     * @brief Chức năng: Hàm hủy giải phóng toàn bộ bộ nhớ bảng băm.
     *        Nhiệm vụ: Hủy mọi HashNode trong các danh sách liên kết và mảng con trỏ buckets.
     */
    ~MyHashMap() {
        clear();
        delete[] buckets;
    }

    /**
     * @brief Chức năng: Thêm mới hoặc cập nhật giá trị gắn với khóa key.
     *        Nhiệm vụ: Tự động rehash nếu hệ số tải vượt 0.75, cập nhật nếu khóa đã tồn tại
     *        hoặc chèn nút mới vào đầu bucket trong O(1) trung bình.
     */
    void put(const string& key, const V& value) {
        if ((itemCount + 1) * 4 > bucketCount * 3) {
            rehash(bucketCount * 2);
        }
        size_t idx = hashFunc(key);
        for (HashNode* cur = buckets[idx]; cur != nullptr; cur = cur->next) {
            if (cur->key == key) {
                cur->value = value;
                return;
            }
        }
        buckets[idx] = new HashNode(key, value, buckets[idx]);
        itemCount++;
    }

    /**
     * @brief Chức năng: Tra cứu giá trị theo khóa key.
     *        Nhiệm vụ: Tìm kiếm nút trùng khóa trong bucket tương ứng, gán vào outValue và trả về true nếu tìm thấy.
     */
    bool get(const string& key, V& outValue) const {
        size_t idx = hashFunc(key);
        for (HashNode* cur = buckets[idx]; cur != nullptr; cur = cur->next) {
            if (cur->key == key) {
                outValue = cur->value;
                return true;
            }
        }
        return false;
    }

    /**
     * @brief Chức năng: Kiểm tra sự tồn tại của một khóa trong bảng băm.
     *        Nhiệm vụ: Trả về true nếu tìm thấy key trong O(1) trung bình, ngược lại false.
     */
    bool contains(const string& key) const {
        V dummy;
        return get(key, dummy);
    }

    /**
     * @brief Chức năng: Nạp chồng toán tử [] truy cập hoặc tạo mặc định phần tử theo khóa.
     *        Nhiệm vụ: Trả về tham chiếu tới giá trị của key; nếu chưa tồn tại thì khởi tạo V() rồi trả về.
     */
    V& operator[](const string& key) {
        if ((itemCount + 1) * 4 > bucketCount * 3) {
            rehash(bucketCount * 2);
        }
        size_t idx = hashFunc(key);
        for (HashNode* cur = buckets[idx]; cur != nullptr; cur = cur->next) {
            if (cur->key == key) return cur->value;
        }
        buckets[idx] = new HashNode(key, V(), buckets[idx]);
        itemCount++;
        return buckets[idx]->value;
    }

    /**
     * @brief Chức năng: Xóa một cặp (key, value) khỏi bảng băm.
     *        Nhiệm vụ: Gỡ bỏ HashNode khớp khóa khỏi danh sách liên kết, giải phóng bộ nhớ và giảm itemCount.
     */
    bool remove(const string& key) {
        size_t idx = hashFunc(key);
        HashNode* cur = buckets[idx];
        HashNode* prev = nullptr;
        while (cur) {
            if (cur->key == key) {
                if (prev) prev->next = cur->next;
                else buckets[idx] = cur->next;
                delete cur;
                itemCount--;
                return true;
            }
            prev = cur;
            cur = cur->next;
        }
        return false;
    }

    /**
     * @brief Chức năng: Xóa toàn bộ phần tử trong bảng băm nhưng giữ lại mảng bucket.
     *        Nhiệm vụ: Giải phóng toàn bộ HashNode và đặt itemCount về 0.
     */
    void clear() {
        for (size_t i = 0; i < bucketCount; ++i) {
            HashNode* cur = buckets[i];
            while (cur) {
                HashNode* nxt = cur->next;
                delete cur;
                cur = nxt;
            }
            buckets[i] = nullptr;
        }
        itemCount = 0;
    }

    /**
     * @brief Chức năng: Lấy tổng số cặp khóa-giá trị đang lưu trong bảng băm.
     *        Nhiệm vụ: Trả về itemCount trong O(1).
     */
    size_t size() const { return itemCount; }
};

/**
 * @class MyQueue
 * @brief Chức năng: Hàng đợi vòng (Circular Queue / Ring Buffer) hoạt động theo cơ chế FIFO.
 *        Nhiệm vụ: Phục vụ xếp hàng thông báo (Toast) với độ phức tạp O(1) cho enqueue, dequeue, front
 *        và tự động mở rộng sức chứa khi đầy.
 */
template <typename T>
class MyQueue {
private:
    T* buffer;      // Vùng nhớ mảng vòng lưu các phần tử
    size_t head;    // Chỉ số phần tử đầu hàng đợi
    size_t tail;    // Chỉ số vị trí chèn tiếp theo ở cuối hàng đợi
    size_t count;   // Số phần tử hiện có
    size_t cap;     // Sức chứa tối đa hiện tại

    /**
     * @brief Chức năng: Mở rộng kích thước bộ đệm mảng vòng.
     *        Nhiệm vụ: Cấp phát mảng mới newCap, trải phẳng phần tử theo đúng thứ tự FIFO từ head
     *        và đặt lại head = 0, tail = count.
     */
    void grow(size_t newCap) {
        if (newCap <= cap) return;
        T* newBuf = new T[newCap];
        for (size_t i = 0; i < count; ++i) {
            newBuf[i] = buffer[(head + i) % cap];
        }
        if (buffer) delete[] buffer;
        buffer = newBuf;
        head = 0;
        tail = count;
        cap = newCap;
    }

public:
    /**
     * @brief Chức năng: Khởi tạo hàng đợi vòng với dung lượng ban đầu.
     *        Nhiệm vụ: Đảm bảo tối thiểu 4 ô nhớ và cấp phát bộ đệm ban đầu.
     */
    MyQueue(size_t initCap = 16) : buffer(nullptr), head(0), tail(0), count(0), cap(0) {
        if (initCap < 4) initCap = 4;
        grow(initCap);
    }

    /**
     * @brief Chức năng: Hàm khởi tạo sao chép sâu cho hàng đợi.
     *        Nhiệm vụ: Sao chép các phần tử từ hàng đợi other theo đúng thứ tự FIFO.
     */
    MyQueue(const MyQueue<T>& other) : buffer(nullptr), head(0), tail(0), count(0), cap(0) {
        if (other.cap > 0) {
            grow(other.cap);
            for (size_t i = 0; i < other.count; ++i) {
                buffer[i] = other.buffer[(other.head + i) % other.cap];
            }
            count = other.count;
            head = 0;
            tail = count % cap;
        }
    }

    /**
     * @brief Chức năng: Toán tử gán sao chép sâu cho hàng đợi.
     *        Nhiệm vụ: Xóa dữ liệu hiện tại, mở rộng nếu cần và sao chép phần tử từ other.
     */
    MyQueue<T>& operator=(const MyQueue<T>& other) {
        if (this != &other) {
            clear();
            if (other.count > 0) {
                if (cap < other.cap) grow(other.cap);
                for (size_t i = 0; i < other.count; ++i) {
                    buffer[i] = other.buffer[(other.head + i) % other.cap];
                }
                count = other.count;
                head = 0;
                tail = count % cap;
            }
        }
        return *this;
    }

    /**
     * @brief Chức năng: Hàm hủy giải phóng bộ đệm mảng vòng.
     *        Nhiệm vụ: Giải phóng vùng nhớ động buffer khi đối tượng hết vòng đời.
     */
    ~MyQueue() {
        if (buffer) delete[] buffer;
    }

    /**
     * @brief Chức năng: Đưa một phần tử vào cuối hàng đợi (FIFO).
     *        Nhiệm vụ: Tự mở rộng khi đầy, ghi item vào tail và xoay vòng chỉ số tail theo modulo.
     */
    void enqueue(const T& item) {
        if (count >= cap) {
            grow(cap == 0 ? 8 : cap * 2);
        }
        buffer[tail] = item;
        tail = (tail + 1) % cap;
        count++;
    }

    /**
     * @brief Chức năng: Lấy và loại bỏ phần tử đầu hàng đợi (FIFO).
     *        Nhiệm vụ: Trả false nếu rỗng; ngược lại gán phần tử tại head vào outItem và tiến head lên 1.
     */
    bool dequeue(T& outItem) {
        if (count == 0) return false;
        outItem = buffer[head];
        head = (head + 1) % cap;
        count--;
        return true;
    }

    /**
     * @brief Chức năng: Xem phần tử đầu hàng đợi (có thể ghi).
     *        Nhiệm vụ: Ném ngoại lệ std::out_of_range nếu rỗng, ngược lại trả về tham chiếu buffer[head].
     */
    T& front() {
        if (count == 0) throw out_of_range("MyQueue::front() trên hàng đợi rỗng");
        return buffer[head];
    }

    /**
     * @brief Chức năng: Xem phần tử đầu hàng đợi (chỉ đọc).
     *        Nhiệm vụ: Ném ngoại lệ std::out_of_range nếu rỗng, ngược lại trả về tham chiếu hằng buffer[head].
     */
    const T& front() const {
        if (count == 0) throw out_of_range("MyQueue::front() trên hàng đợi rỗng");
        return buffer[head];
    }

    /**
     * @brief Chức năng: Kiểm tra hàng đợi có rỗng hay không.
     *        Nhiệm vụ: Trả về true nếu count == 0.
     */
    bool empty() const { return count == 0; }

    /**
     * @brief Chức năng: Lấy số phần tử hiện có trong hàng đợi.
     *        Nhiệm vụ: Trả về count trong O(1).
     */
    size_t size() const { return count; }

    /**
     * @brief Chức năng: Xóa logic toàn bộ phần tử trong hàng đợi.
     *        Nhiệm vụ: Đặt lại head, tail và count về 0 mà không cần giải phóng bộ đệm.
     */
    void clear() {
        head = 0;
        tail = 0;
        count = 0;
    }
};

/**
 * @namespace Algorithm
 * @brief Chức năng: Tập hợp các thuật toán tiện ích dùng chung cho toàn hệ thống.
 *        Nhiệm vụ: Cung cấp hàm sinh mã tự tăng (Template) và bộ chuẩn hóa/tìm kiếm chuỗi
 *        tiếng Việt không phân biệt dấu và chữ hoa/thường.
 */
namespace Algorithm {

    /**
     * @brief Chức năng: Hàm mẫu sinh mã định danh tự tăng có tiền tố (VD: C06, ST09, SW03, P04).
     *        Nhiệm vụ: Duyệt danh sách vec, tách phần số lớn nhất sau prefix và trả về mã kế tiếp (max + 1).
     */
    template <typename T, typename KeyFn>
    inline string generateNextId(const MyVector<T>& vec, const string& prefix, KeyFn getKey) {
        int maxId = 0;
        size_t pLen = prefix.size();
        for (size_t i = 0; i < vec.size(); ++i) {
            string id = getKey(vec[i]);
            if (id.size() > pLen && id.compare(0, pLen, prefix) == 0) {
                try {
                    int num = stoi(id.substr(pLen));
                    if (num > maxId) maxId = num;
                } catch (...) {}
            }
        }
        char buf[32];
        snprintf(buf, sizeof(buf), "%s%02d", prefix.c_str(), maxId + 1);
        return string(buf);
    }

    /**
     * @brief Chức năng: Chuyển một ký tự ASCII chữ hoa sang chữ thường.
     *        Nhiệm vụ: Phục vụ bước chuẩn hóa chuỗi phục vụ tìm kiếm không phân biệt hoa/thường.
     */
    inline unsigned char toLowerAscii(unsigned char c) {
        return (c >= 'A' && c <= 'Z') ? (unsigned char)(c + ('a' - 'A')) : c;
    }

    /**
     * @brief Chức năng: Quy đổi một điểm mã Unicode tiếng Việt có dấu về chữ cái ASCII thường không dấu.
     *        Nhiệm vụ: Ánh xạ các nhóm nguyên âm tiếng Việt (a, e, i, o, u, y) và chữ Đ/đ về dạng chuẩn,
     *        bỏ qua dấu tổ hợp (combining diacritics).
     */
    inline char foldVietnameseCodepoint(unsigned int cp) {
        if (cp < 128) return (char)toLowerAscii((unsigned char)cp);
        if ((cp >= 0x00C0 && cp <= 0x00C5) || (cp >= 0x00E0 && cp <= 0x00E5) ||
            cp == 0x0102 || cp == 0x0103 || (cp >= 0x1EA0 && cp <= 0x1EB7)) return 'a';
        if (cp == 0x0110 || cp == 0x0111) return 'd';
        if ((cp >= 0x00C8 && cp <= 0x00CB) || (cp >= 0x00E8 && cp <= 0x00EB) ||
            (cp >= 0x1EB8 && cp <= 0x1EC7)) return 'e';
        if ((cp >= 0x00CC && cp <= 0x00CF) || (cp >= 0x00EC && cp <= 0x00EF) ||
            cp == 0x0128 || cp == 0x0129 || cp == 0x1EC8 || cp == 0x1EC9 ||
            cp == 0x1ECA || cp == 0x1ECB) return 'i';
        if ((cp >= 0x00D2 && cp <= 0x00D6) || (cp >= 0x00F2 && cp <= 0x00F6) ||
            cp == 0x01A0 || cp == 0x01A1 || (cp >= 0x1ECC && cp <= 0x1EE3)) return 'o';
        if ((cp >= 0x00D9 && cp <= 0x00DC) || (cp >= 0x00F9 && cp <= 0x00FC) ||
            cp == 0x0168 || cp == 0x0169 || cp == 0x01AF || cp == 0x01B0 ||
            (cp >= 0x1EE4 && cp <= 0x1EF1)) return 'u';
        if (cp == 0x00DD || cp == 0x00FD || cp == 0x00FF || (cp >= 0x1EF2 && cp <= 0x1EF9)) return 'y';
        if (cp >= 0x0300 && cp <= 0x036F) return 0;
        return '?';
    }

    /**
     * @brief Chức năng: Chuẩn hóa toàn bộ chuỗi UTF-8 tiếng Việt về chữ thường không dấu.
     *        Nhiệm vụ: Giải mã từng ký tự UTF-8 (1-4 byte) và gọi foldVietnameseCodepoint
     *        để tạo chuỗi chuẩn hóa phục vụ đối khớp văn bản.
     */
    inline string normalizeVietnamese(const string& s) {
        string out;
        out.reserve(s.size());
        size_t i = 0;
        while (i < s.size()) {
            unsigned char b0 = (unsigned char)s[i];
            if (b0 < 0x80) {
                out.push_back((char)toLowerAscii(b0));
                i += 1;
            } else if ((b0 & 0xE0) == 0xC0 && i + 1 < s.size()) {
                unsigned int cp = ((unsigned int)(b0 & 0x1F) << 6) | ((unsigned char)s[i + 1] & 0x3F);
                char folded = foldVietnameseCodepoint(cp);
                if (folded != 0) out.push_back(folded);
                i += 2;
            } else if ((b0 & 0xF0) == 0xE0 && i + 2 < s.size()) {
                unsigned int cp = ((unsigned int)(b0 & 0x0F) << 12) |
                                  (((unsigned int)((unsigned char)s[i + 1] & 0x3F)) << 6) |
                                  ((unsigned char)s[i + 2] & 0x3F);
                char folded = foldVietnameseCodepoint(cp);
                if (folded != 0) out.push_back(folded);
                i += 3;
            } else if ((b0 & 0xF8) == 0xF0 && i + 3 < s.size()) {
                out.push_back('?');
                i += 4;
            } else {
                i += 1;
            }
        }
        return out;
    }

    /**
     * @brief Chức năng: Kiểm tra chuỗi rawText có chứa từ khóa rawPattern hay không.
     *        Nhiệm vụ: Chuẩn hóa tiếng Việt cả hai chuỗi rồi đối khớp chuỗi con không phân biệt dấu/hoa-thường.
     */
    inline bool containsText(const string& rawText, const string& rawPattern) {
        if (rawPattern.empty()) return true;
        string pattern = normalizeVietnamese(rawPattern);
        if (pattern.empty()) return true;
        return normalizeVietnamese(rawText).find(pattern) != string::npos;
    }
}

/**
 * @class IndexedStore
 * @brief Chức năng: Kho lưu trữ tổng hợp kết hợp MyVector<T> và chỉ mục bảng băm MyHashMap<size_t>.
 *        Nhiệm vụ: Cho phép vừa duyệt tuần tự toàn bộ đối tượng vừa tra cứu theo khóa chính O(1),
 *        đồng thời tự động bảo toàn tính nhất quán của chỉ mục khi thêm, xóa hoặc nạp lại dữ liệu.
 */
template <typename T, typename KeyExtractor>
class IndexedStore {
private:
    MyVector<T> items;          // Danh sách lưu trữ tuần tự các đối tượng
    MyHashMap<size_t> idIndex;  // Bảng băm ánh xạ khóa chính -> chỉ số trong mảng items
    KeyExtractor keyOf;         // Functor trích xuất khóa chính của đối tượng T

public:
    /**
     * @brief Chức năng: Xây dựng lại toàn bộ bảng băm chỉ mục từ mảng items.
     *        Nhiệm vụ: Đồng bộ lại ánh xạ khóa chính -> vị trí sau khi nạp dữ liệu, xóa hoặc sắp xếp.
     */
    void rebuildIndex() {
        idIndex.clear();
        for (size_t i = 0; i < items.size(); ++i) {
            idIndex.put(keyOf(items[i]), i);
        }
    }

    /**
     * @brief Chức năng: Xóa toàn bộ đối tượng và chỉ mục trong kho lưu trữ.
     *        Nhiệm vụ: Dọn sạch cả mảng items và bảng băm idIndex.
     */
    void clear() {
        items.clear();
        idIndex.clear();
    }

    /**
     * @brief Chức năng: Lấy số lượng phần tử hiện có trong kho.
     *        Nhiệm vụ: Trả về kích thước của mảng items.
     */
    size_t size() const { return items.size(); }

    /**
     * @brief Chức năng: Kiểm tra kho lưu trữ có rỗng hay không.
     *        Nhiệm vụ: Trả về true nếu không có phần tử nào.
     */
    bool empty() const { return items.empty(); }

    /**
     * @brief Chức năng: Truy cập trực tiếp mảng nội bộ items (có thể ghi).
     *        Nhiệm vụ: Cho phép duyệt, nạp hàng loạt hoặc sắp xếp danh sách đối tượng.
     */
    MyVector<T>& raw() { return items; }

    /**
     * @brief Chức năng: Truy cập trực tiếp mảng nội bộ items (chỉ đọc).
     *        Nhiệm vụ: Cho phép đọc tuần tự danh sách đối tượng trên ngữ cảnh const.
     */
    const MyVector<T>& raw() const { return items; }

    /**
     * @brief Chức năng: Tra cứu đối tượng theo khóa chính trong O(1) (có thể ghi).
     *        Nhiệm vụ: Tìm chỉ số qua bảng băm idIndex và trả về con trỏ tới phần tử tương ứng (hoặc nullptr).
     */
    T* findById(const string& key) {
        size_t idx = 0;
        if (idIndex.get(key, idx) && idx < items.size() && keyOf(items[idx]) == key) {
            return &items[idx];
        }
        return nullptr;
    }

    /**
     * @brief Chức năng: Tra cứu đối tượng theo khóa chính trong O(1) (chỉ đọc).
     *        Nhiệm vụ: Trả về con trỏ hằng tới phần tử có khóa key nếu tồn tại, ngược lại nullptr.
     */
    const T* findById(const string& key) const {
        size_t idx = 0;
        if (idIndex.get(key, idx) && idx < items.size() && keyOf(items[idx]) == key) {
            return &items[idx];
        }
        return nullptr;
    }

    /**
     * @brief Chức năng: Kiểm tra một khóa chính có tồn tại trong kho hay không.
     *        Nhiệm vụ: Trả về true nếu findById(key) khác nullptr trong O(1).
     */
    bool contains(const string& key) const {
        return findById(key) != nullptr;
    }

    /**
     * @brief Chức năng: Thêm một phần tử mới vào kho và cập nhật chỉ mục ngay lập tức.
     *        Nhiệm vụ: Đẩy item vào cuối mảng items và ghi nhận chỉ số vào idIndex trong O(1) amortized.
     */
    void add(const T& item) {
        items.push_back(item);
        idIndex.put(keyOf(item), items.size() - 1);
    }

    /**
     * @brief Chức năng: Xóa phần tử theo khóa chính nếu thỏa mãn điều kiện kiểm tra canRemove.
     *        Nhiệm vụ: Tra cứu O(1), kiểm tra ràng buộc nghiệp vụ, xóa khỏi mảng và xây dựng lại chỉ mục.
     */
    template <typename CanRemovePred>
    bool removeByIdIf(const string& key, CanRemovePred canRemove) {
        size_t idx = 0;
        if (!idIndex.get(key, idx) || idx >= items.size() || keyOf(items[idx]) != key) {
            return false;
        }
        if (!canRemove(items[idx])) return false;
        items.removeAt(idx);
        rebuildIndex();
        return true;
    }

    /**
     * @brief Chức năng: Xóa không điều kiện một phần tử theo khóa chính.
     *        Nhiệm vụ: Gọi removeByIdIf với điều kiện luôn đúng để xóa và đồng bộ chỉ mục.
     */
    bool removeById(const string& key) {
        return removeByIdIf(key, [](const T&) { return true; });
    }

    /**
     * @brief Chức năng: Sinh mã định danh tự tăng kế tiếp dựa trên các phần tử hiện có.
     *        Nhiệm vụ: Gọi Algorithm::generateNextId với tiền tố prefix và khóa của kho.
     */
    string generateNextId(const string& prefix) const {
        return Algorithm::generateNextId(items, prefix, keyOf);
    }
};
