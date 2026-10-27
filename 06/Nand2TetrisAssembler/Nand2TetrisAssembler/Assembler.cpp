#include "Assembler.h"
#include <iostream>
#include <fstream>
#include <utility>
#include <charconv>
#include "Instruction.h"
#include "Code.h"


Assembler::Assembler(const std::filesystem::path& input_file_path)
	: output_file_path_(MakeOutputPath(input_file_path))
	, parser_(std::make_unique<Parser>(input_file_path))
	, symbol_table_(std::make_unique<SymbolTable>())
{

}

void Assembler::Assemble()
{
	BuildSymbolTable();
	ConvertInstructionsToBinary();
	WriteToOutputFile();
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

void Assembler::BuildSymbolTable()
{
	std::cout << "シンボルテーブルを構築します。" << std::endl;

	//ループ用indexの初期化ではないのでforの構造が読みにくいかも
	//whileにしてそれぞれ分離しても良いが、とりあえず全部ループ内の処理に関するものなのでforで書くとする
	for (std::size_t rom_address = 0; parser_->HasMoreLines(); parser_->NextLineRead())
	{
		if (parser_->GetCurrentInstructionType() != InstructionType::L_INSTRUCTION)
		{
			rom_address++;
			continue;
		}

		const std::string& symbol = parser_->GetCurrentSymbol();
		if (symbol_table_->Contains(symbol))
		{
			continue;
		}

		symbol_table_->AddLabel(symbol, rom_address);
	}
	parser_->ResetLineRead();//バイナリ変換のために再度先頭から読み込む必要があるのでリセットしておく

	std::cout << "シンボルテーブルの構築が完了しました。" << std::endl;
	std::cout << "----------------------------------------" << std::endl;
}

void Assembler::ConvertInstructionsToBinary()
{
	std::cout << "命令をバイナリに変換します。" << std::endl;
	while (parser_->HasMoreLines())
	{
		std::pair<InstructionType, std::vector<std::string>> line_info = parser_->GetCurrentLineInfo();

		switch (line_info.first)
		{
		case InstructionType::A_INSTRUCTION:
		{
			std::size_t symbol_value = ResolveAInstruction(line_info.second[0]);
			binary_instructions_.push_back(Code::ConvertAValueToBinary(symbol_value));
			break;
		}
		case InstructionType::C_INSTRUCTION:
			binary_instructions_.push_back(Code::ConvertCInstructionToBinary(line_info.second[0], line_info.second[1], line_info.second[2]));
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
	parser_->ResetLineRead();
	std::cout << "命令のバイナリ変換が完了しました。" << std::endl;
	std::cout << "----------------------------------------" << std::endl;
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
	for (std::size_t i = 1; i < binary_instructions_.size(); i++)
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

std::size_t Assembler::ResolveAInstruction(const std::string& symbol)
{
	std::size_t value;
	auto[ptr,ec] = std::from_chars
	(
		symbol.data(),
		symbol.data() + symbol.size(),
		value
	);
	if (ec == std::errc() && ptr == symbol.data() + symbol.size())
	{
		return value;
	}
	else if (ec == std::errc() || ec == std::errc::result_out_of_range)
	{
		//数字で始まるシンボルは仕様上存在しないので、数字で始まるのに数値として読み切れないものは不正な値として扱う
		throw std::runtime_error("A命令の値が不正です: " + symbol);
	}
	else
	{
		if (symbol_table_->Contains(symbol) == false)
		{
			symbol_table_->AddVariable(symbol);
		}
		return symbol_table_->GetAddress(symbol);
	}


	/*try 
	{
		int value = std::stoi(symbol);
		return value;
	}
	catch (const std::invalid_argument&)
	{
		if (symbol_table_->Contains(symbol)==false)
		{
			symbol_table_->AddVariable(symbol);
		}
		return symbol_table_->GetAddress(symbol);
	}*/
}