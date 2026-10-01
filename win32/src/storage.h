// ============================================================================
//  storage.h
//
//  options.ini / todos.ini 的读写，与 Qt 版及 Python 原版文件格式字节级兼容：
//
//    * options.ini：每行 "key = value"，只接受恰好含一个 '=' 且键值非空的行；
//      布尔值写作 True / False。写回时保持键在文件中的原始顺序。
//    * todos.ini：UTF-8，每条待办以 "<TODO-START-MARK>" 作前缀直接拼接，
//      读取时按标记切分并丢弃第 0 段。
//    * done.ini（本版新增）：已完成的待办，格式同 todos.ini，分隔标记为
//      "<DONE-START-MARK>"，标记后紧跟完成时间（Unix 秒）和 '|'，再接正文。
//
//  写盘一律先写临时文件再 MoveFileEx 原子替换，进程在写到一半时被杀也不会
//  留下被截断的文件。
// ============================================================================

#pragma once

#include <cstdint>
#include <utility>

#include "common.h"

namespace todo {

std::wstring fromUtf8(const std::string &bytes);
std::string toUtf8(const std::wstring &text);

/// 原子写文件：写临时文件、刷盘、再替换目标。失败时返回 false 并输出调试信息
bool atomicWrite(const std::wstring &path, const std::string &bytes);

class Settings
{
public:
    explicit Settings(std::wstring path);

    void load();
    bool write() const;

    bool getBool(const std::wstring &key, bool fallback) const;
    int getInt(const std::wstring &key, int fallback) const;

    void setBool(const std::wstring &key, bool value);
    void setInt(const std::wstring &key, int value);

private:
    const std::wstring *find(const std::wstring &key) const;
    void set(const std::wstring &key, const std::wstring &value);

    std::wstring path_;
    std::vector<std::pair<std::wstring, std::wstring>> items_; ///< 保持文件中的顺序
};

class TodoStore
{
public:
    static const wchar_t *startMark() { return L"<TODO-START-MARK>"; }

    explicit TodoStore(std::wstring path);

    void read();
    bool write() const;

    const std::vector<std::wstring> &todos() const { return todos_; }
    void setTodos(const std::vector<std::wstring> &todos);

    /// 剔除分隔标记（待办与已完成两种），否则写盘后该条目会被切成多条
    static std::wstring sanitize(std::wstring text);

private:
    std::wstring path_;
    std::vector<std::wstring> todos_;
};

/// 当前时间（Unix 秒）
int64_t unixNow();

struct DoneEntry
{
    std::wstring text;
    int64_t time = 0; ///< 完成时间（Unix 秒）
};

/// 已完成待办：按完成先后排列，超过保留天数的条目在读取与写入时丢弃
class DoneStore
{
public:
    static const wchar_t *startMark() { return L"<DONE-START-MARK>"; }

    explicit DoneStore(std::wstring path);

    void read();
    bool write() const;

    const std::vector<DoneEntry> &entries() const { return entries_; }
    void add(const std::wstring &text, int64_t time);
    void removeAt(size_t index);
    /// 按完成时间与正文定位条目并删除（下标可能已因列表重建而失效）
    bool remove(int64_t time, const std::wstring &text);
    void clear() { entries_.clear(); }

    /// 删除早于 now - days 天的条目；days <= 0 表示永久保留。返回是否删除了条目
    bool prune(int days, int64_t now);

private:
    std::wstring path_;
    std::vector<DoneEntry> entries_;
};

} // namespace todo
