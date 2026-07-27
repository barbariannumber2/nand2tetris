#include "VMTranslator.h"
#include <iostream>
#include "CodeWriter.h"
#include "CommandType.h"

VMTranslator::VMTranslator(const std::filesystem::path& input_file_path)
	: output_file_path_(MakeOutputPath(input_file_path))
	, parser_(std::make_unique<Parser>(input_file_path))
{}

void VMTranslator::DrawAnalysis() const
{
	std::cout << "ファイルの内容を解析します。" << std::endl;
	std::cout << "解析結果は以下の通りです。" << std::endl;
	std::cout << "----------------------------------------" << std::endl;
	while (parser_->HasMoreLines())
	{
		switch (parser_->GetCurrentCommandType())
		{
		case CommandType::C_ARITHMETIC:
			std::cout << "算術/論理コマンド：" << parser_->GetCurrentCommandArg1();
			break;
		case CommandType::C_PUSH:
			std::cout << "PUSHコマンド セグメント：" << parser_->GetCurrentCommandArg1() << "  値：" << parser_->GetCurrentCommandArg2();
			break;
		case CommandType::C_POP:
			std::cout << "POPコマンド セグメント：" << parser_->GetCurrentCommandArg1() << "  値：" << parser_->GetCurrentCommandArg2();
			break;
		case CommandType::C_LABEL:
			std::cout << "LABELコマンド：" << parser_->GetCurrentCommandArg1();
			break;
		case CommandType::C_GOTO:
			std::cout << "GOTOコマンド：" << parser_->GetCurrentCommandArg1();
			break;
		case CommandType::C_IF:
			std::cout << "IF-GOTOコマンド：" << parser_->GetCurrentCommandArg1();
			break;
		case CommandType::C_FUNCTION:
			std::cout << "FUNCTIONコマンド 関数名：" << parser_->GetCurrentCommandArg1() << "  ローカル変数の数：" << parser_->GetCurrentCommandArg2();
			break;
		case CommandType::C_CALL:
			std::cout << "CALLコマンド 関数名：" << parser_->GetCurrentCommandArg1() << "  引数の数：" << parser_->GetCurrentCommandArg2();
			break;
		case CommandType::C_RETURN:
			std::cout << "RETURNコマンド";
			break;
		default:
			std::cout << "その他";
			break;
		}

		std::cout << std::endl;
		parser_->NextLineRead();
	}

	std::cout << "----------------------------------------" << std::endl;
	parser_->ResetLineRead();
}

void VMTranslator::Translate()
{
	std::cout << "アセンブリに変換してファイルに書き込みます" << std::endl;
	CodeWriter writer(output_file_path_);
	for (; parser_->HasMoreLines(); parser_->NextLineRead())
	{
		switch (parser_->GetCurrentCommandType())
		{
		case CommandType::C_ARITHMETIC:
			writer.WriteArithmetic(parser_->GetCurrentCommandArg1());
			break;
		case CommandType::C_PUSH:
			writer.WritePush(parser_->GetCurrentCommandArg1(), parser_->GetCurrentCommandArg2());
			break;
		case CommandType::C_POP:
			writer.WritePop(parser_->GetCurrentCommandArg1(), parser_->GetCurrentCommandArg2());
			break;
		case CommandType::C_LABEL:
			writer.WriteLabel(parser_->GetCurrentCommandArg1());
			break;
		case CommandType::C_GOTO:
			writer.WriteGoto(parser_->GetCurrentCommandArg1());
			break;
		case CommandType::C_IF:
			writer.WriteIf(parser_->GetCurrentCommandArg1());
			break;
		case CommandType::C_FUNCTION:
			
			break;
		case CommandType::C_CALL:
			
			break;
		case CommandType::C_RETURN:
			
			break;
		default:
			break;
		}
	}
	writer.WriteEndLoop();
	writer.close();
	std::cout << "アセンブリへの変換が完了しました" << std::endl;
	std::cout << "----------------------------------------" << std::endl;
	parser_->ResetLineRead();
}

std::filesystem::path VMTranslator::MakeOutputPath(const std::filesystem::path & input)
{
	std::filesystem::path output = input;
	output.replace_extension(OUTPUT_FILE_EXTENSION);
	return output;
}
