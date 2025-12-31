#include <iostream>
#include <vector>
#include <thread>
// #include <pthread.h>
#include <fstream>
#include <windows.h>
#include <algorithm>
#include <chrono>
#include <random>
#include <ctime>
#include <mutex>

#ifdef _WIN32
#define USE_WINDOWS_THREADS
#else
#define USE_PTHREADS
#endif



struct BlockThreadData {
    std::vector<std::vector<int>>* A;
    std::vector<std::vector<int>>* B;
    std::vector<std::vector<int>>* C;
    int a_i;
    int a_j;
    int b_j;
    int blockSize;
    int n;
};

std::vector<std::vector<int>> createMatrix(int n) {
    std::vector<std::vector<int>> matrix(n, std::vector<int>(n));
    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < n; ++j) {
            matrix[i][j] = std::rand() % 100;
        }
    }
    return matrix;
}

void multiplyMatrix(std::vector<std::vector<int>>& A, std::vector<std::vector<int>>& B, std::vector<std::vector<int>>& C) {
    int n = A.size();

    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < n; ++j) {
            for (int k = 0; k < n; ++k) {
                C[i][j] += A[i][k] * B[k][j];
            }
        }
    }
}

// std::mutex mtx;
//
// void multiplyBlock_stdthread(BlockThreadData* data) {
//     int n = data->n;
//     int blockSize = data->blockSize;
//     auto& A = *data->A;
//     auto& B = *data->B;
//     auto& C = *data->C;
//
//     for (int i = data->ai * blockSize; i < std::min((data->ai + 1) * blockSize, n); ++i) {
//         for (int j = data->bj * blockSize; j < std::min((data->bj + 1) * blockSize, n); ++j) {
//             int sum = 0;
//             for (int k = data->aj * blockSize; k < std::min((data->aj + 1) * blockSize, n); ++k) {
//                 sum += A[i][k] * B[k][j];
//             }
//             std::lock_guard<std::mutex> lock(mtx);
//             C[i][j] += sum;
//         }
//     }
//     delete data;
// }

// void threadedMultiply_stdthread(std::vector<std::vector<int>>& A,
//                                 std::vector<std::vector<int>>& B,
//                                 std::vector<std::vector<int>>& C,
//                                 int blockSize) {
//     int n = A.size();
//     int blocks = (n + blockSize - 1) / blockSize;
//     std::vector<std::thread> threads;
//
//     for (int ai = 0; ai < blocks; ++ai) {
//         for (int aj = 0; aj < blocks; ++aj) {
//             for (int bj = 0; bj < blocks; ++bj) {
//                 BlockThreadData* data = new BlockThreadData{&A, &B, &C, ai, aj, bj, blockSize, n};
//                 threads.emplace_back(multiplyBlock_stdthread, data);
//             }
//         }
//     }
//
//     for (auto& t : threads) {
//         t.join();
//     }
// }

// pthread_mutex_t pthread_mutex = PTHREAD_MUTEX_INITIALIZER;
//
// void* multiplyBlock_pthread(void* arg) {
//     BlockThreadData* data = static_cast<BlockThreadData*>(arg);
//     int n = data->n;
//     int blockSize = data->blockSize;
//     auto& A = *data->A;
//     auto& B = *data->B;
//     auto& C = *data->C;
//
//     for (int i = data->ai * blockSize; i < std::min((data->ai + 1) * blockSize, n); ++i) {
//         for (int j = data->bj * blockSize; j < std::min((data->bj + 1) * blockSize, n); ++j) {
//             int sum = 0;
//             for (int k = data->aj * blockSize; k < std::min((data->aj + 1) * blockSize, n); ++k) {
//                 sum += A[i][k] * B[k][j];
//             }
//             pthread_mutex_lock(&pthread_mutex);
//             C[i][j] += sum;
//             pthread_mutex_unlock(&pthread_mutex);
//         }
//     }
//     delete data;
//     return nullptr;
// }

// void threadedMultiply_pthread(std::vector<std::vector<int>>& A,
//                               std::vector<std::vector<int>>& B,
//                               std::vector<std::vector<int>>& C,
//                               int blockSize) {
//     int n = A.size();
//     int blocks = (n + blockSize - 1) / blockSize;
//     std::vector<pthread_t> threads;
//     threads.reserve(blocks * blocks * blocks);
//
//     for (int ai = 0; ai < blocks; ++ai) {
//         for (int aj = 0; aj < blocks; ++aj) {
//             for (int bj = 0; bj < blocks; ++bj) {
//                 BlockThreadData* data = new BlockThreadData{&A, &B, &C, ai, aj, bj, blockSize, n};
//                 pthread_t thread;
//                 if (pthread_create(&thread, nullptr, multiplyBlock_pthread, data) != 0) {
//                     std::cerr << "Failed to create pthread" << std::endl;
//                     delete data;
//                     continue;
//                 }
//                 threads.push_back(thread);
//             }
//         }
//     }
//
//     for (auto& t : threads) {
//         pthread_join(t, nullptr);
//     }
// }

