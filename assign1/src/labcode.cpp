#include <algorithm>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

using namespace std;

#define SYSTEMTIME clock_t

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
    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < cols; j++) {
            matrix[i * cols + j] = 0.0;
        }
    }
}

void printMatrix(double* matrix, int rows, int cols) {
    for (int i = 0; i < 1; i++) {
        for (int j = 0; j < min(10, cols); j++) {
            cout << matrix[i * cols + j] << " ";
        }
        cout << endl << endl;
    }
}

void appendLog(const string& text) {
    ofstream outputFile("output.txt", ios::app);
    outputFile << text << endl;
}

void OnMult(double* matrixA, double* matrixB, double* matrixRes, int matrixSize) {
    SYSTEMTIME Time1, Time2;
    char st[128];
    double temp;

    Time1 = clock();

    for (int i = 0; i < matrixSize; i++) {
        for (int j = 0; j < matrixSize; j++) {
            temp = 0.0;
            for (int k = 0; k < matrixSize; k++) {
                temp += matrixA[i * matrixSize + k] * matrixB[k * matrixSize + j];
            }
            matrixRes[i * matrixSize + j] = temp;
        }
    }

    Time2 = clock();

    snprintf(st, sizeof(st),
             "OnMult /// Matrix Size: %d\nTime: %.6f seconds\n",
             matrixSize, (double)(Time2 - Time1) / CLOCKS_PER_SEC);

    cout << st << endl;
    appendLog(st);
    printMatrix(matrixRes, matrixSize, matrixSize);
    resetMatrix(matrixRes, matrixSize, matrixSize);
}

void OnMultLine(double* matrixA, double* matrixB, double* matrixRes, int matrixSize) {
    SYSTEMTIME Time1, Time2;
    char st[128];

    Time1 = clock();

    for (int i = 0; i < matrixSize; i++) {
        for (int k = 0; k < matrixSize; k++) {
            for (int j = 0; j < matrixSize; j++) {
                matrixRes[i * matrixSize + j] += matrixA[i * matrixSize + k] * matrixB[k * matrixSize + j];
            }
        }
    }

    Time2 = clock();

    snprintf(st, sizeof(st),
             "OnMultLine /// Matrix Size: %d\nTime: %.6f seconds\n",
             matrixSize, (double)(Time2 - Time1) / CLOCKS_PER_SEC);

    cout << st << endl;
    appendLog(st);
    printMatrix(matrixRes, matrixSize, matrixSize);
    resetMatrix(matrixRes, matrixSize, matrixSize);
}

void OnMultBlock(double* matrixA, double* matrixB, double* matrixRes, int blockSize, int matrixSize) {
    clock_t Time1, Time2;
    char st[160];

    Time1 = clock();

    for (int ii = 0; ii < matrixSize; ii += blockSize) {
        for (int jj = 0; jj < matrixSize; jj += blockSize) {
            for (int kk = 0; kk < matrixSize; kk += blockSize) {
                for (int i = ii; i < min(ii + blockSize, matrixSize); i++) {
                    for (int k = kk; k < min(kk + blockSize, matrixSize); k++) {
                        for (int j = jj; j < min(jj + blockSize, matrixSize); j++) {
                            matrixRes[i * matrixSize + j] +=
                                matrixA[i * matrixSize + k] * matrixB[k * matrixSize + j];
                        }
                    }
                }
            }
        }
    }

    Time2 = clock();

    snprintf(st, sizeof(st),
             "OnMultBlock /// Matrix Size: %d /// Block Size: %d\nTime: %.6f seconds\n",
             matrixSize, blockSize, (double)(Time2 - Time1) / CLOCKS_PER_SEC);

    cout << st << endl;
    appendLog(st);
    printMatrix(matrixRes, matrixSize, matrixSize);
    resetMatrix(matrixRes, matrixSize, matrixSize);
}

struct Matrices {
    double* A;
    double* B;
    double* C;
};

Matrices allocateMatrices(int matrixSize) {
    Matrices m{};
    m.A = (double*)malloc((matrixSize * matrixSize) * sizeof(double));
    m.B = (double*)malloc((matrixSize * matrixSize) * sizeof(double));
    m.C = (double*)calloc(matrixSize * matrixSize, sizeof(double));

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

void freeMatrices(Matrices& m) {
    free(m.A);
    free(m.B);
    free(m.C);
    m.A = nullptr;
    m.B = nullptr;
    m.C = nullptr;
}

void runNormal(int matrixSize) {
    Matrices m = allocateMatrices(matrixSize);
    OnMult(m.A, m.B, m.C, matrixSize);
    freeMatrices(m);
}

void runLine(int matrixSize) {
    Matrices m = allocateMatrices(matrixSize);
    OnMultLine(m.A, m.B, m.C, matrixSize);
    freeMatrices(m);
}

void runBlock(int matrixSize, int blockSize) {
    if (blockSize <= 0) {
        cerr << "Invalid block size: " << blockSize << endl;
        exit(1);
    }

    Matrices m = allocateMatrices(matrixSize);
    OnMultBlock(m.A, m.B, m.C, blockSize, matrixSize);
    freeMatrices(m);
}

vector<int> parseSizes(int start, int argc, char* argv[]) {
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

void printUsage(const char* program) {
    cerr << "Usage:\n";
    cerr << "  " << program << " normal <size1> <size2> ...\n";
    cerr << "  " << program << " line   <size1> <size2> ...\n";
    cerr << "  " << program << " block  <blockSize> <size1> <size2> ...\n";
}

int main(int argc, char* argv[]) {
    srand(time(NULL));

    if (argc < 3) {
        printUsage(argv[0]);
        return 1;
    }

    string cmd = argv[1];

    if (cmd == "normal") {
        vector<int> sizes = parseSizes(2, argc, argv);
        for (int size : sizes) {
            runNormal(size);
        }
        return 0;
    }

    if (cmd == "line") {
        vector<int> sizes = parseSizes(2, argc, argv);
        for (int size : sizes) {
            runLine(size);
        }
        return 0;
    }

    if (cmd == "block") {
        if (argc < 4) {
            printUsage(argv[0]);
            return 1;
        }

        int blockSize = atoi(argv[2]);
        if (blockSize <= 0) {
            cerr << "Invalid block size: " << argv[2] << endl;
            return 1;
        }

        vector<int> sizes = parseSizes(3, argc, argv);
        for (int size : sizes) {
            runBlock(size, blockSize);
        }
        return 0;
    }

    printUsage(argv[0]);
    return 1;
}