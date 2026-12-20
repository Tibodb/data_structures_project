#include <catch2/catch.hpp>
#include "sparse_matrix/sparse_matrix.hpp"
#include <iostream>
#include <list>
#include <string>
#include <vector>
#include <sstream>
//region standard constructor tests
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
//endregion
//region ---------- operator() const ----------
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
//endregion
//region ---------- operator() non-const ----------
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
//endregion
//region ---------- operator* ----------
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
//endregion
//region ---------- begin() / end() ----------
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
//endregion
//region ---------- getters ----------
TEST_CASE("Getters: rows() and columns() return the constructed size", "[getters]")
{
    const SparseMatrix<int> m(3, 7);
    CHECK(m.rows() == 3);
    CHECK(m.columns() == 7);
}

TEST_CASE("Getters: zero-sized matrix", "[getters]")
{
    const SparseMatrix<int> m(0, 0);
    CHECK(m.rows() == 0);
    CHECK(m.columns() == 0);
}

TEST_CASE("operator*: result has rows of left and columns of right", "[multiply][getters]")
{
    SparseMatrix<int> a(2, 3), b(3, 4);
    const auto c = a * b;
    CHECK(c.rows() == 2);
    CHECK(c.columns() == 4);
}
//endregion
//region ---------- operator() extra ----------
TEST_CASE("operator(): overwriting a value", "[access]")
{
    SparseMatrix<int> m(2, 2);
    m(0, 0) = 1;
    m(0, 0) = 2;
    CHECK(m(0, 0) == 2);
}

TEST_CASE("operator(): writing one element does not change others", "[access]")
{
    SparseMatrix<int> m(3, 3);
    m(1, 1) = 9;
    CHECK(m(0, 0) == 0);
    CHECK(m(1, 0) == 0);
    CHECK(m(1, 2) == 0);
    CHECK(m(2, 2) == 0);
}

TEST_CASE("operator(): negative values and last valid index", "[access]")
{
    SparseMatrix<int> m(4, 5);
    m(3, 4) = -8;
    CHECK(m(3, 4) == -8);
    CHECK_THROWS_AS(m(4, 4), std::out_of_range);
    CHECK_THROWS_AS(m(3, 5), std::out_of_range);
}

TEST_CASE("operator(): works with other element types", "[access]")
{
    SparseMatrix<double> m(2, 2);
    m(0, 1) = 2.5;
    CHECK(m(0, 1) == 2.5);
    CHECK(m(1, 0) == 0.0);
}

TEST_CASE("Copy: a copied matrix is independent", "[copy]")
{
    SparseMatrix<int> a(2, 2);
    a(0, 0) = 5;
    SparseMatrix<int> b = a;
    b(0, 0) = 99;
    CHECK(a(0, 0) == 5);
    CHECK(b(0, 0) == 99);
}
//endregion
//region ---------- operator* extra ----------
TEST_CASE("operator*: identity matrix keeps the other matrix", "[multiply]")
{
    SparseMatrix<int> id(3, 3), m(3, 3);
    for (std::size_t i = 0; i < 3; ++i) id(i, i) = 1;
    m(0, 2) = 4; m(1, 0) = -2; m(2, 1) = 7;

    const auto left  = id * m;
    const auto right = m * id;
    for (std::size_t i = 0; i < 3; ++i)
        for (std::size_t j = 0; j < 3; ++j)
        {
            CHECK(left(i, j) == m(i, j));
            CHECK(right(i, j) == m(i, j));
        }
}

TEST_CASE("operator*: does not modify its operands", "[multiply]")
{
    SparseMatrix<int> a(2, 2), b(2, 2);
    a(0, 0) = 1; a(1, 1) = 2;
    b(0, 1) = 3; b(1, 0) = 4;
    const auto c = a * b;
    (void)c;
    CHECK(a(0, 0) == 1);
    CHECK(a(1, 1) == 2);
    CHECK(a(0, 1) == 0);
    CHECK(b(0, 1) == 3);
    CHECK(b(1, 0) == 4);
}

TEST_CASE("operator*: row vector times column vector gives 1x1", "[multiply]")
{
    SparseMatrix<int> row(1, 3), col(3, 1);
    row(0, 0) = 1; row(0, 1) = 2; row(0, 2) = 3;
    col(0, 0) = 4; col(1, 0) = 5; col(2, 0) = 6;
    const auto c = row * col;
    CHECK(c(0, 0) == 32);   // 4 + 10 + 18
}

TEST_CASE("operator*: column vector times row vector gives full matrix", "[multiply]")
{
    SparseMatrix<int> col(2, 1), row(1, 2);
    col(0, 0) = 2; col(1, 0) = 3;
    row(0, 0) = 4; row(0, 1) = 5;
    const auto c = col * row;
    CHECK(c(0, 0) == 8);
    CHECK(c(0, 1) == 10);
    CHECK(c(1, 0) == 12);
    CHECK(c(1, 1) == 15);
}

