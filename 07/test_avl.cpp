#include <gtest/gtest.h>

#include <cmath>
#include <stdexcept>
#include <string>

#include "allocator.hpp"
#include "avl.hpp"

TEST(Avl, InsertAndAccess) {
    avl<int, std::string> tree;
    EXPECT_TRUE(tree.empty());

    tree.insert({2, "two"});
    tree[1] = "one";
    EXPECT_FALSE(tree.insert({2, "other"}).second);

    EXPECT_EQ(tree.size(), 2u);
    EXPECT_EQ(tree.at(2), "two");
    EXPECT_TRUE(tree.contains(1));
    EXPECT_TRUE(tree.find(3) == tree.end());
    EXPECT_THROW(tree.at(3), std::out_of_range);
}

TEST(Avl, Balance) {
    avl<int, int> tree;
    for (int i = 0; i < 1000; ++i) {
        tree[i] = i;
    }
    EXPECT_LT(tree.height(), 1.5 * std::log2(1001.0));
}

TEST(Avl, Erase) {
    avl<int, int> tree;
    for (int i = 1; i <= 7; ++i) {
        tree[i] = i;
    }

    EXPECT_EQ(tree.erase(4), 1u);
    EXPECT_EQ(tree.erase(4), 0u);
    EXPECT_FALSE(tree.contains(4));
    EXPECT_EQ(tree.size(), 6u);

    tree.clear();
    EXPECT_TRUE(tree.empty());
    EXPECT_TRUE(tree.begin() == tree.end());
}

TEST(Avl, Iterators) {
    avl<int, int> tree;
    tree[3] = 0;
    tree[1] = 0;
    tree[2] = 0;

    std::string forward;
    for (const auto& [key, value] : tree) {
        forward += std::to_string(key);
    }
    EXPECT_EQ(forward, "123");

    std::string backward;
    for (auto it = tree.rbegin(); it != tree.rend(); ++it) {
        backward += std::to_string(it->first);
    }
    EXPECT_EQ(backward, "321");

    auto it = tree.end();
    --it;
    EXPECT_EQ(it->first, 3);
}

TEST(Avl, CopyAndMove) {
    avl<int, int> a;
    a[1] = 10;

    avl<int, int> b = a;
    b[1] = 20;
    EXPECT_EQ(a.at(1), 10);

    avl<int, int> c = std::move(b);
    EXPECT_EQ(c.at(1), 20);
    EXPECT_TRUE(b.empty());
}

TEST(Avl, MyAllocator) {
    avl<int, int, std::less<int>, MyAllocator<std::pair<const int, int>>> tree;
    tree[1] = 1;
    tree[2] = 2;
    tree.erase(1);
    EXPECT_EQ(tree.size(), 1u);
    EXPECT_EQ(tree.at(2), 2);
}
