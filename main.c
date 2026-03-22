#include <stdio.h>
#include <sys/types.h>
#include <unistd.h>
#include <stdlib.h>
#include <sys/wait.h>

// checks if the given number is prime
int isPrime(int num) {

    if (num < 2) return 0;
    if (num == 2) return 1;

    int i;

    // check if num is divisible by any number from 2 to square root of num
    for (i = 2; i * i <= num; i++) {
        if (num % i == 0) {
            return 0;
        }
    }
    // if not, return 1
    return 1;
}

// checks if the given number is abundant
int isAbundant(int num){
    int sum = 0;
    int i;

    // if i is a divisor of num, add it to sum
    for (i = 1; i < num; i++) {
        if (num % i == 0) {
            sum += i;
        }
    }

    // compare sum of divisors with num, return the result
    return sum > num;
}

// creates an array of random int with given size
int *createRandomArray(int size) {

    // create an array ptr
    int *arr = (int *)malloc(size * sizeof(int));
    int i;

    // fill array with random numbers between 0-194 (inclusive)
    for (i = 0; i < size; i++) {
        arr[i] = rand() % 195;
    }
    return arr;
}

// saves an array into a file, each element in a new line
void saveToFile(int *arr, int size, FILE *fp) {
    int i;

    // write every elemnt of received array to file:
    // example txt output:
    // 5
    // 10
    // 3
    // 192
    // 6
    // 13
    // ...
    for (i = 0; i < size; i++) {
        fprintf(fp, "%d\n", arr[i]);
    }
}

int main (int argc, char *argv[]) {


    // read N from input
    printf("Please enter a number: ");
    int n;
    if (scanf("%d", &n) != 1) {
        printf("Invalid input. Please enter an integer.\n");
        return 1;
    }

    if (n <= 0) {
        printf("n must be greater than 0.\n");
        return 1;
    }

    // create 2 files and write N random numbers to each file
    FILE *fp1 = fopen("File1.txt", "w");
    if (fp1 == NULL) {
    printf("Error opening file.\n");
    return 1;
    }
    int *randArray1 = createRandomArray(n);
    saveToFile(randArray1, n, fp1);
    free(randArray1); // free memory - belongs to malloc() in createRandomArray()
    fclose(fp1);

    FILE *fp2 = fopen("File2.txt", "w");
    if (fp2 == NULL) {
        printf("Error opening file.\n");
        return 1;
    }
    int *randArray2 = createRandomArray(n);
    saveToFile(randArray2, n, fp2);
    free(randArray2);
    fclose(fp2);


    int fd[4][2];
    // fd[x][0] for reading, fd[x][1] for writing
    // fd[0] -> P1 to P2
    // fd[1] -> P1 to P3
    // fd[2] -> P2 to P1
    // fd[3] -> P3 to P1

    int i;
    for (i = 0; i < 4; i++) {
        if (pipe(fd[i]) == -1) {
            perror("pipe create error");
            exit(EXIT_FAILURE);
        }
    }

    int id = fork(); // creates P2:

    if (id == 0){
        // P2:

        int count = 0;
        read(fd[0][0], &n, sizeof(int)); // read N: P3 <- P1
        FILE *fp = fopen("File1.txt", "r");
        if (fp == NULL) {
            printf("Error opening file.\n");
            return 1;
        }


        int i = 0;
        for (i = 0; i < n; i++) {
            int num;
            fscanf(fp, "%d", &num);
            if (isPrime(num)) {
                // if num is prime, increment prime number count
                count++;
            }
        }

        int results[2];

        // close unused pipes
        close(fd[0][1]);
        close(fd[1][0]);
        close(fd[1][1]);
        close(fd[2][0]);
        close(fd[3][0]);
        close(fd[3][1]);


        write(fd[2][1], &count, sizeof(int)); // write prime number count: P2 -> P1
        read(fd[0][0], &results, sizeof(results)); // read results: P2 <- P1

        close(fd[0][0]); // close read: P1 -> P2
        close(fd[2][1]); // close write: P2 -> P1
        
        if (results[0] > results[1]){
            printf("I am Child process P2: The winner is child process P2\n");
            return 0;
        }

        printf("I am Child process P2: The winner is child process P3\n");
        return 0;
    }
    else {
        // P1:
        int id2 = fork(); // creates P3:
        if (id2 == 0){
            // P3:

            int count = 0;
            read(fd[1][0], &n, sizeof(int)); // read N: P2 <- P1
            FILE *fp = fopen("File2.txt", "r");
            if (fp == NULL) {
                printf("Error opening file.\n");
                return 1;
            }


            int i = 0;
            for (i = 0; i < n; i++) {
                int num;
                fscanf(fp, "%d", &num);
                if (isAbundant(num)) {
                    // if num is abundant, increment abundant number count
                    count++;
                }
            }

            int results[2];

            // close unused pipes
            close(fd[0][0]);
            close(fd[0][1]); 
            close(fd[1][1]);
            close(fd[2][0]);
            close(fd[2][1]);


            write(fd[3][1], &count, sizeof(int)); // write abundant number count: P3 -> P1
            read(fd[1][0], &results, sizeof(results)); // read results: P1 -> P3

            close(fd[1][0]); // close read: P1 -> P3
            close(fd[3][0]); // close read: P3 -> P1
            close(fd[3][1]); // close write: P3 -> P1
            
            if (results[0] > results[1]){
                printf("I am Child process P3: The winner is child process P2\n");
                return 0;
            }

            printf("I am Child process P3: The winner is child process P3\n");
            return 0;
        }
        else {
            // P1:

            int pn, an; 
            // pn -> prime number count
            // an -> abundant number count

            // close unused pipes
            close(fd[0][0]);
            close(fd[1][0]);
            close(fd[2][1]);
            close(fd[3][1]);

            write(fd[0][1], &n, sizeof(int)); // write N: P1 -> P2
            write(fd[1][1], &n, sizeof(int)); // write N: P1 -> P3
            read(fd[2][0], &pn, sizeof(int)); // read prime number count: P2 -> P1
            read(fd[3][0], &an, sizeof(int)); // read abundant number count: P3 -> P1

            int results[2] = {pn, an};
            write(fd[0][1], results, sizeof(results)); // write results: P1 -> P2   
            write(fd[1][1], results, sizeof(results)); // write results: P1 -> P3

            wait(NULL); // wait for P2 and P3 to finish
            wait(NULL);


            close(fd[0][1]); // close write: P1 -> P2
            close(fd[1][1]); // close write: P1 -> P3
            close(fd[2][0]); // close read: P2 -> P1
            close(fd[3][0]); // close read: P3 -> P1

            printf("The number of positive integers in each file: %d\n", n);
            printf("The number of prime numbers in File1: %d\n", pn);
            printf("The number of abundant numbers in File2: %d\n", an);

            return 0;
        }
    }

    return 0;
}
