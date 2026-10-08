#include "CompilationEngine.h"
#include "IJackTokenizer.h"
#include "SymbolKind.h"
#include <unordered_map>
#include <unordered_set>

namespace 
{
	const std::unordered_map<TokenType, std::string_view> TOKEN_TYPE_TAG_NAME = {
		{ TokenType::KEYWORD, "keyword" },
		{ TokenType::SYMBOL, "symbol" },
		{ TokenType::IDENTIFIER, "identifier" },
		{ TokenType::INT_CONST, "integerConstant" },
		{ TokenType::STRING_CONST, "stringConstant" }//書籍の記載ではstringConstantのsが大文字になっているが、xmlのタグ名は小文字だった
	};

	const std::unordered_set <std::string_view> OPERATOR_SYMBOLS = { "+", "-", "*", "/", "&", "|", "<", ">", "=" };
	const std::unordered_set <KeywordType> KEYWORD_CONSTANTS = { 
		KeywordType::TRUE, KeywordType::FALSE, 
		KeywordType::NULL_KEYWORD, KeywordType::THIS
	};
}

CompilationEngine::CompilationEngine(const std::filesystem::path& output_file_path, IJackTokenizer& tokenizer)
	: tokenizer_(tokenizer)
	, vm_writer_(output_file_path)
	, class_symbol_table_()
	, subroutine_symbol_table_()
	, current_class_name_()
{}

CompilationEngine::~CompilationEngine()
{
	vm_writer_.close();
}

void CompilationEngine::CompileClass()
{
	ConsumeExpectedKeyword({ KeywordType::CLASS }, "現在のトークンがclass キーワードではない時にCompileClassが呼び出されました");

	current_class_name_ = ConsumeExpectedToken({ TokenType::IDENTIFIER }, "classキーワードの次がIdentifierになっていません");

	ConsumeExpectedSymbol("{", "class名の次が '{' になっていません");

	CompileClassVarDec();
	CompileSubroutine();

	ConsumeExpectedSymbol("}", "クラス定義を閉じる'}' が見つかりません");

}

void CompilationEngine::CompileClassVarDec()
{
	if (tokenizer_.GetCurrentTokenType() != TokenType::KEYWORD)
	{
		return;//再帰的に呼び出す構造にしているので、ここで構文不一致の場合は何もせずに戻る
	}

	SymbolKind kind;
	switch (tokenizer_.GetCurrentKeywordType())
	{
	case KeywordType::STATIC:
		kind = SymbolKind::STATIC;
		break;
	case KeywordType::FIELD:
		kind = SymbolKind::FIELD;
		break;
	default:
		return;//他は全て構文不一致
	}
	tokenizer_.ReadNextToken();

	std::string_view var_type = ConsumeExpectedToken({ TokenType::IDENTIFIER, TokenType::KEYWORD }, "classVarDecの型が正しく設定されていません");
	
	std::string_view var_name = ConsumeExpectedToken({ TokenType::IDENTIFIER }, "classVarDecの変数名が正しく設定されていません");
	class_symbol_table_.Define(var_name, var_type, kind);
	WriteSymbolTableData(var_name, false, class_symbol_table_);

	while (TryConsumeExpectedSymbol(","))
	{
		var_name = ConsumeExpectedToken({ TokenType::IDENTIFIER }, "classVarDecの連続した変数定義が正しい構造になっていません");
		class_symbol_table_.Define(var_name, var_type, kind);
		WriteSymbolTableData(var_name, false, class_symbol_table_);
	}

	ConsumeExpectedSymbol(";", "classVarDecの最後が';'になっていません");
	
	CompileClassVarDec();//再帰的に呼び出して、連続するclassVarDecを処理する
}

