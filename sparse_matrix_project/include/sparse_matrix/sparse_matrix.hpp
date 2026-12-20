#pragma once

#include <string>
#include <cstddef>
#include <unordered_map>
#include <iterator>


//region
// This class represents our sparse matrix.
    // It takes 1 template argument,
    // which reflects the type of element the matrix will be made up of
    // (int, float, double, ...)
    // Operations between two matrices (Such as multiplication)
    // are only allowed between matrices with the same template argument.
    //
    // A sparse matrix of size N x M with Z non-zero elements
    // (Z <= N x M) should have a space complexity of O(Z).
//endregion
template <typename ElementType>
class SparseMatrix {
    class iterator
    {
    public:
        iterator(SparseMatrix* m, std::size_t i) : m_(m), i_(i) {}

        ElementType& operator*() { return (*m_)(i_ / m_->columns_, i_ % m_->columns_); }
        iterator& operator++() { ++i_; return *this; }
        bool operator!=(const iterator& o) const { return i_ != o.i_; }
        bool operator==(const iterator& o) const { return i_ == o.i_; }

    private:
        SparseMatrix* m_;
        std::size_t i_;
    };

    class const_iterator
    {
    public:
        const_iterator(const SparseMatrix* m, std::size_t i) : m_(m), i_(i) {}

        const ElementType& operator*() const { return (*m_)(i_ / m_->columns_, i_ % m_->columns_); }
        const_iterator& operator++() { ++i_; return *this; }
        bool operator!=(const const_iterator& o) const { return i_ != o.i_; }
        bool operator==(const const_iterator& o) const { return i_ == o.i_; }
    private:
        const SparseMatrix* m_;
        std::size_t i_;
    };
public:
    //region
    // Our matrix has a fixed size, specified by the `rows` and
    // `columns` arguments here.
    //endregion
    SparseMatrix(std::size_t rows, std::size_t columns)
        : rows_(rows), columns_(columns) {}
    //region
    // getters for the rows and columns alternative to friend declaration
    //endregion
    std::size_t rows() const { return rows_; }
    std::size_t columns() const { return columns_; }
    const std::unordered_map<std::size_t, std::unordered_map<std::size_t, ElementType>>& data() const{ return data_; }
    // extra getter for in the gui and for performance const + & was used so no copies are made 'read format'
    //region
        // We use operator() to access individual elements of the matrix.
        // Note that this method returns a const reference.
        // This means that the element must exist
        // (Otherwise, you can’t return a reference to it),
        // and the element will not be modified
        // (Because the reference is const).
        // Note that the method itself is not marked const.
        // This is to accommodate the case where
        // an element that has not been accessed before is accessed.
        // In this case, you must assume the element is zero,
        // and return a const-reference to a default-constructed object
        // of type ElementType.
        // (We will make the assumption that default constructing
        // an element yields the equivalent of the value 0).
        // Note that the method is marked `const`.
        // This is required to distinguish it from the non-const overload.
        // This will prevent you from modifying the underlying matrix,
        // however, this shouldn’t be an issue.
    //endregion
    const ElementType& operator()(std::size_t row, std::size_t column)
    const
    {
        check(row, column);
        auto r = data_.find(row);
        if (r == data_.end()) return zero_;
        auto c = r->second.find(column);
        return c == r->second.end() ? zero_ : c->second;
    }
    //region
        // This is another overload of the operator().
        // This one, however returns a mutable reference (non-const),
        // which means the user may assign to or otherwise modify
        // the value returned.
        // Thus, it is important that this value already exists,
        // and is in its final place.
        // When accessing an element that hasn’t been accessed before,
        // the same rules apply as in the previous overload of operator().
    //endregion
    ElementType& operator()(std::size_t row, std::size_t column)
    {
        check(row, column);
        return data_[row][column];
    }
    //region
        // In this case, operator* implements matrix-matrix multiplication.
        // For 2 sparse matrices A and B of size
        // N x M and M x K respectively, each with
        // Y or Z non-zero elements respectively,
        // the time-complexity of this operation should be
        // O((K * Y) + (N * Z)).
        // Before this method starts calculating,
        // it should verify that both matrices have compatible shapes
        // (`left` should have the same number of columns as
        // `right` has rows).
        // If this is not the case, the method should throw an exception.
        // We only allow this operation between matrices with
        // the same template argument.
    //endregion
    template<typename U>
    friend SparseMatrix<U> operator*(
        const SparseMatrix<U>& left,
        const SparseMatrix<U>& right
    );
    //region
        // This method should return an iterator that iterates over
        // all elements in the matrix,
        // regardless of whether they are non-zero or not.
        // When dereferenced, the elements in the iterator can be
        // mutable or immutable.
        // TODO: You should decide the return type of this method.
    //endregion
    iterator begin() { return iterator(this, 0); }
    const_iterator begin() const {return const_iterator(this, 0); }
    //region
        // This method should return an end iterator,
        // that can be compared against the iterator returned by begin().
        // When dereferenced, the elements in the iterator can be
        // mutable or immutable.
        // TODO: You should decide the return type of this method.
    //endregion
    iterator end() { return iterator(this, rows_*columns_); }
    const_iterator end() const { return const_iterator(this, rows_*columns_); };

    private:
        std::size_t rows_;
        std::size_t columns_;
        std::unordered_map<std::size_t, std::unordered_map<std::size_t, ElementType>> data_;
        ElementType zero_{};
        void check(std::size_t row, std::size_t column) const
        {
            if (row >= rows_ || column >= columns_)
                throw std::out_of_range("SparseMatrix: index out of range");
        }
};

template <typename U>
SparseMatrix<U> operator*(const SparseMatrix<U>& left, const SparseMatrix<U>& right)
{
    if (left.columns() != right.rows())
        throw std::invalid_argument("SparseMatrix: incompatible sizes");

    SparseMatrix<U> result(left.rows(), right.columns());

    for (const auto& [i, left_row] : left.data_)
    {
        for (const auto& [j, a] : left_row)
        {
            if (a == U{})
                continue;

            auto right_row_it = right.data_.find(j);
            if (right_row_it == right.data_.end())
                continue;

            for (const auto& [k, b] : right_row_it->second)
            {
                if (b == U{})
                    continue;

                const U prod = a * b;
                if (prod == U{})
                    continue;

                auto row_it = result.data_.find(i);
                if (row_it == result.data_.end()) {
                    std::unordered_map<std::size_t, U> row;
                    row.emplace(k,prod);
                    result.data_.emplace(i,std::move(row));
                }
                else {
                    auto& row = row_it->second;
                    auto col_it = row.find(k);
                    if (col_it == row.end())
                    {
                        row.emplace(k, prod);
                    }
                    else
                    {
                        col_it->second += prod;
                        if (col_it->second == U{})
                        {
                            row.erase(col_it);
                            if (row.empty())
                                result.data_.erase(row_it);
                        }
                    }
                }
            }
        }
    }
    return result;
}