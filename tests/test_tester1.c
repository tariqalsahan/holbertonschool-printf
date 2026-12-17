#include <stdio.h>
#include "../main.h"

/**
 * main - tester 1: checks the specifiers required by the project
 *
 * Return: Always 0
 */
int main(void)
{
	int a, b;

	a = _printf("Let's try to printf a simple sentence.\n");
	b = printf("Let's try to printf a simple sentence.\n");
	printf("[plain] mine=%d real=%d\n\n", a, b);

	a = _printf("Char:[%c]\n", 'H');
	b = printf("Char:[%c]\n", 'H');
	printf("[%%c] mine=%d real=%d\n\n", a, b);

	a = _printf("String:[%s]\n", "I am a string !");
	b = printf("String:[%s]\n", "I am a string !");
	printf("[%%s] mine=%d real=%d\n\n", a, b);

	a = _printf("Percent:[%%]\n");
	b = printf("Percent:[%%]\n");
	printf("[%%%%] mine=%d real=%d\n\n", a, b);

	a = _printf("Int:[%d] [%i]\n", -762534, 1024);
	b = printf("Int:[%d] [%i]\n", -762534, 1024);
	printf("[%%d %%i] mine=%d real=%d\n\n", a, b);

	a = _printf("Three:[%d %d %d]\n", 1, 22, 333);
	b = printf("Three:[%d %d %d]\n", 1, 22, 333);
	printf("[3 args] mine=%d real=%d\n", a, b);
	return (0);
}
