#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#define BUF_SIZE 1024

/**
 * close_fd - closes a file descriptor and exits with 100 on failure
 * @fd: file descriptor to close
 */
void close_fd(int fd)
{
	if (close(fd) == -1)
	{
		dprintf(STDERR_FILENO, "Error: Can't close fd %d\n", fd);
		exit(100);
	}
}

/**
 * copy_fd - copies data from fd_from to fd_to using a 1024-byte buffer
 * @fd_from: source file descriptor
 * @fd_to: destination file descriptor
 * @file_from: source filename for error messages
 * @file_to: destination filename for error messages
 */
void copy_fd(int fd_from, int fd_to, char *file_from, char *file_to)
{
	char buf[BUF_SIZE];
	ssize_t r, w, total;

	while ((r = read(fd_from, buf, BUF_SIZE)) > 0)
	{
		total = 0;
		while (total < r)
		{
			w = write(fd_to, buf + total, r - total);
			if (w <= 0)
			{
				close_fd(fd_from);
				close_fd(fd_to);
				dprintf(STDERR_FILENO, "Error: Can't write to %s\n", file_to);
				exit(99);
			}
			total += w;
		}
	}
	if (r == -1)
	{
		close_fd(fd_from);
		close_fd(fd_to);
		dprintf(STDERR_FILENO, "Error: Can't read from file %s\n", file_from);
		exit(98);
	}
}

/**
 * main - copies the content of a file to another file
 * @ac: number of arguments
 * @av: array of arguments
 *
 * Return: 0 on success
 */
int main(int ac, char **av)
{
	int fd_from, fd_to;

	if (ac != 3)
	{
		dprintf(STDERR_FILENO, "Usage: cp file_from file_to\n");
		exit(97);
	}
	fd_from = open(av[1], O_RDONLY);
	if (fd_from == -1)
	{
		dprintf(STDERR_FILENO, "Error: Can't read from file %s\n", av[1]);
		exit(98);
	}
	fd_to = open(av[2], O_CREAT | O_WRONLY | O_TRUNC, 0664);
	if (fd_to == -1)
	{
		close_fd(fd_from);
		dprintf(STDERR_FILENO, "Error: Can't write to %s\n", av[2]);
		exit(99);
	}
	copy_fd(fd_from, fd_to, av[1], av[2]);
	close_fd(fd_from);
	close_fd(fd_to);
	return (0);
}