TEST_CASE("operator*: doubles", "[multiply]")
{
    SparseMatrix<double> a(2, 2), b(2, 2);
    a(0, 0) = 0.5; a(1, 1) = 2.0;
    b(0, 0) = 4.0; b(1, 1) = 0.25;
    const auto c = a * b;
    CHECK(c(0, 0) == 2.0);
    CHECK(c(1, 1) == 0.5);
    CHECK(c(0, 1) == 0.0);
}

TEST_CASE("operator*: cancelling terms give zero", "[multiply]")
{
    SparseMatrix<int> a(1, 2), b(2, 1);
    a(0, 0) = 1; a(0, 1) = 1;
    b(0, 0) = 3; b(1, 0) = -3;
    const auto c = a * b;
    CHECK(c(0, 0) == 0);
}

TEST_CASE("operator*: incompatible because rows/columns swapped", "[multiply]")
{
    SparseMatrix<int> a(2, 3), b(2, 3);
    CHECK_THROWS_AS(a * b, std::invalid_argument);
    SparseMatrix<int> c(3, 2);
    CHECK_NOTHROW(a * c);
}

TEST_CASE("operator*: huge but sparse matrices stay fast", "[multiply][complexity]")
{
    const std::size_t n = 100000;
    SparseMatrix<int> a(n, n), b(n, n);
    a(0, 5) = 2;
    a(n - 1, n - 1) = 3;
    b(5, 7) = 4;
    b(n - 1, 0) = 5;

    const auto c = a * b;
    CHECK(c(0, 7) == 8);
    CHECK(c(n - 1, 0) == 15);
    CHECK(c(1, 1) == 0);
}
TEST_CASE("operator*: cancelling terms leave no stored zeros", "[multiply]")
{
    SparseMatrix<int> a(1, 2), b(2, 1);
    a(0, 0) = 1; a(0, 1) = 1;
    b(0, 0) = 3; b(1, 0) = -3;

    const auto c = a * b;
    CHECK(c(0, 0) == 0);
    for (const auto& [row_idx, row] : c.data())
    {
        CHECK(!row.empty());
        for (const auto& [col_idx, val] : row)
            CHECK(val != 0);
    }
}
//endregion
//region ---------- iterator extra ----------
TEST_CASE("Iterator: number of visited elements is rows * columns", "[iterator]")
{
    const SparseMatrix<int> m(4, 6);
    int count = 0;
    for (const auto& x : m) { (void)x; ++count; }
    CHECK(count == 24);
}

TEST_CASE("Iterator: single element matrix", "[iterator]")
{
    SparseMatrix<int> m(1, 1);
    m(0, 0) = 42;
    const SparseMatrix<int>& c = m;
    std::vector<int> seen;
    for (const auto& x : c) seen.push_back(x);
    CHECK(seen == std::vector<int>{42});
}

TEST_CASE("Iterator: single row and single column", "[iterator]")
{
    SparseMatrix<int> row(1, 3), col(3, 1);
    row(0, 2) = 1;
    col(2, 0) = 2;

    const SparseMatrix<int>& r = row;
    const SparseMatrix<int>& c = col;
    std::vector<int> a, b;
    for (const auto& x : r) a.push_back(x);
    for (const auto& x : c) b.push_back(x);
    CHECK(a == std::vector<int>{0, 0, 1});
    CHECK(b == std::vector<int>{0, 0, 2});
}

TEST_CASE("Iterator: begin differs from end on non-empty matrix", "[iterator]")
{
    SparseMatrix<int> m(2, 2);
    const SparseMatrix<int>& c = m;
    CHECK(m.begin() != m.end());
    CHECK(c.begin() != c.end());
}

TEST_CASE("Iterator: increment moves one element", "[iterator]")
{
    SparseMatrix<int> m(1, 3);
    m(0, 0) = 1; m(0, 1) = 2; m(0, 2) = 3;
    auto it = m.begin();
    CHECK(*it == 1);
    ++it;
    CHECK(*it == 2);
    ++it;
    CHECK(*it == 3);
    ++it;
    CHECK_FALSE(it != m.end());
}

TEST_CASE("Iterator: writes through iterator are visible via operator()", "[iterator]")
{
    SparseMatrix<int> m(2, 3);
    int v = 0;
    for (auto& x : m) x = v++;
    CHECK(m(0, 0) == 0);
    CHECK(m(0, 2) == 2);
    CHECK(m(1, 0) == 3);
    CHECK(m(1, 2) == 5);
}

TEST_CASE("Iterator: works with doubles", "[iterator]")
{
    SparseMatrix<double> m(1, 2);
    m(0, 1) = 1.5;
    const SparseMatrix<double>& c = m;
    std::vector<double> seen;
    for (const auto& x : c) seen.push_back(x);
    CHECK(seen == std::vector<double>{0.0, 1.5});
}
//endregion