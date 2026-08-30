// ============================================================================
// test_util.h — 本地刷题调试辅助工具库（单头文件，C++11 及以上）
//
// 引入方式：只需 include 本头文件，即可使用全局单例对象 test_util：
//   #include "test_util.h"
//   test_util.logInfo("hello");
//   ListNode* head = test_util.buildList({1, 2, 3});
//   TreeNode* root = test_util.buildBinaryTree({3, 9, 20, 15, 7}, {9, 3, 15, 20, 7});
//
// 功能一览：
//   - 格式化日志：logDebug / logInfo / logWarn / logError（变参流式拼接、时间戳、颜色、级别过滤）
//   - 链表：buildList（数组/初始化列表）、listToVector、listToString、printList、
//           hasCycle（快慢指针判环）、makeCycle（构造环）、listSize、freeList
//   - 二叉树：buildBinaryTree（前序 + 中序唯一构建）、buildLevelOrderTree（层序，null 用 INT_MIN 占位）、
//             treeToLevelOrderVector、printTree（树形打印）、treeHeight、inorderVector、preorderVector、freeTree
//   - 断言与测试：check、assertEq（含 vector 重载，失败时提示首个差异下标）、runTest、summary、reset
//
// 编译要求：C++11 及以上（推荐 C++17），仅依赖标准库。
//   g++    : g++ -std=c++17 -Iinclude main.cpp -o demo   （最低 g++ -std=c++11 亦可）
//   clang++: clang++ -std=c++17 -Iinclude main.cpp -o demo
//   MSVC   : cl /nologo /std:c++17 /EHsc /utf-8 /Iinclude main.cpp /Fe:demo.exe
//    说明：1) C++17 时全局单例使用 inline 变量，多翻译单元共享同一实例；
//            C++11/14 自动退化为内部链接的 static 变量（单文件工程无感知差异）。
//          2) MSVC 默认把字符串字面量转码为系统 ANSI 代码页（中文系统为 GBK），
//           与库内 SetConsoleOutputCP(CP_UTF8) 不一致会导致中文乱码，故 MSVC 必须加 /utf-8。
// ============================================================================

#ifndef TEST_UTIL_H_
#define TEST_UTIL_H_

#include <algorithm>
#include <chrono>
#include <climits>
#include <ctime>
#include <iomanip>
#include <initializer_list>
#include <iostream>
#include <queue>
#include <sstream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#ifdef ERROR
#undef ERROR  // 避免与下方 LogLevel::ERROR 枚举名冲突
#endif
// 旧版 Windows SDK / MinGW-w64 头文件可能未定义该宏，手动补齐（值取自 wincon.h）
#ifndef ENABLE_VIRTUAL_TERMINAL_PROCESSING
#define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004
#endif
#endif

// ----------------------------------------------------------------------------
// 数据结构定义（LeetCode 风格）。
// 若你已在代码中自行定义了 ListNode / TreeNode，可在 include 本头文件之前定义
// TEST_UTIL_NO_DEFAULT_TYPES 宏以跳过这里的定义（字段名须一致：val / next / left / right）。
// ----------------------------------------------------------------------------
#ifndef TEST_UTIL_NO_DEFAULT_TYPES
struct ListNode {
    int val;
    ListNode* next;
    ListNode() : val(0), next(nullptr) {}
    ListNode(int x) : val(x), next(nullptr) {}
    ListNode(int x, ListNode* next) : val(x), next(next) {}
};

struct TreeNode {
    int val;
    TreeNode* left;
    TreeNode* right;
    TreeNode() : val(0), left(nullptr), right(nullptr) {}
    TreeNode(int x) : val(x), left(nullptr), right(nullptr) {}
    TreeNode(int x, TreeNode* left, TreeNode* right) : val(x), left(left), right(right) {}
};
#endif  // TEST_UTIL_NO_DEFAULT_TYPES

