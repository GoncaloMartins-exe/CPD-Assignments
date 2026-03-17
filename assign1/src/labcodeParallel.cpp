#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <omp.h>
#include <string>
#include <vector>

using namespace std;

void generateMatrixA(double *matrix, int rows, int cols) {
    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < cols; j++) {
            matrix[i * cols + j] = 1.0;
        }
    }
}

void generateMatrixB(double *matrix, int rows, int cols) {
    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < cols; j++) {
            matrix[i * cols + j] = (double)(i + 1);
        }
    }
}

void resetMatrix(double *matrix, int rows, int cols) {
    for (int i = 0; i < rows * cols; i++) {
        matrix[i] = 0.0;
    }
}

void printMatrix(double *matrix, int rows, int cols) {
    for (int i = 0; i < 1; i++) {
        for (int j = 0; j < min(10, cols); j++) {
            cout << matrix[i * cols + j] << " ";
        }
        cout << endl << endl;
    }
}

void appendLog(const string &text) {
    ofstream outputFile("output.txt", ios::app);
    outputFile << text << endl;
}

double calcGFlops(int n, double seconds) {
    return (2.0 * n * n * n) / (seconds * 1e9);
}

int getActualThreads(int requestedThreads) {
    omp_set_num_threads(requestedThreads);
    int actualThreads = 1;

    #pragma omp parallel default(none) shared(actualThreads)
    {
        #pragma omp single
        actualThreads = omp_get_num_threads();
    }

    return actualThreads;
}

void logResult(const string &name, int matrixSize, double seconds, int threadsUsed) {
    char st[256];
    snprintf(st, sizeof(st),
             "%s /// Matrix Size: %d /// Threads: %d\nTime: %.6f seconds\nGFLOPS: %.6f\n",
             name.c_str(), matrixSize, threadsUsed, seconds, calcGFlops(matrixSize, seconds));

    cout << st << endl;
    appendLog(st);
}

// -------------------- VERSION 1 --------------------
// i-j-k

void OnMult(double *matrixA, double *matrixB, double *matrixRes, int matrixSize) {
    double start = omp_get_wtime();

    for (int i = 0; i < matrixSize; i++) {
        for (int j = 0; j < matrixSize; j++) {
            double temp = 0.0;
            for (int k = 0; k < matrixSize; k++) {
                temp += matrixA[i * matrixSize + k] * matrixB[k * matrixSize + j];
            }
            matrixRes[i * matrixSize + j] = temp;
        }
    }

    double end = omp_get_wtime();

    logResult("OnMult", matrixSize, end - start, 1);
    printMatrix(matrixRes, matrixSize, matrixSize);
    resetMatrix(matrixRes, matrixSize, matrixSize);
}

void OnMultParallel(double *matrixA, double *matrixB, double *matrixRes, int matrixSize, int numThreads) {
    int threadsUsed = getActualThreads(numThreads);

    int i, j, k;
    double temp;
    double start = omp_get_wtime();

    #pragma omp parallel for default(none) \
        shared(matrixA, matrixB, matrixRes, matrixSize) \
        private(i, j, k, temp) \
        schedule(static)
    for (i = 0; i < matrixSize; i++) {
        for (j = 0; j < matrixSize; j++) {
            temp = 0.0;
            for (k = 0; k < matrixSize; k++) {
                temp += matrixA[i * matrixSize + k] * matrixB[k * matrixSize + j];
            }
            matrixRes[i * matrixSize + j] = temp;
        }
    }

    double end = omp_get_wtime();

    logResult("OnMultParallel", matrixSize, end - start, threadsUsed);
    printMatrix(matrixRes, matrixSize, matrixSize);
    resetMatrix(matrixRes, matrixSize, matrixSize);
}

void OnMultParallelCollapse(double *matrixA, double *matrixB, double *matrixRes, int matrixSize, int numThreads) {
    int threadsUsed = getActualThreads(numThreads);

    int i, j, k;
    double temp;
    double start = omp_get_wtime();

    #pragma omp parallel for collapse(2) default(none) \
        shared(matrixA, matrixB, matrixRes, matrixSize) \
        private(i, j, k, temp) \
        schedule(static)
    for (i = 0; i < matrixSize; i++) {
        for (j = 0; j < matrixSize; j++) {
            temp = 0.0;
            for (k = 0; k < matrixSize; k++) {
                temp += matrixA[i * matrixSize + k] * matrixB[k * matrixSize + j];
            }
            matrixRes[i * matrixSize + j] = temp;
        }
    }

    double end = omp_get_wtime();

    logResult("OnMultParallelCollapse", matrixSize, end - start, threadsUsed);
    printMatrix(matrixRes, matrixSize, matrixSize);
    resetMatrix(matrixRes, matrixSize, matrixSize);
}

