#include <stdio.h>
#include <iostream>
#include <fstream>
#include <time.h>
#include <cstdlib>
#include <string>

using namespace std;

#define SYSTEMTIME clock_t

void generateMatrixA(double *matrix, int rows, int cols) {
    for (int i = 0; i<rows; i++){
        for (int j = 0; j<cols; j++){
            matrix[i*cols + j] = 1.0;
        }
    }

    return;
}

void generateMatrixB(double *matrix, int rows, int cols) {
    for (int i = 0; i<rows; i++){
        for (int j = 0; j<cols; j++){
            matrix[i*cols + j] = (double)(i + 1);
        }
    }

    return;
}

void resetMatrix(double *matrix, int rows, int cols) {
    for(int i = 0; i<rows; i++){
        for(int j = 0; j<cols; j++){
            matrix[i*cols + j] = 0.0;
        }
    }
}

void printMatrix(double* matrix, int rows, int cols) {
    for (int i = 0; i<1; i++){
        for (int j = 0; j<min(10, cols); j++){
            cout << matrix[i*cols + j] << " ";
        }

        cout << endl;
    }
}

void OnMult(double* matrixA, double* matrixB, double* matrixRes, int blockSize) {
    SYSTEMTIME Time1, Time2;
    
    char st[100];
    double temp;

    Time1 = clock();

    for(int i = 0; i < blockSize; i++) {
        for(int j = 0; j < blockSize; j++) {

            temp = 0.0;
            for(int k = 0; k < blockSize; k++) {    
                temp += matrixA[i*blockSize + k] * matrixB[k*blockSize + j];
            }
            matrixRes[i*blockSize + j] = temp;
        }
    }

    Time2 = clock();

    snprintf(st, sizeof(st), "Time: %3.3f seconds\n",
         (double)(Time2 - Time1) / CLOCKS_PER_SEC);
    cout << st;

    printMatrix(matrixRes, blockSize, blockSize);
    resetMatrix(matrixRes, blockSize, blockSize);
    
    return;
}


// Line-by-line matrix multiplication
void OnMultLine(double* matrixA, double* matrixB, double* matrixRes, int blockSize)
{
    SYSTEMTIME Time1, Time2;
    char st[100];
    double temp;

    Time1 = clock();

    for(int i = 0; i < blockSize; i++) {
        for(int k = 0; k < blockSize; k++) {
            for(int j = 0; j < blockSize; j++) {    
                matrixRes[i*blockSize + j] += matrixA[i*blockSize + k] * matrixB[k*blockSize + j]; //TODO: CONSERTAR CODIGO PARA ADMITIR MATRIXRES != 0.0
            }
        }
    }

    Time2 = clock();
    snprintf(st, sizeof(st), "Time: %3.3f seconds\n",
         (double)(Time2 - Time1) / CLOCKS_PER_SEC);
    cout << st;

    printMatrix(matrixRes, blockSize, blockSize);
    resetMatrix(matrixRes, blockSize, blockSize);

    return;
}


// Block matrix multiplication
void OnMultBlock(double* matrixA, double* matrixB, double* matrixRes, int blockSize) {
    SYSTEMTIME Time1, Time2;
    char st[100];
    double temp;

    Time1 = clock();

    for(int i = 0; i < blockSize; i += blockSize){
        for(int k = 0; k < blockSize; k += blockSize){
            for(int j = 0; j < blockSize; j += blockSize){
                // next step
            }
        }
    }

    Time2 = clock();
    snprintf(st, sizeof(st), "Time: %3.3f seconds\n",
         (double)(Time2 - Time1) / CLOCKS_PER_SEC);
    cout << st;


    //TODO: FINISH AND ALTER FORMAT TO MATCH REST
    printMatrix(matrixRes, blockSize, blockSize);
    resetMatrix(matrixRes, blockSize, blockSize);

    return;
}

void generateTests() {
    int blockSize;

    cout << "Block Size? ";
    cin >> blockSize;

    double *matrixA, *matrixB, *matrixRes;
    matrixA = (double *)malloc((blockSize * blockSize) * sizeof(double));
    matrixB = (double *)malloc((blockSize * blockSize) * sizeof(double));
    matrixRes = (double *)calloc(blockSize * blockSize, sizeof(double));
    generateMatrixA(matrixA, blockSize, blockSize);
    generateMatrixB(matrixB, blockSize, blockSize);

    
    OnMult(matrixA, matrixB, matrixRes, blockSize);
    OnMultLine(matrixA, matrixB, matrixRes, blockSize);
    //TODO: ADD OTHER ALGORITHMS


    free(matrixA);
    free(matrixB);
    free(matrixRes);

    return;
}



int main(int argc, char *argv[]) {
    srand(time(NULL));

    int lin, col, blockSize;
    int op;

    do {
        cout << "1. Multiplication" << endl;
        cout << "2. Line Multiplication" << endl;
        cout << "3. Block Multiplication" << endl;
        cout << "4. Run tests" << endl;
        cout << "0. Exit" << endl;
        cout << "Selection?: ";
        cin >> op;

        if (op == 0)
            break;

        else if(op == 4){
            generateTests();
        }

        else{
            cout << "Dimensions: lins=cols ? ";
            cin >> lin;
            col = lin;
        }

        switch (op) {
            case 1:
                //OnMult(lin, col);
                break;
            case 2:
                //OnMultLine(lin, col);
                break;
            case 3:
                cout << "Block Size? ";
                cin >> blockSize;
                //OnMultBlock(lin, col, blockSize);
                break;
        }

    } while (op != 0);

    return 0;
}