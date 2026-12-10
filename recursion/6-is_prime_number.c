#include "main.h"

int _check_prime(int n, int d);

/**
 * is_prime_number - checks if an integer is a prime number
 * @n: integer to check
 *
 * Return: 1 if n is a prime number, 0 otherwise
 */
int is_prime_number(int n)
{
	if (n <= 1)
		return (0);

	return (_check_prime(n, 2));
}

/**
 * _check_prime - recursively checks if n has any divisor starting from d
 * @n: number to check
 * @d: current divisor candidate
 *
 * Return: 1 if prime, 0 if divisible by d
 */
int _check_prime(int n, int d)
{
	if (n % d == 0)
		return (0);
	if (d * d > n)
		return (1);

	return (_check_prime(n, d + 1));
}
