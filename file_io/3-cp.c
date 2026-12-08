#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include "main.h"

#define BUFFER_SIZE 1024

/**
 * close_fd - closes a file descriptor and exits on failure
 * @fd: the file descriptor to close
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
 * error_exit - prints an error message, closes descriptors and exits
 * @code: exit code (98 for read errors, 99 for write errors)
 * @name: name of the file that caused the error
 * @fd_from: source file descriptor, or -1 if not opened
 * @fd_to: destination file descriptor, or -1 if not opened
 */
void error_exit(int code, char *name, int fd_from, int fd_to)
{
	if (code == 98)
		dprintf(STDERR_FILENO, "Error: Can't read from file %s\n",
			name);
	else
		dprintf(STDERR_FILENO, "Error: Can't write to %s\n", name);
	if (fd_from != -1)
		close_fd(fd_from);
	if (fd_to != -1)
		close_fd(fd_to);
	exit(code);
}

/**
 * main - copies the content of a file to another file
 * @argc: number of arguments
 * @argv: array of arguments
 *
 * Return: 0 on success, exits with 97, 98, 99 or 100 on failure
 */
int main(int argc, char *argv[])
{
	int fd_from, fd_to;
	ssize_t n_read, n_written;
	char buffer[BUFFER_SIZE];

	if (argc != 3)
	{
		dprintf(STDERR_FILENO, "Usage: cp file_from file_to\n");
		exit(97);
	}
	fd_from = open(argv[1], O_RDONLY);
	if (fd_from == -1)
		error_exit(98, argv[1], -1, -1);
	fd_to = open(argv[2], O_CREAT | O_WRONLY | O_TRUNC, 0664);
	if (fd_to == -1)
		error_exit(99, argv[2], fd_from, -1);
	while ((n_read = read(fd_from, buffer, BUFFER_SIZE)) > 0)
	{
		n_written = write(fd_to, buffer, n_read);
		if (n_written == -1 || n_written != n_read)
			error_exit(99, argv[2], fd_from, fd_to);
	}
	if (n_read == -1)
		error_exit(98, argv[1], fd_from, fd_to);
	close_fd(fd_from);
	close_fd(fd_to);
	return (0);
}
