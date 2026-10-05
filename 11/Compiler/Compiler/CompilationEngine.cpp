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
	: output_stream_(output_file_path)
	, tokenizer_(tokenizer)
	, class_symbol_table_()
	, subroutine_symbol_table_()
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

	//ConsumeExpectedToken({ TokenType::IDENTIFIER }, "classキーワードの次がIdentifierになっていません");
	if (tokenizer_.GetCurrentTokenType() == TokenType::IDENTIFIER)
	{
		WriteClassIdentifierData(tokenizer_.GetCurrentIdentifier());
		tokenizer_.ReadNextToken();
	}
	else
	{
		throw std::runtime_error("classキーワードの次がIdentifierになっていません");
	}

	ConsumeExpectedSymbol("{", "class名の次が '{' になっていません");

	CompileClassVarDec();
	CompileSubroutine();

	ConsumeExpectedSymbol("}", "クラス定義を閉じる'}' が見つかりません");

	WriteBlockEndTag(keyword);
}

//11で行うこれの拡張はとりあえずのシンボルテーブルの確認なのでConsumeの動作との若干の不都合は目をつむる
void CompilationEngine::CompileClassVarDec()
{
	if (tokenizer_.GetCurrentTokenType() != TokenType::KEYWORD)
	{
		return;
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
	WriteBlockStartTag("classVarDec");
	WriteCurrentToken();
	tokenizer_.ReadNextToken();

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
		ConsumeIfVarType("classVarDecの型が正しく設定されていません");
		break;
	default:
		break;
	}
	
	//ConsumeExpectedToken({ TokenType::IDENTIFIER }, "classVarDecの変数名が正しく設定されていません");
	if (tokenizer_.GetCurrentTokenType() == TokenType::IDENTIFIER)
	{
		std::string_view name = tokenizer_.GetCurrentIdentifier();
		class_symbol_table_.Define(name, type, kind);
		WriteSymbolTableData(name,false,class_symbol_table_);
		tokenizer_.ReadNextToken();
	}
	else
	{
		throw std::runtime_error("classVarDecの変数名が正しく設定されていません");
	}

	while (tokenizer_.GetCurrentTokenType() == TokenType::SYMBOL && tokenizer_.GetCurrentSymbol() == ",")
	{
		WriteCurrentToken();
		tokenizer_.ReadNextToken();
		//ConsumeExpectedToken({ TokenType::IDENTIFIER }, "classVarDecの連続した変数定義が正しい構造になっていません");
		if (tokenizer_.GetCurrentTokenType() == TokenType::IDENTIFIER)
		{
			std::string_view name = tokenizer_.GetCurrentIdentifier();
			class_symbol_table_.Define(name, type, kind);
			WriteSymbolTableData(name, false, class_symbol_table_);
			tokenizer_.ReadNextToken();
		}
		else
		{
			throw std::runtime_error("classVarDecの連続した変数定義が正しい構造になっていません");
		}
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
	subroutine_symbol_table_.Reset();

	WriteBlockStartTag("subroutineDec");
	WriteCurrentToken();
	tokenizer_.ReadNextToken();
	//ConsumeIfReturnType("subroutineの戻り値の型が正しく設定されていません");
	if (tokenizer_.GetCurrentTokenType() == TokenType::IDENTIFIER)
	{
		WriteClassIdentifierData(tokenizer_.GetCurrentIdentifier());
		tokenizer_.ReadNextToken();
	}
	else
	{
		ConsumeIfReturnType("subroutineの戻り値の型が正しく設定されていません");
	}
	
	//ConsumeExpectedToken({ TokenType::IDENTIFIER }, "subroutineの名前が正しく設定されていません");
	if(tokenizer_.GetCurrentTokenType() == TokenType::IDENTIFIER)
	{
		WriteSubroutineIdentifierData(tokenizer_.GetCurrentIdentifier());
		tokenizer_.ReadNextToken();
	}
	else
	{
		throw std::runtime_error("subroutineの名前が正しく設定されていません");
	}
	ConsumeExpectedSymbol("(", "subroutineの名前の次にパラメータリストの'('が見つかりません");
	CompileParameterList();
	ConsumeExpectedSymbol(")", "subroutineのパラメータリストを閉じる')'が見つかりません");
	CompileSubroutineBody();
	WriteBlockEndTag("subroutineDec");
	CompileSubroutine();//再帰的に呼び出して、連続するsubroutineを処理する
}

void CompilationEngine::CompileParameterList()
{
	WriteBlockStartTag("parameterList");
	if (tokenizer_.GetCurrentTokenType() == TokenType::SYMBOL && tokenizer_.GetCurrentSymbol() == ")")
	{
		WriteBlockEndTag("parameterList");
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
		ConsumeIfVarType("parameterListの型が正しく設定されていません");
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
			ConsumeIfVarType("classVarDecの型が正しく設定されていません");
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
	WriteBlockEndTag("parameterList");
}

void CompilationEngine::CompileSubroutineBody()
{
	WriteBlockStartTag("subroutineBody");
	ConsumeExpectedSymbol("{", "subroutineBodyの始まりが'{'になっていません");
	CompileVarDec();
	CompileStatements();
	ConsumeExpectedSymbol("}", "subroutineBodyを閉じる'{'が正しい位置に設定されていません");
	WriteBlockEndTag("subroutineBody");
}

void CompilationEngine::CompileVarDec()
{
	if (tokenizer_.GetCurrentTokenType() != TokenType::KEYWORD|| tokenizer_.GetCurrentKeywordType() != KeywordType::VAR)
	{
		return;
	}
	WriteBlockStartTag("varDec");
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
		ConsumeIfVarType("varDecの型が正しく設定されていません");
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
	WriteBlockEndTag("varDec");
	CompileVarDec();//再帰的に呼び出して、連続するvarDecを処理する
}

void CompilationEngine::CompileStatements()
{
	WriteBlockStartTag("statements");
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
			WriteBlockEndTag("statements");
			return;
		}
	}
	WriteBlockEndTag("statements");
}

