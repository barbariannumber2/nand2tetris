#pragma once
#include <filesystem>
#include <memory>
#include <vector>
#include "JackTokenizer.h"
class JackAnalyzer
{
public:
	JackAnalyzer(const std::filesystem::path& input_path);
	~JackAnalyzer() {};
private:
	static std::filesystem::path MakeOutputPath(const std::filesystem::path& input);
	static std::vector<std::filesystem::path> CollectTargetFiles(const std::filesystem::path& input);
private:
	constexpr static std::string_view TARGET_FILE_EXTENSION = ".jack";
	constexpr static std::string_view OUTPUT_FILE_EXTENSION = ".xml";
	const std::filesystem::path output_file_path_;
	std::vector<std::unique_ptr<JackTokenizer>> tokenizers_;
};

