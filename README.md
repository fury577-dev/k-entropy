# 🌌 k-entropy
### High-Performance Linux Kernel Cryptographic Entropy Harvester

```text
  _                      _
 | | __ ___  ___ _ __  _| |_ _ __ ___  _ __  _   _
 | |/ // _ \/ _ \ '_ \|  _| __| '__/ _ \| '_ \| | | |
 |   <|  __/  __/ | | | |_| |_| | | (_) | |_) | |_| |
 |_|\_\\___|\___|_| |_|\__|\__|_|  \___/| .__/ \__, |
                                        |_|    |___/
```

`k-entropy` is a lightweight, low-level command-line utility written in C that harvests true hardware-backed cryptographic entropy directly from the Linux kernel. It bypasses user-space abstractions and high-level wrappers to interface natively with the kernel's CSPRNG pool and query available entropy stats in real-time.

---

## 🔬 Systems Architecture

`k-entropy` operates on the boundary between user space and kernel space, leveraging native POSIX system calls and driver control gates:

```mermaid
graph TD
    UserSpace[User Space: k-entropy CLI] -- ioctl RNDGETENTCNT --> RandomDev[Kernel: /dev/random]
    UserSpace -- getrandom system call --> CSPRNG[Kernel: CSPRNG Pool]
    RandomDev -- Read Entropy Bits Count --> UserSpace
    CSPRNG -- Harvest Cryptographic Bytes --> UserSpace
    UserSpace -- Output Streams --> Output[Hex / Base64 / Binary / Raw Pipe]
```

1. **Direct System Call**: Bypasses traditional `/dev/urandom` file operations to invoke the modern `getrandom(2)` system call directly, preventing file descriptor exhaustion attacks.
2. **Entropy Diagnostics**: Interrogates the `/dev/random` character device driver using `ioctl(2)` control gates with the `RNDGETENTCNT` request flag, outputting the exact available bit count in the kernel's entropy pool.
3. **Memory Cleansing**: Implements rigorous security hygiene by using `memset` to zero-out the buffer memory before free/deallocation, permanently erasing traces of harvested random keys.

---

## 🛠️ Build & Installation

To compile `k-entropy` on any modern Linux distribution (Arch, Debian, etc.), clone this laboratory and compile via the provided strict `Makefile`:

```bash
# Clone and enter directory
cd labs/k-entropy

# Compile with strict warnings (-Wall -Wextra -Werror) and high optimization (-O3)
make

# Verify the compiled binary
./k-entropy --help
```

To clean compiled object files and binaries:
```bash
make clean
```

---

## ⚙️ Command-Line Interface

```text
Usage: ./k-entropy [options]

Options:
  -b, --bytes <N>      Number of secure random bytes to harvest (default: 32, max: 1048576)
  -f, --format <F>     Output format: hex | binary | base64 | raw (default: hex)
  -d, --diagnose       Query active kernel entropy status metrics and exit
  -h, --help           Display this elite systems help panel
```

---

## 🚀 Advanced Piping & Integration Examples

`k-entropy` compiles into a highly versatile systems utility. You can easily integrate it with standard pipelines:

### 1. Symmetric GPG File Encryption
Pipe cryptographically secure random bytes directly into your passphrase buffer for GPG:
```bash
./k-entropy --bytes 64 --format base64 | gpg --symmetric --cipher-algo AES256 -o secret.enc source.txt
```

### 2. High-Entropy Keyfile Generation
Generate a raw binary keyfile to unlock encrypted volumes (e.g., LUKS partitions):
```bash
./k-entropy --bytes 512 --format raw > /media/secure_key.bin
```

### 3. Secure SSH Keypair Generation
Generate high-entropy random passphrases for SSH key generation:
```bash
ssh-keygen -t ed25519 -N "$(./k-entropy --bytes 32 --format base64)" -f ~/.ssh/id_elite
```

---

## 🛡️ OpSec & Safety
- **No Pseudo-Random Logic**: `k-entropy` completely avoids standard `rand()` or `srand()` logic, which are mathematically deterministic.
- **Zero Heap Footprint**: The memory buffer is immediately scrubbed and deallocated after outputting, preventing forensic ram-dump extraction vector vulnerabilities.
- **Standard Compliant**: Built strictly on the POSIX `gnu99` standards.

---
*Developed under shadow-identity operational protocols by 0xph4nt0m.sec (fury577-dev).*
