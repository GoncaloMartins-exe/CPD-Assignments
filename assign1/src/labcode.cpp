#include <stdio.h>
#include <iostream>
#include <fstream>
#include <iomanip>
#include <time.h>
#include <cstdlib>
#include <string>

using namespace std;

#define SYSTEMTIME clock_t

void cleanTerminal(){
    #if defined(_WIN32) || defined(_WIN64)
        system("cls");
    #else
        system("clear");
    #endif
}

void OnMult(int m_ar, int m_br) 
{
    SYSTEMTIME Time1, Time2;
    
    char st[100];
    double temp;
    int i, j, k;

    double *pha, *phb, *phc;

    pha = (double *)malloc((m_ar * m_ar) * sizeof(double));
    phb = (double *)malloc((m_ar * m_ar) * sizeof(double));
    phc = (double *)malloc((m_ar * m_ar) * sizeof(double));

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

void loadFile(int &lin, int &col, int &blockSize){
    string name;
    ifstream file;
    bool success = false;
    char opt;

    do{
        cleanTerminal();
        cout << "Insert the name of the file (e.g. matrix1.csv)" << endl;
        cin >> name;

        string file_path = "dataset/" + name;
        std::ifstream file(file_path);

        if(file.is_open()){
            int rows1, cols1;

            file >> rows1 >> cols1;

            if(rows1 <=0 || cols1 <= 0){
                cout << "Invalid number of rows or columns for the first matrix";
                break;
            }

            int matrix1[rows1][cols1];

            for (int i = 0; i < rows1; i++) {
                for (int j = 0; j < cols1; j++) {
                    if (!(file >> matrix1[i][j])) {
                        cout << "Invalid format: not enough values for the first matrix.\n";
                        break;
                    }
                }
            }

            int rows2, cols2;

            file >> rows2 >> cols2;

            if(rows2 <=0 || cols2 <= 0){
                cout << "Invalid number of rows or columns for the second matrix";
                break;
            }

            int matrix2[rows2][cols2];

            for (int i = 0; i < rows2; i++) {
                for (int j = 0; j < cols2; j++) {
                    if (!(file >> matrix2[i][j])) {
                        cout << "Invalid format: not enough values for second matrix.\n";
                        break;
                    }
                }
            }

            file.close();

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



int main(int argc, char *argv[])
{
    int lin, col, blockSize;
    int op;

    do {
        cout << "1. Import Matrix Data (External)" << endl;
        cout << "2. Multiplication" << endl;
        cout << "3. Line Multiplication" << endl;
        cout << "4. Block Multiplication" << endl;
        cout << "0. Exit" << endl;
        cout << "Selection?: ";
        cin >> op;

        if (op == 0)
            break;

        if(op == 1){
            loadFile(lin, col, blockSize);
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