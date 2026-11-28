#pragma once
#include <string>
#include <iostream>

using namespace std;

// =====================================================================
// 1. CAU TRUC DU LIEU 1: MANG DONG TU CAI DAT MYVECTOR<T>
//    + THUAT TOAN SAP XEP NHANH QUICKSORT O(N LOG N)
//    + THUAT TOAN SAP XEP TRON ON DINH MERGESORT O(N LOG N)
//    + THUAT TOAN TIM KIEM NHI PHAN BINARY SEARCH O(LOG N)
// =====================================================================

/**
 * @brief Lop Template MyVector<T> tu cai dat mang dong thay the std::vector.
 * - Ho tro day du: them cuoi O(1) amortized (push_back), xoa O(n) (erase, removeAt),
 *   truy cap ngau nhien O(1) (operator[]), duyet Iterator (begin, end).
 * - Thuat toan sap xep: QuickSort O(n log n) cho sortAscending/sortDescending
 *   va MergeSort O(n log n) on dinh (Stable Sort) cho sort(Compare).
 * - Thuat toan tim kiem: Binary Search O(log n) tren danh sach da sap xep.
 */
template <typename T>
class MyVector {
private:
    T* data;        // Con tro vung nho dong luu tru cac phan tu
    size_t count;   // So luong phan tu hien tai
    size_t cap;     // Dung luong vung nho da cap phat

    /**
     * @brief Mo rong dung luong mang dong khi day (nhan doi dung luong)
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
     * @brief Hoan doi 2 phan tu
     */
    static void swapElem(T& a, T& b) {
        T tmp = a;
        a = b;
        b = tmp;
    }

    /**
     * @brief Thuat toan QuickSort tang dan - Do phuc tap trung binh O(n log n)
     * Su dung phan hoach Hoare voi chot (pivot) o giua mang
     */
    void quickSortAsc(int left, int right) {
        int i = left, j = right;
        T pivot = data[left + (right - left) / 2];
        while (i <= j) {
            while (pivot > data[i]) i++;
            while (data[j] > pivot) j--;
            if (i <= j) {
                swapElem(data[i], data[j]);
                i++;
                j--;
            }
        }
        if (left < j) quickSortAsc(left, j);
        if (i < right) quickSortAsc(i, right);
    }

    /**
     * @brief Thuat toan QuickSort giam dan - Do phuc tap trung binh O(n log n)
     */
    void quickSortDesc(int left, int right) {
        int i = left, j = right;
        T pivot = data[left + (right - left) / 2];
        while (i <= j) {
            while (pivot < data[i]) i++;
            while (data[j] < pivot) j--;
            if (i <= j) {
                swapElem(data[i], data[j]);
                i++;
                j--;
            }
        }
        if (left < j) quickSortDesc(left, j);
        if (i < right) quickSortDesc(i, right);
    }