void CompilationEngine::CompileSubroutine()
{
	std::optional<KeywordType> subroutine_type = TryConsumeExpectedKeyword({ KeywordType::CONSTRUCTOR, KeywordType::FUNCTION, KeywordType::METHOD });
	if (subroutine_type == std::nullopt)
	{
		return;//再帰的に呼び出す構造にしているので、ここで構文不一致の場合は何もせずに戻る
	}

	subroutine_symbol_table_.Reset();
	if (subroutine_type.value() == KeywordType::METHOD)
	{
		subroutine_symbol_table_.Define("this", current_class_name_, SymbolKind::ARG);
	}

	ConsumeExpectedReturnType("subroutineの戻り値の型が正しく設定されていません");
	
	std::string_view subroutine_name = ConsumeExpectedToken({ TokenType::IDENTIFIER }, "subroutineの名前が正しく設定されていません");
	ConsumeExpectedSymbol("(", "subroutineの名前の次にパラメータリストの'('が見つかりません");
	CompileParameterList();
	ConsumeExpectedSymbol(")", "subroutineのパラメータリストを閉じる')'が見つかりません");
	CompileSubroutineBody();

	CompileSubroutine();//再帰的に呼び出して、連続するsubroutineを処理する
}

void CompilationEngine::CompileParameterList()
{
	if (tokenizer_.GetCurrentTokenType() == TokenType::SYMBOL && tokenizer_.GetCurrentSymbol() == ")")
	{
		return;
	}

	//ConsumeIfVarType("parameterListの型が正しく設定されていません");
	std::string_view type;
	switch (tokenizer_.GetCurrentTokenType())
	{
	case TokenType::IDENTIFIER://Identifierの場合のみXML出力差し替え
		type = tokenizer_.GetCurrentIdentifier();
		WriteClassIdentifierData(type);
		tokenizer_.ReadNextToken();
		break;
	case TokenType::KEYWORD:
		type = tokenizer_.GetCurrentKeywordString();
		ConsumeExpectedVarType("parameterListの型が正しく設定されていません");
		break;
	default:
		break;
	}
	//ConsumeExpectedToken({ TokenType::IDENTIFIER }, "parameterListの変数名が正しく設定されていません");
	if (tokenizer_.GetCurrentTokenType() == TokenType::IDENTIFIER)
	{
		std::string_view name = tokenizer_.GetCurrentIdentifier();
		subroutine_symbol_table_.Define(name, type, SymbolKind::ARG);
		WriteSymbolTableData(name, false, subroutine_symbol_table_);
		tokenizer_.ReadNextToken();
	}
	else
	{
		throw std::runtime_error("parameterListの変数名が正しく設定されていません");
	}

	while (tokenizer_.GetCurrentTokenType() == TokenType::SYMBOL && tokenizer_.GetCurrentSymbol() == ",")
	{
		WriteCurrentToken();
		tokenizer_.ReadNextToken();
		//ConsumeIfVarType("parameterListの型が正しく設定されていません");
		switch (tokenizer_.GetCurrentTokenType())
		{
		case TokenType::IDENTIFIER://Identifierの場合のみXML出力差し替え
			type = tokenizer_.GetCurrentIdentifier();
			WriteClassIdentifierData(type);
			tokenizer_.ReadNextToken();
			break;
		case TokenType::KEYWORD:
			type = tokenizer_.GetCurrentKeywordString();
			ConsumeExpectedVarType("classVarDecの型が正しく設定されていません");
			break;
		default:
			break;
		}

		//ConsumeExpectedToken({ TokenType::IDENTIFIER }, "parameterListの変数名が正しく設定されていません");
		if (tokenizer_.GetCurrentTokenType() == TokenType::IDENTIFIER)
		{
			std::string_view name = tokenizer_.GetCurrentIdentifier();
			subroutine_symbol_table_.Define(name, type, SymbolKind::ARG);
			WriteSymbolTableData(name, false, subroutine_symbol_table_);
			tokenizer_.ReadNextToken();
		}
		else
		{
			throw std::runtime_error("parameterListの変数名が正しく設定されていません");
		}
	}
}

void CompilationEngine::CompileSubroutineBody()
{
	ConsumeExpectedSymbol("{", "subroutineBodyの始まりが'{'になっていません");
	CompileVarDec();
	CompileStatements();
	ConsumeExpectedSymbol("}", "subroutineBodyを閉じる'{'が正しい位置に設定されていません");
}

