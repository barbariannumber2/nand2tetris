#include "JackAnalyzer.h"
#include <iostream>

JackAnalyzer::JackAnalyzer(const std::filesystem::path& input_path)
	: output_file_path_(MakeOutputPath(input_path))
	, tokenizers_()
{
	const auto target_files = CollectTargetFiles(input_path);
	for (const auto& file : target_files)
	{
		tokenizers_.emplace_back(std::make_unique<JackTokenizer>(file));
	}
}


std::filesystem::path JackAnalyzer::MakeOutputPath(const std::filesystem::path& input)
{
	if (std::filesystem::is_directory(input))
	{
		const std::string output_file_name = input.filename().string() + std::string(OUTPUT_FILE_EXTENSION);
		return input / output_file_name;
	}

	std::filesystem::path output = input;
	output.replace_extension(OUTPUT_FILE_EXTENSION);
	return output;
}

std::vector<std::filesystem::path> JackAnalyzer::CollectTargetFiles(const std::filesystem::path& input)
{
	if (std::filesystem::is_regular_file(input))
	{
		if (input.extension() != TARGET_FILE_EXTENSION)
		{
			throw std::runtime_error(std::string(TARGET_FILE_EXTENSION) + "ファイルを指定してください。");
		}
		return { input };
	}

	if (!std::filesystem::is_directory(input))
	{
		throw std::runtime_error("入力パスがファイルまたはフォルダではありません。");
	}

	std::vector<std::filesystem::path> files;
	for (const auto& entry : std::filesystem::directory_iterator(input))
	{
		if (entry.is_regular_file() && entry.path().extension() == TARGET_FILE_EXTENSION)
		{
			files.push_back(entry.path());
		}
	}

	// directory_iterator の順序は保証されないため、出力を再現可能にする。
	std::sort(files.begin(), files.end());

	if (files.empty())
	{
		throw std::runtime_error("フォルダ内に " + std::string(TARGET_FILE_EXTENSION) + " ファイルがありません。");
	}
	return files;
}