# SimpleConfig

[中文](README_CN.md) | English

A lightweight, thread-safe C++ JSON configuration file management library. Built on `nlohmann/json` and C++17 filesystem, supporting atomic writes and path-based access.

## Features

- 🚀 **Lightweight**: Single header file design, easy to integrate.
- 🔒 **Thread-Safe**: Uses `std::shared_mutex` internally to protect data cache.
- 💾 **Atomic Writes**: Uses temp file + rename strategy to prevent config corruption during writes.
- 🛣️ **Path Access**: Supports JSON Pointer-like path access (e.g., `a/b/c`) for nested configs.
- 🔄 **Auto Sync**: Automatically saves changes on object destruction if loaded.
- 🛡️ **Type-Safe**: Templated interfaces supporting automatic conversion for various data types.

## Dependencies

- **Compiler**: C++17 or later (requires `std::filesystem` and `std::shared_mutex`).
- **Library**: [nlohmann/json](https://github.com/nlohmann/json) (Single header JSON library).

## Installation

Simply copy `SimpleConfig.hpp` into your project directory and ensure the include path is configured.

## Usage Examples

### Basic Usage

```cpp
#include "SimpleConfig.hpp"
#include <iostream>

int main() {
    SimpleConfig::ConfigFile config;

    // 1. Load configuration file
    auto err = config.load("config.json");
    if (err != SimpleConfig::ErrorCode::OK) {
        std::cerr << "Load failed: " << static_cast<int>(err) << std::endl;
        return 1;
    }

    // 2. Read configuration
    std::string host;
    int port;

    // Get value
    config.get("database/host", host);
    config.get("database/port", port);

    // Or get with default value
    int timeout;
    config.getOrDefault("database/timeout", 30, timeout);

    std::cout << "DB: " << host << ":" << port << " (timeout: " << timeout << ")" << std::endl;

    // 3. Modify configuration
    config.set("database/port", 3307);
    config.set("logging/level", "debug");

    // 4. Save to disk (Atomic operation)
    config.sync();

    // sync() is also called automatically when object is destroyed (if loaded)
    return 0;
}
```

### Example Config File (`config.json`)

```json
{
    "database": {
        "host": "localhost",
        "port": 3306,
        "timeout": 30
    },
    "logging": {
        "level": "info"
    }
}
```

## API Reference

| Method | Signature | Description | Returns |
| :--- | :--- | :--- | :--- |
| **Ctor/Dtor** | `ConfigFile()` | Default constructor, unloaded state. | - |
| | `~ConfigFile()` | Destructor. Calls `sync()` automatically if `isLoaded()` is true. | - |
| **Load** | `ErrorCode load(const std::string& path)` | Load JSON file from disk into memory cache. | `ErrorCode` |
| **Get** | `template <typename T> ErrorCode get(const std::string& path, T& out)` | Get value by path. Returns error if path not found or type mismatch. | `ErrorCode` |
| | `template <typename T> ErrorCode getOrDefault(const std::string& path, const T& default, T& out)` | Get value. If path not found, outputs default value and returns OK. | `ErrorCode` |
| **Set** | `template <typename T> ErrorCode set(const std::string& path, const T& value)` | Set configuration value in memory. Does not write to disk immediately. | `ErrorCode` |
| **Sync** | `ErrorCode sync()` | Write memory cache to disk file. | `ErrorCode` |
| **Status** | `const std::string& path() const` | Get the currently loaded configuration file path. | `std::string` |
| | `bool isLoaded() const` | Check if file has been successfully loaded. | `bool` |

## Error Codes (ErrorCode)

- `OK`: Success
- `FILE_NOT_FOUND`: File does not exist
- `JSON_PARSE_ERROR`: JSON parsing failed
- `KEY_NOT_FOUND`: Configuration key path does not exist
- `TYPE_MISMATCH`: Type mismatch
- `IO_WRITE_ERROR`: Disk write failed
- `INVALID_PATH`: Key path format error
- `NOT_INITIALIZED`: Object not initialized

## Thread Safety

- `load()`, `set()`, `sync()` use `std::unique_lock` (Exclusive Lock).
- `get()`, `getOrDefault()`, `path()`, `isLoaded()` use `std::shared_lock` (Shared Lock).
- Safe for concurrent reads across multiple threads; write operations will block reads.

## License

This project is licensed under the **MIT License**. See the LICENSE file for details.

## Contributing

Issues and Pull Requests are welcome!