void CompilationEngine::CompileVarDec()
{
	if (tokenizer_.GetCurrentTokenType() != TokenType::KEYWORD|| tokenizer_.GetCurrentKeywordType() != KeywordType::VAR)
	{
		return;
	}
	WriteCurrentToken();
	tokenizer_.ReadNextToken();

	//ConsumeIfVarType("varDecの型が正しく設定されていません");
	std::string_view type;
	switch (tokenizer_.GetCurrentTokenType())
	{
	case TokenType::IDENTIFIER://Identifierの場合のみXML出力差し替え
		type = tokenizer_.GetCurrentIdentifier();
		WriteClassIdentifierData(type);
		tokenizer_.ReadNextToken();
		break;
	case TokenType::KEYWORD:
		type = tokenizer_.GetCurrentKeywordString();
		ConsumeExpectedVarType("varDecの型が正しく設定されていません");
		break;
	default:
		break;
	}

	//ConsumeExpectedToken({ TokenType::IDENTIFIER }, "varDecの変数名が正しく設定されていません");
	if (tokenizer_.GetCurrentTokenType() == TokenType::IDENTIFIER)
	{
		std::string_view name = tokenizer_.GetCurrentIdentifier();
		subroutine_symbol_table_.Define(name, type, SymbolKind::VAR);
		WriteSymbolTableData(name, false, subroutine_symbol_table_);
		tokenizer_.ReadNextToken();
	}
	else
	{
		throw std::runtime_error("varDecの変数名が正しく設定されていません");
	}

	while (tokenizer_.GetCurrentTokenType() == TokenType::SYMBOL && tokenizer_.GetCurrentSymbol() == ",")
	{
		WriteCurrentToken();
		tokenizer_.ReadNextToken();
		//ConsumeExpectedToken({ TokenType::IDENTIFIER }, "varDecの連続した変数定義が正しい構造になっていません");
		if (tokenizer_.GetCurrentTokenType() == TokenType::IDENTIFIER)
		{
			std::string_view name = tokenizer_.GetCurrentIdentifier();
			subroutine_symbol_table_.Define(name, type, SymbolKind::VAR);
			WriteSymbolTableData(name, false, subroutine_symbol_table_);
			tokenizer_.ReadNextToken();
		}
		else
		{
			throw std::runtime_error("varDecの連続した変数定義が正しい構造になっていません");
		}
	}
	ConsumeExpectedSymbol(";", "varDecの最後が';'になっていません");
	CompileVarDec();//再帰的に呼び出して、連続するvarDecを処理する
}

void CompilationEngine::CompileStatements()
{
	while (tokenizer_.GetCurrentTokenType() == TokenType::KEYWORD)
	{
		switch (tokenizer_.GetCurrentKeywordType())
		{
		case KeywordType::LET:
			CompileLet();
			break;
		case KeywordType::IF:
			CompileIf();
			break;
		case KeywordType::WHILE:
			CompileWhile();
			break;
		case KeywordType::DO:
			CompileDo();
			break;
		case KeywordType::RETURN:
			CompileReturn();
			break;
		default:
			return;
		}
	}
}

void CompilationEngine::CompileLet()
{
	//事前にCompileStatementsでLETキーワードが来ているのは確認している前提
	WriteCurrentToken();
	tokenizer_.ReadNextToken();
	//ConsumeExpectedToken({ TokenType::IDENTIFIER }, "letStatementの変数名が正しく設定されていません");
	if (tokenizer_.GetCurrentTokenType() == TokenType::IDENTIFIER)
	{
		std::string_view name = tokenizer_.GetCurrentIdentifier();
		if (subroutine_symbol_table_.KindOf(name) != SymbolKind::NONE)
		{
			WriteSymbolTableData(name, true, subroutine_symbol_table_);
		}
		else if (class_symbol_table_.KindOf(name) != SymbolKind::NONE)
		{
			WriteSymbolTableData(name, true, class_symbol_table_);
		}
		else
		{
			throw std::runtime_error("letStatementの変数名が正しく設定されていません");
		}
		tokenizer_.ReadNextToken();
	}
	else
	{
		throw std::runtime_error("letStatementの変数名が正しく設定されていません");
	}

	if (tokenizer_.GetCurrentTokenType() == TokenType::SYMBOL && tokenizer_.GetCurrentSymbol() == "[")
	{
		WriteCurrentToken();
		tokenizer_.ReadNextToken();
		CompileExpression();
		ConsumeExpectedSymbol("]", "letStatementで配列のインデックス指定が']'で閉じられていません");
	}
	ConsumeExpectedSymbol("=", "letStatementに'='が正しく設定されていません");
	CompileExpression();
	ConsumeExpectedSymbol(";", "letStatementの最後が';'になっていません");
}