CRITICAL_SECTION cs;

DWORD WINAPI multiplyBlock_windows(LPVOID lpParam) {
    BlockThreadData* data = static_cast<BlockThreadData*>(lpParam);
    int n = data->n;
    int blockSize = data->blockSize;
    auto& A = *data->A;
    auto& B = *data->B;
    auto& C = *data->C;

    for (int i = data->a_i * blockSize; i < std::min((data->a_i + 1) * blockSize, n); ++i) {
        for (int j = data->b_j * blockSize; j < std::min((data->b_j + 1) * blockSize, n); ++j) {
            int sum = 0;
            for (int k = data->a_j * blockSize; k < std::min((data->a_j + 1) * blockSize, n); ++k) {
                sum += A[i][k] * B[k][j];
            }
            EnterCriticalSection(&cs);
            C[i][j] += sum;
            LeaveCriticalSection(&cs);
        }
    }
    delete data;
    return 0;
}

void threadedMultiply_windows_blocks(std::vector<std::vector<int>>& A,
                                     std::vector<std::vector<int>>& B,
                                     std::vector<std::vector<int>>& C,
                                     int blockSize) {
    int n = A.size();
    int blocks = (n + blockSize - 1) / blockSize;
    std::vector<HANDLE> threads;
    threads.reserve(blocks * blocks * blocks);

    InitializeCriticalSection(&cs);

    for (int ai = 0; ai < blocks; ++ai) {
        for (int aj = 0; aj < blocks; ++aj) {
            for (int bj = 0; bj < blocks; ++bj) {
                BlockThreadData* data = new BlockThreadData{&A, &B, &C, ai, aj, bj, blockSize, n};
                HANDLE hThread = CreateThread(nullptr, 0, multiplyBlock_windows, data, 0, nullptr);
                if (hThread == nullptr) {
                    std::cerr << "Failed to create thread" << std::endl;
                    delete data;
                    continue;
                }
                threads.push_back(hThread);
            }
        }
    }

    WaitForMultipleObjects(static_cast<DWORD>(threads.size()), threads.data(), TRUE, INFINITE);
    for (auto h : threads) {
        CloseHandle(h);
    }

    DeleteCriticalSection(&cs);
}

std::ostream & printMatrix(std::vector<std::vector<int>>& matrix, std::ostream & output) {
    for (auto& row : matrix) {
        for (auto& elem : row) {
            output << elem << " ";
        }
        output << std::endl;
    }
    return output;
}

int main() {
    int n = 1000;
    std::vector<int> blockSizes = {n/2};
    std::ofstream out("output.txt");

    auto A = createMatrix(n);
    auto B = createMatrix(n);
    std::vector<std::vector<int>> C(n, std::vector<int>(n, 0));
    std::vector<std::vector<int>> D(n, std::vector<int>(n, 0));
    std::vector<std::vector<int>> E(n, std::vector<int>(n, 0));

    auto start = std::chrono::high_resolution_clock::now();
    multiplyMatrix(A, B, C);
    auto end = std::chrono::high_resolution_clock::now();
    std::cout << "Simple: " << std::chrono::duration<double>(end - start).count() << " s\n";

    // for (int bs : blockSizes) {
    //     std::fill(D.begin(), D.end(), std::vector<int>(n, 0));
    //     start = std::chrono::high_resolution_clock::now();
    //     threadedMultiply_stdthread(A, B, D, bs);
    //     end = std::chrono::high_resolution_clock::now();
    //     std::cout << "std::thread (block=" << bs << "): " << std::chrono::duration<double>(end - start).count() << " s\n";
    // }


#ifdef USE_PTHREADS
    for (int bs : blockSizes) {
        std::fill(E.begin(), E.end(), std::vector<int>(n, 0));
        start = std::chrono::high_resolution_clock::now();
        threadedMultiply_pthread(A, B, E, bs);
        end = std::chrono::high_resolution_clock::now();
        std::cout << "pthread (block=" << bs << "): " << std::chrono::duration<double>(end - start).count() << " s\n";
    }
#endif

#ifdef USE_WINDOWS_THREADS
    for (int bs : blockSizes) {
        std::fill(E.begin(), E.end(), std::vector<int>(n, 0));
        start = std::chrono::high_resolution_clock::now();
        threadedMultiply_windows_blocks(A, B, E, bs);
        end = std::chrono::high_resolution_clock::now();
        std::cout << "Windows threads (block=" << bs << "): " << std::chrono::duration<double>(end - start).count() << " s\n";
    }
#endif
}