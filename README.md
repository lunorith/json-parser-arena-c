# JSON Parser Arena C

A recursive JSON parser written in C using a custom arena allocator.

## Features

* JSON Objects
* JSON Arrays
* JSON Strings
* JSON Numbers
* JSON Booleans
* JSON Null
* Arena-based memory management
* Dynamic growth for arrays and objects
* Recursive descent parsing

## Project Structure

* `json.c` - parser implementation
* `json.h` - public API and data structures
* `arena.c` - arena allocator implementation
* `arena.h` - arena allocator interface
* `main.c`   - example program / parser entry point

## Supported JSON Examples

```json
{"name":"moon","age":20}
```

```json
[1,2,3]
```

```json
{"users":[{"id":1},{"id":2}]}
```

## Rejected Invalid JSON

```json
{"name":"moon","age":}
```

```json
[1,]
```

```json
12.
```

```json
123abc
```

## Current Limitations

* No escaped string support (`\"`, `\\`, `\n`)
* No Unicode escape sequences
* No scientific notation (`1e10`)

## How It Works

The parser uses recursive descent parsing. Memory for parsed JSON values is allocated from a custom arena allocator, allowing all parser allocations to be released at once by resetting the arena.

## Build

```bash
gcc main.c json.c arena.c -o test
```

## Run

```bash
./test
```
