#include <iostream>
#include <unistd.h>
#include <sys/wait.h>
#include <vector>
#include <cstring>
#include <cstdlib>

int main() {
    int pipe_MA[2];
    int pipe_AP[2];
    int pipe_PS[2];

    if (pipe(pipe_MA) == -1 || pipe(pipe_AP) == -1 || pipe(pipe_PS) == -1) {
        perror("pipe");
        return 1;
    }

    std::vector<pid_t> children;

    pid_t pidS = fork();
    if (pidS == 0) {
        dup2(pipe_PS[0], STDIN_FILENO);
        close(pipe_PS[0]); close(pipe_PS[1]);
        close(pipe_AP[0]); close(pipe_AP[1]);
        close(pipe_MA[0]); close(pipe_MA[1]);
        execl("./processS", "processS", (char*)nullptr);
        perror("execl processS");
        _exit(1);
    }
    children.push_back(pidS);
    close(pipe_PS[0]);

    pid_t pidP = fork();
    if (pidP == 0) {
        dup2(pipe_AP[0], STDIN_FILENO);
        dup2(pipe_PS[1], STDOUT_FILENO);
        close(pipe_AP[0]); close(pipe_AP[1]);
        close(pipe_PS[0]); close(pipe_PS[1]);
        close(pipe_MA[0]); close(pipe_MA[1]);
        execl("./processP", "processP", (char*)nullptr);
        perror("execl processP");
        _exit(1);
    }
    children.push_back(pidP);
    close(pipe_AP[0]); close(pipe_PS[1]);

    pid_t pidA = fork();
    if (pidA == 0) {
        dup2(pipe_MA[0], STDIN_FILENO);
        dup2(pipe_AP[1], STDOUT_FILENO);
        close(pipe_MA[0]); close(pipe_MA[1]);
        close(pipe_AP[0]); close(pipe_AP[1]);
        close(pipe_PS[0]); close(pipe_PS[1]);
        execl("./processA", "processA", (char*)nullptr);
        perror("execl processA");
        _exit(1);
    }
    children.push_back(pidA);
    close(pipe_MA[0]); close(pipe_AP[1]);

    const char* input = "1 2 3 4 5\n";
    write(pipe_MA[1], input, strlen(input));
    close(pipe_MA[1]);

    for (pid_t pid : children) {
        int status;
        waitpid(pid, &status, 0);
    }

    std::cout << "All processes completed.\n";
    return 0;
}