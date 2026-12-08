#include "main.h"

/**
 * check_divisor - checks if n has a divisor between i and sqrt(n)
 * @n: the number
 * @i: the current divisor
 *
 * Return: 1 if n is prime, 0 otherwise
 */
int check_divisor(int n, int i)
{
	if ((long)i * i > n)
		return (1);
	if (n % i == 0)
		return (0);
	return (check_divisor(n, i + 1));
}

/**
 * is_prime_number - checks if an integer is a prime number
 * @n: the number
 *
 * Return: 1 if n is a prime number, 0 otherwise
 */
int is_prime_number(int n)
{
	if (n < 2)
		return (0);
	return (check_divisor(n, 2));
}
