#include "CandidateExport.h"
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <iomanip>
#include <random>
#include <sstream>
#include <stdexcept>

void replaceCandidateFile(const std::filesystem::path& destination, const std::string& contents)
{
    std::filesystem::path temporary;
    std::FILE* file = nullptr;
    bool ownsTemporary = false;
    auto fail = [&](const char* operation) {
        throw std::runtime_error(std::string(operation)+": "+std::strerror(errno));
    };
    try {
        std::random_device random;
        for (int attempt=0; attempt<16; ++attempt) {
            std::ostringstream suffix;
            for (int i=0; i<4; ++i) suffix<<std::hex<<std::setw(8)<<std::setfill('0')<<random();
            temporary=destination.parent_path()/(destination.filename().string()+".tmp."+suffix.str());
            // C11 的 x 模式独占创建，碰撞时不会截断别人已有的临时文件。
            file=std::fopen(temporary.string().c_str(),"wbx");
            if (file) { ownsTemporary=true; break; }
            if (errno!=EEXIST) fail("Create temporary file failed");
            temporary.clear(); // 未取得所有权，不清理别人的文件。
        }
        if (!file) throw std::runtime_error("Cannot create unique candidate temporary file");
        if (std::fwrite(contents.data(),1,contents.size(),file)!=contents.size()) fail("Write failed");
        if (std::fflush(file)!=0) fail("Flush failed");
        const int closeResult=std::fclose(file);
        file=nullptr; // fclose 失败也不能重复使用/关闭这个 stream。
        if (closeResult!=0) fail("Close failed");
        // macOS 同目录 rename 原子替换现有文件；其他平台失败时保留旧文件。
        std::filesystem::rename(temporary,destination);
        temporary.clear();
    } catch (...) {
        if (file) std::fclose(file);
        if (ownsTemporary && !temporary.empty()) {
            std::error_code ignored;
            std::filesystem::remove(temporary,ignored);
        }
        throw;
    }
}
