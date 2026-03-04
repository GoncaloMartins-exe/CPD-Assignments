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

void OnMult(int m_ar, int m_br) 
{
    SYSTEMTIME Time1, Time2;
    
    char st[100];
    double temp;
    int i, j, k;

    double *pha, *phb, *phc;

    pha = (double *)malloc((m_ar * m_ar) * sizeof(double));
    phb = (double *)malloc((m_br * m_br) * sizeof(double));
    phc = (double *)malloc((m_ar * m_br) * sizeof(double));

    for(i = 0; i < m_ar; i++)
        for(j = 0; j < m_ar; j++)
            pha[i*m_ar + j] = 1.0;

    for(i = 0; i < m_br; i++)
        for(j = 0; j < m_br; j++)
            phb[i*m_br + j] = (double)(i + 1);

    Time1 = clock();

    for(i = 0; i < m_ar; i++)
    {
        for(j = 0; j < m_br; j++)
        {
            temp = 0;
            for(k = 0; k < m_ar; k++)
            {    
                temp += pha[i*m_ar + k] * phb[k*m_br + j];
            }
            phc[i*m_ar + j] = temp;
        }
    }

    Time2 = clock();
    snprintf(st, sizeof(st), "Time: %3.3f seconds\n",
         (double)(Time2 - Time1) / CLOCKS_PER_SEC);
    cout << st;

    cout << "Result matrix: " << endl;
    for(i = 0; i < 1; i++)
    {
        for(j = 0; j < min(10, m_br); j++)
            cout << phc[j] << " ";
    }
    cout << endl;

    free(pha);
    free(phb);
    free(phc);
}


// Line-by-line matrix multiplication
void OnMultLine(int m_ar, int m_br)
{
   
}


// Block matrix multiplication
void OnMultBlock(int m_ar, int m_br, int bkSize)
{
 
}

void loadFile(int &lin, int &col){
    string name;
    bool success = false;
    char opt;

    do{
        cleanTerminal();
        cout << "Insert the name of the file (e.g. matrix1.txt): " << endl;
        cin >> name;

        string file_path = "dataset/" + name;
        ifstream file(file_path);

        if(file.is_open()){
            file >> g_lin1 >> g_col1;

            if(g_lin1 <=0 || g_col1 <= 0){
                cout << "Invalid number of rows or columns for the first matrix";
                file.close();
                break;
            }

            if (g_pha) free(g_pha);
            g_pha = (double *)malloc((g_lin1 * g_col1) * sizeof(double));

            for(int i = 0; i < g_lin1; i++){
                for(int j = 0; j < g_col1; j++){
                    if (!(file >> g_pha[i * g_col1 + j])){
                        cout << "Invalid format: not enough values for the first matrix.\n";
                        break;
                    }
                }
            }

            file >> g_lin2 >> g_col2;

            if(g_lin2 <=0 || g_col2 <= 0){
                cout << "Invalid number of rows or columns for the second matrix";
                file.close();
                break;
            }

            if (g_col1 != g_lin2) {
                cout << "Error: Unrealistic dimensions for multiplication (Col1 != Lin2)." << endl;
                file.close();
                break; 
            }

            if (g_phb) free(g_phb);
            g_phb = (double *)malloc((g_lin2 * g_col2) * sizeof(double));

            for(int i = 0; i < g_lin2; i++){
                for(int j = 0; j < g_col2; j++){
                    if (!(file >> g_phb[i * g_col2 + j])){
                        cout << "Invalid format: not enough values for second matrix.\n";
                        break;
                    }
                }
            }

            file.close();
            
            lin = g_lin1;
            col = g_col1;
            
            cout << "Matrices loaded successfully! \n" << endl;
            success = true;
        }
        else{
            cout << "Error!\nFile " << file_path << " not found!\n";
            cout << "Try again? (y/n): ";
            cin >> opt;
            if(opt == 'n' || opt == 'N'){
                cleanTerminal();
                break;
            }
        }

    } while (!success);
}

void generateTests() {
    int blockSize;

    cout << "Block Size? ";
    cin >> blockSize;

    double *matrixA, *matrixB;
    matrixA = (double *)malloc((blockSize * blockSize) * sizeof(double));
    matrixB = (double *)malloc((blockSize * blockSize) * sizeof(double));
    generateMatrixA(matrixA, blockSize, blockSize);
    generateMatrixB(matrixB, blockSize, blockSize);

    printMatrix(matrixB, blockSize, blockSize);

    return;
}



int main(int argc, char *argv[]) {
    srand(time(NULL));

    int lin, col, blockSize;
    int op;

    do {
        cout << "1. Import Matrix Data (External)" << endl;
        cout << "2. Multiplication" << endl;
        cout << "3. Line Multiplication" << endl;
        cout << "4. Block Multiplication" << endl;
        cout << "5. Run tests" << endl;
        cout << "0. Exit" << endl;
        cout << "Selection?: ";
        cin >> op;

        if (op == 0)
            break;

        if(op == 1){
            loadFile(lin, col);
        }

        else if(op == 5){
            generateTests();
        }

        else{
            cout << "Dimensions: lins=cols ? ";
            cin >> lin;
            col = lin;
        }

        switch (op) {
            case 2:
                OnMult(lin, col);
                break;
            case 3:
                OnMultLine(lin, col);
                break;
            case 4:
                cout << "Block Size? ";
                cin >> blockSize;
                OnMultBlock(lin, col, blockSize);
                break;
        }

    } while (op != 0);

    return 0;
}