void CompilationEngine::CompileIf()
{
	//事前にCompileStatementsでIFキーワードが来ているのは確認している前提
	WriteCurrentToken();
	tokenizer_.ReadNextToken();
	ConsumeExpectedSymbol("(", "ifStatementの条件式を括る'('が見つかりません");
	CompileExpression();
	ConsumeExpectedSymbol(")", "ifStatementの条件式を括る')'が見つかりません");
	ConsumeExpectedSymbol("{", "ifStatementの条件式の次が'{'になっていません");
	CompileStatements();
	ConsumeExpectedSymbol("}", "ifStatementで条件式がtrueだった時の処理を閉じる'}'が見つかりません");
	if (tokenizer_.GetCurrentTokenType() == TokenType::KEYWORD && tokenizer_.GetCurrentKeywordType() == KeywordType::ELSE)
	{
		WriteCurrentToken();
		tokenizer_.ReadNextToken();
		ConsumeExpectedSymbol("{", "ifStatementのelseの次が'{'になっていません");
		CompileStatements();
		ConsumeExpectedSymbol("}", "ifStatementでelseだった時の処理を閉じる'}'が見つかりません");
	}
}

void CompilationEngine::CompileWhile()
{
	//事前にCompileStatementsでWHILEキーワードが来ているのは確認している前提
	WriteCurrentToken();
	tokenizer_.ReadNextToken();
	ConsumeExpectedSymbol("(", "whileStatementの条件式を括る'('が見つかりません");
	CompileExpression();
	ConsumeExpectedSymbol(")", "whileStatementの条件式を括る')'が見つかりません");
	ConsumeExpectedSymbol("{", "whileStatementの条件式の次が'{'になっていません");
	CompileStatements();
	ConsumeExpectedSymbol("}", "whileStatementの繰り返し処理を閉じる'}'が見つかりません");
}

void CompilationEngine::CompileDo()
{
	//事前にCompileStatementsでDOキーワードが来ているのは確認している前提
	WriteCurrentToken();
	tokenizer_.ReadNextToken();
	//CompileExpression();//書籍注釈の「xmlタグ除去で調整が必要かも」に該当して層な場面が確認できているので
	//xmlテストの間だけサブルーチンの処理をここにほぼコピペで持ってくる 比較の邪魔
	//ConsumeExpectedToken({ TokenType::IDENTIFIER },"サブルーチン呼び出しの先頭にidentifierが必要です");
	CompileExpression();
	////////
	ConsumeExpectedSymbol(";", "doStatementの最後が';'になっていません");
}

void CompilationEngine::CompileReturn()
{
	//事前にCompileStatementsでRETURNキーワードが来ているのは確認している前提
	WriteCurrentToken();
	tokenizer_.ReadNextToken();
	if (tokenizer_.GetCurrentTokenType() != TokenType::SYMBOL || tokenizer_.GetCurrentSymbol() != ";")
	{
		CompileExpression();
	}
	ConsumeExpectedSymbol(";", "returnStatementの最後が';'になっていません");
}

void CompilationEngine::CompileExpression()
{
	CompileTerm();
	while (tokenizer_.GetCurrentTokenType() == TokenType::SYMBOL && OPERATOR_SYMBOLS.contains(tokenizer_.GetCurrentSymbol()))
	{
		WriteCurrentToken();
		tokenizer_.ReadNextToken();
		CompileTerm();
	}
}