// -------------------- VERSION 2 --------------------
// i-k-j

void OnMultLine(double *matrixA, double *matrixB, double *matrixRes, int matrixSize) {
    double start = omp_get_wtime();

    for (int i = 0; i < matrixSize; i++) {
        for (int k = 0; k < matrixSize; k++) {
            double a_ik = matrixA[i * matrixSize + k];
            for (int j = 0; j < matrixSize; j++) {
                matrixRes[i * matrixSize + j] += a_ik * matrixB[k * matrixSize + j];
            }
        }
    }

    double end = omp_get_wtime();

    logResult("OnMultLine", matrixSize, end - start, 1);
    printMatrix(matrixRes, matrixSize, matrixSize);
    resetMatrix(matrixRes, matrixSize, matrixSize);
}

void OnMultLineParallel(double *matrixA, double *matrixB, double *matrixRes, int matrixSize, int numThreads) {
    int threadsUsed = getActualThreads(numThreads);

    int i, j, k;
    double a_ik;
    double start = omp_get_wtime();

    #pragma omp parallel for default(none) \
        shared(matrixA, matrixB, matrixRes, matrixSize) \
        private(i, j, k, a_ik) \
        schedule(static)
    for (i = 0; i < matrixSize; i++) {
        for (k = 0; k < matrixSize; k++) {
            a_ik = matrixA[i * matrixSize + k];
            for (j = 0; j < matrixSize; j++) {
                matrixRes[i * matrixSize + j] += a_ik * matrixB[k * matrixSize + j];
            }
        }
    }

    double end = omp_get_wtime();

    logResult("OnMultLineParallel", matrixSize, end - start, threadsUsed);
    printMatrix(matrixRes, matrixSize, matrixSize);
    resetMatrix(matrixRes, matrixSize, matrixSize);
}

void OnMultLineParallelSimd(double *matrixA, double *matrixB, double *matrixRes, int matrixSize, int numThreads) {
    int threadsUsed = getActualThreads(numThreads);

    int i, j, k;
    double a_ik;
    double start = omp_get_wtime();

    #pragma omp parallel for default(none) \
        shared(matrixA, matrixB, matrixRes, matrixSize) \
        private(i, j, k, a_ik) \
        schedule(static)
    for (i = 0; i < matrixSize; i++) {
        for (k = 0; k < matrixSize; k++) {
            a_ik = matrixA[i * matrixSize + k];
            #pragma omp simd
            for (j = 0; j < matrixSize; j++) {
                matrixRes[i * matrixSize + j] += a_ik * matrixB[k * matrixSize + j];
            }
        }
    }

    double end = omp_get_wtime();

    logResult("OnMultLineParallelSimd", matrixSize, end - start, threadsUsed);
    printMatrix(matrixRes, matrixSize, matrixSize);
    resetMatrix(matrixRes, matrixSize, matrixSize);
}

// collapse(2) on (i,k) causes races on C[i][j], so atomic is needed
void OnMultLineParallelCollapseAtomic(double *matrixA, double *matrixB, double *matrixRes, int matrixSize, int numThreads) {
    int threadsUsed = getActualThreads(numThreads);

    int i, j, k;
    double a_ik;
    double start = omp_get_wtime();

    #pragma omp parallel for collapse(2) default(none) \
        shared(matrixA, matrixB, matrixRes, matrixSize) \
        private(i, j, k, a_ik) \
        schedule(static)
    for (i = 0; i < matrixSize; i++) {
        for (k = 0; k < matrixSize; k++) {
            a_ik = matrixA[i * matrixSize + k];
            for (j = 0; j < matrixSize; j++) {
                matrixRes[i * matrixSize + j] += a_ik * matrixB[k * matrixSize + j];
            }
        }
    }

    double end = omp_get_wtime();

    logResult("OnMultLineParallelCollapseAtomic", matrixSize, end - start, threadsUsed);
    printMatrix(matrixRes, matrixSize, matrixSize);
    resetMatrix(matrixRes, matrixSize, matrixSize);
}