    /**
     * @brief Thuat toan MergeSort O(n log n) on dinh (Stable Sort) voi ham so sanh Compare
     */
    template <typename Compare>
    void mergeSort(size_t left, size_t right, T* aux, Compare comp) {
        if (left >= right) return;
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
    MyVector() : data(nullptr), count(0), cap(0) {}

    MyVector(const MyVector<T>& other) : data(nullptr), count(0), cap(0) {
        if (other.count > 0) {
            reserve(other.count);
            for (size_t i = 0; i < other.count; ++i) {
                data[i] = other.data[i];
            }
            count = other.count;
        }
    }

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

    ~MyVector() {
        if (data) {
            delete[] data;
            data = nullptr;
        }
        count = 0;
        cap = 0;
    }

    void push_back(const T& item) {
        if (count >= cap) {
            size_t nextCap = (cap == 0) ? 8 : (cap * 2);
            reserve(nextCap);
        }
        data[count++] = item;
    }

    T* erase(T* pos) {
        if (!data || pos < data || pos >= data + count) return end();
        size_t idx = (size_t)(pos - data);
        for (size_t i = idx; i + 1 < count; ++i) {
            data[i] = data[i + 1];
        }
        count--;
        return data + idx;
    }

    void removeAt(size_t index) {
        if (index >= count) return;
        for (size_t i = index; i + 1 < count; ++i) {
            data[i] = data[i + 1];
        }
        count--;
    }

    void clear() {
        if (data) {
            delete[] data;
            data = nullptr;
        }
        count = 0;
        cap = 0;
    }

    size_t size() const { return count; }
    bool empty() const { return count == 0; }

    T& operator[](size_t index) { return data[index]; }
    const T& operator[](size_t index) const { return data[index]; }

    T* begin() { return data; }
    T* end() { return data + count; }
    const T* begin() const { return data; }
    const T* end() const { return data + count; }

    /**
     * @brief Sap xep tang dan bang QuickSort O(n log n) su dung toan tu > cua T
     */
    void sortAscending() {
        if (count < 2) return;
        quickSortAsc(0, (int)count - 1);
    }

    /**
     * @brief Sap xep giam dan bang QuickSort O(n log n) su dung toan tu < cua T
     */
    void sortDescending() {
        if (count < 2) return;
        quickSortDesc(0, (int)count - 1);
    }

    /**
     * @brief Sap xep tuy chinh bang MergeSort O(n log n) on dinh (Stable Sort)
     */
    template <typename Compare>
    void sort(Compare comp) {
        if (count < 2) return;
        T* aux = new T[count];
        mergeSort(0, count - 1, aux, comp);
        delete[] aux;
    }

    /**
     * @brief Thuat toan Tim kiem nhi phan (Binary Search) - Do phuc tap O(log n)
     * Ap dung tren mang da sap xep tang dan theo khoa trich xuat boi getKey(elem).
     * @return Chi so phan tu neu tim thay, hoac -1 neu khong tim thay.
     */
    template <typename Key, typename KeyExtractor>
    int binarySearch(const Key& targetKey, KeyExtractor getKey) const {
        int left = 0;
        int right = (int)count - 1;
        while (left <= right) {
            int mid = left + (right - left) / 2;
            Key midKey = getKey(data[mid]);
            if (midKey == targetKey) return mid;
            if (midKey < targetKey) left = mid + 1;
            else right = mid - 1;
        }
        return -1;
    }
};

// =====================================================================
// 2. CAU TRUC DU LIEU 2: BANG BAM NOI KET MYHASHMAP<V>
//    (HASH TABLE VOI SEPARATE CHAINING BANG DANH SACH LIEN KET DON)
//    - Ham bam FNV-1a 32-bit tren chuoi ky tu (string key)
//    - Do phuc tap tra cuu / them / xoa trung binh: O(1)
// =====================================================================

template <typename V>
class MyHashMap {
private:
    struct HashNode {
        string key;
        V value;
        HashNode* next; // Con tro danh sach lien ket don giai quyet dung do (Separate Chaining)
        HashNode(const string& k, const V& v, HashNode* n = nullptr)
            : key(k), value(v), next(n) {}
    };

    HashNode** buckets;     // Mang dong cac con tro dau danh sach lien ket
    size_t bucketCount;     // So luong bucket hien tai
    size_t itemCount;       // So phan tu dang luu trong bang bam

    /**
     * @brief Ham bam FNV-1a (Fowler-Noll-Vo) cho chuoi string - Phan bo deu, it dung do
     */
    size_t hashFunc(const string& key) const {
        unsigned int h = 2166136261u;
        for (size_t i = 0; i < key.size(); ++i) {
            h ^= (unsigned char)key[i];
            h *= 16777619u;
        }
        return (size_t)(h % bucketCount);
    }

