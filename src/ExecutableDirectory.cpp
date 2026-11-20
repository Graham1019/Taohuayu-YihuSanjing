#include "ExecutableDirectory.h"

#ifdef _WIN32
#include <windows.h>
#include <system_error>
#include <vector>
#endif

std::filesystem::path executableDirectory(const std::filesystem::path& invocation)
{
#ifdef _WIN32
    (void)invocation;
    std::vector<wchar_t> buffer(MAX_PATH);
    for (;;) {
        const DWORD length = GetModuleFileNameW(nullptr, buffer.data(), static_cast<DWORD>(buffer.size()));
        if (length == 0)
            throw std::system_error(GetLastError(), std::system_category(), "GetModuleFileNameW");
        if (length < buffer.size())
            return std::filesystem::path(buffer.begin(), buffer.begin() + length).parent_path();
        buffer.resize(buffer.size() * 2);
    }
#else
    return std::filesystem::canonical(invocation).parent_path();
#endif
}
