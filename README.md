# my_muduo

A step-by-step C++11 reimplementation scaffold inspired by muduo.

## Directory Layout

- include: public headers (Timestamp, EventLoop, noncopyable, ...)
- src: library source files
- examples: demo programs
- tests: smoke and unit tests

## Build

```bash
cmake -S . -B build
cmake --build build -j
ctest --test-dir build --output-on-failure
```

## Current Stage

- Project skeleton ready
- C++11 toolchain configured
- Minimal core library and smoke test added
