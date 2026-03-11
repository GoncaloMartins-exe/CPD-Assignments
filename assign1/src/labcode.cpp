#include <cstddef>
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

        cout << endl << endl;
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

    snprintf(st, sizeof(st), "OnMult /// Matrix Size: %d\nTime: %3.3f seconds\n\n",
         blockSize, (double)(Time2 - Time1) / CLOCKS_PER_SEC);
    cout << st;

    ofstream outputFile;
    outputFile.open("output.txt", ios::app);
    outputFile << st << endl;
    outputFile.close();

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
                matrixRes[i*blockSize + j] += matrixA[i*blockSize + k] * matrixB[k*blockSize + j];
            }
        }
    }

    Time2 = clock();
    
    snprintf(st, sizeof(st), "OnMultLine /// Matrix Size: %d\nTime: %3.3f seconds\n\n",
         blockSize, (double)(Time2 - Time1) / CLOCKS_PER_SEC);
    cout << st;

    ofstream outputFile;
    outputFile.open("output.txt", ios::app);
    outputFile << st << endl;
    outputFile.close();

    printMatrix(matrixRes, blockSize, blockSize);
    resetMatrix(matrixRes, blockSize, blockSize);

    return;
}


// Block matrix multiplication
void OnMultBlock(double* matrixA, double* matrixB, double* matrixRes, int n, int blockSize) {

    clock_t Time1, Time2;
    char st[100];

    Time1 = clock();

    for(int ii = 0; ii < blockSize; ii += n){
        for(int jj = 0; jj < blockSize; jj += n){
            for(int kk = 0; kk < blockSize; kk += n){

                for(int i = ii; i < min(ii + n, blockSize); i++){
                    for(int k = kk; k < min(kk + n, blockSize); k++){
                        for(int j = jj; j < min(jj + n, blockSize); j++){

                            matrixRes[i*blockSize + j] +=
                                matrixA[i*blockSize + k] *
                                matrixB[k*blockSize + j];
                        }
                    }
                }

            }
        }
    }

    Time2 = clock();

    snprintf(st, sizeof(st), "OnMultBlock /// Matrix Size: %d /// Block Size: %d\nTime: %3.3f seconds\n\n",
         blockSize, n, (double)(Time2 - Time1) / CLOCKS_PER_SEC);
    cout << st;

    ofstream outputFile;
    outputFile.open("output.txt", ios::app);
    outputFile << st << endl;
    outputFile.close();

    printMatrix(matrixRes, blockSize, blockSize);
    resetMatrix(matrixRes, blockSize, blockSize);

    return;
}

void generateTests() {
    int blockSize;

    cout << "Matrix Size? ";
    cin >> blockSize;

    double *matrixA, *matrixB, *matrixRes;
    matrixA = (double *)malloc((blockSize * blockSize) * sizeof(double));
    matrixB = (double *)malloc((blockSize * blockSize) * sizeof(double));
    matrixRes = (double *)calloc(blockSize * blockSize, sizeof(double));
    generateMatrixA(matrixA, blockSize, blockSize);
    generateMatrixB(matrixB, blockSize, blockSize);

    
    OnMult(matrixA, matrixB, matrixRes, blockSize);
    OnMultLine(matrixA, matrixB, matrixRes, blockSize);
    OnMultBlock(matrixA, matrixB, matrixRes, 4, blockSize);
    //TODO: ADD OTHER ALGORITHMS


    free(matrixA);
    free(matrixB);
    free(matrixRes);

    return;
}

void menu() {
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
                cout << "Matrix Size? ";
                cin >> blockSize;
                //OnMultBlock(lin, col, blockSize);
                break;
        }

    } while (op != 0);
}

void scriptedOnMult(int numberOfSamples, char *argv[]){
    double *matrixA, *matrixB, *matrixRes;
    int blockSize;

    for(int i = 0; i<numberOfSamples; i++){
        blockSize = atoi(argv[i+1]);

        matrixA = (double *)malloc((blockSize * blockSize) * sizeof(double));
        matrixB = (double *)malloc((blockSize * blockSize) * sizeof(double));
        matrixRes = (double *)calloc(blockSize * blockSize, sizeof(double));
        generateMatrixA(matrixA, blockSize, blockSize);
        generateMatrixB(matrixB, blockSize, blockSize);

        OnMult(matrixA, matrixB, matrixRes, blockSize);

        free(matrixA);
        free(matrixB);
        free(matrixRes);
    }
}

