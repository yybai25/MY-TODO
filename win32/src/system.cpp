#include "system.h"

namespace todo {

namespace {

bool readDword(HKEY root, const wchar_t *path, const wchar_t *name, DWORD &out)
{
    DWORD size = sizeof(out);
    return RegGetValueW(root, path, name, RRF_RT_REG_DWORD, nullptr, &out, &size) == ERROR_SUCCESS;
}

} // namespace

DWORD windowsBuild()
{
    using RtlGetVersionFn = LONG(WINAPI *)(OSVERSIONINFOW *);
    static DWORD build = [] {
        OSVERSIONINFOW vi{sizeof(vi)};
        auto fn = reinterpret_cast<RtlGetVersionFn>(GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "RtlGetVersion"));
        return (fn != nullptr && fn(&vi) == 0) ? vi.dwBuildNumber : 0;
    }();
    return build;
}

bool envFlag(const wchar_t *name)
{
    wchar_t buf[8] = {};
    return GetEnvironmentVariableW(name, buf, 8) > 0 && buf[0] == L'1';
}

bool acrylicEnabled()
{
    if (envFlag(L"MYTODOS_NO_ACRYLIC") || windowsBuild() < 22621) {
        return false;
    }
    DWORD transparency = 1;
    readDword(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
              L"EnableTransparency", transparency);
    return transparency != 0;
}

Argb systemAccent(bool dark)
{
    // AccentPalette：8 个 RGBA 颜色，依次为 Light3, Light2, Light1, 强调色, Dark1, Dark2, Dark3, 保留
    BYTE palette[32] = {};
    DWORD size = sizeof(palette);
    if (RegGetValueW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Accent",
                     L"AccentPalette", RRF_RT_REG_BINARY, nullptr, palette, &size)
            == ERROR_SUCCESS
        && size >= 28) {
        const BYTE *c = palette + (dark ? 1 : 4) * 4;
        return 0xFF000000u | (static_cast<Argb>(c[0]) << 16) | (static_cast<Argb>(c[1]) << 8) | c[2];
    }
    return dark ? 0xFF60CDFF : 0xFF005FB8; // Win 11 默认蓝
}

} // namespace todo
