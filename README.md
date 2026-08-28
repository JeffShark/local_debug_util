# test_util — 本地刷题调试辅助工具库

> 单头文件 · C++11 及以上（推荐 C++17）· 仅依赖标准库 · 引入即用
>
> 一个用于 LeetCode 本地刷题调试的 C++ 工具库：include 一个头文件，即可通过全局单例 `test_util`
> 完成**格式化日志输出、链表/二叉树快速构造、可读化打印、断言与用例运行**。本项目由人与 AI
> Agent 协作开发，是"AI 生成 → 人工 review → 单测回归 → 反馈迭代"协作流程的实践产物。

---

## 目录

- [特性一览](#特性一览)
- [快速开始](#快速开始)
- [全局单例 test_util](#全局单例-test_util)
- [API 详解](#api-详解)
  - [1. 格式化日志](#1-格式化日志)
  - [2. 链表](#2-链表)
  - [3. 二叉树](#3-二叉树)
  - [4. 断言与测试](#4-断言与测试)
- [完整示例输出](#完整示例输出)
- [目录结构](#目录结构)
- [常见问题 FAQ](#常见问题-faq)

---

## 特性一览

| 模块 | 能力 |
| --- | --- |
| 格式化日志 | `logDebug / logInfo / logWarn / logError`，变参流式拼接、毫秒时间戳、ANSI 颜色、级别过滤 |
| 链表 | 数组/初始化列表 → 链表；链表 → 数组/字符串；箭头链式打印；快慢指针判环；构造环；长度；安全释放 |
| 二叉树 | **前序 + 中序唯一构建**（LeetCode 105）；层序构建（null 占位）；层序回读；树形打印；树高；前序/中序遍历；安全释放 |
| 断言与测试 | `check` / `assertEq`（含 `vector` 重载，失败时提示**首个差异下标**）、`runTest`（异常捕获）、`summary` 统计、`allPassed` 退出码 |

---

## 快速开始

### 1. 引入

把 `include/test_util.h` 拷到你的项目里，`include` 即可，无需链接任何库：

```cpp
#include "test_util.h"
```

### 2. 编译运行

```bash
# g++ / clang++（Linux / macOS / MinGW；最低 C++11，-std=c++11 亦可）
g++ -std=c++17 -Wall -Wextra -Iinclude main.cpp -o demo

# MSVC（Windows，注意 /utf-8 必须加，防止中文乱码，见 FAQ）
cl /nologo /std:c++17 /EHsc /utf-8 /Iinclude main.cpp /Fe:demo.exe

# 或用仓库自带的构建文件
make run                 # 等价于 make && ./demo
cmake -B build && cmake --build build && ./build/demo
```

### 3. 最小示例

```cpp
#include "test_util.h"

int main() {
    // 日志
    test_util.logInfo("开始调试");

    // 链表：{1,2,3} → 1 -> 2 -> 3
    ListNode* head = test_util.buildList({1, 2, 3});
    test_util.printList(head);

    // 二叉树：前序 + 中序 唯一构建
    TreeNode* root = test_util.buildBinaryTree({3, 9, 20, 15, 7}, {9, 3, 15, 20, 7});
    test_util.printTree(root);

    // 断言
    test_util.assertEq(vector<int>{3, 9, 20, 15, 7}, test_util.preorderVector(root), "前序回读");
    test_util.summary();
    return test_util.allPassed() ? 0 : 1;
}
```

完整可运行的示例见仓库根目录 [main.cpp](main.cpp)（覆盖全部能力，含一个"故意失败"用例演示 diff 输出）。

---

## 全局单例 test_util

本库定义了一个全局单例对象 `test_util`（`inline` 变量，C++17），所有能力都通过它调用：

```cpp
test_util.logInfo(...);                                // 日志
ListNode* h = test_util.buildList({1, 2, 3});          // 链表
TreeNode* t = test_util.buildBinaryTree(pre, in);      // 二叉树
test_util.assertEq(expected, actual, "说明");           // 断言
```

同时本库按 LeetCode 风格定义了 `ListNode` / `TreeNode` 两个结构体（含默认构造），你从 LeetCode
粘贴题解代码时无需再手动定义它们。若你已有自己的定义，可在 include 前定义宏
`TEST_UTIL_NO_DEFAULT_TYPES` 跳过内置定义（字段名须一致：`val / next / left / right`）：

```cpp
#define TEST_UTIL_NO_DEFAULT_TYPES
#include "test_util.h"
```

---

## API 详解

### 1. 格式化日志

| 方法 | 说明 |
| --- | --- |
| `logDebug(...)` / `logInfo(...)` / `logWarn(...)` / `logError(...)` | 四种级别日志，任意可 `<<` 打印的参数**流式拼接**，输出形如 `[14:06:09.678] [INFO] 内容`，INFO 白 / DEBUG 青 / WARN 黄 / ERROR 红 |
| `setLogLevel(LogLevel)` | 设置最低输出级别（`LogLevel::DEBUG/INFO/WARN/ERROR`），低于该级别的日志被过滤，默认 `INFO` |
| `setColorEnabled(bool)` | 开关 ANSI 颜色，默认开 |

```cpp
test_util.logInfo("1 + 1 = ", 1 + 1, "，2 * 3 = ", 2 * 3);   // 流式拼接
test_util.logWarn("注意：这是一条警告");
test_util.logError("这是一条错误");
test_util.logDebug("默认被过滤");
test_util.setLogLevel(LogLevel::DEBUG);                     // 打开后 DEBUG 可见
```

### 2. 链表

| 方法 | 说明 |
| --- | --- |
| `ListNode* buildList(const vector<int>&)` | 数组 → 链表，返回头节点 |
| `ListNode* buildList(initializer_list<int>)` | `buildList({1, 2, 3})` 便捷写法 |
| `vector<int> listToVector(ListNode*)` | 链表 → 数组（**遇环自动截断**，不会死循环） |
| `string listToString(ListNode*)` | 链表 → `"1 -> 2 -> 3"`；含环时追加 `" [cycle back to x]"` |
| `void printList(ListNode*)` | 打印链表（走日志通道，带时间戳） |
| `bool hasCycle(ListNode*)` | 快慢指针判环，O(n) 时间 / O(1) 空间 |
| `void makeCycle(ListNode*, int pos)` | 把末尾节点的 `next` 接到下标 `pos` 处节点，构造环（须在无环链表上调用） |
| `int listSize(ListNode*)` | 链表长度（遇环自动截断） |
| `void freeList(ListNode*)` | 释放整条链表（**含环安全**） |

```cpp
ListNode* head = test_util.buildList({1, 2, 3, 4, 5});   // 或 buildList(vector<int>{...})
test_util.printList(head);                               // [LIST] 1 -> 2 -> 3 -> 4 -> 5
test_util.assertEq(5, test_util.listSize(head));

test_util.makeCycle(head, 1);                            // 末尾接到下标 1 处，成环
test_util.assertEq(true, test_util.hasCycle(head), "应检测到环");
test_util.printList(head);                               // [LIST] 1 -> 2 -> 3 -> 4 -> 5 [cycle back to 2]
test_util.freeList(head);                                // 环上释放也安全
```

### 3. 二叉树

| 方法 | 说明 |
| --- | --- |
| `TreeNode* buildBinaryTree(preorder, inorder)` | **前序 + 中序唯一构建**（LeetCode 105）。哈希表定位中序根位置，递归划分左右区间，O(n) 时间 / O(n) 空间；**前提：节点值互不重复**。非法输入给出 WARN 并返回 `nullptr` |
| `TreeNode* buildLevelOrderTree(arr, nullSentinel = INT_MIN)` | 层序构建（LeetCode 风格），`INT_MIN` 表示 null。队列逐层消费数组：null 只占位、不入队 |
| `vector<int> treeToLevelOrderVector(root, nullSentinel = INT_MIN)` | 树 → 层序数组（与 LeetCode 输出一致，保留 null 占位，仅去掉末尾 null） |
| `string treeToString(TreeNode*)` | 树 → 可读树形字符串（`├─ / └─` 缩进风格） |
| `void printTree(TreeNode*)` | 树形打印（多行，直接输出到 stdout） |
| `int treeHeight(TreeNode*)` | 树高（空树为 0） |
| `vector<int> inorderVector(TreeNode*)` | 中序遍历结果（常用于验证 buildBinaryTree） |
| `vector<int> preorderVector(TreeNode*)` | 前序遍历结果 |
| `void freeTree(TreeNode*)` | 后序遍历释放整棵树 |

```cpp
// 层序构建：      3                 前序+中序构建同构的一棵树：
//               /   \                   preorder [3,9,20,15,7]
//              9    20                  inorder  [9,3,15,20,7]
//                  /  \
//                15    7
TreeNode* t1 = test_util.buildLevelOrderTree({3, 9, 20, INT_MIN, INT_MIN, 15, 7});
TreeNode* t2 = test_util.buildBinaryTree({3, 9, 20, 15, 7}, {9, 3, 15, 20, 7});

test_util.printTree(t2);                 // 输出见下
test_util.assertEq(vector<int>{9, 3, 15, 20, 7}, test_util.inorderVector(t2), "中序回读一致");
test_util.assertEq(3, test_util.treeHeight(t2));
test_util.freeTree(t1);
test_util.freeTree(t2);
```

`printTree` 输出效果：

```
3
├─ 9
└─ 20
   ├─ 15
   └─ 7
```

### 4. 断言与测试

| 方法 | 说明 |
| --- | --- |
| `bool check(bool cond, msg = "")` | 条件断言，失败时输出 `[FAIL]` 并计入统计 |
| `bool assertEq(expected, actual, msg = "")` | 值断言：`int / double / bool / std::string` 及任何可 `==` 且可 `<<` 的类型；字符串字面量按字符串比较（`assertEq("abc", "abd")`） |
| `bool assertEq(vec, vec, msg = "")` | `vector<int>` / `vector<string>` / `vector<vector<int>>` 重载，失败时额外提示**首个差异下标** |
| `void runTest(name, lambda)` | 运行一组用例：捕获异常；用例内若存在失败断言，该用例整体判 FAIL |
| `void summary()` | 输出用例与断言两级统计 |
| `bool allPassed()` | 是否全部通过，可用于退出码：`return test_util.allPassed() ? 0 : 1;` |
| `void reset()` | 清空统计 |

```cpp
test_util.runTest("合并两个有序链表", [] {
    ListNode* a = test_util.buildList({1, 2, 4});
    ListNode* b = test_util.buildList({1, 3, 4});
    ListNode* merged = Solution().mergeTwoLists(a, b);          // 你的题解
    test_util.assertEq(vector<int>{1, 1, 2, 3, 4, 4},
                       test_util.listToVector(merged), "合并结果");
    test_util.freeList(merged);
});

test_util.runTest("题解抛异常会被捕获", [] {
    throw runtime_error("模拟题解抛异常");                        // 不会中断整个程序
});

test_util.summary();
// 输出：
//   tests   : 1 passed / 1 failed / 2 total
//   asserts : 1 passed / 1 failed
```

`vector` 断言失败时的 diff 输出示例：

```
[FAIL] 数组不一致 | expected = [1, 2, 3], actual = [1, 2, 4] | first diff at index 2
```

---

## 完整示例输出

`main.cpp`（仓库根目录）的运行结果（颜色与时间戳从略）：

```
[INFO] ===== test_util demo 开始 =====
[INFO] 变参流式拼接：1 + 1 = 2，2 * 3 = 6
[WARN] 这是一条警告（黄色）
[ERROR] 这是一条错误（红色）
[DEBUG] 现在 DEBUG 也能看到了
[INFO] [LIST] 1 -> 2 -> 3 -> 4 -> 5
[PASS] 链表长度
[PASS] check 用法：条件成立
[PASS] 链表转数组
[INFO] [LIST] 9 -> 8 -> 7
[PASS] 构造环后应检测到环
[PASS] 空链表无环
[INFO] [LIST] 1 -> 2 -> 3 -> 4 -> 5 [cycle back to 2]
3
├─ 9
└─ 20
   ├─ 15
   └─ 7

[PASS] 层序回读
[PASS] 树高
1
└─ 2
   └─ 3

3
├─ 9
└─ 20
   ├─ 15
   └─ 7

[PASS] 中序回读一致
[PASS] 前序回读一致
[WARN] buildBinaryTree: 输入为空或前序/中序长度不一致，返回 nullptr
[PASS] 非法输入返回 nullptr
[PASS] 合并结果
[TEST PASS] 合并两个有序链表
[FAIL] 数组不一致 | expected = [1, 2, 3], actual = [1, 2, 4] | first diff at index 2
[TEST FAIL] 故意失败的用例（演示 vector diff 输出） (包含失败的断言)
[TEST FAIL] 题解抛异常会被捕获 threw: 模拟题解抛异常
[PASS] 字符串相等
[TEST PASS] 字符串字面量断言
=================== Test Summary ===================
  tests   : 2 passed / 2 failed / 4 total
  asserts : 12 passed / 1 failed
====================================================
```

> 说明：示例包含两个故意失败的用例（演示 diff 与异常捕获），因此正常退出码为 1（`allPassed() == false`）。

---

## 目录结构

```
test_util_project/
├── include/
│   └── test_util.h      # 单头文件库（全部实现，C++11 及以上）
├── main.cpp             # 使用示例（覆盖全部能力）
├── README.md            # 本文档
├── Makefile             # make 构建（g++/clang++）
└── CMakeLists.txt       # CMake 构建（MSVC 自动加 /utf-8）
```

---

## 常见问题 FAQ

**Q1：为什么用 MSVC 编译时中文输出是乱码？**
MSVC 默认把字符串字面量转码为系统 ANSI 代码页（中文系统为 GBK），而本库会把控制台输出代码页切到
UTF-8，两者不一致就会乱码。**MSVC 编译必须加 `/utf-8`**（CMakeLists 已自动处理）。g++ / clang++
默认即 UTF-8，无需额外参数。

**Q2：`buildBinaryTree` 要求节点值互不重复吗？**
是的。前序 + 中序**唯一**确定一棵二叉树的前提是节点值互不重复（LeetCode 105 同款前提）。序列含重复值
时库会输出 WARN，但结果不再保证唯一。这是题意本身的性质，不是实现缺陷。

**Q3：`buildLevelOrderTree` 里 null 怎么表示？**
层序数组中的 null 用 `INT_MIN`（-2147483648）占位，例如 `{3,9,20,INT_MIN,INT_MIN,15,7}`。可传第二个
参数自定义哨兵值。如果你的用例本身会出现 `INT_MIN`，请换成其它哨兵。

**Q4：链表/树的内存谁来释放？**
库负责构造，不负责释放（与 LeetCode 一致）。请用 `freeList` / `freeTree` 释放，两者分别对**带环链表**
和任意二叉树安全。也可以不释放——本地调试程序退出后系统会回收。

**Q5：`makeCycle` 会不会死循环？**
只在**无环链表**上调用，且 `pos` 需在 `[0, len-1]` 内。`listToVector / listSize / printList / freeList`
对带环链表都是安全的（内部有指针判重保护）。

**Q6：`assertEq` 支持哪些类型？**
任意可 `==` 且可 `<<` 打印的类型（int / double / bool / string / 结构体等），以及
`vector<int>`、`vector<string>`、`vector<vector<int>>` 专用重载（失败时提示首个差异下标）。
比较浮点数时注意精度问题，请自行做容差比较。

**Q7：`runTest` 里断言失败了为什么用例也算 FAIL？**
`runTest` 会统计用例执行期间的断言失败数：只要有失败断言（或抛异常），该用例整体判 FAIL；这样
`summary` 的"用例数"和"断言数"两级统计都真实反映结果。

**Q8：我已有自己的 `ListNode` / `TreeNode` 定义，会冲突吗？**
在 include 前定义 `TEST_UTIL_NO_DEFAULT_TYPES` 即可跳过库内置定义，要求你自己的结构体字段名为
`val / next / left / right`。

**Q9：为什么在 Windows 上运行时会自动切换控制台代码页？**
库初始化时会调用 `SetConsoleOutputCP(CP_UTF8)`，配合 `/utf-8` 编译，保证中文日志在
cmd / Windows Terminal / VSCode 终端下均正常显示；重定向到文件时输出为 UTF-8 文本，不受影响。

**Q10：支持 C++11 / C++14 吗？**
支持。库本身只用到 C++11 特性（变参模板、SFINAE、`initializer_list` 等），仅有的两处 C++17
语法已做兼容处理：① 变参日志的折叠表达式改写为 C++11 的 initializer-list 展开；② 全局单例在
C++17+ 使用 `inline` 变量共享实例，C++11/14 自动退化为内部链接的 `static` 变量（单文件工程无感知
差异；多文件工程中各翻译单元各持一份实例，统计计数不跨文件共享）。`main.cpp` 示例同样兼容 C++11。
已用 MSVC 在 `/std:c++11`、`/std:c++14`、`/std:c++17` 三种标准下编译运行验证，输出完全一致。

**Q11：在 VS 中编译报 C2589 / C2059 语法错误（`test_util.h` 的 `treeHeight` / `assertEqVec` 附近）？**
这是 `windows.h`（或其它头文件）先于 `test_util.h` 被包含、且未定义 `NOMINMAX` 导致的：`min` / `max`
宏会把 `std::min` / `std::max` 展开成非法语法。本库已改为不依赖 `std::min` / `std::max` 的三元表达式
（对宏污染免疫），请用新版头文件覆盖你工程里的旧副本；或在你的工程中先 `#define NOMINMAX` 再包含
`windows.h`（或在 项目属性 → C/C++ → 预处理器 → 预处理器定义 中加入 `NOMINMAX`）。

---

## 关于本项目

本项目由人与 AI Agent 协作完成，实践了"AI 生成 → 人工 review → 单测回归 → 反馈迭代"的协作闭环：

- **人**负责：需求定义、API 设计、关键算法决策（如层序建树的 null 处理、判环与打印的安全边界）、代码 review 与验收；
- **AI** 负责：代码草稿生成、文档初稿与用例组织；
- **测试**负责把关：`main.cpp` 即一个覆盖全部能力的可运行验收用例集，任何改动跑一遍即可回归。
