/*
 *  @author Thomas Cassimon
 *  @date   08/09/2022.
 */

#include "sparse_matrix/sparse_matrix.hpp"
#include <cstdlib> // srand, rand
#include <iostream>
#include <ostream>

#include "catch2/catch.hpp"
using namespace std;

SparseMatrix::SparseMatrix(std::size_t rows, std::size_t columns) {
    this->rows = rows;
    this->columns = columns;
}