void scriptedOnMultLine(int numberOfSamples, char *argv[]){
    double *matrixA, *matrixB, *matrixRes;
    int blockSize;

    for(int i = 0; i<numberOfSamples; i++){
        blockSize = atoi(argv[i+1]);

        matrixA = (double *)malloc((blockSize * blockSize) * sizeof(double));
        matrixB = (double *)malloc((blockSize * blockSize) * sizeof(double));
        matrixRes = (double *)calloc(blockSize * blockSize, sizeof(double));
        generateMatrixA(matrixA, blockSize, blockSize);
        generateMatrixB(matrixB, blockSize, blockSize);

        OnMultLine(matrixA, matrixB, matrixRes, blockSize);

        free(matrixA);
        free(matrixB);
        free(matrixRes);
    }
}

void scriptedOnMultBlock(int numberOfSamples, char *argv[]){
    double *matrixA, *matrixB, *matrixRes;
    int blockSize;
    int n = atoi(argv[numberOfSamples + 1]);

    if(n <= 0) {
        cout << "Incorrect usage of scripted mode: Block Size for Block Multiplication invalid (Block_Size > 0)";
        return;
    }

    for(int i = 0; i<numberOfSamples; i++){
        blockSize = atoi(argv[i+1]);

        matrixA = (double *)malloc((blockSize * blockSize) * sizeof(double));
        matrixB = (double *)malloc((blockSize * blockSize) * sizeof(double));
        matrixRes = (double *)calloc(blockSize * blockSize, sizeof(double));
        generateMatrixA(matrixA, blockSize, blockSize);
        generateMatrixB(matrixB, blockSize, blockSize);

        OnMultBlock(matrixA, matrixB, matrixRes, n, blockSize);

        free(matrixA);
        free(matrixB);
        free(matrixRes);
    }
}

void scriptedAll(int numberOfSamples, char *argv[]){
    double *matrixA, *matrixB, *matrixRes;
    int blockSize;
    int n = atoi(argv[numberOfSamples + 1]);

    if(n <= 0) {
        cout << "Incorrect usage of scripted mode: Block Size for Block Multiplication invalid (Block_Size > 0)";
        return;
    }

    for(int i = 0; i<numberOfSamples; i++){
        blockSize = atoi(argv[i+1]);

        matrixA = (double *)malloc((blockSize * blockSize) * sizeof(double));
        matrixB = (double *)malloc((blockSize * blockSize) * sizeof(double));
        matrixRes = (double *)calloc(blockSize * blockSize, sizeof(double));
        generateMatrixA(matrixA, blockSize, blockSize);
        generateMatrixB(matrixB, blockSize, blockSize);

        OnMult(matrixA, matrixB, matrixRes, blockSize);
        OnMultLine(matrixA, matrixB, matrixRes, blockSize);
        OnMultBlock(matrixA, matrixB, matrixRes, n, blockSize);

        free(matrixA);
        free(matrixB);
        free(matrixRes);
    }
}

void scripted(int argc, char *argv[]) {

    if(argc == 2){
        cout << "Incorrect usage of Scripted Mode: size1(lines=cols) <size2, size3, ...> mode(1[Normal], 2[By Line], [blockSize] 3[By Block], [blockSize] 4[All])" << endl;
        return;
    }

    int numberOfSamples;
    int mode;

    mode = atoi(argv[argc-1]);

    if(mode > 4 || mode < 1){
        cout << "Incorrect usage of Scripted Mode: Mode should be 1[Normal], 2[By Line], 3[By Block], 4[All]" << endl;
        return;
    }

    switch (mode) {
        case 1:
            numberOfSamples = argc - 2;
            scriptedOnMult(numberOfSamples, argv);
            break;
        case 2:
            numberOfSamples = argc - 2;
            scriptedOnMultLine(numberOfSamples, argv);
            break;
        case 3:
            numberOfSamples = argc - 3;
            scriptedOnMultBlock(numberOfSamples, argv);
            break;
        case 4:
            numberOfSamples = argc - 3;
            scriptedAll(numberOfSamples, argv);
            break;
    }
}

int main(int argc, char *argv[]) {
    srand(time(NULL));

    if (argc > 1) {
        scripted(argc, argv);
    }
    else {
        menu();
    }
    

    return 0;
}