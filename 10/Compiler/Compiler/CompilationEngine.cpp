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
	{ TokenType::STRING_CONST, "stringConstant" }//書籍の記載ではstringConstantのsが大文字になっているが、xmlのタグ名は小文字だった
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
	WriteCurrentToken();
	tokenizer_.ReadNextToken();

	ConsumeExpectedToken({ TokenType::IDENTIFIER }, "classキーワードの次がIdentifierになっていません");

	ConsumeExpectedSymbol("{", "class名の次が '{' になっていません");

	CompileClassVarDec();
	CompileSubroutine();

	ConsumeExpectedSymbol("}", "クラス定義を閉じる'}' が見つかりません");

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
	WriteBlockStartTag("classVarDec");
	WriteCurrentToken();
	tokenizer_.ReadNextToken();

	ConsumeIfVarType("classVarDecの型が正しく設定されていません");

	ConsumeExpectedToken({ TokenType::IDENTIFIER }, "classVarDecの変数名が正しく設定されていません");

	while (tokenizer_.GetCurrentTokenType() == TokenType::SYMBOL && tokenizer_.GetCurrentSymbol() == ",")
	{
		WriteCurrentToken();
		tokenizer_.ReadNextToken();
		ConsumeExpectedToken({ TokenType::IDENTIFIER }, "classVarDecの連続した変数定義が正しい構造になっていません");
	}

	ConsumeExpectedSymbol(";", "classVarDecの最後が';'になっていません");
	
	WriteBlockEndTag("classVarDec");
	CompileClassVarDec();//再帰的に呼び出して、連続するclassVarDecを処理する
}

void CompilationEngine::CompileSubroutine()
{
	if (tokenizer_.GetCurrentTokenType() != TokenType::KEYWORD)
	{
		return;
	}
	if (tokenizer_.GetCurrentKeywordType() != KeywordType::CONSTRUCTOR && tokenizer_.GetCurrentKeywordType() != KeywordType::FUNCTION && tokenizer_.GetCurrentKeywordType() != KeywordType::METHOD)
	{
		return;
	}
	WriteBlockStartTag("subroutineDec");
	WriteCurrentToken();
	tokenizer_.ReadNextToken();
	ConsumeIfReturnType("subroutineの戻り値の型が正しく設定されていません");
	ConsumeExpectedToken({ TokenType::IDENTIFIER }, "subroutineの名前が正しく設定されていません");
	ConsumeExpectedSymbol("(", "subroutineの名前の次にパラメータリストの'('が見つかりませんません");
	CompileParameterList();
	ConsumeExpectedSymbol(")", "subroutineのパラメータリストを閉じる')'が見つかりません");
	CompileSubroutineBody();
	WriteBlockEndTag("subroutineDec");
	CompileSubroutine();//再帰的に呼び出して、連続するsubroutineを処理する
}

void CompilationEngine::CompileParameterList()
{}

void CompilationEngine::CompileSubroutineBody()
{
	WriteBlockStartTag("subroutineBody");
	ConsumeExpectedSymbol("{", "subroutineBodyの始まりが'{'になっていません");
	CompileVarDec();
	CompileStatements();
	WriteBlockEndTag("subroutineBody");
}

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

/// <summary>
/// 現在のトークンタイプが、引数に渡された期待値のいずれかと一致する場合、現在のトークンを出力し、次のトークンに進める。
/// </summary>
/// <param name="expected_types">出力として期待されるトークンのタイプ</param>
/// <param name="error_message">一致しなかった場合に例外として出すメッセージ</param>
void CompilationEngine::ConsumeExpectedToken(std::initializer_list<TokenType> expected_types, std::string_view error_message)
{
	auto is_expected_func = [&expected_types](const IJackTokenizer& tokenizer){
			const TokenType actual_type = tokenizer.GetCurrentTokenType();
			for (const TokenType expected_type : expected_types)
			{
				if (actual_type == expected_type)
				{
					return true;
				}
			}
			return false;
		};
	ConsumeIfExpected(is_expected_func, error_message);
}

