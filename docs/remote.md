# Existing Linux build host

The coordinator can use pinned ia32 GCC kits from an existing checkout over
SSH. The host must already have Python 3.11 or newer, Git, a container runtime
capable of Linux i386 execution, and a successful local kit setup. Run
`python3 -m recon setup --only toolchains --name gcc336-i386` **on the build
host** if that kit needs installation. The coordinator still needs local
copies of the original programs and source inputs for the independent judge.
Only use a trusted host authorized to receive those inputs.

Configure the following table in the coordinator's ignored
`recon.local.toml`, replacing all three placeholders.

```toml
[build_host]
host = "user@host"
identity_file = "/absolute/path/to/ssh-identity"
root = "/absolute/path/to/checkout"
```

The host key must already be trusted. SSH runs in batch mode with strict host
key checking, a ten-second connection timeout and forwarding disabled. The
operation timeout is the coordinator's `container.timeout` plus one minute.
Remove the table to return to local execution. A configured host failure
stops the operation. Nested build hosts are refused.

The adapter supports `gcc336-i386` and `gcc424-i386` for disassembly, unit
builds, calibration and candidate comparison. Setup, proofs and arbitrary
`toolchain run` commands still run where invoked. The remote checkout needs
`recon.build.kit_identity` and the existing `recon.toolchains.run` interface.
Each exchange checks the two checkouts' lock and expectation hashes. The
remote identity check verifies the installation and returns the image ID,
root filesystem digest and compiler driver SHA-256.

The coordinator passes a transient Python helper to the remote interpreter.
Compiler arguments and inputs travel in a compressed stdin stream with
individual SHA-256 digests. A fresh directory below the host's `cache/work`
holds the inputs and compiler work files. The container runs offline with a
read-only source snapshot at `/checkout` or original at `/original/program`.
Ordinary builds send C/C++ files and headers from `src/`, `include/` and
`third_party/`. The suffix allowlist is `SOURCE_SUFFIXES` in `recon/remote.py`.
Candidate builds and calibration send their isolated snapshots. Disassembly
also sends a symbol list for demangling. Hidden and linked source inputs are
refused. Keep private files outside source directories.

Only compiler diagnostics, `unit.o`, `unit.d`, `objdump.txt` and `demangled`
can return from the kit. The coordinator checks all file hashes in staging
before publishing outputs. Both endpoints use temporary storage. A forced
termination can leave an abandoned temporary directory on the host. No
checkout synchronization, remote installation or remote ledger update occurs.
