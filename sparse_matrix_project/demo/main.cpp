#include "catch2/catch.hpp"
#include <iostream>
#include <stdexcept>
#include "sparse_matrix/sparse_matrix.hpp"
#include <iomanip>

SparseMatrix<int> readMatrix()
{
    std::size_t rows, cols;
    std::cout << "Aantal rijen en kolommen: ";
    std::cin >> rows >> cols;

    SparseMatrix<int> m(rows, cols);

    std::cout << "Geef elementen als: rij kolom waarde (stop met -1)\n";
    long long r;
    while (std::cin >> r && r != -1)
    {
        long long c;
        int v;
        std::cin >> c >> v;
        try
        {
            m(r, c) = v;
        }
        catch (const std::out_of_range&)
        {
            std::cout << "Ongeldige positie, genegeerd.\n";
        }
    }
    return m;
}

void printMatrix(const SparseMatrix<int>& m)
{
    for (std::size_t i = 0; i < m.rows(); ++i)
    {
        for (std::size_t j = 0; j < m.columns(); ++j)
        {
            int v = m(i, j);
            if (v == 0)
                std::cout << std::setw(4) << '.';
            else
                std::cout << std::setw(4) << v;
        }
        std::cout << '\n';
    }
}

void printWithIterator(const SparseMatrix<int>& m)
{
    std::size_t count = 0;
    int sum = 0;

    for (const auto& x : m)                 // const matrix -> const_iterator
    {
        std::cout << std::setw(4) << x;
        sum += x;
        if (++count % m.columns() == 0)
            std::cout << '\n';
    }
    std::cout << "Aantal bezochte elementen: " << count << '\n';
    std::cout << "Som van alle elementen: " << sum << '\n';
}

int main()
{
    std::cout << "Matrix A:\n";
    SparseMatrix<int> a = readMatrix();

    std::cout << "\nMatrix B:\n";
    SparseMatrix<int> b = readMatrix();

    std::cout << "\nA =\n";
    printMatrix(a);
    std::cout << "\nB =\n";
    printMatrix(b);

    try
    {
        SparseMatrix<int> c = a * b;
        std::cout << "\nA * B =\n";
        printMatrix(c);
    }
    catch (const std::invalid_argument& e)
    {
        std::cout << "\nVermenigvuldigen niet mogelijk: " << e.what() << '\n';
    }
    std::cout << "\nA doorlopen met de iterator:\n";
    printWithIterator(a);
}