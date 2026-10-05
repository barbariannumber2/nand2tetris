#pragma once
#include <filesystem>
#include <fstream>
#include <initializer_list>
#include <string_view>
#include <functional>
#include "SymbolTable.h"
#include "KeywordType.h"
#include "TokenType.h"

class IJackTokenizer;
class CompilationEngine
{
public:
	CompilationEngine(const std::filesystem::path& output_file_path, IJackTokenizer& tokenizer);
	~CompilationEngine();

	void CompileClass();
	void CompileClassVarDec();
	void CompileSubroutine();
	void CompileParameterList();
	void CompileSubroutineBody();
	void CompileVarDec();
	void CompileStatements();
	void CompileLet();
	void CompileIf();
	void CompileWhile();
	void CompileDo();
	void CompileReturn();
	void CompileExpression();
	void CompileTerm();
	std::size_t CompileExpressionList();
	/// <summary>
	/// 書き込み先ファイルを明示的に閉じる
	/// デストラクタでも勝手に呼ばれるので呼ばなくてもよい
	/// </summary>
	void close();
private:
	using IsExpectedFunc = std::function<bool(const IJackTokenizer&)>;

	void ConsumeExpectedToken(std::initializer_list<TokenType> expected_types, std::string_view error_message);
	void ConsumeExpectedKeyword(std::initializer_list <KeywordType> expected_keywords, std::string_view error_message);
	void ConsumeExpectedSymbol(std::string_view expected_symbol, std::string_view error_message);
	void ConsumeIfVarType(std::string_view error_message);
	void ConsumeIfReturnType(std::string_view error_message);
	void ConsumeIfExpected(IsExpectedFunc is_expected_func, std::string_view error_message);

	void WriteCurrentToken();
	void WriteBlockStartTag(const std::string_view tag_name);
	void WriteBlockEndTag(const std::string_view tag_name);
	
	//11章、ステージ1のシンボルテーブル実装に伴うXML出力の追加
	void WriteSymbolTableData(std::string_view name,bool usage,SymbolTable& symbol_table);
	void WriteClassIdentifierData(std::string_view name);
	void WriteSubroutineIdentifierData(std::string_view name);
private:
	std::ofstream output_stream_;
	IJackTokenizer& tokenizer_;
	SymbolTable class_symbol_table_;
	SymbolTable	subroutine_symbol_table_;
};

