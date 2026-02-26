#include <fstream>
#include <iostream>

int main() {
    std::string file_path = "input.txt";
    std::ifstream file(file_path);

    if(!file.is_open()) {
        std::cout << "Deu ruim\n";
        return -1;
    }

    int rows1, cols1;

    file >> rows1 >> cols1;

    int matrix1[rows1][cols1];

    for(int i = 0; i < rows1; i++) {
        for(int j = 0; j < cols1; j++) {
            file >> matrix1[i][j]; 

        }
    }

    int rows2, cols2;

    file >> rows2 >> cols2;

    int matrix2[rows2][cols2];

    for(int i = 0; i < rows2; i++) {
        for(int j = 0; j < cols2; j++) {
            file >> matrix2[i][j]; 

        }
    }


    file.close();

    // Print matrices to verify
    std::cout << "Matrix 1:\n";
    for(int i = 0; i < rows1; i++) {
        for(int j = 0; j < cols1; j++) {
            std::cout << matrix1[i][j]; 

        }
        std::cout << "\n";
    }

    std::cout << "\nMatrix 2:\n";
    for(int i = 0; i < rows2; i++) {
        for(int j = 0; j < cols2; j++) {
            std::cout << matrix2[i][j]; 

        }
        std::cout << "\n";
    }

    return 0;
}