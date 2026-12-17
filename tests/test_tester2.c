#include <limits.h>
#include <stdio.h>
#include "../main.h"

/**
 * main - tester 2: edge cases and malformed format strings
 *
 * Return: Always 0
 */
int main(void)
{
	int a, b;

	a = _printf(NULL);
	printf("[NULL format] mine=%d\n\n", a);

	a = _printf("");
	b = printf("");
	printf("[empty] mine=%d real=%d\n\n", a, b);

	a = _printf("[%d] [%d] [%d]\n", INT_MIN, INT_MAX, 0);
	b = printf("[%d] [%d] [%d]\n", INT_MIN, INT_MAX, 0);
	printf("[limits] mine=%d real=%d\n\n", a, b);

	a = _printf("Unknown:[%r]\n");
	b = printf("Unknown:[%r]\n");
	printf("[%%r] mine=%d real=%d\n\n", a, b);

	a = _printf("abc %c def\n", 'x');
	printf("\n[partial] mine=%d\n\n", a);

	a = _printf("Long:[%ld]\n", 5L);
	b = printf("Long:[%ld]\n", 5L);
	printf("\n[%%ld] mine=%d real=%d\n\n", a, b);

	fflush(stdout);
	a = _printf("hello%");
	printf("\n[trailing %%] mine=%d\n", a);
	return (0);
}
