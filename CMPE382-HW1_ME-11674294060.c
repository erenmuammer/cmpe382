// CMPE382 Operating Systems - HW1
// Muammer Eren - 11674294060
// fork() and pipe() IPC program

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <time.h>

#define MAX_RANGE 160   // 060 + 100

// checks if number is prime
int isPrime(int n){
    int i;
    if(n < 2) return 0;
    if(n == 2) return 1;
    if(n % 2 == 0) return 0;
    for(i = 3; i * i <= n; i += 2){
        if(n % i == 0)
            return 0;
    }
    return 1;
}

// checks if number is abundant
// abundant = sum of proper divisors > number itself
int isAbundant(int n){
    int i, sum = 0;
    if(n < 2) return 0;
    for(i = 1; i <= n/2; i++){
        if(n % i == 0)
            sum = sum + i;
    }
    return (sum > n) ? 1 : 0;
}

int main(){
    int N, i, num;
    int pn, an;         // prime count and abundant count
    int other;          // the other childs count
    FILE *fp;
    pid_t pid1, pid2;

    // we need 4 pipes for bidirectional communication
    // p1: parent writes to P2, p2: P2 writes to parent
    // p3: parent writes to P3, p4: P3 writes to parent
    int p1[2], p2[2], p3[2], p4[2];

    printf("Enter the number of integers (N): ");
    scanf("%d", &N);

    srand(time(NULL));

    // create File1 with random numbers
    fp = fopen("File1", "w");
    for(i = 0; i < N; i++){
        fprintf(fp, "%d\n", rand() % (MAX_RANGE + 1));
    }
    fclose(fp);

    // create File2
    fp = fopen("File2", "w");
    for(i = 0; i < N; i++){
        fprintf(fp, "%d\n", rand() % (MAX_RANGE + 1));
    }
    fclose(fp);

    // create pipes before forking
    if(pipe(p1) == -1 || pipe(p2) == -1 || pipe(p3) == -1 || pipe(p4) == -1){
        printf("pipe error\n");
        return 1;
    }

    pid1 = fork();  // create child P2

    if(pid1 < 0){
        printf("fork error\n");
        return 1;
    }

    if(pid1 == 0){
        // --- child P2 ---
        // close the ends we dont need
        close(p1[1]); close(p2[0]);
        close(p3[0]); close(p3[1]);
        close(p4[0]); close(p4[1]);

        // get N from parent through pipe
        read(p1[0], &N, sizeof(int));

        // open File1 and count primes
        fp = fopen("File1", "r");
        pn = 0;
        for(i = 0; i < N; i++){
            fscanf(fp, "%d", &num);
            if(isPrime(num))
                pn++;
        }
        fclose(fp);

        // send prime count back to parent
        write(p2[1], &pn, sizeof(int));

        // now get the other childs count from parent
        read(p1[0], &other, sizeof(int));

        // compare and print winner
        if(pn >= other)
            printf("I am Child process P2: The winner is child process P2\n");
        else
            printf("I am Child process P2: The winner is child process P3\n");

        close(p1[0]); close(p2[1]);
        exit(0);
    }

    pid2 = fork();  // create child P3

    if(pid2 < 0){
        printf("fork error\n");
        return 1;
    }

    if(pid2 == 0){
        // --- child P3 ---
        close(p3[1]); close(p4[0]);
        close(p1[0]); close(p1[1]);
        close(p2[0]); close(p2[1]);

        // get N from parent
        read(p3[0], &N, sizeof(int));

        // open File2 and count abundant numbers
        fp = fopen("File2", "r");
        an = 0;
        for(i = 0; i < N; i++){
            fscanf(fp, "%d", &num);
            if(isAbundant(num))
                an++;
        }
        fclose(fp);

        // send abundant count to parent
        write(p4[1], &an, sizeof(int));

        // receive the other childs result
        read(p3[0], &other, sizeof(int));

        if(an >= other)
            printf("I am Child process P3: The winner is child process P3\n");
        else
            printf("I am Child process P3: The winner is child process P2\n");

        close(p3[0]); close(p4[1]);
        exit(0);
    }

    // --- parent process P1 ---
    // close unused ends
    close(p1[0]); close(p2[1]);
    close(p3[0]); close(p4[1]);

    // send N to both children
    write(p1[1], &N, sizeof(int));
    write(p3[1], &N, sizeof(int));

    // receive results from children
    read(p2[0], &pn, sizeof(int));   // prime count from P2
    read(p4[0], &an, sizeof(int));   // abundant count from P3

    // now share each childs result with the other
    write(p1[1], &an, sizeof(int));  // send P3s count to P2
    write(p3[1], &pn, sizeof(int));  // send P2s count to P3

    close(p1[1]); close(p2[0]);
    close(p3[1]); close(p4[0]);

    // wait for children to finish
    wait(NULL);
    wait(NULL);

    printf("The number of positive integers in each file: %d\n", N);
    printf("The number of prime numbers in File1: %d\n", pn);
    printf("The number of abundant numbers in File2: %d\n", an);

    return 0;
}
