#include <chrono>
#include <fstream>
#include <iostream>
#include <vector>

#include "buffered_channel.h"
struct Matrix {
    std::vector<std::vector<int>> data;
    int rows = 0, cols = 0;

    Matrix(int r = 0, int c = 0) : rows(r), cols(c), data(r, std::vector<int>(c, 0)) {}

    static Matrix random(int r, int c) {
        Matrix m(r, c);
        static int seed = 0;
        std::srand(seed++);
        for (int i = 0; i < r; i++)
            for (int j = 0; j < c; j++)
                m.data[i][j] = std::rand() % 20;
        return m;
    }

    void print() const {
        for (const auto& row : data) {
            for (int val : row) std::cout << val << " ";
            std::cout << std::endl;
        }
    }

    std::ostream & printMatrix(std::ostream & output) {
        for (const auto& row : data) {
            for (auto& elem : row) {
                output << elem << " ";
            }
            output << std::endl;
        }
        return output;
    }
};

void multiplyMatrixByBlocks(const std::vector<std::vector<int>>& A,
        const std::vector<std::vector<int>>& B,
        std::vector<std::vector<int>>& C,
        int startRow, int endRow,
        int startCol, int endCol) {

    size_t k = A[0].size();
    for (int i = startRow; i < endRow; ++i) {
        for (int j = startCol; j < endCol; ++j) {
            int sum = 0;
            for (int p = 0; p < k; ++p) {
                sum += A[i][p] * B[p][j];
            }
            C[i][j] = sum;
        }
    }
}

Matrix threadedMultiply_thread(Matrix &A, Matrix &B, int blockSize) {
    int n = static_cast<int>(A.rows);
    Matrix C(n, n);
    std::vector<std::thread> threads;

    for (int i = 0; i < n; i += blockSize) {
        int endRow = std::min(i + blockSize, n);
        for (int j = 0; j < n; j += blockSize) {
            int endCol = std::min(j + blockSize, n);
            threads.emplace_back(
                multiplyMatrixByBlocks,
                std::cref(A.data),
                std::cref(B.data),
                std::ref(C.data),
                i, endRow, j, endCol
            );
        }
    }

    for (auto& t : threads) {
        t.join();
    }
    return C;
}

int main() {
    int blockSize = 100;
    Matrix m1 = Matrix::random(blockSize, blockSize);
    Matrix m2 = Matrix::random(blockSize, blockSize);
    Matrix m3 = Matrix::random(blockSize, blockSize);
    const int BUFFER_SIZE = 10;
    auto file = "output.txt";
    std::ofstream out(file);
    BufferedChannel<Matrix> bufferedChannel(BUFFER_SIZE);

    std::thread producer([&] {
        auto startThreaded = std::chrono::high_resolution_clock::now();
        bufferedChannel.Send(threadedMultiply_thread(m1, m2, BUFFER_SIZE));
        auto endThreaded = std::chrono::high_resolution_clock::now();
        auto durationThreaded = std::chrono::duration_cast<std::chrono::microseconds>(endThreaded - startThreaded);
        std::cout << static_cast<double>(durationThreaded.count())/1000000 << " s" << std::endl;
        bufferedChannel.Close();
    });

    std::thread consumer([&]() {
       int processed = 0;
       while (true) {
           auto [result, ok] = bufferedChannel.Recv();
           if (!ok) break;
           ++processed;
           result.printMatrix(out);
       }
   });

    producer.join();
    consumer.join();
}
