#include "VMTranslator.h"
#include <iostream>
#include <algorithm>
#include "CodeWriter.h"
#include "CommandType.h"

VMTranslator::VMTranslator(const std::filesystem::path& input_path)
	: output_file_path_(MakeOutputPath(input_path))
{
	for (const auto& vm_file : CollectTargetFiles(input_path))
	{
		parsers_.push_back(std::make_unique<Parser>(vm_file));
	}
}

void VMTranslator::DrawAnalysis() const
{
	std::cout << "ファイルの内容を解析します。" << std::endl;
	std::cout << "解析結果は以下の通りです。" << std::endl;
	std::cout << "----------------------------------------" << std::endl;
	for (const auto& parser : parsers_)
	{
		std::cout << parser->GetFileNameStem() << "ファイルの内容" << std::endl;
		for (; parser->HasMoreLines(); parser->NextLineRead())
		{
			switch (parser->GetCurrentCommandType())
			{
			case CommandType::C_ARITHMETIC:
				std::cout << "算術/論理コマンド：" << parser->GetCurrentCommandArg1();
				break;
			case CommandType::C_PUSH:
				std::cout << "PUSHコマンド セグメント：" << parser->GetCurrentCommandArg1() << "  値：" << parser->GetCurrentCommandArg2();
				break;
			case CommandType::C_POP:
				std::cout << "POPコマンド セグメント：" << parser->GetCurrentCommandArg1() << "  値：" << parser->GetCurrentCommandArg2();
				break;
			case CommandType::C_LABEL:
				std::cout << "LABELコマンド：" << parser->GetCurrentCommandArg1();
				break;
			case CommandType::C_GOTO:
				std::cout << "GOTOコマンド：" << parser->GetCurrentCommandArg1();
				break;
			case CommandType::C_IF:
				std::cout << "IF-GOTOコマンド：" << parser->GetCurrentCommandArg1();
				break;
			case CommandType::C_FUNCTION:
				std::cout << "FUNCTIONコマンド 関数名：" << parser->GetCurrentCommandArg1() << "  ローカル変数の数：" << parser->GetCurrentCommandArg2();
				break;
			case CommandType::C_CALL:
				std::cout << "CALLコマンド 関数名：" << parser->GetCurrentCommandArg1() << "  引数の数：" << parser->GetCurrentCommandArg2();
				break;
			case CommandType::C_RETURN:
				std::cout << "RETURNコマンド";
				break;
			default:
				std::cout << "その他";
				break;
			}

			std::cout << std::endl;
		}
		parser->ResetLineRead();//後から再度ループ回してリセットかけるのがめんどくさいのでここで読み終わったのをリセット
		std::cout << std::endl;
	}
	std::cout << "----------------------------------------" << std::endl;
}

void VMTranslator::Translate()
{
	std::cout << "アセンブリに変換してファイルに書き込みます" << std::endl;
	CodeWriter writer(output_file_path_);
	if (NeedsBootstrap())
	{
		writer.WriteBootstrap();
	}
	for (const auto& parser : parsers_)
	{
		for (; parser->HasMoreLines(); parser->NextLineRead())
		{
			switch (parser->GetCurrentCommandType())
			{
			case CommandType::C_ARITHMETIC:
				writer.WriteArithmetic(parser->GetCurrentCommandArg1());
				break;
			case CommandType::C_PUSH:
				writer.WritePush(parser->GetCurrentCommandArg1(), parser->GetCurrentCommandArg2(), parser->GetFileNameStem());
				break;
			case CommandType::C_POP:
				writer.WritePop(parser->GetCurrentCommandArg1(), parser->GetCurrentCommandArg2(), parser->GetFileNameStem());
				break;
			case CommandType::C_LABEL:
				writer.WriteLabel(parser->GetCurrentCommandArg1());
				break;
			case CommandType::C_GOTO:
				writer.WriteGoto(parser->GetCurrentCommandArg1());
				break;
			case CommandType::C_IF:
				writer.WriteIf(parser->GetCurrentCommandArg1());
				break;
			case CommandType::C_FUNCTION:
				writer.WriteFunction(parser->GetCurrentCommandArg1(), parser->GetCurrentCommandArg2());
				break;
			case CommandType::C_CALL:
				writer.WriteCall(parser->GetCurrentCommandArg1(), parser->GetCurrentCommandArg2());
				break;
			case CommandType::C_RETURN:
				writer.WriteReturn();
				break;
			default:
				break;
			}
		}
		parser->ResetLineRead();//後から再度ループ回してリセットかけるのがめんどくさいのでここで読み終わったのをリセット
	}
	writer.WriteEndLoop();
	writer.close();
	std::cout << "アセンブリへの変換が完了しました" << std::endl;
	std::cout << "----------------------------------------" << std::endl;
	
}

std::filesystem::path VMTranslator::MakeOutputPath(const std::filesystem::path & input)
{
	if (std::filesystem::is_directory(input))
	{
		//"Pong\"のように末尾に区切り文字があるとfilename()が空になるので、正規化してからフォルダ名を取り出す
		const std::filesystem::path directory = std::filesystem::canonical(input);
		const std::string output_file_name = directory.filename().string() + std::string(OUTPUT_FILE_EXTENSION);
		return directory / output_file_name;
	}

	std::filesystem::path output = input;
	output.replace_extension(OUTPUT_FILE_EXTENSION);
	return output;
}

std::vector<std::filesystem::path> VMTranslator::CollectTargetFiles(const std::filesystem::path& input)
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

/// <summary>
/// ブートストラップ(SPの初期化とSys.initの呼び出し)が必要かを判定する
/// Sys.vmを含まないプログラム(単体の関数のテストなど)でSys.initを呼ぶと未定義のラベルへジャンプしてしまうため、Sys.vmがある場合のみ必要とする
/// </summary>
bool VMTranslator::NeedsBootstrap() const
{
	return std::any_of(parsers_.begin(), parsers_.end(), [](const std::unique_ptr<Parser>& parser) {
		return parser->GetFileNameStem() == "Sys";
	});
}
