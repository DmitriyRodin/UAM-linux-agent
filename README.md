## Linux UAM Agent
is a lightweight, high-performance system daemon, designed for real-time process activity monitoring.

Built with **eBPF (Extended Berkeley Packet Filter)**, **C++17**, and **SQLite**.

The agent intercepts process execution syscalls (`execve`) directly within kernel space with minimal overhead, streaming audit events concurrently to `stdout` and an asynchronous SQLite database engine.

## Installing Dependencies on Ubuntu: ##
```
sudo apt update
sudo apt install -y \
    build-essential \
    cmake \
    clang \
    llvm \
    libbpf-dev \
    libsqlite3-dev \
    libboost-dev \
    bpftool \
    sqlite3
 ```   
## Architecture information


1. Kernel Space **eBPF Probe**: runs directly inside the Linux kernel.
It listens for every new process starting up (execve syscall).

2. User Space Monitor **LinuxProcessMonitor**: acts as the bridge between the kernel and the C++ application.
It continuously reads raw events from the eBPF Ring Buffer and passes them to two places at the same time:
Console: Prints the event directly to the terminal screen.
Memory Queue: Sends the event into a fast, thread-safe memory queue (boost::lockfree::spsc_queue).

3. Asynchronous Database Logger **SqliteLogger**: saves new proccess logs safely to the databse on the disk without freezing the application.
A separate background thread picks up events from the queue, collects them into small groups (batches), and writes them to uam_audit.db using fast SQLite transactions.

## License

This project is licensed under the [MIT](https://opensource.org/licenses/MIT?utm_source=copilot.com).
