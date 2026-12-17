// Test-only positive control. Leave one empty file beside the temporary copy.
#include <windows.h>
#include <filesystem>

int main() {
  wchar_t path[MAX_PATH];
  const DWORD length = GetModuleFileNameW(nullptr, path, MAX_PATH);
  if (!length || length >= MAX_PATH)
    return 1;
  const auto marker = std::filesystem::path(path).replace_extension(L".started");
  HANDLE file = CreateFileW(marker.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW,
                            FILE_ATTRIBUTE_NORMAL, nullptr);
  if (file == INVALID_HANDLE_VALUE)
    return 1;
  return CloseHandle(file) ? 0 : 1;
}
