# SimpleConfig

[English](README.md) | 中文

轻量级、线程安全的 C++ JSON 配置文件管理库。基于 `nlohmann/json` 和 C++17 文件系统构建，支持原子写入和路径式访问。

## 特性

- 🚀 **轻量级**：单头文件设计，易于集成。
- 🔒 **线程安全**：内部使用 `std::shared_mutex` 保护数据缓存。
- 💾 **原子写入**：使用临时文件 + 重命名策略，防止写入过程中损坏配置文件。
- 🛣️ **路径访问**：支持类似 `a/b/c` 的 JSON Pointer 路径访问嵌套配置。
- 🔄 **自动同步**：对象析构时可自动保存更改。
- 🛡️ **类型安全**：模板化接口，支持多种数据类型自动转换。

## 依赖

- **编译器**: 支持 C++17 或更高版本 (需要 `std::filesystem` 和 `std::shared_mutex`)。
- **库**: [nlohmann/json](https://github.com/nlohmann/json) (单头文件 JSON 库)。

## 安装

只需将 `SimpleConfig.hpp` 复制到您的项目目录，并确保包含路径已配置。

## 使用示例

### 基本用法

```cpp
#include "SimpleConfig.hpp"
#include <iostream>

int main() {
    SimpleConfig::ConfigFile config;

    // 1. 加载配置文件
    auto err = config.load("config.json");
    if (err != SimpleConfig::ErrorCode::OK) {
        std::cerr << "加载失败：" << static_cast<int>(err) << std::endl;
        return 1;
    }

    // 2. 读取配置
    std::string host;
    int port;

    // 获取值
    config.get("database/host", host);
    config.get("database/port", port);

    // 或者使用默认值
    int timeout;
    config.getOrDefault("database/timeout", 30, timeout);

    std::cout << "DB: " << host << ":" << port << " (timeout: " << timeout << ")" << std::endl;

    // 3. 修改配置
    config.set("database/port", 3307);
    config.set("logging/level", "debug");

    // 4. 保存到磁盘
    config.sync();

    // 对象析构时也会自动调用 sync() (如果已加载)
    return 0;
}
```

### 配置文件示例 (`config.json`)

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

## API 参考

| 方法 | 签名 | 描述 | 返回值 |
| :--- | :--- | :--- | :--- |
| **构造/析构** | `ConfigFile()` | 默认构造函数，未加载状态。 | - |
| | `~ConfigFile()` | 析构函数。若 `isLoaded()` 为 true，自动调用 `sync()`。 | - |
| **加载** | `ErrorCode load(const std::string& path)` | 从磁盘加载 JSON 文件到内存缓存。 | `ErrorCode` |
| **读取** | `template <typename T> ErrorCode get(const std::string& path, T& out)` | 根据路径获取值。若路径不存在或类型不匹配返回错误。 | `ErrorCode` |
| | `template <typename T> ErrorCode getOrDefault(const std::string& path, const T& default, T& out)` | 获取值。若路径不存在，则输出默认值并返回 OK。 | `ErrorCode` |
| **写入** | `template <typename T> ErrorCode set(const std::string& path, const T& value)` | 设置内存中的配置值。不立即写入磁盘。 | `ErrorCode` |
| **同步** | `ErrorCode sync()` | 将内存缓存写入磁盘文件。 | `ErrorCode` |
| **状态** | `const std::string& path() const` | 获取当前加载的配置文件路径。 | `std::string` |
| | `bool isLoaded() const` | 检查文件是否已成功加载。 | `bool` |

## 错误码 (ErrorCode)

- `OK`: 成功
- `FILE_NOT_FOUND`: 文件不存在
- `JSON_PARSE_ERROR`: JSON 格式错误
- `KEY_NOT_FOUND`: 键路径不存在
- `TYPE_MISMATCH`: 类型不匹配
- `IO_WRITE_ERROR`: 磁盘写入失败
- `INVALID_PATH`: 路径格式错误
- `NOT_INITIALIZED`: 对象未初始化

## 线程安全说明

- `load()`, `set()`, `sync()` 使用 `std::unique_lock` (独占锁)。
- `get()`, `getOrDefault()`, `path()`, `isLoaded()` 使用 `std::shared_lock` (共享锁)。
- 可以在多个线程中安全地并发读取，但写入操作会阻塞读取。

## 许可证

本项目采用 **MIT 许可证**。详见 LICENSE 文件。

## 贡献

欢迎提交 Issue 和 Pull Request！