void CompilationEngine::CompileTerm()
{
	switch (tokenizer_.GetCurrentTokenType())
	{
	case TokenType::INT_CONST:
	case TokenType::STRING_CONST:
		WriteCurrentToken();
		tokenizer_.ReadNextToken();
		break;
	case TokenType::KEYWORD:
		if (KEYWORD_CONSTANTS.contains(tokenizer_.GetCurrentKeywordType()))
		{
			WriteCurrentToken();
			tokenizer_.ReadNextToken();
		}
		else
		{
			throw std::runtime_error("termの構文が指定のキーワード定数以外のキーワードで始まっています");
		}
		break;
	case TokenType::SYMBOL:
		if (tokenizer_.GetCurrentSymbol() == "-" || tokenizer_.GetCurrentSymbol() == "~")
		{
			WriteCurrentToken();
			tokenizer_.ReadNextToken();
			CompileTerm();
		}
		else
		{
			ConsumeExpectedSymbol("(", "termの構文が'('以外のシンボルで始まっています");
			CompileExpression();
			ConsumeExpectedSymbol(")", "termでexpressionを囲む')'が見つかりません");
		}
		break;
	case TokenType::IDENTIFIER:
		//WriteCurrentToken();//varName || varName[] || subroutineCall
		{
			std::string_view name = tokenizer_.GetCurrentIdentifier();
			tokenizer_.ReadNextToken();
			if (tokenizer_.GetCurrentTokenType() != TokenType::SYMBOL)
			{
				throw std::runtime_error("Identifierから始まるtermで、Identifierの次がシンボルではありません");
			}

			if (tokenizer_.GetCurrentSymbol() == "[")//配列の場合はここで処理して終わり
			{
				if (subroutine_symbol_table_.KindOf(name) != SymbolKind::NONE)
				{
					WriteSymbolTableData(name, true, subroutine_symbol_table_);
				}
				else if (class_symbol_table_.KindOf(name) != SymbolKind::NONE)
				{
					WriteSymbolTableData(name, true, class_symbol_table_);
				}
				else
				{
					throw std::runtime_error("未定義の配列変数がtermで使用されています");
				}
				WriteCurrentToken();
				tokenizer_.ReadNextToken();
				CompileExpression();
				ConsumeExpectedSymbol("]", "termで配列のインデックス指定が']'で閉じられていません");
				break;
			}
			
		
			if (tokenizer_.GetCurrentSymbol() == ".")//.がある場合は.の前のvarNameなどを処理
			{
				if (subroutine_symbol_table_.KindOf(name) != SymbolKind::NONE)
				{
					WriteSymbolTableData(name, true, subroutine_symbol_table_);
				}
				else if (class_symbol_table_.KindOf(name) != SymbolKind::NONE)
				{
					WriteSymbolTableData(name, true, class_symbol_table_);
				}
				else
				{
					WriteClassIdentifierData(name);
				}
				WriteCurrentToken();
				tokenizer_.ReadNextToken();
				//ConsumeExpectedToken({ TokenType::IDENTIFIER }, "subroutineCallの'.'の次がIdentifierタイプのトークンになっていません");
				if (tokenizer_.GetCurrentTokenType() == TokenType::IDENTIFIER)
				{
					name = tokenizer_.GetCurrentIdentifier();//最初に保存されていたnameはクラス名か変数名なので、ここでsubroutineNameに書き換える
					tokenizer_.ReadNextToken();
				}
				else
				{
					throw std::runtime_error("subroutineCallの'.'の次がIdentifierタイプのトークンになっていません");
				}
			}
			if (tokenizer_.GetCurrentSymbol() == "(")//サブルーチンの(expression)の部分が続くならsubroutineNameから処理していく
			{
				WriteSubroutineIdentifierData(name);//(expression)の部分を処理する前に呼び出しているサブルーチンの情報を出力
				WriteCurrentToken();
				tokenizer_.ReadNextToken();
				CompileExpressionList();
				ConsumeExpectedSymbol(")", "subroutineCallのExpressionListの次にあるべき')'が見つかりません");
				break;
			}

			//配列でもサブルーチン呼び出しでもない場合は、変数の使用として処理
			if (subroutine_symbol_table_.KindOf(name) != SymbolKind::NONE)
			{
				WriteSymbolTableData(name, true, subroutine_symbol_table_);
			}
			else if (class_symbol_table_.KindOf(name) != SymbolKind::NONE)
			{
				WriteSymbolTableData(name, true, class_symbol_table_);
			}
		}
		break;
	default:
		break;
	}
}

