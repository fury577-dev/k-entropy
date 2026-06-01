/**
 *   _                      _
 *  | | __ ___  ___ _ __  _| |_ _ __ ___  _ __  _   _
 *  | |/ // _ \/ _ \ '_ \|  _| __| '__/ _ \| '_ \| | | |
 *  |   <|  __/  __/ | | | |_| |_| | | (_) | |_) | |_| |
 *  |_|\_\\___|\___|_| |_|\__|\__|_|  \___/| .__/ \__, |
 *                                         |_|    |___/
 *
 *  k-entropy — The Linux Kernel Cryptographic Entropy Harvester
 *  Author: 0xph4nt0m.sec (fury577-dev)
 *  Systems Logic: Invokes direct kernel CSPRNG pools via getrandom(2)
 *  and queries active entropy pool counts using ioctl(2).
 */

/* _GNU_SOURCE is defined in Makefile */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <getopt.h>
#include <sys/ioctl.h>
#include <sys/syscall.h>
#include <sys/types.h>
#include <linux/random.h>

/* Fallback for older glibc configurations lacking getrandom() symbol */
#if !defined(__GLIBC__) || (__GLIBC__ < 2) || (__GLIBC__ == 2 && __GLIBC_MINOR__ < 25)
#include <sys/syscall.h>
#if defined(SYS_getrandom)
static ssize_t getrandom(void *buf, size_t buflen, unsigned int flags) {
    return syscall(SYS_getrandom, buf, buflen, flags);
}
#else
#error "SYS_getrandom system call not defined on this architecture."
#endif
#else
#include <sys/random.h>
#endif

#define DEFAULT_BYTES 32
#define MAX_BYTES (1024 * 1024) /* 1MB limit for safety and performance */

