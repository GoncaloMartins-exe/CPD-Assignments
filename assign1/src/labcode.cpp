#include <stdio.h>
#include <iostream>
#include <fstream>
#include <time.h>
#include <cstdlib>
#include <string>

using namespace std;

double *g_pha = NULL; // A
double *g_phb = NULL; // B
double *g_phc = NULL; // Result
int g_lin1, g_col1, g_lin2, g_col2; // Dimensions

#define SYSTEMTIME clock_t

void cleanTerminal(){
    #if defined(_WIN32) || defined(_WIN64)
        system("cls");
    #else
        system("clear");
    #endif
}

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

void printMatrix(double* matrix, int rows, int cols) {
    for (int i = 0; i<rows; i++){
        for (int j = 0; j<cols; j++){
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

            temp = 0;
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

    cout << "Result matrix: " << endl;
    for(int i = 0; i < 1; i++) {
        for(int j = 0; j < min(10, blockSize); j++)
            cout << matrixRes[j] << " ";
    }
    cout << endl;
}


// Line-by-line matrix multiplication
void OnMultLine(int m_ar, int m_br)
{
   
}


// Block matrix multiplication
void OnMultBlock(int m_ar, int m_br, int bkSize)
{
 
}

void generateTests() {
    int blockSize;

    cout << "Block Size? ";
    cin >> blockSize;

    double *matrixA, *matrixB, *matrixRes;
    matrixA = (double *)malloc((blockSize * blockSize) * sizeof(double));
    matrixB = (double *)malloc((blockSize * blockSize) * sizeof(double));
    matrixRes = (double *)malloc((blockSize * blockSize) * sizeof(double));
    generateMatrixA(matrixA, blockSize, blockSize);
    generateMatrixB(matrixB, blockSize, blockSize);

    //printMatrix(matrixB, blockSize, blockSize);

    OnMult(matrixA, matrixB, matrixRes, blockSize);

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
                OnMultBlock(lin, col, blockSize);
                break;
        }

    } while (op != 0);

    return 0;
}