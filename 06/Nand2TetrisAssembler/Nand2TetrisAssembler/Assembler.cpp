#include "Assembler.h"
#include <iostream>
#include <fstream>
#include <utility>
#include <bitset>
#include "Instruction.h"
#include "Code.h"


Assembler::Assembler(const std::filesystem::path& input_file_path)
	: output_file_path_(MakeOutputPath(input_file_path))
	, parser_(std::make_unique<Parser>(input_file_path))
{

}

void Assembler::DrawAnalysis()
{
	std::cout << "ファイルの内容を解析します。" << std::endl;
	std::cout << "解析結果は以下の通りです。" << std::endl;
	std::cout << "----------------------------------------" << std::endl;
	while (parser_->HasMoreLines())
	{
		switch (parser_->GetCurrentInstructionType())
		{
		case InstructionType::A_INSTRUCTION:
			std::cout << "A命令: " << parser_->GetCurrentSymbol() << std::endl;
			break;
		case InstructionType::C_INSTRUCTION:
			std::cout << "C命令: dest=" << parser_->GetCurrentDest() << ", comp=" << parser_->GetCurrentComp() << ", jump=" << parser_->GetCurrentJump() << std::endl;
			break;
		case InstructionType::L_INSTRUCTION:
			std::cout << "L命令: " << parser_->GetCurrentSymbol() << std::endl;
			break;
		default:
			break;
		}
		parser_->NextLineRead();
	}
	std::cout << "----------------------------------------" << std::endl;
	parser_->ResetLineRead();
}

void Assembler::ConvertInstructionsToBinary()
{
	std::cout << "命令をバイナリに変換します。" << std::endl;
	while (parser_->HasMoreLines())
	{
		std::pair<InstructionType, std::vector<std::string>> line_info = parser_->GetCurrentLineInfo();

		std::string binary_instruction;
		switch (line_info.first)
		{
		case InstructionType::A_INSTRUCTION:
			// A命令の処理
			// ここでA命令をバイナリに変換
			binary_instructions_.push_back(ConvertAInstructionToBinary(line_info.second[0]));
			break;
		case InstructionType::C_INSTRUCTION:
			// C命令の処理
			// ここでC命令をバイナリに変換
			binary_instructions_.push_back(ConvertCInstructionToBinary(line_info.second[0], line_info.second[1], line_info.second[2]));
			break;
		case InstructionType::L_INSTRUCTION:
			// L命令の処理
			// L命令はラベルなので、出力ファイルには書き込まない
			break;
		default:
			break;
		}

		parser_->NextLineRead();
	}
	std::cout << "命令のバイナリ変換が完了しました。" << std::endl;
}

void Assembler::WriteToOutputFile()
{
	std::ofstream output_file(output_file_path_);
	if (!output_file)
	{
		throw std::runtime_error("出力ファイルを開くことができませんでした。");
	}

	if (binary_instructions_.empty())
	{
		std::cout << "出力する命令がありません。" << std::endl;
		return;
	}

	//最後の行は改行は不要なので、最初の命令を書き込んだ後は改行を入れてから次の命令を書き込む
	output_file << binary_instructions_[0];
	for (std::size_t i=1;i<binary_instructions_.size(); i++)
	{
		output_file << std::endl << binary_instructions_[i];
	}
	output_file.close();
	std::cout << "出力ファイルに書き込みました: " << output_file_path_ << std::endl;
}

std::filesystem::path Assembler::MakeOutputPath(const std::filesystem::path& input)
{
    std::filesystem::path output = input;
    output.replace_extension(OUTPUT_FILE_EXTENSION);
    return output;
}

std::string Assembler::ConvertAInstructionToBinary(const std::string& symbol)
{
	// TODO:第一段階では一旦ラベルや変数はないものとしておく
	std::string binary_instruction = "0"; // A命令の先頭ビットは0
	return binary_instruction + std::bitset<15>(std::stoi(symbol)).to_string();
}

std::string Assembler::ConvertCInstructionToBinary(const std::string& dest, const std::string& comp, const std::string& jump)
{
	std::string binary_instruction = "111"; // C命令の先頭ビットは111
	return binary_instruction + Code::ConvertCompToBinary(comp) + Code::ConvertDestToBinary(dest) + Code::ConvertJumpToBinary(jump);
}

