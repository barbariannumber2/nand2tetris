#include "JackAnalyzer.h"
#include "CompilationEngine.h"
#include <iostream>
#include <algorithm>

JackAnalyzer::JackAnalyzer(const std::filesystem::path& input_path)
	: tokenizers_()
{
	const auto target_files = CollectTargetFiles(input_path);
	for (const auto& file : target_files)
	{
		tokenizers_.push_back(std::make_unique<JackTokenizer>(file));
	}
}


void JackAnalyzer::Compile()
{
	for (auto& tokenizer : tokenizers_)
	{
		std::cout << "コンパイル対象: " << tokenizer->GetSourceFilePath() << std::endl;
		CompilationEngine engine(MakeOutputPath(tokenizer->GetSourceFilePath()), *tokenizer);
		engine.CompileClass();
		engine.close();
	}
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


std::filesystem::path JackAnalyzer::MakeOutputPath(const std::filesystem::path& input)
{
	//○○T.xmlはトークナイザ単体の確認用ファイル
	/*std::filesystem::path stem = input.stem();
	stem += 'T';
	stem += OUTPUT_FILE_EXTENSION;
	std::filesystem::path output = input;
	output.replace_filename(stem);*/

	//最終結果は普通に○○.xml
	std::filesystem::path output = input;
	output.replace_extension(OUTPUT_FILE_EXTENSION);
	return output;
}