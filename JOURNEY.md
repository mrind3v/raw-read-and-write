# Technical Journey: Raw File I/O on ARM64 Darwin

This document records the implementation of a file read/write program using direct kernel traps. It bypasses all user-space libraries (Standard Library/libc) to interact directly with the macOS kernel.

## 1. Core Concept: Privilege Separation
In modern operating systems, hardware resources (SSD, Screen, Memory) are protected.
- **User Mode (EL0):** Where our application runs. It has restricted access to prevent accidental or malicious system damage.
- **Kernel Mode (EL1):** Where the OS runs. It has full authority over the hardware.

To write to a file, the process must temporarily "elevate" its privilege. This is achieved through a **System Call (Syscall)**.

## 2. Hardware Mechanism: The ARM64 Exception
On the ARM64 architecture (Apple Silicon), the bridge between User and Kernel mode is the `svc` (Supervisor Call) instruction.

### The Register Layout
Registers are small, high-speed storage slots inside the CPU. For syscalls, we use them to pass arguments:
- **x0 - x7:** Used for arguments (e.g., file descriptors, buffer addresses).
- **x16:** Stores the **Syscall Number**. This tells the CPU which specific function we want to run.
- **x0 (again):** After the call finishes, the CPU places the return value (or error code) here.

### The Trap (`svc #0x80`)
Executing `svc #0x80` triggers a **Synchronous Exception**. The CPU halts user execution, saves the current state, and jumps to a fixed location in the Kernel's memory called the **Exception Vector Table**.

## 3. The Darwin (macOS) ABI
Every OS has an Application Binary Interface (ABI) that defines how to talk to the kernel. macOS (Darwin) has two specific requirements:

1.  **The Class Offset:** Unix-style syscalls must be offset by `0x2000000`. 
    -   Example: The `write` syscall is ID `4`. For macOS, we must use `0x2000000 + 4 = 0x2000004`.
2.  **The Signature:** We use `#0x80` with the `svc` instruction. While the hardware jumps to the same location for any `svc` call, the kernel inspects the instruction opcode. The `#0x80` acts as a signature confirming this is a standard Unix syscall request.

## 4. Operational Flow: Step-by-Step

### Phase A: Writing to File
1.  **Open:** We load the filename address into `x0` and the flags (Write/Create) into `x1`. We set `x16` to `0x2000005` (open) and call `svc`. The kernel returns a **File Descriptor** (a unique ID) in `x0`.
2.  **Write:** We move the File Descriptor to `x0`, the data address to `x1`, and the length to `x2`. We set `x16` to `0x2000004` (write) and call `svc`.
3.  **Close:** We move the File Descriptor to `x0`, set `x16` to `0x2000006` (close), and call `svc`.

### Phase B: Reading and Outputting
1.  **Open:** Re-open the file in Read-Only mode (`0x2000005`).
2.  **Read:** Call `0x2000003` (read) to pull data into a local char array (buffer).
3.  **STDOUT:** To print to the terminal, we use the `write` syscall again, but use File Descriptor `1` (the standard ID for the console output).

## 5. Implementation Hurdles
- **No libc:** Because headers like `<string.h>` were forbidden, I had to manually calculate string lengths using pointer arithmetic (`while(str[i]) i++`).
- **Inline Assembly:** I used `asm volatile` blocks in C++ to prevent the compiler from optimizing away the register movements. This ensures the CPU sees exactly the instructions required for the syscall.
- **Register Clobbering:** The compiler must be told that `x0`, `x1`, `x2`, and `x16` will be modified by the kernel, preventing "use-after-modify" bugs in the surrounding C++ code.
