# xv6 System Call Statistics

CS-333 Operating Systems semester project, NUST SEECS, Fall 2026.

## Team

BSCS-14C | Gp-C1 | Module 17

| Name | CMS ID |
| --- | --- |
| Muhammad Hamza Malik | 503376 |
| Ahsan Adil | 523193 |

## Status

Phase 1 imports the unmodified MIT xv6-RISC-V kernel and user programs at
[`fa2ddcb7ca87a77af579380a6eafd5aff163b44f`](https://github.com/mit-pdos/xv6-riscv/commit/fa2ddcb7ca87a77af579380a6eafd5aff163b44f).
The [baseline run](docs/DEVELOPMENT_PLAN.md#linux-baseline-17-december-2026)
passed all 75 xv6 tests with three CPUs. The `sysstat` syscall and commands
are planned.

## Module 17 scope

- Maintain per-process system call counters.
- Provide a `sysstat` interface and controlled workload.
- Define failed-call and fork policies.
- Verify counts and explain process isolation and syscall dispatch.

## Build and run on Linux

The baseline was built on Linux Mint 22.1 (x86-64) with GNU Make 4.3,
host GCC 13.3.0, `riscv64-unknown-elf-gcc` 13.2.0, RISC-V binutils 2.42
and QEMU 8.2.2. The Makefile requires QEMU 7.2 or newer.

On Linux Mint 22.1, install any missing build tools with

```sh
sudo apt update
sudo apt install build-essential gcc-riscv64-unknown-elf binutils-riscv64-unknown-elf qemu-system-misc bc perl
```

From the repository root, start a clean build and boot xv6. `make clean`
removes the previous `fs.img`, including any files you created inside xv6.

```sh
make clean
make qemu
```

At the xv6 `$` prompt, run each command separately.

```sh
ls
echo hello
usertests
```

Expect a directory listing, `hello` and finally `ALL TESTS PASSED`.
The full suite takes several minutes. To quit QEMU, press **Ctrl+A**,
release both keys, then press **X**. The default is three CPUs. For
a single CPU, start xv6 with `make qemu CPUS=1`.

## Source and attribution

MIT's [LICENSE](LICENSE) and [upstream README](README) are included.
The Makefile copies the upstream README into the xv6 filesystem.
OpenAI Codex assisted with the baseline import, verification and documentation.

## References

- [Development plan](docs/DEVELOPMENT_PLAN.md)
- [Project handout](references/CS333_Project_Handout.docx)
- [MIT xv6-RISC-V](https://github.com/mit-pdos/xv6-riscv)
- [xv6 book](https://github.com/mit-pdos/xv6-riscv-book)
- [Development conventions](CONVENTIONS.md)
