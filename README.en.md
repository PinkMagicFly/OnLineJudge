# Load-Balanced Online Judge (OnLineJudge)

A lightweight Online Judge system written in C++, using a **gateway + multiple compile-run workers** architecture.

## Overview

This project demonstrates the core workflow of an online judge:
- Show problem list and problem details.
- Submit C++ code from a web page.
- Let the OJ gateway select a compile server by load-balancing.
- Return execution result (stdout, stderr, status, etc.).

It is suitable for learning:
- Service decomposition and backend architecture.
- Core implementation of online judge systems.
- Practical C++ web backend development.

## Architecture

The project has three main modules:

1. **comm/**: shared utilities  
   - Common helpers and logging wrappers.  
   - HTTP dependency headers.

2. **compile_server/**: compile & run worker service  
   - Accepts source code, compiles it, runs it, and returns result.  
   - Multiple instances can be deployed as worker nodes.

3. **oj_server/**: OJ gateway service  
   - Provides problem list, problem details, and submit API.  
   - Maintains worker list and dispatches by load balancing.  
   - Aggregates and returns final response to frontend.

The whole system follows a Browser/Server pattern: browser requests `oj_server`, and `oj_server` serves frontend assets plus APIs while forwarding code execution requests to one `compile_server` node.

## Project Structure

```text
.
├── comm/                 # Common module (logging, utilities, HTTP header)
├── compile_server/       # Compile & run worker service
├── oj_server/            # OJ gateway + frontend pages + problem set
├── LICENSE
├── Makefile              # Root build entry
├── README.md
└── README.en.md
```

## Requirements

Recommended environment: Linux
- `g++` (C++11/14/17 depending on code requirements)
- `make`
- `mysql` (if DB-backed problem storage is enabled)

> Problem data can come from files or MySQL, depending on your configuration/code path.

## Build

### Option 1: Build from repository root

```bash
make
```

### Option 2: Build each module separately

```bash
cd compile_server && make
cd ../oj_server && make
```

## Run (Example Workflow)

> Commands may vary based on generated targets in each Makefile.

1. Start one or more `compile_server` instances (possibly on different ports).
2. Start `oj_server`.
3. Open the page exposed by `oj_server` in your browser.
4. Submit code; `oj_server` dispatches to a worker node and returns the result.

## Configuration

- `oj_server/conf/service_machine.conf`: compile worker node list.
- `oj_server/questions/`: problems and test cases.

For multi-node deployment, append more worker entries to scale horizontally.

## Implemented Features

- Problem browsing and code submission.
- Code compilation and execution.
- Basic load balancing over worker list.
- Integrated frontend + backend service flow.

## Future Improvements

- Better judging strategy (multi-test-point, resource limits, checker).
- Stronger sandboxing (namespace/cgroup/seccomp).
- Job queue and asynchronous judging.
- Worker health check and dynamic removal.
- User system, rank list, persistent submission history.

## Contributing

Contributions are welcome:

1. Fork this repository.
2. Create a feature branch.
3. Commit your changes with clear descriptions.
4. Open a Pull Request.

## License

Licensed under the terms described in the repository `LICENSE` file.
