/* xmbprobe.skprx: fault-safe memory reads for the SceShell probe.
 *
 * Reading a wrong pointer from a user plugin crashes SceShell (and at boot,
 * that means stuck at the PS logo). Copying through the kernel returns an
 * error code instead, so the probe can read anything without risk. */
#include <psp2kern/kernel/modulemgr.h>
#include <psp2kern/kernel/sysmem/data_transfers.h>
#include <psp2kern/kernel/cpu.h>
#include <stdint.h>

#define XMBP_MAX 256

/* Copies len bytes (max 256) from src to dst, both in the caller's memory.
 * 0 on success, <0 if any of it isn't readable/writable. */
int xmbpRead(const void *src, void *dst, unsigned len) {
    int state, r;
    uint32_t buf[XMBP_MAX / 4];
    ENTER_SYSCALL(state);
    if (len == 0 || len > XMBP_MAX) {
        r = -1;
    } else {
        r = ksceKernelCopyFromUser(buf, src, len);
        if (r >= 0) r = ksceKernelCopyToUser(dst, buf, len);
    }
    EXIT_SYSCALL(state);
    return r < 0 ? r : 0;
}

void _start() __attribute__((weak, alias("module_start")));

int module_start(SceSize argc, const void *args) {
    (void)argc;
    (void)args;
    return SCE_KERNEL_START_SUCCESS;
}

int module_stop(SceSize argc, const void *args) {
    (void)argc;
    (void)args;
    return SCE_KERNEL_STOP_SUCCESS;
}
