#pragma once
#include <filesystem>
#include <string>

// 完整写入并关闭同目录独占临时文件后，再 rename；失败不删除目的文件。
void replaceCandidateFile(const std::filesystem::path& destination, const std::string& contents);
