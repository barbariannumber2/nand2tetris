#include "Parser.h"
#include <fstream>
#include <iostream>
#include "Instruction.h"
#include "MyUtility.h"

Parser::Parser(const std::filesystem::path& file_path)
	: file_contents_()
{ 
	std::ifstream file(file_path);
	if (! file)
	{
		std::cerr << "ファイルを開くのに失敗しました。　ファイルパス: " << file_path << std::endl;
		throw std::runtime_error("ファイルを開くのに失敗しました。");
	}

	//実装途中のロジックの確認も兼ねて、読み込んで保存した内容を出力
	std::cout << "ファイルの内容を読み込みます。" << std::endl;
	std::cout << "読み込んだ内容は以下の通りです。" << std::endl;
	std::cout << "----------------------------------------" << std::endl;

	std::string line;
	while (std::getline(file,line) )
	{
		RemoveComment(line);
		Trim(line);
		if (line.empty())
		{
			continue;
		}
		
		
		std::cout << line << std::endl;
		FileContent content;
		content.line = std::move(line);
		file_contents_.push_back(content);//有効行だけ保存
	}

	std::cout << "----------------------------------------" << std::endl;
	
	file.close();

	for (auto& content : file_contents_)
	{
		content.instruction_type = DetermineInstructionType(content.line);
	}
}

bool Parser::HasMoreLines() const
{
	return index_ < file_contents_.size();
}


std::pair<InstructionType, std::vector<std::string>> Parser::GetCurrentLineInfo() const
{
	if (IsOutOfRange())
	{
		throw std::out_of_range("indexが正しく設定されていない状態でGetCurrentLineInfo()が呼び出されました。");
	}
	//構造を変えないなら、多分parser呼び出し側でtypeチェックして各データ取得処理を呼び出す方が良いとは思う
	//(後続のバイナリ変換処理のためにtypeの判別が必要なため、これで取得処理をまとめても呼び出し側のswitch分岐は減らせない)
	switch (GetCurrentInstructionType())
	{
	case InstructionType::A_INSTRUCTION:
		return std::make_pair(InstructionType::A_INSTRUCTION, std::vector<std::string>{GetCurrentSymbol()});
		break;
	case InstructionType::C_INSTRUCTION:
		return std::make_pair(InstructionType::C_INSTRUCTION, std::vector<std::string>{GetCurrentDest(), GetCurrentComp(), GetCurrentJump()});
		break;
	case InstructionType::L_INSTRUCTION:
		return std::make_pair(InstructionType::L_INSTRUCTION, std::vector<std::string>{GetCurrentSymbol()});
		break;
	default:
		throw std::logic_error("不正なInstructionTypeがGetCurrentLineInfo()で検出されました。");
		break;
	}

	return std::pair<InstructionType, std::vector<std::string>>();
}

InstructionType Parser::GetCurrentInstructionType() const
{
	if (IsOutOfRange())
	{
		throw std::out_of_range("indexが正しく設定されていない状態でCurrentInstructionType()が呼び出されました。");
	}
	return file_contents_[index_].instruction_type.value();
}

std::string Parser::GetCurrentSymbol() const
{
	if (IsOutOfRange())
	{
		throw std::out_of_range("indexが正しく設定されていない状態でCurrentSymbol()が呼び出されました。");
	}

	switch (file_contents_[index_].instruction_type.value())
	{
	case InstructionType::A_INSTRUCTION:
		return file_contents_[index_].line.substr(1);//@を除外したシンボル
		break;
	case InstructionType::C_INSTRUCTION:
		//C命令はシンボルを持たない
		throw std::logic_error("「C命令」と解釈されている行でCurrentSymbol()が呼び出されました。");
		break;
	case InstructionType::L_INSTRUCTION:
		return file_contents_[index_].line.substr(1, file_contents_[index_].line.size() - 2);//()を除外したシンボル
	default:
		throw std::logic_error("不正なInstructionTypeがCurrentSymbol()で検出されました。");
	}
}

std::string Parser::GetCurrentDest() const
{
	if (IsOutOfRange())
	{
		throw std::out_of_range("indexが正しく設定されていない状態でDest()が呼び出されました。");
	}
	if (file_contents_[index_].instruction_type.value() != InstructionType::C_INSTRUCTION)
	{
		throw std::logic_error("「C命令ではない」と解釈されている行でDest()が呼び出されました。");
	}

	const std::size_t equal_pos = file_contents_[index_].line.find('=');
	if (IsNotFound(equal_pos))
	{
		return ""; // '='が見つからない場合はdest部無しの命令文なので空文字列を返す
	}
	else
	{
		return file_contents_[index_].line.substr(0, equal_pos);
	}
}

std::string Parser::GetCurrentComp() const
{
	if (IsOutOfRange())
	{
		throw std::out_of_range("indexが正しく設定されていない状態でComp()が呼び出されました。");
	}
	if (file_contents_[index_].instruction_type.value() != InstructionType::C_INSTRUCTION)
	{
		throw std::logic_error("「C命令ではない」と解釈されている行でComp()が呼び出されました。");
	}


	const std::size_t equal_pos = file_contents_[index_].line.find('=');
	// '='が見つからない場合はdest部無しの命令文なので、comp部は行の先頭から始まる
	const std::size_t start_pos = IsNotFound(equal_pos) ? 0 : equal_pos + 1;

	const std::size_t semicolon_pos = file_contents_[index_].line.find(';');
	// ';'が見つからない場合はjump部無しの命令文なので、comp部は行の末尾まで続く
	const std::size_t end_pos = IsNotFound(semicolon_pos) ? file_contents_[index_].line.size() : semicolon_pos;

	return file_contents_[index_].line.substr(start_pos, end_pos - start_pos);
}

std::string Parser::GetCurrentJump() const
{
	if (IsOutOfRange())
	{
		throw std::out_of_range("indexが正しく設定されていない状態でJump()が呼び出されました。");
	}
	if (file_contents_[index_].instruction_type.value() != InstructionType::C_INSTRUCTION)
	{
		throw std::logic_error("「C命令ではない」と解釈されている行でJump()が呼び出されました。");
	}

	const std::size_t semicolon_pos = file_contents_[index_].line.find(';');
	if (IsNotFound(semicolon_pos))
	{
		return ""; // ';'が見つからない場合はjump部無しの命令文なので空文字列を返す
	}
	else
	{
		return file_contents_[index_].line.substr(semicolon_pos + 1);
	}
}

InstructionType Parser::DetermineInstructionType(const std::string& line) const
{
	if (line[0] == '@')
	{
		return InstructionType::A_INSTRUCTION;
	}
	else if (line[0] == '(' && line.back() == ')')
	{
		return InstructionType::L_INSTRUCTION;
	}
	else
	{
		return InstructionType::C_INSTRUCTION;
	}
}