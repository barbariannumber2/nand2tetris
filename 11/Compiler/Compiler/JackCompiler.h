#pragma once
#include <filesystem>
#include <memory>
#include <vector>
#include "JackTokenizer.h"
class JackCompiler
{
public:
	JackCompiler(const std::filesystem::path& input_path);
	~JackCompiler() {};
	void Compile();
private:
	static std::vector<std::filesystem::path> CollectTargetFiles(const std::filesystem::path& input);
	static std::filesystem::path MakeOutputPath(const std::filesystem::path& input);
private:
	constexpr static std::string_view TARGET_FILE_EXTENSION = ".jack";
	constexpr static std::string_view OUTPUT_FILE_EXTENSION = ".vm";
	std::vector<std::unique_ptr<JackTokenizer>> tokenizers_;
};

