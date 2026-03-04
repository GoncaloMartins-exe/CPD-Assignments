#include <stdio.h>
#include <iostream>
#include <fstream>
#include <iomanip>
#include <time.h>
#include <cstdlib>
#include <string>

using namespace std;

double *pha = NULL; // A
double *phb = NULL; // B
double *phc = NULL; // Result

#define SYSTEMTIME clock_t

void MatrixCreate(int m_ar, int m_br){
    pha = (double *)malloc((m_ar * m_ar) * sizeof(double));
    phb = (double *)malloc((m_ar * m_ar) * sizeof(double));
    phc = (double *)malloc((m_ar * m_ar) * sizeof(double));

    for(int i = 0; i < m_ar; i++)        
        for(int j = 0; j < m_ar; j++)
            pha[i*m_ar + j] = 1.0;

    for(int i = 0; i < m_br; i++)
        for(int j = 0; j < m_br; j++)
            phb[i*m_br + j] = (double)(i + 1);
}

void PrintMatrix(int m_br){
    cout << "Result matrix: " << endl;
    for(int i = 0; i < 1; i++)
    {
        for(int j = 0; j < min(10, m_br); j++)
            cout << phc[j] << " ";
    }
    cout << endl;
}

// Classic matrix multiplication (Line-column)
void OnMult(int m_ar, int m_br) 
{
    SYSTEMTIME Time1, Time2;
    char st[100];
    double temp;

    MatrixCreate(m_ar, m_br);

    Time1 = clock();

    for(int i = 0; i < m_ar; i++)
    {
        for(int j = 0; j < m_br; j++)
        {
            temp = 0;
            for(int k = 0; k < m_ar; k++)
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

    PrintMatrix(m_br);

    free(pha);
    pha = NULL;
    free(phb);
    phb = NULL;
    free(phc);
    phc = NULL;
}


// Line-by-line matrix multiplication
void OnMultLine(int m_ar, int m_br)
{
    SYSTEMTIME Time1, Time2;
    char st[100];
    double temp;

    MatrixCreate(m_ar, m_br);

    Time1 = clock();

    for(int i = 0; i < m_ar; i++)
    {
        for(int k = 0; k < m_ar; k++)
        {
            for(int j = 0; j < m_ar; j++)
            {    
                phc[i * m_ar + j] += pha[i * m_ar + k] * phb[k * m_br + j];
            }
        }
    }

    Time2 = clock();
    snprintf(st, sizeof(st), "Time: %3.3f seconds\n",
         (double)(Time2 - Time1) / CLOCKS_PER_SEC);
    cout << st;

    PrintMatrix(m_br);

    free(pha);
    pha = NULL;
    free(phb);
    phb = NULL;
    free(phc);
    phc = NULL;
}


// Block matrix multiplication
void OnMultBlock(int m_ar, int m_br, int bkSize)
{
    SYSTEMTIME Time1, Time2;
    char st[100];
    double temp;

    MatrixCreate(m_ar, m_br);

    Time1 = clock();

    for(int i = 0; i < m_ar; i += bkSize){
        for(int k = 0; k < m_ar; k += bkSize){
            for(int j = 0; j < m_br; j += bkSize){
                // next step
            }
        }
    }

    Time2 = clock();
    snprintf(st, sizeof(st), "Time: %3.3f seconds\n",
         (double)(Time2 - Time1) / CLOCKS_PER_SEC);
    cout << st;

    PrintMatrix(m_br);

    free(pha);
    pha = NULL;
    free(phb);
    phb = NULL;
    free(phc);
    phc = NULL;
}

int main(int argc, char *argv[])
{
    int lin, col, blockSize;
    int op;

    do {
        /*
        1. Multiplication
        2. Line Multiplication
        3. Block Multiplication
        0. Exit
        */
        cin >> op;

        if (op == 0)
            break;

        //Dimensions: lins=cols
        cin >> lin;
        col = lin;

        switch (op) {
            case 1:
                OnMult(lin, col);
                break;
            case 2:
                OnMultLine(lin, col);
                break;
            case 3:
                //Block Size
                cin >> blockSize;
                OnMultBlock(lin, col, blockSize);
                break;
        }

    } while (op != 0);

    return 0;
}