    /**
     * @brief Tu dong nhan doi so bucket va bam lai (Rehash) khi he so tai > 0.75
     */
    void rehash(size_t newBucketCount) {
        HashNode** newBuckets = new HashNode*[newBucketCount];
        for (size_t i = 0; i < newBucketCount; ++i) newBuckets[i] = nullptr;

        for (size_t i = 0; i < bucketCount; ++i) {
            HashNode* cur = buckets[i];
            while (cur) {
                HashNode* nxt = cur->next;
                unsigned int h = 2166136261u;
                for (size_t c = 0; c < cur->key.size(); ++c) {
                    h ^= (unsigned char)cur->key[c];
                    h *= 16777619u;
                }
                size_t idx = (size_t)(h % newBucketCount);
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
    MyHashMap(size_t initBuckets = 32) : bucketCount(initBuckets), itemCount(0) {
        if (bucketCount < 8) bucketCount = 8;
        buckets = new HashNode*[bucketCount];
        for (size_t i = 0; i < bucketCount; ++i) buckets[i] = nullptr;
    }

    MyHashMap(const MyHashMap<V>& other) : bucketCount(other.bucketCount), itemCount(0) {
        buckets = new HashNode*[bucketCount];
        for (size_t i = 0; i < bucketCount; ++i) buckets[i] = nullptr;
        for (size_t i = 0; i < other.bucketCount; ++i) {
            for (HashNode* cur = other.buckets[i]; cur != nullptr; cur = cur->next) {
                put(cur->key, cur->value);
            }
        }
    }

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

    ~MyHashMap() {
        clear();
        delete[] buckets;
    }

    /**
     * @brief Them hoac cap nhat cap (key, value) - Do phuc tap trung binh O(1)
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
     * @brief Tra cuu gia tri theo key - Do phuc tap trung binh O(1)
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

    bool contains(const string& key) const {
        V dummy;
        return get(key, dummy);
    }

    /**
     * @brief Xoa phan tu theo key khoi danh sach lien ket trong bucket - O(1)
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

    size_t size() const { return itemCount; }
};

// =====================================================================
// 3. CAU TRUC DU LIEU 3: HANG DOI VONG MYQUEUE<T>
//    (CIRCULAR QUEUE / RING BUFFER - CO CHE FIFO O(1))
//    - Su dung 2 chi so head va tail xoay vong theo modulo (% cap)
//    - Do phuc tap enqueue (them cuoi), dequeue (lay dau), front: O(1)
// =====================================================================

template <typename T>
class MyQueue {
private:
    T* buffer;      // Vung nho mang dong luu phan tu
    size_t head;    // Chi so phan tu dau hang doi
    size_t tail;    // Chi so vi tri chen tiep theo o cuoi hang doi
    size_t count;   // So phan tu hien co
    size_t cap;     // Suc chua hien tai cua ring buffer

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
    MyQueue(size_t initCap = 16) : buffer(nullptr), head(0), tail(0), count(0), cap(0) {
        if (initCap < 4) initCap = 4;
        grow(initCap);
    }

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

    ~MyQueue() {
        if (buffer) delete[] buffer;
    }

    /**
     * @brief Them phan tu vao cuoi hang doi (FIFO) - Do phuc tap O(1) amortized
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
     * @brief Lay va xoa phan tu o dau hang doi (FIFO) - Do phuc tap O(1)
     */
    bool dequeue(T& outItem) {
        if (count == 0) return false;
        outItem = buffer[head];
        head = (head + 1) % cap;
        count--;
        return true;
    }

    T& front() { return buffer[head]; }
    const T& front() const { return buffer[head]; }

    bool empty() const { return count == 0; }
    size_t size() const { return count; }

    void clear() {
        head = 0;
        tail = 0;
        count = 0;
    }
};

// =====================================================================
// 4. THUAT TOAN DOI SANH CHUOI BOYER-MOORE-HORSPOOL (BMH)
//    - Su dung bang dich chuyen ky tu xau (Bad-Character Shift Table 256 byte)
//    - Tim kiem chuoi con khong phan biet hoa thuong voi toc do trung binh O(N / M)
// =====================================================================

namespace Algorithm {

    inline unsigned char toLowerAscii(unsigned char c) {
        return (c >= 'A' && c <= 'Z') ? (unsigned char)(c + ('a' - 'A')) : c;
    }

    // Chuyen mot ky tu Unicode tieng Viet (co dau / hoa) ve chu cai ASCII thuong khong dau
    inline char foldVietnameseCodepoint(unsigned int cp) {
        if (cp < 128) return (char)toLowerAscii((unsigned char)cp);
        // a / A
        if ((cp >= 0x00C0 && cp <= 0x00C5) || (cp >= 0x00E0 && cp <= 0x00E5) ||
            cp == 0x0102 || cp == 0x0103 || (cp >= 0x1EA0 && cp <= 0x1EB7)) return 'a';
        // d / D (Đ / đ)
        if (cp == 0x0110 || cp == 0x0111) return 'd';
        // e / E
        if ((cp >= 0x00C8 && cp <= 0x00CB) || (cp >= 0x00E8 && cp <= 0x00EB) ||
            (cp >= 0x1EB8 && cp <= 0x1EC7)) return 'e';
        // i / I
        if ((cp >= 0x00CC && cp <= 0x00CF) || (cp >= 0x00EC && cp <= 0x00EF) ||
            cp == 0x0128 || cp == 0x0129 || cp == 0x1EC8 || cp == 0x1EC9 ||
            cp == 0x1ECA || cp == 0x1ECB) return 'i';
        // o / O
        if ((cp >= 0x00D2 && cp <= 0x00D6) || (cp >= 0x00F2 && cp <= 0x00F6) ||
            cp == 0x01A0 || cp == 0x01A1 || (cp >= 0x1ECC && cp <= 0x1EE3)) return 'o';
        // u / U
        if ((cp >= 0x00D9 && cp <= 0x00DC) || (cp >= 0x00F9 && cp <= 0x00FC) ||
            cp == 0x0168 || cp == 0x0169 || cp == 0x01AF || cp == 0x01B0 ||
            (cp >= 0x1EE4 && cp <= 0x1EF1)) return 'u';
        // y / Y
        if (cp == 0x00DD || cp == 0x00FD || cp == 0x00FF || (cp >= 0x1EF2 && cp <= 0x1EF9)) return 'y';
        // Bo qua dau to hop (combining diacritics 0x0300..0x036F)
        if (cp >= 0x0300 && cp <= 0x036F) return 0;
        return '?';
    }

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
     * @brief Thuat toan Boyer-Moore-Horspool (BMH) tim pattern trong text
     * (khong phan biet hoa/thuong va khong phan biet dau tieng Viet).
     * Nhay coc qua cac ky tu khong khop nho bang dich chuyen shift[256].
     */
    inline bool containsBMH(const string& rawText, const string& rawPattern) {
        if (rawPattern.empty()) return true;
        string text = normalizeVietnamese(rawText);
        string pattern = normalizeVietnamese(rawPattern);
        size_t n = text.size();
        size_t m = pattern.size();
        if (m == 0) return true;
        if (n < m) return false;

        size_t shift[256];
        for (size_t i = 0; i < 256; ++i) shift[i] = m;
        for (size_t i = 0; i + 1 < m; ++i) {
            shift[(unsigned char)pattern[i]] = m - 1 - i;
        }

        size_t idx = 0;
        while (idx <= n - m) {
            size_t j = m;
            while (j > 0 && text[idx + j - 1] == pattern[j - 1]) {
                j--;
            }
            if (j == 0) return true; // Tim thay chuoi con tai vi tri idx
            idx += shift[(unsigned char)text[idx + m - 1]];
        }
        return false;
    }
}

// =====================================================================
// ENUM DINH NGHIA CAC KIEU DU LIEU CO SO
// =====================================================================

enum UserRole {
    ROLE_ADMIN,     // Quan tri vien he thong
    ROLE_CUSTOMER   // Khach hang su dung tram sac
};

enum PortType {
    AC_STANDARD = 0,    // Sac tieu chuan AC (Cham/Trung binh, ~11-22kW)
    DC_FAST = 1,        // Sac nhanh DC (~50-60kW)
    DC_SUPERCHARGE = 2  // Sac sieu nhanh DC Supercharge (~150-250kW)
};

enum PortStatus {
    AVAILABLE = 0,      // Cong trong, san sang phuc vu
    OCCUPIED = 1,       // Cong dang duoc xe ket noi va sac
    MAINTENANCE = 2     // Cong dang bao tri hoac gap su co ky thuat
};

enum VehicleType {
    VEHICLE_CAR = 0,        // O to dien: chi sac dien bang cong sac o tram sac
    VEHICLE_MOTORBIKE = 1   // Xe may dien: sac dien o tram sac HOAC thay pin o tu doi pin
};

// =====================================================================
// LOP DONG HO DIEN (ELECTRIC METER - THEO GHICHEP_YTUONG.TXT)
// =====================================================================

class ElectricMeter {
private:
    float totalKWh;     // Tong luong dien tieu thu (kWh)

public:
    ElectricMeter(float initialKWh = 0.0f);

    float getTotalKWh() const;
    void setTotalKWh(float kwh);
    void addKWh(float kwh);
};

// =====================================================================
// LOP CO SO PHUONG TIEN & DA HINH (VEHICLE HIERARCHY)
// =====================================================================

class Vehicle {
protected:
    string licensePlate;    // Bien so xe
    string model;           // Ten dong xe (VF8, Feliz S, Evo200...)
    float batteryCapacity;  // Dung luong pin toi da (kWh)
    float batteryPercent;   // Phan tram pin hien tai (0% - 100%)
    VehicleType type;       // Loai phuong tien (VEHICLE_CAR / VEHICLE_MOTORBIKE)

public:
    Vehicle(const string& plate, const string& mdl, float cap, float pct, VehicleType t);
    virtual ~Vehicle() = default;

    string getLicensePlate() const;
    string getModel() const;
    float getBatteryCapacity() const;
    float getBatteryPercent() const;
    VehicleType getType() const;

    void setLicensePlate(const string& plate);
    void setModel(const string& mdl);
    void setBatteryCapacity(float cap);
    void setBatteryPercent(float pct);

    virtual string getVehicleTypeName() const = 0;
    virtual bool canSwapBattery() const = 0;
    virtual bool canChargeAtStation() const = 0;
    virtual Vehicle* clone() const = 0;
};

class ElectricCar : public Vehicle {
public:
    ElectricCar(const string& plate = "", const string& mdl = "", float cap = 75.0f, float pct = 30.0f);

    virtual string getVehicleTypeName() const override;
    virtual bool canSwapBattery() const override;
    virtual bool canChargeAtStation() const override;
    virtual Vehicle* clone() const override;
};

class ElectricMotorbike : public Vehicle {
public:
    ElectricMotorbike(const string& plate = "", const string& mdl = "", float cap = 3.5f, float pct = 30.0f);

    virtual string getVehicleTypeName() const override;
    virtual bool canSwapBattery() const override;
    virtual bool canChargeAtStation() const override;
    virtual Vehicle* clone() const override;
};

// =====================================================================
// LOP CO SO NGUOI DUNG (OOP: BASE CLASS & ABSTRACTION)
// =====================================================================

class User {
protected:
    string id;          // Ma dinh danh nguoi dung (PK)
    string username;    // Ten dang nhap duy nhat
    string password;    // Mat khau tai khoan
    UserRole role;      // Vai tro trong he thong

public:
    User();
    User(const string& id, const string& user, const string& pass, UserRole r);
    virtual ~User() = default;

    string getId() const;
    string getUsername() const;
    string getPassword() const;
    UserRole getRole() const;

    bool checkPassword(const string& pass) const;
    void setPassword(const string& newPass);

    // Nap chong toan tu == so sanh theo ID nguoi dung
    bool operator==(const User& other) const;

    virtual string getRoleName() const = 0;
};

// =====================================================================
// LOP ADMIN (OOP: INHERITANCE)
// =====================================================================

class Admin : public User {
public:
    Admin();
    Admin(const string& id, const string& user, const string& pass);
    virtual string getRoleName() const override;
};

// =====================================================================
// LOP CUSTOMER (OOP: INHERITANCE, ENCAPSULATION & OPERATOR OVERLOADING)
// =====================================================================

class Customer : public User {
private:
    string name;            // Ho va ten khach hang
    string phone;           // So dien thoai lien he
    float balance;          // So du tai khoan vi dien tu (VND)
    Vehicle* vehicle;       // Con tro da hinh toi phuong tien (ElectricCar / ElectricMotorbike)

    void createVehicle(const string& license, const string& model, float cap, float pct, VehicleType vType);

public:
    Customer();
    Customer(const string& id, const string& user, const string& pass,
             const string& name, const string& phone, const string& license,
             const string& carModel, float capacity, float bal,
             float batPct = 30.0f, VehicleType vType = VEHICLE_CAR);

    Customer(const Customer& other);
    Customer& operator=(const Customer& other);
    virtual ~Customer() override;

    // --- Cac ham Getter ---
    string getName() const;
    string getPhone() const;
    string getLicensePlate() const;
    string getCarModel() const;
    float getBatteryCapacity() const;
    float getBalance() const;
    float getBatteryPercent() const;
    VehicleType getVehicleType() const;
    string getVehicleTypeName() const;
    const Vehicle* getVehicle() const;

    // --- Cac ham Setter / Mutator nghiep vu ---
    void setName(const string& n);
    void setPhone(const string& p);
    void setLicensePlate(const string& lp);
    void setCarModel(const string& cm);
    void setBatteryCapacity(float cap);
    void setBalance(float bal);
    void setBatteryPercent(float pct);
    void setVehicleType(VehicleType vType);

    void deductBalance(float amount);
    void addBalance(float amount);

    virtual string getRoleName() const override;

    // --- Nap chong toan tu (Operator Overloading cho PBL2) ---
    /**
     * @brief So sanh 2 khach hang theo ID hoac Bien so xe
     */
    bool operator==(const Customer& other) const;
    bool operator==(const string& idOrPlate) const;

    /**
     * @brief So sanh khach hang theo so du vi (phuc vu sap xep danh sach khach hang)
     */
    bool operator<(const Customer& other) const;
    bool operator>(const Customer& other) const;

    /**
     * @brief Nap chong toan tu xuat luong << de in thong tin khach hang
     */
    friend ostream& operator<<(ostream& os, const Customer& c);
};

// =====================================================================
// LOP CHARGING PORT (CONG SAC)
// =====================================================================

class ChargingPort {
private:
    string portId;              // Ma cong sac trong tram (vi du: P01, P02)
    PortType type;              // Loai cong sac (AC, DC Fast, DC Supercharge)
    float powerKW;              // Cong suat toi da cua cong (kW)
    PortStatus status;          // Trang thai hien tai (Available, Occupied, Maintenance)
    float pricePerKWh;          // Don gia dien tai cong (VND/kWh)
    string currentSessionId;    // Ma phien sac dang thuc hien (neu dang sac)

public:
    ChargingPort();
    ChargingPort(const string& id, PortType type, float pwr, float price,
                 PortStatus st = AVAILABLE, const string& sessId = "");

    string getPortId() const;
    PortType getType() const;
    float getPowerKW() const;
    PortStatus getStatus() const;
    float getPricePerKWh() const;
    string getCurrentSessionId() const;

    void setStatus(PortStatus newStatus);
    void setPricePerKWh(float newPrice);
    void setCurrentSessionId(const string& sessId);

    bool operator==(const ChargingPort& other) const;
    bool operator==(const string& pId) const;
};

// =====================================================================
// LOP CO SO TRAM DICH VU & DA HINH (STATION BASE HIERARCHY)
// =====================================================================

class StationBase {
protected:
    string stationId;       // Ma tram (ST01, SW01...)
    string name;            // Ten tram
    string address;         // Dia chi tram
    ElectricMeter meter;    // Dong ho dien do tong kWh cua tram
    double latitude;        // Vi do GPS (WGS84)
    double longitude;       // Kinh do GPS (WGS84)

public:
    StationBase();
    StationBase(const string& id, const string& n, const string& addr, float totalKWh = 0.0f,
                double lat = 0.0, double lon = 0.0);
    virtual ~StationBase() = default;

    string getStationId() const;
    string getName() const;
    string getAddress() const;
    float getTotalKWh() const;
    double getLatitude() const;
    double getLongitude() const;
    bool hasCoordinates() const;

    void setName(const string& n);
    void setAddress(const string& addr);
    void setTotalKWh(float kwh);
    void addMeterKWh(float kwh);
    void setCoordinates(double lat, double lon);

    bool operator==(const StationBase& other) const;
    bool operator==(const string& stId) const;

    virtual string getStationCategory() const = 0;
    virtual bool isVehicleSupported(const Vehicle& v) const = 0;
    virtual float calculateServiceCost(float energyKWh, float unitPrice) const = 0;
};

// =====================================================================
// LOP CHARGING STATION (TRAM SAC DIEN - KE THUA STATION BASE)
// =====================================================================

class ChargingStation : public StationBase {
private:
    MyVector<ChargingPort> ports;   // Su dung Template MyVector<ChargingPort>

public:
    ChargingStation();
    ChargingStation(const string& id, const string& n, const string& addr, float totalKWh = 0.0f,
                    double lat = 0.0, double lon = 0.0);

    const MyVector<ChargingPort>& getPorts() const;
    MyVector<ChargingPort>& getPorts();

    void addPort(const ChargingPort& port);
    bool removePort(const string& portId);
    ChargingPort* getPortById(const string& portId);

    virtual string getStationCategory() const override;
    virtual bool isVehicleSupported(const Vehicle& v) const override;
    virtual float calculateServiceCost(float energyKWh, float unitPrice) const override;

    friend ostream& operator<<(ostream& os, const ChargingStation& st);
};

// =====================================================================
// LOP SWAP STATION (TRAM / TU DOI PIN XE MAY - KE THUA STATION BASE)
// =====================================================================

class SwapStation : public StationBase {
private:
    int totalSlots;             // Tong so ngan chua pin cua tu
    int availableBatteries;     // So luong pin day san sang de doi
    float swapFee;              // Phi doi pin cho 1 lan doi (VND)

public:
    SwapStation();
    SwapStation(const string& id, const string& n, const string& addr,
                int slots = 10, int avail = 8, float fee = 25000.0f, float totalKWh = 0.0f,
                double lat = 0.0, double lon = 0.0);

    int getTotalSlots() const;
    int getAvailableBatteries() const;
    float getSwapFee() const;

    void setTotalSlots(int slots);
    void setAvailableBatteries(int avail);
    void setSwapFee(float fee);

    bool consumeOneBattery();
    void restockAllBatteries();

    virtual string getStationCategory() const override;
    virtual bool isVehicleSupported(const Vehicle& v) const override;
    virtual float calculateServiceCost(float energyKWh, float unitPrice) const override;

    friend ostream& operator<<(ostream& os, const SwapStation& sw);
};

// =====================================================================
// LOP CHARGING SESSION (PHIEN SAC / DOI PIN)
// =====================================================================

class ChargingSession {
private:
    string sessionId;       // Ma phien sac duy nhat (PK)
    string customerId;      // Ma khach hang thuc hien sac (FK)
    string stationId;       // Ma tram sac hoac tu doi pin (FK)
    string portId;          // Ma cong sac hoac "SWAP" neu doi pin
    long long startTime;    // Thoi gian bat dau sac (timestamp)
    long long endTime;      // Thoi gian ket thuc sac (timestamp)
    float energyKWh;        // Tong dien nang tieu thu trong phien (kWh)
    float cost;             // Tong chi phi phien sac/doi pin (VND)
    bool isActive;          // Trang thai phien sac (true: dang dien ra, false: da ket thuc)

public:
    ChargingSession();
    ChargingSession(const string& sId, const string& cId, const string& stId,
                    const string& pId, long long start);

    string getSessionId() const;
    string getCustomerId() const;
    string getStationId() const;
    string getPortId() const;
    long long getStartTime() const;
    long long getEndTime() const;
    float getEnergyKWh() const;
    float getCost() const;
    bool getIsActive() const;

    void setEndTime(long long endT);
    void setEnergyKWh(float energy);
    void setCost(float c);
    void setIsActive(bool active);

    void endSession(long long endT, float energy, float totalCost);

    bool operator==(const ChargingSession& other) const;
};

// =====================================================================
// LOP INVOICE (HOA DON THANH TOAN - OPERATOR OVERLOADING)
// =====================================================================

class Invoice {
private:
    string invoiceId;   // Ma hoa don duy nhat (PK)
    string sessionId;   // Ma phien sac tuong ung (FK)
    string customerId;  // Ma khach hang thanh toan (FK)
    float totalAmount;  // Tong so tien thanh toan (VND)
    long long date;     // Ngay gio lap hoa don (timestamp)

public:
    Invoice();
    Invoice(const string& id, const string& sId, const string& cId, float amount, long long d);

    string getInvoiceId() const;
    string getSessionId() const;
    string getCustomerId() const;
    float getTotalAmount() const;
    long long getDate() const;

    // --- Nap chong toan tu (Operator Overloading cho PBL2) ---
    bool operator==(const Invoice& other) const;
    bool operator==(const string& invId) const;

    /**
     * @brief So sanh hoa don theo tong tien (neu bang nhau thi so sanh theo thoi gian)
     */
    bool operator<(const Invoice& other) const;
    bool operator>(const Invoice& other) const;

    /**
     * @brief Nap chong toan tu xuat luong << de in thong tin hoa don
     */
    friend ostream& operator<<(ostream& os, const Invoice& inv);
};