// 日志级别（可传给 setLogLevel）
enum class LogLevel {
    DEBUG = 0,
    INFO = 1,
    WARN = 2,
    ERROR = 3
};

// ============================================================================
// 测试工具类：全局单例 test_util（本文件末尾定义）
// ============================================================================
class TestUtil {
public:
    TestUtil() {
#ifdef _WIN32
        // 让 Windows 终端支持 ANSI 颜色（Windows Terminal / VSCode 终端天然支持）
        HANDLE h = ::GetStdHandle(STD_OUTPUT_HANDLE);
        if (h != INVALID_HANDLE_VALUE) {
            DWORD mode = 0;
            if (::GetConsoleMode(h, &mode)) {
                ::SetConsoleMode(h, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
            }
        }
        // 输出代码页切到 UTF-8，避免中文日志在默认 GBK 控制台乱码
        ::SetConsoleOutputCP(CP_UTF8);
#endif
        level_ = LogLevel::INFO;
        color_ = true;
    }

    // ==================== 格式化日志 ====================
    // 用法：test_util.logInfo("val = ", x, ", n = ", n);  任意可 << 打印的参数均可流式拼接
    template <typename... Args>
    void logDebug(Args&&... args) { log(LogLevel::DEBUG, "DEBUG", 36, std::forward<Args>(args)...); }
    template <typename... Args>
    void logInfo(Args&&... args)  { log(LogLevel::INFO,  "INFO",  37, std::forward<Args>(args)...); }
    template <typename... Args>
    void logWarn(Args&&... args)  { log(LogLevel::WARN,  "WARN",  33, std::forward<Args>(args)...); }
    template <typename... Args>
    void logError(Args&&... args) { log(LogLevel::ERROR, "ERROR", 31, std::forward<Args>(args)...); }

    // 设置最低输出级别（低于该级别的日志被过滤），默认 INFO
    void setLogLevel(LogLevel lv) { level_ = lv; }
    // 开关颜色输出，默认开
    void setColorEnabled(bool on) { color_ = on; }

    // ==================== 链表 ====================
    // 数组 → 链表，返回头节点（调用方负责 freeList）
    ListNode* buildList(const std::vector<int>& arr) {
        ListNode dummy(0);
        ListNode* tail = &dummy;
        for (int v : arr) {
            tail->next = new ListNode(v);
            tail = tail->next;
        }
        return dummy.next;
    }

    // 初始化列表 → 链表：test_util.buildList({1, 2, 3})
    ListNode* buildList(std::initializer_list<int> arr) {
        return buildList(std::vector<int>(arr));
    }

    // 链表 → 数组（遇环自动截断，不会死循环）
    std::vector<int> listToVector(ListNode* head) {
        std::vector<int> res;
        std::unordered_set<const ListNode*> seen;
        while (head && seen.insert(head).second) {
            res.push_back(head->val);
            head = head->next;
        }
        return res;
    }

    // 链表 → "1 -> 2 -> 3" 字符串（遇环输出 " [cycle back to x]" 标记）
    std::string listToString(ListNode* head) {
        if (!head) return "(empty list)";
        std::ostringstream oss;
        std::unordered_set<const ListNode*> seen;
        bool first = true;
        while (head) {
            if (seen.count(head)) {
                oss << " [cycle back to " << head->val << "]";
                break;
            }
            seen.insert(head);
            if (!first) oss << " -> ";
            first = false;
            oss << head->val;
            head = head->next;
        }
        return oss.str();
    }

    // 打印链表（走日志通道，带时间戳）
    void printList(ListNode* head) { logInfo("[LIST] ", listToString(head)); }

    // 快慢指针判环：O(n) 时间 / O(1) 空间
    bool hasCycle(ListNode* head) {
        ListNode* slow = head;
        ListNode* fast = head;
        while (fast && fast->next) {
            slow = slow->next;
            fast = fast->next->next;
            if (slow == fast) return true;
        }
        return false;
    }

    // 构造环：把链表末尾节点的 next 接到下标 pos 处的节点（pos 从 0 开始）
    // 注意：须在无环链表上调用
    void makeCycle(ListNode* head, int pos) {
        if (pos < 0 || !head) return;
        ListNode* entry = nullptr;
        ListNode* tail = nullptr;
        int idx = 0;
        for (ListNode* p = head; p; p = p->next) {
            if (idx == pos) entry = p;
            if (!p->next) tail = p;
            ++idx;
        }
        if (entry && tail) tail->next = entry;
    }

    // 链表长度（遇环自动截断）
    int listSize(ListNode* head) {
        int n = 0;
        std::unordered_set<const ListNode*> seen;
        while (head && seen.insert(head).second) {
            ++n;
            head = head->next;
        }
        return n;
    }

    // 释放链表（含环安全）
    void freeList(ListNode* head) {
        std::unordered_set<ListNode*> seen;
        while (head && seen.insert(head).second) {
            ListNode* next = head->next;
            delete head;
            head = next;
        }
    }

    // ==================== 二叉树 ====================
    // 前序 + 中序 唯一构建二叉树（LeetCode 105）。
    // 算法：前序第一个元素是根；用哈希表在中序中定位根，根左侧为左子树、右侧为右子树，递归划分区间。
    // 时间 O(n) / 空间 O(n)。前提：节点值互不重复（否则不满足"唯一"）。
    TreeNode* buildBinaryTree(const std::vector<int>& preorder, const std::vector<int>& inorder) {
        if (preorder.empty() || preorder.size() != inorder.size()) {
            logWarn("buildBinaryTree: 输入为空或前序/中序长度不一致，返回 nullptr");
            return nullptr;
        }
        std::unordered_map<int, int> pos;  // 中序值 → 下标
        for (int i = 0; i < static_cast<int>(inorder.size()); ++i) {
            if (!pos.emplace(inorder[i], i).second) {
                logWarn("buildBinaryTree: 中序序列存在重复值 ", inorder[i], "，无法保证唯一构建");
            }
        }
        std::unordered_set<int> preSet(preorder.begin(), preorder.end());
        if (preSet.size() != preorder.size()) {
            logWarn("buildBinaryTree: 前序序列存在重复值，无法保证唯一构建");
        }
        return buildFromPreIn(preorder, pos, 0, static_cast<int>(preorder.size()) - 1,
                              0, static_cast<int>(inorder.size()) - 1);
    }

    // 层序构建二叉树（LeetCode 风格）：null 节点用 nullSentinel 表示，默认 INT_MIN。
    // 例：test_util.buildLevelOrderTree({3,9,20,INT_MIN,INT_MIN,15,7})
    // 算法：队列逐层消费数组——出队一个节点，依次取下一个元素作左孩子、再下一个作右孩子；null 只占位不入队。
    TreeNode* buildLevelOrderTree(const std::vector<int>& arr, int nullSentinel = INT_MIN) {
        if (arr.empty() || arr[0] == nullSentinel) return nullptr;
        TreeNode* root = new TreeNode(arr[0]);
        std::queue<TreeNode*> q;
        q.push(root);
        size_t i = 1;
        while (!q.empty() && i < arr.size()) {
            TreeNode* node = q.front();
            q.pop();
            if (i < arr.size() && arr[i] != nullSentinel) {
                node->left = new TreeNode(arr[i]);
                q.push(node->left);
            }
            ++i;
            if (i < arr.size() && arr[i] != nullSentinel) {
                node->right = new TreeNode(arr[i]);
                q.push(node->right);
            }
            ++i;
        }
        return root;
    }

    // 二叉树 → 层序数组（与 LeetCode 输出格式一致，保留 null 占位，仅去掉末尾的 null）
    std::vector<int> treeToLevelOrderVector(TreeNode* root, int nullSentinel = INT_MIN) {
        std::vector<int> res;
        if (!root) return res;
        std::queue<TreeNode*> q;
        q.push(root);
        while (!q.empty()) {
            TreeNode* node = q.front();
            q.pop();
            if (!node) {
                res.push_back(nullSentinel);
                continue;
            }
            res.push_back(node->val);
            q.push(node->left);
            q.push(node->right);
        }
        while (!res.empty() && res.back() == nullSentinel) res.pop_back();
        return res;
    }

    // 中序遍历结果（用于验证 buildBinaryTree 的正确性）
    std::vector<int> inorderVector(TreeNode* root) {
        std::vector<int> res;
        inorderImpl(root, res);
        return res;
    }

    // 前序遍历结果
    std::vector<int> preorderVector(TreeNode* root) {
        std::vector<int> res;
        preorderImpl(root, res);
        return res;
    }

    // 树高（空树为 0）
    int treeHeight(TreeNode* root) {
        if (!root) return 0;
        const int lh = treeHeight(root->left);
        const int rh = treeHeight(root->right);
        return 1 + (lh > rh ? lh : rh);
    }

    // 树 → 可读树形字符串（├─ / └─ 缩进风格）
    std::string treeToString(TreeNode* root) {
        if (!root) return "(empty tree)";
        std::ostringstream oss;
        oss << root->val << "\n";
        treeToStringImpl(root->left, "", true, oss);
        treeToStringImpl(root->right, "", false, oss);
        return oss.str();
    }

    // 树形打印（多行结构，直接输出到 stdout）
    void printTree(TreeNode* root) { std::cout << treeToString(root) << std::endl; }

    // 后序遍历释放整棵树
    void freeTree(TreeNode* root) {
        if (!root) return;
        freeTree(root->left);
        freeTree(root->right);
        delete root;
    }

    // ==================== 断言与测试 ====================
    // 条件断言
    bool check(bool condition, const std::string& msg = "") {
        if (condition) {
            ++passed_;
            logPass(msg);
            return true;
        }
        ++failed_;
        if (msg.empty()) logError("[FAIL] check failed");
        else logError("[FAIL] ", msg);
        return false;
    }

    // 值断言（int / double / bool / std::string / 任何可 == 且可 << 的类型）。
    // 字符串字面量请直接传入（如 assertEq("abc", "abd")），会按字符串比较。
    template <typename T,
              typename std::enable_if<!std::is_array<T>::value &&
                                      !std::is_same<T, char*>::value &&
                                      !std::is_same<T, const char*>::value, int>::type = 0>
    bool assertEq(const T& expected, const T& actual, const std::string& msg = "") {
        if (expected == actual) {
            ++passed_;
            logPass(msg);
            return true;
        }
        ++failed_;
        if (msg.empty()) logError("[FAIL] expected = ", toStr(expected), ", actual = ", toStr(actual));
        else logError("[FAIL] ", msg, " | expected = ", toStr(expected), ", actual = ", toStr(actual));
        return false;
    }

    bool assertEq(const char* expected, const char* actual, const std::string& msg = "") {
        return assertEq(std::string(expected ? expected : ""), std::string(actual ? actual : ""), msg);
    }

    // vector 断言（失败时额外提示首个差异下标，便于定位）
    bool assertEq(const std::vector<int>& expected, const std::vector<int>& actual,
                  const std::string& msg = "") {
        return assertEqVec(expected, actual, msg);
    }
    bool assertEq(const std::vector<std::string>& expected, const std::vector<std::string>& actual,
                  const std::string& msg = "") {
        return assertEqVec(expected, actual, msg);
    }
    bool assertEq(const std::vector<std::vector<int>>& expected, const std::vector<std::vector<int>>& actual,
                  const std::string& msg = "") {
        return assertEqVec(expected, actual, msg);
    }

    // 运行一组测试：捕获异常、统计断言失败，整体判定 PASS / FAIL
    template <typename Fn>
    void runTest(const std::string& name, Fn&& fn) {
        ++totalTests_;
        const int failedBefore = failed_;
        try {
            fn();
        } catch (const std::exception& e) {
            ++failedTests_;
            logError("[TEST FAIL] ", name, " threw: ", e.what());
            return;
        } catch (...) {
            ++failedTests_;
            logError("[TEST FAIL] ", name, " threw unknown exception");
            return;
        }
        if (failed_ > failedBefore) {
            ++failedTests_;
            logError("[TEST FAIL] ", name, " (包含失败的断言)");
        } else {
            ++passedTests_;
            logInfo("[TEST PASS] ", name);
        }
    }

    // 汇总统计
    void summary() {
        logInfo("=================== Test Summary ===================");
        logInfo("  tests   : ", passedTests_, " passed / ", failedTests_, " failed / ", totalTests_, " total");
        logInfo("  asserts : ", passed_, " passed / ", failed_, " failed");
        logInfo("====================================================");
    }

    // 是否全部通过（可用于 main 的退出码：return test_util.allPassed() ? 0 : 1;）
    bool allPassed() const { return failed_ == 0 && failedTests_ == 0; }

    // 清空统计
    void reset() {
        passed_ = failed_ = passedTests_ = failedTests_ = totalTests_ = 0;
    }

private:
    // -------------------- 日志实现 --------------------
    template <typename... Args>
    void log(LogLevel lv, const char* tag, int colorCode, Args&&... args) {
        static_assert(sizeof...(Args) >= 1, "log* 至少需要一个参数");
        if (lv < level_) return;
        std::ostringstream oss;
        // 变参展开：C++11 兼容写法（等价于 C++17 折叠表达式 (oss << ... << args)）
        using expander = int[];
        (void)expander{0, ((void)(oss << std::forward<Args>(args)), 0)...};
        std::ostringstream line;
        line << "[" << nowStr() << "] ";
        if (color_) line << "\033[" << colorCode << "m";
        line << "[" << tag << "]";
        if (color_) line << "\033[0m";
        line << " " << oss.str();
        std::cout << line.str() << std::endl;
    }

    static std::string nowStr() {
        using namespace std::chrono;
        const auto now = system_clock::now();
        const std::time_t t = system_clock::to_time_t(now);
        const auto ms = duration_cast<milliseconds>(now.time_since_epoch()) % 1000;
        std::tm tm{};
#ifdef _WIN32
        localtime_s(&tm, &t);
#else
        localtime_r(&t, &tm);
#endif
        std::ostringstream oss;
        oss << std::put_time(&tm, "%H:%M:%S") << "." << std::setfill('0') << std::setw(3) << ms.count();
        return oss.str();
    }

    void logPass(const std::string& msg) {
        if (msg.empty()) logInfo("[PASS] assertEq");
        else logInfo("[PASS] ", msg);
    }

    // -------------------- 树构建/遍历实现 --------------------
    TreeNode* buildFromPreIn(const std::vector<int>& pre, const std::unordered_map<int, int>& pos,
                             int pl, int pr, int il, int ir) {
        if (pl > pr || il > ir) return nullptr;
        const int rootVal = pre[pl];
        const auto it = pos.find(rootVal);
        if (it == pos.end()) {
            throw std::runtime_error("buildBinaryTree: 前序节点值 " + std::to_string(rootVal) + " 不在中序序列中");
        }
        const int rootPos = it->second;
        const int leftLen = rootPos - il;  // 左子树节点数
        TreeNode* root = new TreeNode(rootVal);
        root->left = buildFromPreIn(pre, pos, pl + 1, pl + leftLen, il, rootPos - 1);
        root->right = buildFromPreIn(pre, pos, pl + leftLen + 1, pr, rootPos + 1, ir);
        return root;
    }

    void inorderImpl(TreeNode* node, std::vector<int>& res) const {
        if (!node) return;
        inorderImpl(node->left, res);
        res.push_back(node->val);
        inorderImpl(node->right, res);
    }

    void preorderImpl(TreeNode* node, std::vector<int>& res) const {
        if (!node) return;
        res.push_back(node->val);
        preorderImpl(node->left, res);
        preorderImpl(node->right, res);
    }

    static void treeToStringImpl(TreeNode* node, const std::string& prefix, bool isLeft, std::ostringstream& oss) {
        if (!node) return;
        oss << prefix << (isLeft ? "├─ " : "└─ ") << node->val << "\n";
        const std::string childPrefix = prefix + (isLeft ? "│  " : "   ");
        treeToStringImpl(node->left, childPrefix, true, oss);
        treeToStringImpl(node->right, childPrefix, false, oss);
    }

    // -------------------- 断言实现 --------------------
    template <typename T>
    bool assertEqVec(const std::vector<T>& expected, const std::vector<T>& actual, const std::string& msg) {
        if (expected == actual) {
            ++passed_;
            logPass(msg);
            return true;
        }
        ++failed_;
        std::string info;
        if (expected.size() != actual.size()) {
            info = "size " + std::to_string(expected.size()) + " vs " + std::to_string(actual.size());
            const size_t n = (expected.size() < actual.size()) ? expected.size() : actual.size();
            bool diffFound = false;
            for (size_t i = 0; i < n; ++i) {
                if (!(expected[i] == actual[i])) {
                    info += ", first diff at index " + std::to_string(i);
                    diffFound = true;
                    break;
                }
            }
            if (!diffFound) info += ", extra elements from index " + std::to_string(n);
        } else {
            for (size_t i = 0; i < expected.size(); ++i) {
                if (!(expected[i] == actual[i])) {
                    info = "first diff at index " + std::to_string(i);
                    break;
                }
            }
        }
        if (msg.empty()) logError("[FAIL] expected = ", toStr(expected), ", actual = ", toStr(actual), " | ", info);
        else logError("[FAIL] ", msg, " | expected = ", toStr(expected), ", actual = ", toStr(actual), " | ", info);
        return false;
    }

    // -------------------- 字符串化（用于断言失败信息） --------------------
    static std::string toStr(bool v) { return v ? "true" : "false"; }

    template <typename T>
    static std::string toStr(const T& v) {
        std::ostringstream oss;
        oss << v;
        return oss.str();
    }

    template <typename T>
    static std::string toStr(const std::vector<T>& v) {
        std::ostringstream oss;
        oss << "[";
        for (size_t i = 0; i < v.size(); ++i) {
            if (i) oss << ", ";
            oss << toStr(v[i]);
        }
        oss << "]";
        return oss.str();
    }

    // -------------------- 状态 --------------------
    LogLevel level_ = LogLevel::INFO;
    bool color_ = true;
    int passed_ = 0, failed_ = 0;                       // 断言统计
    int passedTests_ = 0, failedTests_ = 0, totalTests_ = 0;  // 用例统计
};

// ----------------------------------------------------------------------------
// 全局单例：include 后直接使用 test_util.xxx()
//   C++17 及以上：inline 变量，多翻译单元共享同一实例；
//   C++11/14    ：内部链接的 static 变量，每个翻译单元一份（单文件工程无感知差异）。
// ----------------------------------------------------------------------------
#if defined(__cplusplus) && __cplusplus >= 201703L
#define TEST_UTIL_CPP17
#endif
#if defined(_MSVC_LANG) && _MSVC_LANG >= 201703L
#define TEST_UTIL_CPP17
#endif

#ifdef TEST_UTIL_CPP17
inline TestUtil test_util;
#else
static TestUtil test_util;
#endif

#undef TEST_UTIL_CPP17

#endif  // TEST_UTIL_H_
