#pragma once

#include <string>
#include <mutex>
#include <shared_mutex>
#include <fstream>
#include <filesystem>

#include "json.hpp"

namespace SimpleConfig
{
    enum class ErrorCode
    {
        OK = 0,           // 成功
        FILE_NOT_FOUND,   // 文件不存在
        JSON_PARSE_ERROR, // JSON解析失败
        KEY_NOT_FOUND,    // 配置的键路径不存在
        TYPE_MISMATCH,    // 类型不匹配
        IO_WRITE_ERROR,   // 磁盘写入失败
        INVALID_PATH,     // 键路径格式错误
        NOT_INITIALIZED   // 对象未初始化
    };

    class ConfigFile
    {
    public:
        ConfigFile() = default;

        // 禁止拷贝, 保证锁和缓存的唯一性
        ConfigFile(const ConfigFile&) = delete;
        ConfigFile& operator=(const ConfigFile&) = delete;

        // 允许移动
        ConfigFile(ConfigFile&&) = default;
        ConfigFile& operator=(ConfigFile&&) = default;

        // 析构函数自动sync
        ~ConfigFile()
        {
            if(m_loaded)
            {
                sync();
            }
        }

        // 加载配置文件到内存缓存
        ErrorCode load(const std::string& file_path)
        {
            std::unique_lock<std::shared_mutex> lock(m_mutex);
            if(!std::filesystem::exists(file_path))
            {
                return ErrorCode::FILE_NOT_FOUND;
            }
            try
            {
                std::ifstream ifs(file_path);
                if(!ifs.is_open())
                {
                    return ErrorCode::FILE_NOT_FOUND;
                }
                // 解析JSON
                m_data = nlohmann::json::parse(ifs);
                m_path = file_path;
                m_loaded = true;
                return ErrorCode::OK;
            }
            catch(const nlohmann::json::parse_error&)
            {
                return ErrorCode::JSON_PARSE_ERROR;
            }
            catch(...)
            {
                return ErrorCode::IO_WRITE_ERROR;
            }
        }

        // 根据斜杠分隔的路径读取配置值
        template<typename T>
        ErrorCode get(const std::string& key_path, T& out_value) const
        {
            if(!m_loaded)
            {
                return ErrorCode::NOT_INITIALIZED;
            }

            std::shared_lock<std::shared_mutex> lock(m_mutex);
            try
            {
                nlohmann::json::json_pointer ptr = normalizePath(key_path);
                // 检查是否存在
                if(!m_data.contains(ptr))
                {
                    return ErrorCode::KEY_NOT_FOUND;
                }
                // 获取值, 类型不匹配会抛出exception
                out_value = m_data.at(ptr).get<T>();
                return ErrorCode::OK;
            }
            catch(const nlohmann::json::type_error&)
            {
                return ErrorCode::TYPE_MISMATCH;
            }
            catch(const nlohmann::json::out_of_range&)
            {
                return ErrorCode::KEY_NOT_FOUND;
            }
            catch(...)
            {
                return ErrorCode::INVALID_PATH;
            }
        }

        // 读取配置值，若不存在则返回默认值
        template<typename T>
        ErrorCode getOrDefault(const std::string& key_path, const T& default_value, T& out_value) const
        {
            if(!m_loaded)
            {
                return ErrorCode::NOT_INITIALIZED;
            }

            std::shared_lock<std::shared_mutex> lock(m_mutex);
            try
            {
                nlohmann::json::json_pointer ptr = normalizePath(key_path);
                if(!m_data.contains(ptr))
                {
                    out_value = default_value;
                    return ErrorCode::OK; // 视为成功, 使用了默认值
                }
                out_value = m_data.at(ptr).get<T>();
                return ErrorCode::OK;
            }
            catch(const nlohmann::json::type_error&)
            {
                return ErrorCode::TYPE_MISMATCH;
            }
            catch(...)
            {
                return ErrorCode::INVALID_PATH;
            }
        }

        // 根据斜杠分隔的路径写入配置值 (仅更新内存)
        template<typename T> ErrorCode set(const std::string& key_path, const T& value)
        {
            if(!m_loaded)
            {
                return ErrorCode::NOT_INITIALIZED;
            }

            std::unique_lock<std::shared_mutex> lock(m_mutex);
            try
            {
                nlohmann::json::json_pointer ptr = normalizePath(key_path);
                m_data[ptr] = value;
                return ErrorCode::OK;
            }
            catch(...)
            {
                return ErrorCode::INVALID_PATH;
            }
        }

        // 将内存缓存原子性地同步到磁盘
        ErrorCode sync()
        {
            if(!m_loaded)
            {
                return ErrorCode::NOT_INITIALIZED;
            }

            // 使用独占锁，防止同步过程中数据被修改
            std::unique_lock<std::shared_mutex> lock(m_mutex);
            if(m_path.empty())
            {
                return ErrorCode::INVALID_PATH;
            }
            try
            {
                std::string temp_path = m_path + ".tmp";
                // 序列化 JSON
                std::string content = m_data.dump(4); // 4空格缩进
                // 写入临时文件
                std::ofstream ofs(temp_path, std::ios::out | std::ios::trunc);
                if(!ofs.is_open())
                {
                    return ErrorCode::IO_WRITE_ERROR;
                }
                ofs << content;
                ofs.flush();
                ofs.close();
                if(ofs.fail())
                {
                    std::filesystem::remove(temp_path); // 清理失败文件
                    return ErrorCode::IO_WRITE_ERROR;
                }
                std::filesystem::rename(temp_path, m_path);
                return ErrorCode::OK;
            }
            catch(const std::filesystem::filesystem_error&)
            {
                // 清理可能残留的临时文件
                try
                {
                    std::filesystem::remove(m_path + ".tmp");
                }
                catch(...)
                { }
                return ErrorCode::IO_WRITE_ERROR;
            }
            catch(...)
            {
                return ErrorCode::IO_WRITE_ERROR;
            }
        }

        // 获取当前配置文件路径
        const std::string& path() const
        {
            return m_path;
        }

        // 检查是否已成功加载
        bool isLoaded() const
        {
            return m_loaded;
        }

    private:
        // 将 "a/b/c" 转换为 "/a/b/c" 以符合JSON Pointer规范
        static nlohmann::json::json_pointer normalizePath(const std::string& path)
        {
            if(path.empty())
            {
                return nlohmann::json::json_pointer("/");
            }
            if(path[0] == '/')
            {
                return nlohmann::json::json_pointer(path);
            }
            return nlohmann::json::json_pointer("/" + path);
        }

        mutable std::shared_mutex m_mutex; // 共享互斥锁
        nlohmann::json m_data;             // 内存缓存
        std::string m_path;                // 文件路径
        bool m_loaded = false;             // 加载状态
    };
} // namespace SimpleConfig
