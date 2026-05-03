/**
 * main.cpp
 * 
 * A C++ program that reads and writes a file using raw arm64 Darwin system calls.
 * No standard libraries are used.
 * 
 * For detailed documentation of the syscall journey, see JOURNEY.md.
 */

#define SYS_exit  0x2000001
#define SYS_read  0x2000003
#define SYS_write 0x2000004
#define SYS_open  0x2000005
#define SYS_close 0x2000006

#define O_RDONLY 0
#define O_WRONLY 1
#define O_CREAT  512
#define O_TRUNC  1024

// Raw syscall wrapper for 1 argument
static inline long sys_call1(long num, long arg1) {
    long ret;
    asm volatile (
        "mov x16, %1\n"
        "mov x0, %2\n"
        "svc #0x80\n"
        "mov %0, x0\n"
        : "=r"(ret)
        : "r"(num), "r"(arg1)
        : "x16", "x0"
    );
    return ret;
}

// Raw syscall wrapper for 2 arguments
static inline long sys_call2(long num, long arg1, long arg2) {
    long ret;
    asm volatile (
        "mov x16, %1\n"
        "mov x0, %2\n"
        "mov x1, %3\n"
        "svc #0x80\n"
        "mov %0, x0\n"
        : "=r"(ret)
        : "r"(num), "r"(arg1), "r"(arg2)
        : "x16", "x0", "x1"
    );
    return ret;
}

// Raw syscall wrapper for 3 arguments
static inline long sys_call3(long num, long arg1, long arg2, long arg3) {
    long ret;
    asm volatile (
        "mov x16, %1\n"
        "mov x0, %2\n"
        "mov x1, %3\n"
        "mov x2, %4\n"
        "svc #0x80\n"
        "mov %0, x0\n"
        : "=r"(ret)
        : "r"(num), "r"(arg1), "r"(arg2), "r"(arg3)
        : "x16", "x0", "x1", "x2"
    );
    return ret;
}

int main() {
    const char* filename = "raw_output.txt";
    const char* message = "Journey into the Kernel: File I/O via Raw Syscalls Success!\n";
    
    // 1. OPEN (Write mode)
    // Parameters: x0=path, x1=flags, x2=mode
    long fd = sys_call3(SYS_open, (long)filename, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd < 0) return 1;

    // 2. WRITE
    // Parameters: x0=fd, x1=buffer, x2=length
    long msg_len = 0;
    while (message[msg_len]) msg_len++;
    sys_call3(SYS_write, fd, (long)message, msg_len);

    // 3. CLOSE
    // Parameters: x0=fd
    sys_call1(SYS_close, fd);

    // 4. OPEN (Read mode)
    fd = sys_call2(SYS_open, (long)filename, O_RDONLY);
    if (fd < 0) return 2;

    // 5. READ
    // Parameters: x0=fd, x1=buffer, x2=length
    char buffer[128];
    long bytes_read = sys_call3(SYS_read, fd, (long)buffer, 128);

    // 6. CLOSE
    sys_call1(SYS_close, fd);

    // 7. WRITE TO STDOUT
    // stdout is file descriptor 1
    if (bytes_read > 0) {
        sys_call3(SYS_write, 1, (long)buffer, bytes_read);
    }

    // 8. EXIT
    // Parameters: x0=status
    sys_call1(SYS_exit, 0);

    // Should never reach here
    return 0;
}
