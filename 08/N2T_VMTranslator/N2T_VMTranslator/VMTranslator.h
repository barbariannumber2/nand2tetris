#pragma once
#include <filesystem>
#include <memory>
#include <vector>
#include "Parser.h"


class VMTranslator
{
public:
	VMTranslator(const std::filesystem::path& input_path);
	~VMTranslator() {};

	void DrawAnalysis() const;
	void Translate();
private:
	static std::filesystem::path MakeOutputPath(const std::filesystem::path& input);
	static std::vector<std::filesystem::path> CollectTargetFiles(const std::filesystem::path& input);
	bool NeedsBootstrap() const;
private:
	constexpr static std::string_view TARGET_FILE_EXTENSION = ".vm";
	constexpr static std::string_view OUTPUT_FILE_EXTENSION = ".asm";

	const std::filesystem::path output_file_path_;
	/*std::unique_ptr<Parser> parser_;*/
	std::vector<std::unique_ptr<Parser>> parsers_;
};

