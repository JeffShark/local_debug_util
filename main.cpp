// ============================================================================
// main.cpp — test_util.h 使用示例（覆盖全部能力）
//
// 编译（任选其一）：
//   g++    -std=c++17 -Wall -Wextra -Iinclude main.cpp -o demo
//   clang++ -std=c++17 -Wall -Wextra -Iinclude main.cpp -o demo
//   cl /nologo /std:c++17 /EHsc /W4 /Iinclude main.cpp /Fe:demo.exe
// 运行：./demo （Windows 下 .\demo.exe）
//
// 说明：main 末尾包含两个"故意失败"的用例用于演示 diff 输出，
//       因此正常退出码为 1（test_util.allPassed() 为 false）。
// ============================================================================
#include "test_util.h"

#include <climits>
#include <stdexcept>
#include <vector>

using namespace std;

// 模拟一道 LeetCode 题的解（示例题：合并两个有序链表）
class Solution {
public:
    ListNode* mergeTwoLists(ListNode* l1, ListNode* l2) {
        ListNode dummy(0);
        ListNode* tail = &dummy;
        while (l1 && l2) {
            if (l1->val <= l2->val) {
                tail->next = l1;
                l1 = l1->next;
            } else {
                tail->next = l2;
                l2 = l2->next;
            }
            tail = tail->next;
        }
        tail->next = l1 ? l1 : l2;
        return dummy.next;
    }
};

int main() {
    // ---------- 1. 格式化日志 ----------
    test_util.logInfo("===== test_util demo 开始 =====");
    test_util.logInfo("变参流式拼接：1 + 1 = ", 1 + 1, "，2 * 3 = ", 2 * 3);
    test_util.logWarn("这是一条警告（黄色）");
    test_util.logError("这是一条错误（红色）");
    test_util.logDebug("DEBUG 级别默认被过滤，下面打开 DEBUG 级别");
    test_util.setLogLevel(LogLevel::DEBUG);
    test_util.logDebug("现在 DEBUG 也能看到了");

    // ---------- 2. 链表：构造 / 打印 / 断言 ----------
    ListNode* head = test_util.buildList({1, 2, 3, 4, 5});
    test_util.printList(head);
    test_util.assertEq(5, test_util.listSize(head), "链表长度");
    test_util.check(test_util.listSize(head) == 5, "check 用法：条件成立");
    test_util.assertEq(vector<int>({1, 2, 3, 4, 5}), test_util.listToVector(head), "链表转数组");

    // 从 vector 变量构造
    vector<int> arr = {9, 8, 7};
    ListNode* head2 = test_util.buildList(arr);
    test_util.printList(head2);
    test_util.freeList(head2);

    // 构造环 + 判环 + 环上安全打印/释放
    test_util.makeCycle(head, 1);
    test_util.assertEq(true, test_util.hasCycle(head), "构造环后应检测到环");
    test_util.assertEq(false, test_util.hasCycle(nullptr), "空链表无环");
    test_util.printList(head);
    test_util.freeList(head);  // 环上释放也安全

    // ---------- 3. 二叉树：层序构建 + 树形打印 ----------
    TreeNode* tree = test_util.buildLevelOrderTree({3, 9, 20, INT_MIN, INT_MIN, 15, 7});
    test_util.printTree(tree);
    test_util.assertEq(vector<int>({3, 9, 20, INT_MIN, INT_MIN, 15, 7}),
                       test_util.treeToLevelOrderVector(tree), "层序回读");
    test_util.assertEq(3, test_util.treeHeight(tree), "树高");

    // 退化成链状的树
    TreeNode* chain = test_util.buildLevelOrderTree({1, INT_MIN, 2, INT_MIN, 3});
    test_util.printTree(chain);
    test_util.freeTree(chain);
    test_util.freeTree(tree);

    // ---------- 4. 二叉树：前序 + 中序 唯一构建 ----------
    /* 前序 [3,9,20,15,7] 与中序 [9,3,15,20,7] 唯一确定：
            3
           / \
          9   20
             /  \
            15   7
    */
    TreeNode* tree2 = test_util.buildBinaryTree({3, 9, 20, 15, 7}, {9, 3, 15, 20, 7});
    test_util.printTree(tree2);
    test_util.assertEq(vector<int>({9, 3, 15, 20, 7}), test_util.inorderVector(tree2), "中序回读一致");
    test_util.assertEq(vector<int>({3, 9, 20, 15, 7}), test_util.preorderVector(tree2), "前序回读一致");
    test_util.freeTree(tree2);

    // 输入不合法（长度不一致）会给出警告并返回 nullptr
    TreeNode* bad = test_util.buildBinaryTree({1, 2}, {1});
    test_util.assertEq(static_cast<TreeNode*>(nullptr), bad, "非法输入返回 nullptr");
    test_util.freeTree(bad);

    // ---------- 5. 测试运行器 ----------
    test_util.runTest("合并两个有序链表", [] {
        ListNode* a = test_util.buildList({1, 2, 4});
        ListNode* b = test_util.buildList({1, 3, 4});
        ListNode* merged = Solution().mergeTwoLists(a, b);
        test_util.assertEq(vector<int>({1, 1, 2, 3, 4, 4}), test_util.listToVector(merged), "合并结果");
        test_util.freeList(merged);  // merged 已包含 a、b 的所有节点
    });

    test_util.runTest("故意失败的用例（演示 vector diff 输出）", [] {
        test_util.assertEq(vector<int>({1, 2, 3}), vector<int>({1, 2, 4}), "数组不一致");
    });

    test_util.runTest("题解抛异常会被捕获", [] {
        throw runtime_error("模拟题解抛异常");
    });

    test_util.runTest("字符串字面量断言", [] {
        test_util.assertEq("abc", "abc", "字符串相等");
    });

    // ---------- 6. 汇总 ----------
    test_util.summary();

    return test_util.allPassed() ? 0 : 1;
}
