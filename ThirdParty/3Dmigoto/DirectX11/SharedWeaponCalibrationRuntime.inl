// Keep all new files beside Metro, even when a launcher changes the CWD.
static const std::wstring& HandFitDirectory() {
    static const std::wstring path = [] {
        std::wstring exe(32768, L'\0');
        const auto length = GetModuleFileNameW(nullptr, &exe[0], static_cast<DWORD>(exe.size()));
        if (!length || length >= exe.size()) return std::wstring{};
        const auto separator = exe.find_last_of(L"\\/", length - 1);
        if (separator == std::wstring::npos) return std::wstring{};
        exe.resize(separator + 1);
        return exe;
    }();
    return path;
}

static FILE* OpenHandFit(const wchar_t* name,bool legacy) {
    FILE* file=nullptr;
    const auto& dir=HandFitDirectory();
    if(dir.empty())return nullptr;
    if(_wfopen_s(&file,(dir+name).c_str(),L"r")==ENOENT&&legacy)
        _wfopen_s(&file,name,L"r");
    return file;
}
