#include "main.h"

int _find_sqrt(int n, int i);

/**
 * _sqrt_recursion - returns the natural square root of a number
 * @n: number to find the natural square root of
 *
 * Return: natural square root of n, or -1 if none exists
 */
int _sqrt_recursion(int n)
{
	if (n < 0)
		return (-1);

	return (_find_sqrt(n, 0));
}

/**
 * _find_sqrt - recursively searches for the natural square root of n
 * @n: target number
 * @i: current candidate root
 *
 * Return: candidate i if i * i == n, or -1 if not found
 */
int _find_sqrt(int n, int i)
{
	if (i * i == n)
		return (i);
	if (i * i > n)
		return (-1);

	return (_find_sqrt(n, i + 1));
}
