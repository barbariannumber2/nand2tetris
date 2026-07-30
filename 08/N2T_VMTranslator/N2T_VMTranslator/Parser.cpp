#include "Parser.h"
#include <fstream>
#include <iostream>
#include <sstream>
#include <unordered_map>
#include "CommandType.h"
#include "MyUtility.h"

namespace
{
	const std::unordered_map<std::string, CommandType> COMMAND_MAP
	{
		{"add",CommandType::C_ARITHMETIC},
		{"sub",CommandType::C_ARITHMETIC},
		{"neg",CommandType::C_ARITHMETIC},
		{"eq",CommandType::C_ARITHMETIC},
		{"gt",CommandType::C_ARITHMETIC},
		{"lt",CommandType::C_ARITHMETIC},
		{"and",CommandType::C_ARITHMETIC},
		{"or",CommandType::C_ARITHMETIC},
		{"not",CommandType::C_ARITHMETIC},
		{"push",CommandType::C_PUSH},
		{"pop",CommandType::C_POP},
		{"label",CommandType::C_LABEL},
		{"goto",CommandType::C_GOTO},
		{"if-goto",CommandType::C_IF},
		{"function",CommandType::C_FUNCTION},
		{"call",CommandType::C_CALL},
		{"return",CommandType::C_RETURN}
	};
}

Parser::Parser(const std::filesystem::path& file_path)
	: source_file_stem_(file_path.stem().string())//string()はC++26で非推奨となる
	, file_contents_()
{
	std::ifstream file(file_path);
	if (!file)
	{
		std::cerr << "ファイルを開くのに失敗しました。　ファイルパス: " << file_path << std::endl;
		throw std::runtime_error("ファイルを開くのに失敗しました。");
	}

	//実装途中のロジックの確認も兼ねて、読み込んで保存した内容を出力
	std::cout << "ファイルの内容を読み込みます。" << std::endl;
	std::cout << "読み込んだ内容は以下の通りです。" << std::endl;
	std::cout << "----------------------------------------" << std::endl;

	std::string line;
	while (std::getline(file, line))
	{
		RemoveComment(line);
		Trim(line);
		if (line.empty())
		{
			continue;
		}
		//std::cout << line << std::endl;

		std::istringstream iss(line);
		std::vector<std::string> words;
		std::string word;
		while (iss >> word)
		{
			std::cout << word << " ";
			words.push_back(std::move(word));
		}
		std::cout << std::endl;
		
		FileContent content;
		content.command_type = COMMAND_MAP.at(words[0]);
		switch (content.command_type.value())
		{
		case CommandType::C_ARITHMETIC:
			content.arg1 = words[0];
			break;

		case CommandType::C_PUSH: [[fallthrough]];
		case CommandType::C_POP: [[fallthrough]];
		case CommandType::C_FUNCTION: [[fallthrough]];
		case CommandType::C_CALL:
			if (words.size() == 3)
			{
				content.arg1 = words[1];
				content.arg2 = SToSt(words[2]);
			}
			else
			{
				throw std::runtime_error("コマンドが適切な構文で書かれていません");
			}
			break;
		case CommandType::C_LABEL:
		case CommandType::C_GOTO:
		case CommandType::C_IF:
			if (words.size() == 2)
			{
				content.arg1 = words[1];
			}
			else
			{
				throw std::runtime_error("コマンドが適切な構文で書かれていません");
			}
			break;
		case CommandType::C_RETURN:
			//引数はなく、対応する文字列も一つなのでタイプ以外保持する必要はない
			break;
		default:
			break;
		}
		
		file_contents_.push_back(content);//有効行だけ保存
	}

	std::cout << "----------------------------------------" << std::endl;

	file.close();
}

bool Parser::HasMoreLines() const
{
	return current_line_index_ < file_contents_.size();
}

std::string Parser::GetFileNameStem() const
{
	return source_file_stem_;
}

CommandType Parser::GetCurrentCommandType() const
{
	if (IsOutOfRange())
	{
		throw std::out_of_range("indexが正しく設定されていない状態でGetCurrentCommandType()が呼び出されました。");
	}
	
	return file_contents_[current_line_index_].command_type.value();
}

std::string_view Parser::GetCurrentCommandArg1() const
{
	if (IsOutOfRange())
	{
		throw std::out_of_range("indexが正しく設定されていない状態でGetCurrentCommandArg1()が呼び出されました。");
	}
	return file_contents_[current_line_index_].arg1;
}

std::size_t Parser::GetCurrentCommandArg2() const
{
	if (IsOutOfRange())
	{
		throw std::out_of_range("indexが正しく設定されていない状態でGetCurrentCommandArg2()が呼び出されました。");
	}
	return file_contents_[current_line_index_].arg2.value();
}