static const char b64_table[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

/**
 * Encodes input bytes to Base64 format.
 * Returns a newly allocated null-terminated string.
 */
char *base64_encode(const unsigned char *src, size_t len, size_t *out_len) {
    size_t elen = 4 * ((len + 2) / 3);
    char *out = malloc(elen + 1);
    if (!out) {
        return NULL;
    }
    
    size_t i, j;
    for (i = 0, j = 0; i < len; i += 3) {
        uint32_t val = src[i] << 16;
        int count = 1;
        if (i + 1 < len) {
            val |= src[i + 1] << 8;
            count++;
        }
        if (i + 2 < len) {
            val |= src[i + 2];
            count++;
        }
        
        out[j++] = b64_table[(val >> 18) & 0x3F];
        out[j++] = b64_table[(val >> 12) & 0x3F];
        out[j++] = (count > 1) ? b64_table[(val >> 6) & 0x3F] : '=';
        out[j++] = (count > 2) ? b64_table[val & 0x3F] : '=';
    }
    out[j] = '\0';
    if (out_len) {
        *out_len = j;
    }
    return out;
}

/**
 * Formats and outputs the harvested bytes to stdout.
 */
void output_bytes(const unsigned char *buffer, size_t length, const char *format) {
    if (strcmp(format, "raw") == 0) {
        size_t written = fwrite(buffer, 1, length, stdout);
        if (written < length) {
            fprintf(stderr, "\n[-] Error: Failed to write raw bytes to stdout\n");
        }
    } else if (strcmp(format, "hex") == 0) {
        for (size_t i = 0; i < length; i++) {
            printf("%02x", buffer[i]);
        }
        printf("\n");
    } else if (strcmp(format, "binary") == 0) {
        for (size_t i = 0; i < length; i++) {
            for (int bit = 7; bit >= 0; bit--) {
                printf("%d", (buffer[i] >> bit) & 1);
            }
            if (i + 1 < length) printf(" ");
        }
        printf("\n");
    } else if (strcmp(format, "base64") == 0) {
        size_t b64_len;
        char *b64_str = base64_encode(buffer, length, &b64_len);
        if (b64_str) {
            printf("%s\n", b64_str);
            free(b64_str);
        } else {
            fprintf(stderr, "[-] Error: Base64 encoding allocation failed\n");
        }
    }
}

/**
 * Queries and displays active Linux kernel entropy stats.
 */
int query_entropy_diagnostics(void) {
    int fd = open("/dev/random", O_RDONLY);
    if (fd < 0) {
        fprintf(stderr, "[-] Error: Failed to open /dev/random: %s\n", strerror(errno));
        return -1;
    }
    
    int entropy_count = 0;
    if (ioctl(fd, RNDGETENTCNT, &entropy_count) < 0) {
        fprintf(stderr, "[-] Error: ioctl(RNDGETENTCNT) failed: %s\n", strerror(errno));
        close(fd);
        return -1;
    }
    close(fd);
    
    printf("\n\033[1;36m==================================================\033[0m\n");
    printf("\033[1;35m      🌌 KERNEL CRYPTOGRAPHIC ENTROPY STATUS      \033[0m\n");
    printf("\033[1;36m==================================================\033[0m\n");
    printf("  • Entropy Pool Capacity : \033[1;32m%d bits\033[0m\n", entropy_count);
    printf("  • Seeding Readiness    : %s\n", (entropy_count >= 128) ? "\033[1;32mREADY ✓\033[0m" : "\033[1;31mDEGRADED ✗\033[0m");
    printf("  • CSPRNG Source        : \033[1;33m/dev/urandom via getrandom(2)\033[0m\n");
    printf("\033[1;36m==================================================\033[0m\n\n");
    return 0;
}

/**
 * CLI Help Panel
 */
void print_help(const char *prog_name) {
    printf("Usage: %s [options]\n\n", prog_name);
    printf("Options:\n");
    printf("  -b, --bytes <N>      Number of secure random bytes to harvest (default: %d, max: %d)\n", DEFAULT_BYTES, MAX_BYTES);
    printf("  -f, --format <F>     Output format: hex | binary | base64 | raw (default: hex)\n");
    printf("  -d, --diagnose       Query active kernel entropy status metrics and exit\n");
    printf("  -h, --help           Display this elite systems help panel\n\n");
    printf("Examples:\n");
    printf("  %s -b 64 -f base64   Harvest 64 bytes and encode as Base64\n", prog_name);
    printf("  %s -d                View current kernel available entropy state\n", prog_name);
    printf("  %s -b 16 -f raw      Feed raw bytes directly to target pipes\n\n", prog_name);
}

int main(int argc, char *argv[]) {
    int opt;
    size_t byte_count = DEFAULT_BYTES;
    char format[16] = "hex";
    int diagnose_only = 0;
    
    static struct option long_options[] = {
        {"bytes",    required_argument, 0, 'b'},
        {"format",   required_argument, 0, 'f'},
        {"diagnose", no_argument,       0, 'd'},
        {"help",     no_argument,       0, 'h'},
        {0,          0,                 0,  0 }
    };
    
    while ((opt = getopt_long(argc, argv, "b:f:dh", long_options, NULL)) != -1) {
        switch (opt) {
            case 'b': {
                long val = atol(optarg);
                if (val <= 0 || val > MAX_BYTES) {
                    fprintf(stderr, "[-] Error: Invalid byte count. Must be between 1 and %d bytes.\n", MAX_BYTES);
                    return EXIT_FAILURE;
                }
                byte_count = (size_t)val;
                break;
            }
            case 'f':
                if (strcmp(optarg, "hex") != 0 && strcmp(optarg, "binary") != 0 &&
                    strcmp(optarg, "base64") != 0 && strcmp(optarg, "raw") != 0) {
                    fprintf(stderr, "[-] Error: Invalid format '%s'. Supported: hex, binary, base64, raw\n", optarg);
                    return EXIT_FAILURE;
                }
                strncpy(format, optarg, sizeof(format) - 1);
                format[sizeof(format) - 1] = '\0';
                break;
            case 'd':
                diagnose_only = 1;
                break;
            case 'h':
                print_help(argv[0]);
                return EXIT_SUCCESS;
            default:
                print_help(argv[0]);
                return EXIT_FAILURE;
        }
    }
    
    if (diagnose_only) {
        return (query_entropy_diagnostics() == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
    }
    
    /* Allocate buffer securely */
    unsigned char *buffer = malloc(byte_count);
    if (!buffer) {
        fprintf(stderr, "[-] Error: Security allocation failed for %zu bytes: %s\n", byte_count, strerror(errno));
        return EXIT_FAILURE;
    }
    
    /* Harvest bytes direct from Linux Kernel CSPRNG pool */
    size_t harvested = 0;
    while (harvested < byte_count) {
        size_t chunk = byte_count - harvested;
        /* Using GRND_NONBLOCK raises EAGAIN if entropy pool is unseeded during early boots */
        ssize_t result = getrandom(buffer + harvested, chunk, 0);
        
        if (result < 0) {
            if (errno == EINTR) {
                /* System call was interrupted by signal before random bytes were read, retry */
                continue;
            }
            fprintf(stderr, "[-] Error: Kernel getrandom(2) failed: %s\n", strerror(errno));
            free(buffer);
            return EXIT_FAILURE;
        }
        harvested += (size_t)result;
    }
    
    /* Render output according to user specifications */
    output_bytes(buffer, byte_count, format);
    
    /* Cleanse buffer memory before deallocation to prevent lingering key fragments */
    memset(buffer, 0, byte_count);
    free(buffer);
    
    return EXIT_SUCCESS;
}
