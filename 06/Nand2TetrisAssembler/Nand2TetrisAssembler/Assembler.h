#pragma once

#include <filesystem>
#include <string>
#include <memory>
#include <vector>
#include "Parser.h"
#include "SymbolTable.h"


class Assembler
{
public:
	Assembler(const std::filesystem::path& input_file_path);
	~Assembler() {};
	void Assemble();

	void DrawAnalysis();

private:
	void BuildSymbolTable();

	void ConvertInstructionsToBinary();

	void WriteToOutputFile();

	//Effective C++には確か「メンバ関数より普通の関数」みたいなことが書いてあり、
	//この関数は拡張子定義と一緒にcpp側で非メンバとして定義することもできる。
	// が、「.hack」という拡張子及びその拡張子を利用した出力ファイル作成はAssemblerクラスの責務として妥当だと思うので
	// メンバ関数にする(staticメンバ関数だから変に非staticの非constメンバを触るリスクもないし)
	static std::filesystem::path MakeOutputPath(const std::filesystem::path& input);

	std::size_t ResolveAInstruction(const std::string& symbol);
private:
	constexpr static std::string_view OUTPUT_FILE_EXTENSION = ".hack";

	const std::filesystem::path output_file_path_;
	std::unique_ptr<Parser> parser_;
	std::unique_ptr<SymbolTable> symbol_table_;
	std::vector<std::string> binary_instructions_;
};

