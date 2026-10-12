#pragma once
#include <filesystem>
#include <initializer_list>
#include <string_view>
#include "SymbolTable.h"
#include "VMWriter.h"
#include "KeywordType.h"
#include "TokenType.h"

class IJackTokenizer;
class CompilationEngine
{
public:
	CompilationEngine(const std::filesystem::path& output_file_path, IJackTokenizer& tokenizer);
	~CompilationEngine();

	void CompileClass();
private:
	void CompileClassVarDec();
	void CompileSubroutine();
	void CompileParameterList();
	void CompileSubroutineBody(KeywordType subroutine_type, std::string_view subroutine_name);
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

	void CompileIntConstant();
	void CompileStringConstant();
	void CompileKeywordConstant();

	std::string_view ConsumeExpectedToken(std::initializer_list<TokenType> expected_types, std::string_view error_message);
	KeywordType ConsumeExpectedKeyword(std::initializer_list <KeywordType> expected_keywords, std::string_view error_message);
	std::optional<KeywordType> TryConsumeExpectedKeyword(std::initializer_list <KeywordType> expected_keywords);
	void ConsumeExpectedSymbol(std::string_view expected_symbol, std::string_view error_message);
	bool TryConsumeExpectedSymbol(std::string_view expected_symbol);
	std::string_view ConsumeExpectedVarType(std::string_view error_message);
	std::string_view ConsumeExpectedReturnType(std::string_view error_message);


	
	//11章、ステージ1のシンボルテーブル実装に伴うXML出力の追加
	void WriteSymbolTableData(std::string_view name,bool usage,SymbolTable& symbol_table);
	void WriteClassIdentifierData(std::string_view name);
	void WriteSubroutineIdentifierData(std::string_view name);

	void WriteOperator(std::string_view symbol);
	SegmentType ConvertSymbolKindToSegment(SymbolKind kind);
private:
	IJackTokenizer& tokenizer_;
	VMWriter vm_writer_;
	SymbolTable class_symbol_table_;
	SymbolTable	subroutine_symbol_table_;
	std::string current_class_name_;
	std::size_t label_count_;
};

