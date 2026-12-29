#pragma once
#include "Models.h"
#include <string>

using namespace std;

// =====================================================================
// TẦNG NGHIỆP VỤ (BUSINESS LOGIC LAYER) - DỊCH VỤ BẢN ĐỒ & THUẬT TOÁN DIJKSTRA
// - Đồ thị đường bộ offline TP. Đà Nẵng (27 nút giao lộ - 43 cạnh - 5 cây cầu)
// - Công thức khoảng cách địa lý Haversine và thuật toán Dijkstra O(V^2)
// =====================================================================

/**
 * @struct GeoPoint
 * @brief Chức năng: Lưu trữ một cặp tọa độ địa lý trên bản đồ (WGS84).
 *        Nhiệm vụ: Biểu diễn các đỉnh tọa độ dọc theo đường bờ biển, sông và tuyến đường Dijkstra.
 */
struct GeoPoint {
    double lat; // Vĩ độ
    double lon; // Kinh độ
};

/**
 * @struct FixedPoint
 * @brief Chức năng: Đại diện cho một điểm mốc địa danh cố định tại TP. Đà Nẵng.
 *        Nhiệm vụ: Cung cấp tên, địa chỉ và tọa độ đất liền chuẩn để gán mặc định cho trạm mới.
 */
struct FixedPoint {
    const char* name;    // Tên địa danh
    const char* address; // Địa chỉ mô tả
    double lat;          // Vĩ độ chuẩn
    double lon;          // Kinh độ chuẩn
};

/**
 * @struct RoadNode
 * @brief Chức năng: Biểu diễn một đỉnh (nút giao lộ) trong đồ thị đường bộ TP. Đà Nẵng.
 *        Nhiệm vụ: Lưu tên giao lộ và tọa độ địa lý phục vụ tính trọng số cạnh và vẽ bản đồ.
 */
struct RoadNode {
    const char* name; // Tên nút giao lộ
    double lat;       // Vĩ độ nút
    double lon;       // Kinh độ nút
};

/**
 * @struct RoadEdge
 * @brief Chức năng: Biểu diễn một cạnh vô hướng nối hai nút giao lộ trên đồ thị đường bộ.
 *        Nhiệm vụ: Lưu cặp chỉ số đỉnh (u, v) và cờ phân biệt cây cầu bắc qua Sông Hàn.
 */
struct RoadEdge {
    int u;          // Chỉ số đỉnh đầu
    int v;          // Chỉ số đỉnh cuối
    bool isBridge;  // true nếu là cầu bắc qua Sông Hàn
};

/**
 * @struct RouteResult
 * @brief Chức năng: Đóng gói kết quả tìm đường đi ngắn nhất theo thuật toán Dijkstra.
 *        Nhiệm vụ: Lưu trạng thái hợp lệ, tổng quãng đường (km), thời gian dự kiến (phút),
 *        danh sách điểm vẽ tuyến và chuỗi tên các giao lộ đi qua.
 */
struct RouteResult {
    bool valid;                 // true nếu đã tìm thấy lộ trình hợp lệ
    double distanceKm;          // Tổng quãng đường ngắn nhất (km)
    double durationMin;         // Thời gian di chuyển ước tính (~35 km/h)
    int nodeCount;              // Số nút giao lộ đi qua
    MyVector<GeoPoint> points;  // Danh sách tọa độ vẽ polyline trên bản đồ
    string summary;             // Chuỗi tóm tắt khoảng cách & thời gian
    string pathNames;           // Chuỗi liệt kê các nút giao lộ / cây cầu đi qua

    /**
     * @brief Chức năng: Khởi tạo kết quả định tuyến mặc định chưa hợp lệ.
     *        Nhiệm vụ: Đặt valid = false và các đại lượng đo về 0.
     */
    RouteResult() : valid(false), distanceKm(0.0), durationMin(0.0), nodeCount(0) {}
};

/**
 * @struct UserLocation
 * @brief Chức năng: Lưu vị trí xuất phát hiện tại của người dùng trên bản đồ Đà Nẵng.
 *        Nhiệm vụ: Làm điểm gốc cho việc sắp xếp trạm gần nhất và chạy thuật toán Dijkstra.
 */
struct UserLocation {
    double lat;     // Vĩ độ điểm xuất phát
    double lon;     // Kinh độ điểm xuất phát
    string label;   // Nhãn mô tả vị trí xuất phát

    /**
     * @brief Chức năng: Khởi tạo vị trí xuất phát mặc định tại ĐH Bách Khoa Đà Nẵng.
     *        Nhiệm vụ: Gán tọa độ cổng ĐH Bách Khoa và nhãn mặc định.
     */
    UserLocation() : lat(16.075016), lon(108.152724), label("ĐH Bách Khoa Đà Nẵng") {}
};

