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

Several hosts with the same kits are an array of the same tables, in the
order of preference. Each table holds exactly these three keys, the array
one to eight tables, and no host appears twice. Messages name a host by its
position and its `host` value, such as `build_host[1] user@second-host`.

```toml
[[build_host]]
host = "user@first-host"
identity_file = "/absolute/path/to/ssh-identity"
root = "/absolute/path/to/checkout"

[[build_host]]
host = "user@second-host"
identity_file = "/absolute/path/to/ssh-identity"
root = "/absolute/path/to/checkout"
```

The host key must already be trusted. SSH runs in batch mode with strict host
key checking, a ten-second connection timeout and forwarding disabled. The
operation timeout is the coordinator's `container.timeout` plus one minute.
Remove the table to return to local execution. With one host, a host failure
stops the operation. Several hosts pass a request on as described in
[Several hosts](#several-hosts). Nested build hosts are refused. The Windows
pilot uses the first host.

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

## Optional SSH reuse

The default opens a fresh SSH connection for each exchange. To reuse
connections during `auto supervise`, set `compile_workers` in the existing
`[run]` table of the coordinator's local configuration.

```toml
[run]
compile_workers = 2
```

Zero disables reuse. Values from one through four bound the number of
simultaneous compiler connections to each host, so several hosts add their
connections. The supervisor and the bulk commands size their compiler
threads by the total, `remote.connections(config, workers)`. Local
processes, such as the checks of a promotion, stay bounded as with one host.
Each request also walks and hashes every source input on the coordinator,
in one process. Where that work bounds the rate of requests, further hosts
add no speed. A local build without a configured host opens none. The worker count
controls build concurrency independently of model requests.

The supervisor shares one pool across threads for its invocation. Python
callers can scope the same behavior with
`with remote.pool(config, workers) as channels:`. The pool starts one SSH
helper per active request as needed. It closes those helpers when the
outermost matching context exits. There is no service to install. The
coordinator supplies the transport and runner modules to the remote
Python interpreter in memory.

Each channel serves one request at a time. The coordinator hashes every
input and sends the SHA-256 of the complete manifest along with changed
entries, deleted names and changed files. The host reconstructs the
manifest from the previous one on that channel and checks the full digest.
It assembles a fresh tree, checks every file against that manifest and
drops deleted files. An empty
tree therefore cannot expose a prior checkout. The channel retains only
the most recent source snapshot. Originals and demangling inputs use a
fresh transfer. Each reply has its own sequence number, output allowlist
and file digests.

Before the first compiler operation for a kit, each channel validates the
installation and compiler identity. Subsequent requests check the pins,
installation marker and file metadata for changes. The host verifies
the image tag and the warm compiler checks the driver hash. A changed
identity ends the channel. Replacing or updating kits during a run is
unsupported.

Only recognized GCC compile and dependency scans use the resident offline
container. It runs with a read-only root and checkout, an isolated work
directory and a finite lifetime. Version probes, extraction, disassembly
and commands outside that subset use the ordinary disposable runner.
A transport failure invalidates the channel. With one host, the transport
never resends the failed request. With several, it sends the request once
to each other host which is up, as described in [Several hosts](#several-hosts).
Normal shutdown signals EOF to all helpers together, then bounds the wait
before terminating unresponsive SSH processes.

When reuse is active, `channels.stats` counts SSH starts, completed
requests, source files sent and reused, uncompressed source bytes sent,
full and cached identity checks, warm commands and container starts.
`channels.host_stats` holds, for each host in configured order, its
completed requests (identity requests included), its requests without a
reply (time-outs included) and the requests it took after a transport
failure of another host. These counters describe transport
activity only. Comparison and acceptance still use the ordinary compiler
receipts and independent matcher.

## Several hosts

All hosts must report the same kit identity. The first host which answers
for a kit and its lock and expectation hashes sets the reference identity,
and `remote.identity` returns that reference whichever host answers. The
reference is kept in `cache/build-hosts/` of the coordinator, so later
processes compare with the same one; after a deliberate change of the kits
on all hosts, remove that folder. A host answers an identity request before
its first other request for a kit. A host with another identity stops the
operation with an error that names it and the host which set the reference.
Its outputs are never accepted. One host keeps no reference.

Without reuse, each exchange goes to the first host in configured order
which is not down. With reuse, each host has its own channels. A request
takes a free channel of the host with the fewest busy channels, and ties go
to the earlier host.

A transport failure is a request without a reply: SSH could not connect or
exited with status 255, a signal ended SSH or the helper, or the connection
ended before the reply. An error on the coordinator's side, such as an input
which vanished, is none. After a time-out the host is asked for its identity
over a fresh connection, within one minute at most: if it answers, the
time-out belongs to the request, as with one host, and is not passed on; if
not, the time-out is a transport failure. A transport failure marks the
host as down for ten seconds, doubled after each further failure in a row
up to five minutes. A reply ends the series. The same request then goes
once to each other host which is up, because a compile builds in a fresh
directory below the host's `cache/work` and changes nothing else. A reply
which a host produced is never sent again: compiler errors, refused pins,
refused inputs and every other error exit of the helper. When no other host
which is up remains, the request fails with its first transport failure.

While another host is up, a host which is down takes no request before its
waiting time ends; then it takes one request, after an identity request,
and the others go elsewhere until it answers. When no host is up, a request
goes to the host whose waiting time ends first, as with one host, and a
failure there does not lengthen the wait. One line on standard error
reports each host which goes down or answers again.
