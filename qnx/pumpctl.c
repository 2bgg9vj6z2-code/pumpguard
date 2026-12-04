/* pumpctl - tiny client for /dev/pump.  POSIX only.
 *   pumpctl status | rate N | start | stop | clear | pressure N          */
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

int main(int argc, char **argv)
{
    const char *dev = getenv("PUMP_DEV") ? getenv("PUMP_DEV") : "/dev/pump";
    if (argc < 2) { fprintf(stderr, "usage: %s status|rate N|start|stop|clear|pressure N\n", argv[0]); return 2; }
    if (strcmp(argv[1], "status") != 0) {
        char cmd[96] = "";
        for (int i = 1; i < argc; i++) { strncat(cmd, argv[i], sizeof cmd - strlen(cmd) - 2); strncat(cmd, " ", sizeof cmd - strlen(cmd) - 1); }
        int fd = open(dev, O_WRONLY);
        if (fd < 0) { perror(dev); return 1; }
        if (write(fd, cmd, strlen(cmd)) < 0) { perror("write"); close(fd); return 1; }
        close(fd);
    }
    int fd = open(dev, O_RDONLY);
    if (fd < 0) { perror(dev); return 1; }
    char buf[1024]; ssize_t n;
    while ((n = read(fd, buf, sizeof buf)) > 0) fwrite(buf, 1, (size_t)n, stdout);
    close(fd);
    return 0;
}