/**
 * @class MapService
 * @brief Chức năng: Dịch vụ nghiệp vụ xử lý địa lý, đồ thị đường bộ và tìm đường ngắn nhất tại TP. Đà Nẵng.
 *        Nhiệm vụ: Cung cấp công thức Haversine, kiểm tra ranh giới Đà Nẵng, truy xuất đồ thị
 *        giao thông offline, thực thi Dijkstra O(V^2) và đối khớp địa danh cố định.
 */
class MapService {
public:
    /**
     * @brief Chức năng: Tính khoảng cách đường chim bay giữa hai tọa độ GPS bằng công thức Haversine.
     *        Nhiệm vụ: Trả về khoảng cách tính theo kilômét (km) dùng làm trọng số dương cho đồ thị.
     */
    static double haversineKm(double lat1, double lon1, double lat2, double lon2);

    /**
     * @brief Chức năng: Kiểm tra một tọa độ (lat, lon) có nằm trong phạm vi đất liền TP. Đà Nẵng không.
     *        Nhiệm vụ: Ràng buộc tọa độ trạm sạc và vị trí người dùng luôn thuộc vùng bản đồ hợp lệ.
     */
    static bool isInDaNang(double lat, double lon);

    /**
     * @brief Chức năng: Lấy tổng số nút giao lộ trong đồ thị đường bộ Đà Nẵng.
     *        Nhiệm vụ: Trả về kích thước tập đỉnh V của đồ thị.
     */
    static int getRoadNodeCount();

    /**
     * @brief Chức năng: Lấy thông tin một nút giao lộ theo chỉ số.
     *        Nhiệm vụ: Trả về RoadNode tại vị trí index (hoặc đỉnh 0 nếu ngoài biên).
     */
    static RoadNode getRoadNode(int index);

    /**
     * @brief Chức năng: Lấy tổng số đoạn đường (cạnh) trong đồ thị đường bộ Đà Nẵng.
     *        Nhiệm vụ: Trả về kích thước tập cạnh E của đồ thị.
     */
    static int getRoadEdgeCount();

    /**
     * @brief Chức năng: Lấy thông tin một cạnh đường bộ theo chỉ số.
     *        Nhiệm vụ: Trả về RoadEdge tại vị trí index (hoặc cạnh 0 nếu ngoài biên).
     */
    static RoadEdge getRoadEdge(int index);

    /**
     * @brief Chức năng: Tìm chỉ số nút giao lộ gần một tọa độ GPS nhất.
     *        Nhiệm vụ: Gắn (snap) vị trí người dùng hoặc trạm sạc vào đỉnh gần nhất của đồ thị đường bộ.
     */
    static int findNearestRoadNode(double lat, double lon);

    /**
     * @brief Chức năng: Chạy thuật toán Dijkstra O(V^2) từ một đỉnh nguồn startNode.
     *        Nhiệm vụ: Tính khoảng cách đường đi ngắn nhất (outDist) và mảng truy vết đỉnh cha (outParent)
     *        tới mọi đỉnh còn lại trên đồ thị giao thông Đà Nẵng.
     */
    static void runDijkstra(int startNode, MyVector<double>& outDist, MyVector<int>& outParent);

    /**
     * @brief Chức năng: Tìm lộ trình ngắn nhất giữa hai tọa độ bất kỳ trên bản đồ Đà Nẵng.
     *        Nhiệm vụ: Gắn điểm đầu/cuối vào đồ thị, chạy Dijkstra, truy vết đường đi, tính thời gian
     *        và tạo chuỗi tóm tắt các nút giao lộ / cây cầu đi qua.
     */
    static RouteResult findShortestPath(double fromLat, double fromLon, double toLat, double toLon);

    /**
     * @brief Chức năng: Lấy tổng số địa danh mốc cố định tại Đà Nẵng.
     *        Nhiệm vụ: Hỗ trợ xoay vòng gán tọa độ mặc định cho trạm khi chưa có GPS.
     */
    static int getFixedPointCount();

    /**
     * @brief Chức năng: Lấy một địa danh mốc cố định theo chỉ số (xoay vòng modulo an toàn).
     *        Nhiệm vụ: Trả về FixedPoint chuẩn trên đất liền TP. Đà Nẵng.
     */
    static FixedPoint getFixedPoint(int index);

    /**
     * @brief Chức năng: Đối khớp chuỗi tên/địa chỉ với bảng địa danh cố định tại Đà Nẵng.
     *        Nhiệm vụ: Tìm địa danh phù hợp (không phân biệt dấu) và xuất tọa độ chuẩn vào (outLat, outLon).
     */
    static bool matchFixedLandmark(const string& text, bool isSwap, double& outLat, double& outLon);
};