std::size_t CompilationEngine::CompileExpressionList()
{
	if (tokenizer_.GetCurrentTokenType() != TokenType::SYMBOL || tokenizer_.GetCurrentSymbol() != ")")
	{
		CompileExpression();

		while (tokenizer_.GetCurrentTokenType() == TokenType::SYMBOL && tokenizer_.GetCurrentSymbol() == ",")
		{
			WriteCurrentToken();
			tokenizer_.ReadNextToken();
			CompileExpression();
		}
	}
	return 0;
}

/// <summary>
/// 現在のトークンタイプが、引数に渡された期待値のいずれかと一致する場合、次のトークンに進める。不一致の場合は例外を投げる。
/// チェックした時点のトークン文字列を戻り値として返す
/// </summary>
/// <param name="expected_types">出力として期待されるトークンのタイプ</param>
/// <param name="error_message">一致しなかった場合に例外として出すメッセージ</param>
std::string_view CompilationEngine::ConsumeExpectedToken(std::initializer_list<TokenType> expected_types, std::string_view error_message)
{
	const TokenType actual_type = tokenizer_.GetCurrentTokenType();
	for (const TokenType expected_type : expected_types)
	{
		if (actual_type == expected_type)
		{
			std::string_view token = tokenizer_.GetCurrentToken();
			tokenizer_.ReadNextToken();
			return token;
		}
	}
	throw std::runtime_error(std::string(error_message));
}

/// <summary>
/// 現在のトークンが引数に渡されたキーワードタイプのいずれかと一致する場合、次のトークンに進める。不一致の場合は例外を投げる。
/// 一致したキーワードタイプを戻り値として返す
/// </summary>
/// <param name="expected_keyword"></param>
/// <param name="error_message"></param>
KeywordType CompilationEngine::ConsumeExpectedKeyword(std::initializer_list <KeywordType> expected_keywords, std::string_view error_message)
{
	if (tokenizer_.GetCurrentTokenType() != TokenType::KEYWORD)
	{
		throw std::runtime_error(std::string(error_message));
	}
	const KeywordType current_keyword_type = tokenizer_.GetCurrentKeywordType();
	for (const KeywordType expected_keyword : expected_keywords)
	{
		if (current_keyword_type == expected_keyword)
		{
			tokenizer_.ReadNextToken();
			return current_keyword_type;
		}
	}
	throw std::runtime_error(std::string(error_message));
}

std::optional<KeywordType> CompilationEngine::TryConsumeExpectedKeyword(std::initializer_list<KeywordType> expected_keywords)
{
	if (tokenizer_.GetCurrentTokenType() != TokenType::KEYWORD)
	{
		return std::nullopt;
	}
	const KeywordType current_keyword_type = tokenizer_.GetCurrentKeywordType();
	for (const KeywordType expected_keyword : expected_keywords)
	{
		if (current_keyword_type == expected_keyword)
		{
			tokenizer_.ReadNextToken();
			return current_keyword_type;
		}
	}
	return std::nullopt;
}

/// <summary>
/// 現在のトークンが引数に渡されたシンボルに一致する場合、次のトークンに進める。不一致の場合は例外を投げる。
/// </summary>
/// <param name="expected_symbol"></param>
/// <param name="error_message"></param>
std::string_view CompilationEngine::ConsumeExpectedSymbol(std::string_view expected_symbol, std::string_view error_message)
{
	if (tokenizer_.GetCurrentTokenType() == TokenType::SYMBOL && tokenizer_.GetCurrentSymbol() == expected_symbol)
	{
		std::string_view token = tokenizer_.GetCurrentToken();
		tokenizer_.ReadNextToken();
		return token;
	}
	throw std::runtime_error(std::string(error_message));
}