/// <summary>
/// 現在のトークンが引数に渡されたキーワードタイプに一致する場合、現在のトークンを出力し、次のトークンに進める。
/// </summary>
/// <param name="expected_keyword"></param>
/// <param name="error_message"></param>
void CompilationEngine::ConsumeExpectedKeyword(std::initializer_list <KeywordType> expected_keywords, std::string_view error_message)
{
	auto is_expected_func = [expected_keywords](const IJackTokenizer& tokenizer) {
		if (tokenizer.GetCurrentTokenType() != TokenType::KEYWORD)
		{
			return false;
		}
		const KeywordType current_keyword_type = tokenizer.GetCurrentKeywordType();
		for (const KeywordType expected_keyword : expected_keywords)
		{
			if (current_keyword_type == expected_keyword)
			{
				return true;
			}
		}
		return false;
	};
	ConsumeIfExpected(is_expected_func, error_message);
}

/// <summary>
/// 現在のトークンが引数に渡されたシンボルに一致する場合、現在のトークンを出力し、次のトークンに進める。
/// </summary>
/// <param name="expected_symbol"></param>
/// <param name="error_message"></param>
void CompilationEngine::ConsumeExpectedSymbol(std::string_view expected_symbol, std::string_view error_message)
{
	auto is_expected_func = [expected_symbol](const IJackTokenizer& tokenizer) {
		return tokenizer.GetCurrentTokenType() == TokenType::SYMBOL && tokenizer.GetCurrentSymbol() == expected_symbol;
	};
	ConsumeIfExpected(is_expected_func, error_message);
}

/// <summary>
/// 現在のトークンが、変数の型として想定されるトークンの場合、現在のトークンを出力し、次のトークンに進める。
/// </summary>
/// <param name="error_message"></param>
void CompilationEngine::ConsumeIfVarType(std::string_view error_message)
{
	auto is_expected_func = [](const IJackTokenizer& tokenizer) {
		if (tokenizer.GetCurrentTokenType() == TokenType::KEYWORD && (tokenizer.GetCurrentKeywordType() == KeywordType::INT ||
			tokenizer.GetCurrentKeywordType() == KeywordType::CHAR ||	tokenizer.GetCurrentKeywordType() == KeywordType::BOOLEAN))
			{
				return true;
			}
		// intなどのプリミティブ型はキーワードだが、クラス型はIdentifier
		// 二つをまとめて条件式を書くと長くなり、()のくくりも複雑になるので、Identifierの条件は別に書く
		return tokenizer.GetCurrentTokenType() == TokenType::IDENTIFIER;
	};
	ConsumeIfExpected(is_expected_func, error_message);
}

/// <summary>
/// 現在のトークンが、戻り値の型として想定されるトークンの場合、現在のトークンを出力し、次のトークンに進める。
/// </summary>
/// <param name="error_message"></param>
void CompilationEngine::ConsumeIfReturnType(std::string_view error_message)
{
	auto is_expected_func = [](const IJackTokenizer& tokenizer) {
		if (tokenizer.GetCurrentTokenType() == TokenType::KEYWORD && (tokenizer.GetCurrentKeywordType() == KeywordType::INT ||
				tokenizer.GetCurrentKeywordType() == KeywordType::CHAR || tokenizer.GetCurrentKeywordType() == KeywordType::BOOLEAN ||
				tokenizer.GetCurrentKeywordType() == KeywordType::VOID))//変数のの型+voidのキーワードも許容する
		{
			return true;
		}
		return tokenizer.GetCurrentTokenType() == TokenType::IDENTIFIER;
	};
	ConsumeIfExpected(is_expected_func, error_message);
}

void CompilationEngine::ConsumeIfExpected(IsExpectedFunc is_expected_func, std::string_view error_message)
{
	if (is_expected_func(tokenizer_))
	{
		WriteCurrentToken();
		tokenizer_.ReadNextToken();
	}
	else
	{
		throw std::runtime_error(error_message.data());
	}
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


