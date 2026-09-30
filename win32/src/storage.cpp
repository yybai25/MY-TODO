#include "storage.h"

#include <climits>
#include <cmath>
#include <cwchar>

namespace todo {

namespace {

bool readFile(const std::wstring &path, std::string &out)
{
    HANDLE f = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr,
                           OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (f == INVALID_HANDLE_VALUE) {
        return false;
    }
    LARGE_INTEGER size{};
    GetFileSizeEx(f, &size);
    out.resize(static_cast<size_t>(size.QuadPart));
    DWORD read = 0;
    const BOOL ok = out.empty() || ReadFile(f, &out[0], static_cast<DWORD>(out.size()), &read, nullptr);
    CloseHandle(f);
    out.resize(read);
    return ok != FALSE;
}

std::wstring trim(const std::wstring &s)
{
    const wchar_t *ws = L" \t\r\n\f\v";
    const size_t b = s.find_first_not_of(ws);
    if (b == std::wstring::npos) {
        return std::wstring();
    }
    const size_t e = s.find_last_not_of(ws);
    return s.substr(b, e - b + 1);
}

void debugLog(const std::wstring &message)
{
    OutputDebugStringW((L"MyTODOs: " + message + L"\n").c_str());
}

} // namespace

std::wstring fromUtf8(const std::string &bytes)
{
    size_t start = 0;
    // 与 QString::fromUtf8 一样丢弃 BOM
    if (bytes.size() >= 3 && static_cast<unsigned char>(bytes[0]) == 0xEF
        && static_cast<unsigned char>(bytes[1]) == 0xBB && static_cast<unsigned char>(bytes[2]) == 0xBF) {
        start = 3;
    }
    const int len = static_cast<int>(bytes.size() - start);
    if (len <= 0) {
        return std::wstring();
    }
    const int n = MultiByteToWideChar(CP_UTF8, 0, bytes.data() + start, len, nullptr, 0);
    std::wstring out(n, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, bytes.data() + start, len, &out[0], n);
    return out;
}

std::string toUtf8(const std::wstring &text)
{
    if (text.empty()) {
        return std::string();
    }
    const int len = static_cast<int>(text.size());
    const int n = WideCharToMultiByte(CP_UTF8, 0, text.data(), len, nullptr, 0, nullptr, nullptr);
    std::string out(n, '\0');
    WideCharToMultiByte(CP_UTF8, 0, text.data(), len, &out[0], n, nullptr, nullptr);
    return out;
}

bool atomicWrite(const std::wstring &path, const std::string &bytes)
{
    const std::wstring tmp = path + L".tmp";
    HANDLE f = CreateFileW(tmp.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (f == INVALID_HANDLE_VALUE) {
        debugLog(L"无法写入 " + tmp);
        return false;
    }
    DWORD written = 0;
    const BOOL ok = bytes.empty()
                    || WriteFile(f, bytes.data(), static_cast<DWORD>(bytes.size()), &written, nullptr);
    FlushFileBuffers(f);
    CloseHandle(f);
    if (!ok || written != bytes.size()) {
        debugLog(L"写入不完整 " + tmp);
        DeleteFileW(tmp.c_str());
        return false;
    }
    if (!MoveFileExW(tmp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        debugLog(L"替换失败 " + path);
        DeleteFileW(tmp.c_str());
        return false;
    }
    return true;
}

// ---------------------------------------------------------------------------
//  Settings
// ---------------------------------------------------------------------------
Settings::Settings(std::wstring path)
    : path_(std::move(path))
{
    load();
}

void Settings::load()
{
    std::string raw;
    if (!readFile(path_, raw)) {
        return; // 文件不存在时保持为空，与原版首次运行一致
    }
    const std::wstring content = fromUtf8(raw);
    size_t pos = 0;
    while (pos <= content.size()) {
        size_t nl = content.find(L'\n', pos);
        if (nl == std::wstring::npos) {
            nl = content.size();
        }
        const std::wstring line = trim(content.substr(pos, nl - pos));
        pos = nl + 1;

        // 必须恰好含有一个 '='，且键值均非空
        const size_t eq = line.find(L'=');
        if (eq == std::wstring::npos || line.find(L'=', eq + 1) != std::wstring::npos) {
            continue;
        }
        const std::wstring key = trim(line.substr(0, eq));
        const std::wstring value = trim(line.substr(eq + 1));
        if (key.empty() || value.empty()) {
            continue;
        }
        set(key, value);
    }
}

bool Settings::write() const
{
    std::wstring text;
    for (const auto &item : items_) {
        text += item.first + L" = " + item.second + L"\n";
    }
    return atomicWrite(path_, toUtf8(text));
}

const std::wstring *Settings::find(const std::wstring &key) const
{
    for (const auto &item : items_) {
        if (item.first == key) {
            return &item.second;
        }
    }
    return nullptr;
}

void Settings::set(const std::wstring &key, const std::wstring &value)
{
    for (auto &item : items_) {
        if (item.first == key) {
            item.second = value;
            return;
        }
    }
    items_.emplace_back(key, value);
}

bool Settings::getBool(const std::wstring &key, bool fallback) const
{
    const std::wstring *v = find(key);
    if (v == nullptr) {
        return fallback;
    }
    if (*v == L"True") {
        return true;
    }
    if (*v == L"False") {
        return false;
    }
    wchar_t *end = nullptr;
    const double d = std::wcstod(v->c_str(), &end);
    if (end != v->c_str() && *end == L'\0') {
        return d != 0.0;
    }
    return fallback;
}

int Settings::getInt(const std::wstring &key, int fallback) const
{
    const std::wstring *v = find(key);
    if (v == nullptr) {
        return fallback;
    }
    wchar_t *end = nullptr;
    const double d = std::wcstod(v->c_str(), &end);
    if (end == v->c_str() || *end != L'\0' || !std::isfinite(d) || d < INT_MIN || d > INT_MAX) {
        return fallback;
    }
    return static_cast<int>(d);
}

void Settings::setBool(const std::wstring &key, bool value)
{
    set(key, value ? L"True" : L"False");
}

void Settings::setInt(const std::wstring &key, int value)
{
    set(key, std::to_wstring(value));
}

// ---------------------------------------------------------------------------
//  TodoStore
// ---------------------------------------------------------------------------
TodoStore::TodoStore(std::wstring path)
    : path_(std::move(path))
{
    read();
}

void TodoStore::read()
{
    todos_.clear();
    std::string raw;
    if (!readFile(path_, raw)) {
        return;
    }
    const std::wstring content = fromUtf8(raw);
    const std::wstring mark = startMark();

    // 与原版一致：以分隔标记切分后丢弃第 0 段（标记之前的内容）
    size_t pos = content.find(mark);
    while (pos != std::wstring::npos) {
        const size_t begin = pos + mark.size();
        const size_t next = content.find(mark, begin);
        todos_.push_back(content.substr(begin, next == std::wstring::npos ? std::wstring::npos : next - begin));
        pos = next;
    }
}

bool TodoStore::write() const
{
    std::wstring text;
    for (const std::wstring &item : todos_) {
        text += startMark();
        text += sanitize(item);
    }
    return atomicWrite(path_, toUtf8(text));
}

void TodoStore::setTodos(const std::vector<std::wstring> &todos)
{
    todos_.clear();
    for (const std::wstring &item : todos) {
        todos_.push_back(sanitize(item));
    }
}

std::wstring TodoStore::sanitize(std::wstring text)
{
    const std::wstring mark = startMark();
    size_t pos;
    while ((pos = text.find(mark)) != std::wstring::npos) {
        text.erase(pos, mark.size());
    }
    return text;
}

} // namespace todo