/// <summary>
/// 現在のトークンが引数に渡されたシンボルに一致する場合、次のトークンに進め、trueを返す。不一致の場合はfalseを返す。
/// </summary>
bool CompilationEngine::TryConsumeExpectedSymbol(std::string_view expected_symbol)
{
	if (tokenizer_.GetCurrentTokenType() == TokenType::SYMBOL && tokenizer_.GetCurrentSymbol() == expected_symbol)
	{
		tokenizer_.ReadNextToken();
		return true;
	}
	return false;
}

/// <summary>
/// 現在のトークンが、変数の型として想定されるトークンの場合、次のトークンに進める。不一致の場合は例外を投げる。
/// </summary>
/// <param name="error_message"></param>
std::string_view CompilationEngine::ConsumeExpectedVarType(std::string_view error_message)
{
	if (tokenizer_.GetCurrentTokenType() == TokenType::KEYWORD && (tokenizer_.GetCurrentKeywordType() == KeywordType::INT ||
		tokenizer_.GetCurrentKeywordType() == KeywordType::CHAR ||	tokenizer_.GetCurrentKeywordType() == KeywordType::BOOLEAN))
	{
		std::string_view token = tokenizer_.GetCurrentToken();
		tokenizer_.ReadNextToken();
		return token;
	}
	// intなどのプリミティブ型はキーワードだが、クラス型はIdentifier
	// 二つをまとめて条件式を書くと長くなり、()のくくりも複雑になるので、Identifierの条件は別に書く
	if (tokenizer_.GetCurrentTokenType() == TokenType::IDENTIFIER)
	{
		std::string_view token = tokenizer_.GetCurrentToken();
		tokenizer_.ReadNextToken();
		return token;
	}
	throw std::runtime_error(std::string(error_message));
}

/// <summary>
/// 現在のトークンが、戻り値の型として想定されるトークンの場合、次のトークンに進める。不一致の場合は例外を投げる。
/// </summary>
/// <param name="error_message"></param>
std::string_view CompilationEngine::ConsumeExpectedReturnType(std::string_view error_message)
{
	if (tokenizer_.GetCurrentTokenType() == TokenType::KEYWORD && 
		(tokenizer_.GetCurrentKeywordType() == KeywordType::INT || tokenizer_.GetCurrentKeywordType() == KeywordType::CHAR || 
			tokenizer_.GetCurrentKeywordType() == KeywordType::BOOLEAN || tokenizer_.GetCurrentKeywordType() == KeywordType::VOID))//変数のの型+voidのキーワードも許容する
	{
		std::string_view token = tokenizer_.GetCurrentToken();
		tokenizer_.ReadNextToken();
		return token;
	}

	if (tokenizer_.GetCurrentTokenType() == TokenType::IDENTIFIER)
	{
		std::string_view token = tokenizer_.GetCurrentToken();
		tokenizer_.ReadNextToken();
		return token;
	}
	throw std::runtime_error(std::string(error_message));
}

void CompilationEngine::WriteCurrentToken()
{
	std::string_view token_tag = TOKEN_TYPE_TAG_NAME.at(tokenizer_.GetCurrentTokenType());

	switch (tokenizer_.GetCurrentTokenType())
	{
	case TokenType::KEYWORD:

		break;
	case TokenType::SYMBOL:
		{
			std::string_view symbol = tokenizer_.GetCurrentSymbol();
		}
		break;
	case TokenType::IDENTIFIER:
		break;
	case TokenType::INT_CONST:
		break;
	case TokenType::STRING_CONST:
		break;
	default:
		break;
	}


}

void CompilationEngine::WriteSymbolTableData(std::string_view name, bool usage, SymbolTable& symbol_table)
{
	std::string_view kind;
	switch (symbol_table.KindOf(name))
	{
	case SymbolKind::STATIC:
		kind = "static";
		break;
	case SymbolKind::FIELD:
		kind = "field";
		break;
	case SymbolKind::ARG:
		kind = "arg";
		break;
	case SymbolKind::VAR:
		kind = "var";
		break;
	default:
		break;
	}

}

void CompilationEngine::WriteClassIdentifierData(std::string_view name)
{

}

void CompilationEngine::WriteSubroutineIdentifierData(std::string_view name)
{

}


