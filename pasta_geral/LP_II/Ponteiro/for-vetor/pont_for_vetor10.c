
#include <stdio.h>
#include <stdlib.h>
int main()
{
    int v1[5];
    int *v2[5];
    int i;
    
    printf("Digite a cadeia de 5 numeros para o vetor 1:\n");
    for (i=0;i<5;i++){
        scanf("%d", &v1[i]);
    }
    for(i=0;i<5;i++){
        v2[i]=&v1[i];
    }
    
    for(i=0;i<5;i++){
        printf("%d° digito do vetor 1: %d\n", i+1, v1[i]);
    }
    printf("\n");
    printf("\n");
    
    for(i=0;i<5;i++){
        printf("%d° digito do vetor 2: %d\n", i+1, *v2[i]);
    }
    
    **v2+=100;

    printf("\n");
    for(i=0;i<5;i++){
        printf("%d° digito do vetor 1: %d\n", i+1, v1[i]);
    }
    return 0;
}