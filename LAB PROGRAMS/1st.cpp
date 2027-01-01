#include <stdio.h>
#include <ctype.h>
#include <string.h>

int main()
{
    char str[100];
    int i = 0;

    printf("Enter the expression: ");
    fgets(str, sizeof(str), stdin);

    printf("\nIdentifiers: ");

    while (str[i] != '\0')
    {
        if (isalpha(str[i]))
        {
            while (isalnum(str[i]) || str[i] == '_')
            {
                printf("%c", str[i]);
                i++;
            }
            printf(" ");
        }
        else if (isdigit(str[i]))
        {
            printf("%c", str[i]);
            i++;

            while (isdigit(str[i]))
            {
                printf("%c", str[i]);
                i++;
            }
            printf(" ");
        }
        else
        {
            if (strchr("+-*/=%", str[i]) != NULL)
                printf("\nOperator: %c", str[i]);

            i++;
        }
    }

    printf("\n");
    return 0;
}