void CompilationEngine::CompileLet()
{
	//事前にCompileStatementsでLETキーワードが来ているのは確認している前提
	WriteBlockStartTag("letStatement");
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
	WriteBlockEndTag("letStatement");
}

void CompilationEngine::CompileIf()
{
	//事前にCompileStatementsでIFキーワードが来ているのは確認している前提
	WriteBlockStartTag("ifStatement");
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
	WriteBlockEndTag("ifStatement");
}

void CompilationEngine::CompileWhile()
{
	//事前にCompileStatementsでWHILEキーワードが来ているのは確認している前提
	WriteBlockStartTag("whileStatement");
	WriteCurrentToken();
	tokenizer_.ReadNextToken();
	ConsumeExpectedSymbol("(", "whileStatementの条件式を括る'('が見つかりません");
	CompileExpression();
	ConsumeExpectedSymbol(")", "whileStatementの条件式を括る')'が見つかりません");
	ConsumeExpectedSymbol("{", "whileStatementの条件式の次が'{'になっていません");
	CompileStatements();
	ConsumeExpectedSymbol("}", "whileStatementの繰り返し処理を閉じる'}'が見つかりません");
	WriteBlockEndTag("whileStatement");
}

void CompilationEngine::CompileDo()
{
	//事前にCompileStatementsでDOキーワードが来ているのは確認している前提
	WriteBlockStartTag("doStatement");
	WriteCurrentToken();
	tokenizer_.ReadNextToken();
	//CompileExpression();//書籍注釈の「xmlタグ除去で調整が必要かも」に該当して層な場面が確認できているので
	//xmlテストの間だけサブルーチンの処理をここにほぼコピペで持ってくる 比較の邪魔
	//ConsumeExpectedToken({ TokenType::IDENTIFIER },"サブルーチン呼び出しの先頭にidentifierが必要です");
	CompileExpression();
	////////
	ConsumeExpectedSymbol(";", "doStatementの最後が';'になっていません");
	WriteBlockEndTag("doStatement");
}

void CompilationEngine::CompileReturn()
{
	//事前にCompileStatementsでRETURNキーワードが来ているのは確認している前提
	WriteBlockStartTag("returnStatement");
	WriteCurrentToken();
	tokenizer_.ReadNextToken();
	if (tokenizer_.GetCurrentTokenType() != TokenType::SYMBOL || tokenizer_.GetCurrentSymbol() != ";")
	{
		CompileExpression();
	}
	ConsumeExpectedSymbol(";", "returnStatementの最後が';'になっていません");
	WriteBlockEndTag("returnStatement");
}

void CompilationEngine::CompileExpression()
{
	WriteBlockStartTag("expression");
	CompileTerm();
	while (tokenizer_.GetCurrentTokenType() == TokenType::SYMBOL && OPERATOR_SYMBOLS.contains(tokenizer_.GetCurrentSymbol()))
	{
		WriteCurrentToken();
		tokenizer_.ReadNextToken();
		CompileTerm();
	}
	WriteBlockEndTag("expression");
}

void CompilationEngine::CompileTerm()
{
	WriteBlockStartTag("term");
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

	
	WriteBlockEndTag("term");
}

std::size_t CompilationEngine::CompileExpressionList()
{
	WriteBlockStartTag("expressionList");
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
	WriteBlockEndTag("expressionList");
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
	output_stream_ << "<" << token_tag << "> ";
	switch (tokenizer_.GetCurrentTokenType())
	{
	case TokenType::KEYWORD:
		output_stream_ << tokenizer_.GetCurrentKeywordString();
		break;
	case TokenType::SYMBOL:
		{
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

	output_stream_ << " </" << token_tag << ">" << std::endl;
}

void CompilationEngine::WriteBlockStartTag(const std::string_view tag_name	)
{
	output_stream_ << "<" << tag_name << ">" << std::endl;
}

void CompilationEngine::WriteBlockEndTag(const std::string_view tag_name)
{
	output_stream_ << "</" << tag_name << ">" << std::endl;
}

void CompilationEngine::WriteSymbolTableData(std::string_view name, bool usage, SymbolTable& symbol_table)
{
	output_stream_ << "<identifierData>" << std::endl;
	output_stream_ << "name:" << name << std::endl;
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
	output_stream_ << "category:" << kind << std::endl;
	output_stream_ << "index:" << symbol_table.IndexOf(name) << std::endl;
	output_stream_ << "usage:" << (usage ? "use" : "define") << std::endl;
	output_stream_ << "</identifierData>" << std::endl;
}

void CompilationEngine::WriteClassIdentifierData(std::string_view name)
{
	output_stream_ << "<identifierData>" << std::endl;
	output_stream_ << "name:" << name << std::endl;
	output_stream_ << "category:class" << std::endl;
	output_stream_ << "</identifierData>" << std::endl;
}

void CompilationEngine::WriteSubroutineIdentifierData(std::string_view name)
{
	output_stream_ << "<identifierData>" << std::endl;
	output_stream_ << "name:" << name << std::endl;
	output_stream_ << "category:subroutine" << std::endl;
	output_stream_ << "</identifierData>" << std::endl;
}


