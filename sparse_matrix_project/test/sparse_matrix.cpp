#include <catch2/catch.hpp>
#include "sparse_matrix/sparse_matrix.hpp"
#include <algorithm>
#include <iostream> // For std::cout and std::endl
#include <list>
#include <string>
#include <vector>
#include <sstream>

TEST_CASE("Constructor: normal size starts as zeros", "[constructor]")
{
    const SparseMatrix<int> m(3, 4);
    for (std::size_t i = 0; i < 3; ++i)
        for (std::size_t j = 0; j < 4; ++j)
            CHECK(m(i, j) == 0);
}

TEST_CASE("Constructor: empty matrix has no elements", "[constructor]")
{
    const SparseMatrix<int> m(0, 0);
    CHECK_FALSE(m.begin() != m.end());
    CHECK_THROWS_AS(m(0, 0), std::out_of_range);
}

// ---------- operator() const ----------
TEST_CASE("operator() const: returns stored value", "[access][const]")
{
    SparseMatrix<int> m(2, 2);
    m(1, 0) = 7;
    const SparseMatrix<int>& c = m;
    CHECK(c(1, 0) == 7);
}

TEST_CASE("operator() const: missing element is zero, out of range throws", "[access][const]")
{
    const SparseMatrix<double> m(2, 2);
    CHECK(m(0, 1) == 0.0);
    CHECK_THROWS_AS(m(2, 0), std::out_of_range);
    CHECK_THROWS_AS(m(0, 2), std::out_of_range);
}

// ---------- operator() non-const ----------
TEST_CASE("operator() mutable: write and read back", "[access][mutable]")
{
    SparseMatrix<int> m(3, 3);
    m(2, 1) = 42;
    CHECK(m(2, 1) == 42);
    m(2, 1) += 8;
    CHECK(m(2, 1) == 50);
}

TEST_CASE("operator() mutable: reference stays valid when matrix grows", "[access][mutable]")
{
    SparseMatrix<int> m(50, 50);
    int& ref = m(0, 0);
    ref = 5;
    for (std::size_t i = 1; i < 50; ++i)
        m(i, i) = 1;
    CHECK(ref == 5);
    CHECK_THROWS_AS(m(50, 0), std::out_of_range);
}

// ---------- operator* ----------
TEST_CASE("operator*: 2x2 times 2x2", "[multiply]")
{
    SparseMatrix<int> a(2, 2), b(2, 2);
    a(0, 0) = 1; a(0, 1) = 2; a(1, 1) = 3;
    b(0, 0) = 4; b(0, 1) = 5; b(1, 0) = 6; b(1, 1) = 7;

    auto c = a * b;
    CHECK(c(0, 0) == 16);
    CHECK(c(0, 1) == 19);
    CHECK(c(1, 0) == 18);
    CHECK(c(1, 1) == 21);
}

TEST_CASE("operator*: non-square shapes", "[multiply]")
{
    SparseMatrix<int> a(2, 3), b(3, 1);
    a(0, 0) = 1; a(0, 2) = 2; a(1, 1) = 3;
    b(0, 0) = 4; b(1, 0) = 5; b(2, 0) = 6;

    auto c = a * b;                       // 2x1
    CHECK(c(0, 0) == 16);                 // 1*4 + 2*6
    CHECK(c(1, 0) == 15);                 // 3*5
    CHECK_THROWS_AS(c(0, 1), std::out_of_range);
}

TEST_CASE("operator*: incompatible shapes throw", "[multiply]")
{
    SparseMatrix<int> a(2, 3), b(2, 3);
    CHECK_THROWS_AS(a * b, std::invalid_argument);
}

TEST_CASE("operator*: zero matrix gives zero", "[multiply]")
{
    SparseMatrix<int> a(2, 2), b(2, 2);
    b(0, 0) = 5; b(1, 1) = 9;
    const auto c = a * b;
    for (std::size_t i = 0; i < 2; ++i)
        for (std::size_t j = 0; j < 2; ++j)
            CHECK(c(i, j) == 0);
}

// ---------- begin() / end() ----------
TEST_CASE("Iterator: visits all elements in row-major order", "[iterator]")
{
    SparseMatrix<int> m(2, 3);
    m(0, 1) = 5;
    m(1, 2) = 9;

    const SparseMatrix<int>& c = m;
    std::vector<int> seen;
    for (const auto& x : c) seen.push_back(x);

    CHECK(seen == std::vector<int>{0, 5, 0, 0, 0, 9});
}

TEST_CASE("Iterator: empty matrix begin equals end", "[iterator]")
{
    SparseMatrix<int> m(0, 5);
    const SparseMatrix<int>& c = m;
    CHECK_FALSE(m.begin() != m.end());
    CHECK_FALSE(c.begin() != c.end());
}

TEST_CASE("Iterator: mutable iterator can modify", "[iterator]")
{
    SparseMatrix<int> m(2, 2);
    for (auto& x : m) x = 3;
    CHECK(m(0, 0) == 3);
    CHECK(m(1, 1) == 3);
}

TEST_CASE("Iterator: const iterator over const matrix", "[iterator]")
{
    const SparseMatrix<int> m(3, 3);
    int count = 0;
    for (const auto& x : m) { CHECK(x == 0); ++count; }
    CHECK(count == 9);
}