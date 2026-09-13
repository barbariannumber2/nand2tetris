#pragma once
#include <filesystem>
#include <fstream>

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
	void WriteCurrentToken();
	void WriteBlockStartTag(const std::string_view tag_name);
	void WriteBlockEndTag(const std::string_view tag_name);
	
private:
	std::ofstream output_stream_;
	IJackTokenizer& tokenizer_;
};