struct Matrices {
    double *A;
    double *B;
    double *C;
};

Matrices allocateMatrices(int matrixSize) {
    Matrices m{};
    size_t total = (size_t)matrixSize * (size_t)matrixSize;

    m.A = (double *)malloc(total * sizeof(double));
    m.B = (double *)malloc(total * sizeof(double));
    m.C = (double *)calloc(total, sizeof(double));

    if (!m.A || !m.B || !m.C) {
        cerr << "Memory allocation failed for matrix size " << matrixSize << endl;
        free(m.A);
        free(m.B);
        free(m.C);
        exit(1);
    }

    generateMatrixA(m.A, matrixSize, matrixSize);
    generateMatrixB(m.B, matrixSize, matrixSize);
    return m;
}

void freeMatrices(Matrices &m) {
    free(m.A);
    free(m.B);
    free(m.C);
    m.A = nullptr;
    m.B = nullptr;
    m.C = nullptr;
}

vector<int> parseSizes(int start, int argc, char *argv[]) {
    vector<int> sizes;
    for (int i = start; i < argc; i++) {
        int value = atoi(argv[i]);
        if (value <= 0) {
            cerr << "Invalid matrix size: " << argv[i] << endl;
            exit(1);
        }
        sizes.push_back(value);
    }
    return sizes;
}

void printUsage(const char *program) {
    cerr << "Usage:\n";
    cerr << "  " << program << " v1_serial <size1> <size2> ...\n";
    cerr << "  " << program << " v1_omp <threads> <size1> <size2> ...\n";
    cerr << "  " << program << " v1_collapse <threads> <size1> <size2> ...\n";
    cerr << "  " << program << " v2_serial <size1> <size2> ...\n";
    cerr << "  " << program << " v2_omp <threads> <size1> <size2> ...\n";
    cerr << "  " << program << " v2_simd <threads> <size1> <size2> ...\n";
    cerr << "  " << program << " v2_collapse <threads> <size1> <size2> ...\n";
}

int main(int argc, char *argv[]) {
    if (argc < 3) {
        printUsage(argv[0]);
        return 1;
    }

    string cmd = argv[1];

    if (cmd == "v1_serial") {
        vector<int> sizes = parseSizes(2, argc, argv);
        for (int size : sizes) {
            Matrices m = allocateMatrices(size);
            OnMult(m.A, m.B, m.C, size);
            freeMatrices(m);
        }
        return 0;
    }

    if (cmd == "v2_serial") {
        vector<int> sizes = parseSizes(2, argc, argv);
        for (int size : sizes) {
            Matrices m = allocateMatrices(size);
            OnMultLine(m.A, m.B, m.C, size);
            freeMatrices(m);
        }
        return 0;
    }

    if (argc < 4) {
        printUsage(argv[0]);
        return 1;
    }

    int numThreads = atoi(argv[2]);
    if (numThreads <= 0) {
        cerr << "Invalid number of threads: " << argv[2] << endl;
        return 1;
    }

    vector<int> sizes = parseSizes(3, argc, argv);

    if (cmd == "v1_omp") {
        for (int size : sizes) {
            Matrices m = allocateMatrices(size);
            OnMultParallel(m.A, m.B, m.C, size, numThreads);
            freeMatrices(m);
        }
        return 0;
    }

    if (cmd == "v1_collapse") {
        for (int size : sizes) {
            Matrices m = allocateMatrices(size);
            OnMultParallelCollapse(m.A, m.B, m.C, size, numThreads);
            freeMatrices(m);
        }
        return 0;
    }

    if (cmd == "v2_omp") {
        for (int size : sizes) {
            Matrices m = allocateMatrices(size);
            OnMultLineParallel(m.A, m.B, m.C, size, numThreads);
            freeMatrices(m);
        }
        return 0;
    }

    if (cmd == "v2_simd") {
        for (int size : sizes) {
            Matrices m = allocateMatrices(size);
            OnMultLineParallelSimd(m.A, m.B, m.C, size, numThreads);
            freeMatrices(m);
        }
        return 0;
    }

    if (cmd == "v2_collapse") {
        for (int size : sizes) {
            Matrices m = allocateMatrices(size);
            OnMultLineParallelCollapseAtomic(m.A, m.B, m.C, size, numThreads);
            freeMatrices(m);
        }
        return 0;
    }

    printUsage(argv[0]);
    return 1;
}