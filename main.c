/*
 * Test file for Hamburger device driver
 */

#include <errno.h>
#include <fcntl.h> 
#include <string.h>
#include <termios.h>
#include <unistd.h>
#include <stdio.h>

#define BUF_LEN 512

int main()
{
    char buf[BUF_LEN];
    int fd = open("/dev/hamburger", O_RDWR);
    if (fd < 0)
    {
        perror("Error opening device");
        return -1;
    }
    ssize_t size = read(fd, buf, BUF_LEN);
    if (size < 0)
    {
        perror("Error reading from device");
        return -1;
    }

    printf("Read %d bytes:\n%s\n", size, buf);

    char writeBuf[] = "Hello World";
    size = write(fd, writeBuf, sizeof(writeBuf));
    if (size < 0)
    {
        perror("Error writing to device");
        return -1;
    }

    printf("Wrote %d bytes\n%s\n\n", size, writeBuf);

    size = read(fd, buf, BUF_LEN);
    if (size < 0)
    {
        perror("Error reading from device");
        return -1;
    }

    printf("Read %d bytes:\n%s\n", size, buf);

    return 0;
}