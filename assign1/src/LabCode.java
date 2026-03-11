import java.util.ArrayList;
import java.util.List;

public class LabCode {

    public static void generateMatrixA(double[] matrix, int rows, int cols) {
        for (int i = 0; i < rows; i++) {
            for (int j = 0; j < cols; j++) {
                matrix[i * cols + j] = 1.0;
            }
        }
    }

    public static void generateMatrixB(double[] matrix, int rows, int cols) {
        for (int i = 0; i < rows; i++) {
            for (int j = 0; j < cols; j++) {
                matrix[i * cols + j] = (double) (i + 1);
            }
        }
    }

    public static void resetMatrix(double[] matrix, int rows, int cols) {
        for (int i = 0; i < rows; i++) {
            for (int j = 0; j < cols; j++) {
                matrix[i * cols + j] = 0.0;
            }
        }
    }

    public static void printMatrix(double[] matrix, int rows, int cols) {
        for (int i = 0; i < 1; i++) {
            for (int j = 0; j < Math.min(10, cols); j++) {
                System.out.print(matrix[i * cols + j] + " ");
            }
            System.out.println();
            System.out.println();
        }
    }

    public static void onMult(double[] matrixA, double[] matrixB, double[] matrixRes, int matrixSize) {
        double temp;
        long time1 = System.nanoTime();

        for (int i = 0; i < matrixSize; i++) {
            for (int j = 0; j < matrixSize; j++) {
                temp = 0.0;
                for (int k = 0; k < matrixSize; k++) {
                    temp += matrixA[i * matrixSize + k] * matrixB[k * matrixSize + j];
                }
                matrixRes[i * matrixSize + j] = temp;
            }
        }

        long time2 = System.nanoTime();
        double seconds = (time2 - time1) / 1_000_000_000.0;

        System.out.printf("OnMult /// Matrix Size: %d%n", matrixSize);
        System.out.printf("Time: %.6f seconds%n%n", seconds);

        printMatrix(matrixRes, matrixSize, matrixSize);
        resetMatrix(matrixRes, matrixSize, matrixSize);
    }

    public static void onMultLine(double[] matrixA, double[] matrixB, double[] matrixRes, int matrixSize) {
        long time1 = System.nanoTime();

        for (int i = 0; i < matrixSize; i++) {
            for (int k = 0; k < matrixSize; k++) {
                for (int j = 0; j < matrixSize; j++) {
                    matrixRes[i * matrixSize + j] +=
                        matrixA[i * matrixSize + k] * matrixB[k * matrixSize + j];
                }
            }
        }

        long time2 = System.nanoTime();
        double seconds = (time2 - time1) / 1_000_000_000.0;

        System.out.printf("OnMultLine /// Matrix Size: %d%n", matrixSize);
        System.out.printf("Time: %.6f seconds%n%n", seconds);

        printMatrix(matrixRes, matrixSize, matrixSize);
        resetMatrix(matrixRes, matrixSize, matrixSize);
    }

    public static void onMultBlock(double[] matrixA, double[] matrixB, double[] matrixRes, int blockSize, int matrixSize) {
        long time1 = System.nanoTime();

        for (int ii = 0; ii < matrixSize; ii += blockSize) {
            for (int jj = 0; jj < matrixSize; jj += blockSize) {
                for (int kk = 0; kk < matrixSize; kk += blockSize) {
                    for (int i = ii; i < Math.min(ii + blockSize, matrixSize); i++) {
                        for (int k = kk; k < Math.min(kk + blockSize, matrixSize); k++) {
                            for (int j = jj; j < Math.min(jj + blockSize, matrixSize); j++) {
                                matrixRes[i * matrixSize + j] +=
                                    matrixA[i * matrixSize + k] * matrixB[k * matrixSize + j];
                            }
                        }
                    }
                }
            }
        }

        long time2 = System.nanoTime();
        double seconds = (time2 - time1) / 1_000_000_000.0;

        System.out.printf("OnMultBlock /// Matrix Size: %d /// Block Size: %d%n", matrixSize, blockSize);
        System.out.printf("Time: %.6f seconds%n%n", seconds);

        printMatrix(matrixRes, matrixSize, matrixSize);
        resetMatrix(matrixRes, matrixSize, matrixSize);
    }

    private static double[] createMatrix(int matrixSize) {
        return new double[matrixSize * matrixSize];
    }

    public static void runNormal(int matrixSize) {
        double[] matrixA = createMatrix(matrixSize);
        double[] matrixB = createMatrix(matrixSize);
        double[] matrixRes = createMatrix(matrixSize);

        generateMatrixA(matrixA, matrixSize, matrixSize);
        generateMatrixB(matrixB, matrixSize, matrixSize);

        onMult(matrixA, matrixB, matrixRes, matrixSize);
    }

    public static void runLine(int matrixSize) {
        double[] matrixA = createMatrix(matrixSize);
        double[] matrixB = createMatrix(matrixSize);
        double[] matrixRes = createMatrix(matrixSize);

        generateMatrixA(matrixA, matrixSize, matrixSize);
        generateMatrixB(matrixB, matrixSize, matrixSize);

        onMultLine(matrixA, matrixB, matrixRes, matrixSize);
    }

    public static void runBlock(int matrixSize, int blockSize) {
        if (blockSize <= 0) {
            System.err.println("Invalid block size: " + blockSize);
            System.exit(1);
        }

        double[] matrixA = createMatrix(matrixSize);
        double[] matrixB = createMatrix(matrixSize);
        double[] matrixRes = createMatrix(matrixSize);

        generateMatrixA(matrixA, matrixSize, matrixSize);
        generateMatrixB(matrixB, matrixSize, matrixSize);

        onMultBlock(matrixA, matrixB, matrixRes, blockSize, matrixSize);
    }

    public static List<Integer> parseSizes(String[] args, int startIndex) {
        List<Integer> sizes = new ArrayList<>();

        for (int i = startIndex; i < args.length; i++) {
            int value = Integer.parseInt(args[i]);
            if (value <= 0) {
                System.err.println("Invalid matrix size: " + args[i]);
                System.exit(1);
            }
            sizes.add(value);
        }

        return sizes;
    }

    public static void printUsage() {
        System.err.println("Usage:");
        System.err.println("  java LabCode normal <size1> <size2> ...");
        System.err.println("  java LabCode line   <size1> <size2> ...");
        System.err.println("  java LabCode block  <blockSize> <size1> <size2> ...");
    }

    public static void main(String[] args) {
        if (args.length < 2) {
            printUsage();
            System.exit(1);
        }

        String command = args[0];

        if (command.equals("normal")) {
            List<Integer> sizes = parseSizes(args, 1);
            for (int size : sizes) {
                runNormal(size);
            }
            return;
        }

        if (command.equals("line")) {
            List<Integer> sizes = parseSizes(args, 1);
            for (int size : sizes) {
                runLine(size);
            }
            return;
        }

        if (command.equals("block")) {
            if (args.length < 3) {
                printUsage();
                System.exit(1);
            }

            int blockSize = Integer.parseInt(args[1]);
            if (blockSize <= 0) {
                System.err.println("Invalid block size: " + args[1]);
                System.exit(1);
            }

            List<Integer> sizes = parseSizes(args, 2);
            for (int size : sizes) {
                runBlock(size, blockSize);
            }
            return;
        }

        printUsage();
        System.exit(1);
    }
}