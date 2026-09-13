#include "CompilationEngine.h"
#include "IJackTokenizer.h"
#include "KeywordType.h"
#include "TokenType.h"
#include <unordered_map>

namespace 
{
	const std::unordered_map<TokenType, std::string_view> TOKEN_TYPE_TAG_NAME = {
	{ TokenType::KEYWORD, "keyword" },
	{ TokenType::SYMBOL, "symbol" },
	{ TokenType::IDENTIFIER, "identifier" },
	{ TokenType::INT_CONST, "integerConstant" },
	{ TokenType::STRING_CONST, "StringConstant" }
	};
}

CompilationEngine::CompilationEngine(const std::filesystem::path& output_file_path, IJackTokenizer& tokenizer)
	: output_stream_(output_file_path)
	, tokenizer_(tokenizer)
{}

CompilationEngine::~CompilationEngine()
{
	close();
}

void CompilationEngine::CompileClass()
{
	if(tokenizer_.GetCurrentKeywordType() != KeywordType::CLASS)
	{
		throw std::runtime_error("現在のトークンがclass キーワードではない時にCompileClassが呼び出されました");
	}
	std::string_view keyword = tokenizer_.GetCurrentKeywordString();
	WriteBlockStartTag(keyword);
	tokenizer_.ReadNextToken();

	if (tokenizer_.GetCurrentTokenType() != TokenType::IDENTIFIER)
	{
		throw std::runtime_error("classキーワードの次がIdentifierになっていません");
	}
	WriteCurrentToken();
	tokenizer_.ReadNextToken();

	if(tokenizer_.GetCurrentTokenType() != TokenType::SYMBOL || tokenizer_.GetCurrentSymbol() != "{")
	{
		throw std::runtime_error("class名の次が '{' になっていません");
	}
	WriteCurrentToken();
	tokenizer_.ReadNextToken();

	CompileClassVarDec();
	CompileSubroutine();

	if (tokenizer_.GetCurrentTokenType() != TokenType::SYMBOL || tokenizer_.GetCurrentSymbol() != "}")
	{
		throw std::runtime_error(" クラス定義の'}' が正しい位置に見つかりません");
	}
	WriteCurrentToken();
	tokenizer_.ReadNextToken();

	WriteBlockEndTag(keyword);
}

void CompilationEngine::CompileClassVarDec()
{
	if (tokenizer_.GetCurrentTokenType() != TokenType::KEYWORD)
	{
		return;
	}
	if(tokenizer_.GetCurrentKeywordType() != KeywordType::STATIC && tokenizer_.GetCurrentKeywordType() != KeywordType::FIELD)
	{
		return;
	}
	WriteCurrentToken();
	tokenizer_.ReadNextToken();

	if (tokenizer_.GetCurrentTokenType() != TokenType::KEYWORD && tokenizer_.GetCurrentTokenType() != TokenType::IDENTIFIER)
	{
		throw std::runtime_error("classVarDecの型が正しく設定されていません");
	}
	//ちょっとめんどくさいのでキーワードの詳細な型の判定は一旦さぼる、キーワードかIdentifierかだけみる
	WriteCurrentToken();
	tokenizer_.ReadNextToken();


	if (tokenizer_.GetCurrentTokenType() != TokenType::IDENTIFIER)
	{
		throw std::runtime_error("classVarDecの変数名が正しく設定されていません");
	}
	WriteCurrentToken();
	tokenizer_.ReadNextToken();

	while (tokenizer_.GetCurrentTokenType() == TokenType::SYMBOL && tokenizer_.GetCurrentSymbol() == ",")
	{
		WriteCurrentToken();
		tokenizer_.ReadNextToken();
		if (tokenizer_.GetCurrentTokenType() != TokenType::IDENTIFIER)
		{
			throw std::runtime_error("classVarDecの連続した変数定義が正しい構造になっていません");
		}
		WriteCurrentToken();
		tokenizer_.ReadNextToken();
	}

	if (tokenizer_.GetCurrentTokenType() != TokenType::SYMBOL || tokenizer_.GetCurrentSymbol() != ";")
	{
		throw std::runtime_error("classVarDecの最後が';'になっていません");
	}
	WriteCurrentToken();
	tokenizer_.ReadNextToken();

	CompileClassVarDec();//再帰的に呼び出して、連続するclassVarDecを処理する
}

void CompilationEngine::CompileSubroutine()
{}

void CompilationEngine::CompileParameterList()
{}

void CompilationEngine::CompileVarDec()
{}

void CompilationEngine::CompileStatements()
{}

void CompilationEngine::CompileLet()
{}

void CompilationEngine::CompileIf()
{}

void CompilationEngine::CompileWhile()
{}

void CompilationEngine::CompileDo()
{}

void CompilationEngine::CompileReturn()
{}

void CompilationEngine::CompileExpression()
{}

void CompilationEngine::CompileTerm()
{}

std::size_t CompilationEngine::CompileExpressionList()
{
	return 0;
}
void CompilationEngine::close()
{
	output_stream_.close();
}

void CompilationEngine::WriteCurrentToken()
{
	std::string_view token_tag = TOKEN_TYPE_TAG_NAME.at(tokenizer_.GetCurrentTokenType());
	output_stream_ << '<' << token_tag << '> ';
	switch (tokenizer_.GetCurrentTokenType())
	{
	case TokenType::KEYWORD:
		output_stream_ << tokenizer_.GetCurrentKeywordString();
		break;
	case TokenType::SYMBOL:
		std::string_view symbol = tokenizer_.GetCurrentSymbol();
		if (symbol == "<")
		{
			output_stream_ << "&lt;";
		}
		else if (symbol == ">")
		{
			output_stream_ << "&gt;";
		}
		else if (symbol == "&")
		{
			output_stream_ << "&amp;";
		}
		else
		{
			output_stream_ << symbol;
		}
		break;
	case TokenType::IDENTIFIER:
		output_stream_ << tokenizer_.GetCurrentIdentifier();
		break;
	case TokenType::INT_CONST:
		output_stream_ << tokenizer_.GetCurrentIntVal();
		break;
	case TokenType::STRING_CONST:
		output_stream_ << tokenizer_.GetCurrentStringVal();
		break;
	default:
		break;
	}

	output_stream_ << ' </' << token_tag << '>' << std::endl;
}

void CompilationEngine::WriteBlockStartTag(const std::string_view tag_name	)
{
	output_stream_ << '<' << tag_name << '>' << std::endl;
}

void CompilationEngine::WriteBlockEndTag(const std::string_view tag_name)
{
	output_stream_ << '</' << tag_name << '>' << std::endl;
}

