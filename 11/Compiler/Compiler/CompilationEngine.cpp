#include "CompilationEngine.h"
#include "IJackTokenizer.h"
#include "SymbolKind.h"
#include "SegmentType.h"
#include  "VMCommand.h"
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

	enum class JackBinaryOperator { ADD, SUB, MUL, DIV, AND, OR, LT, GT, EQ };
	const std::unordered_map <std::string_view, JackBinaryOperator> OPERATOR_SYMBOLS = { 
		{ "+", JackBinaryOperator::ADD },
		{ "-", JackBinaryOperator::SUB },
		{ "*", JackBinaryOperator::MUL },
		{ "/", JackBinaryOperator::DIV },
		{ "&", JackBinaryOperator::AND },
		{ "|", JackBinaryOperator::OR },
		{ "<", JackBinaryOperator::LT },
		{ ">", JackBinaryOperator::GT },
		{ "=", JackBinaryOperator::EQ }
	};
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
	, label_count_(0)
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

	std::string_view var_type = ConsumeExpectedVarType("classVarDecの型が正しく設定されていません");
	
	std::string_view var_name = ConsumeExpectedToken({ TokenType::IDENTIFIER }, "classVarDecの変数名が正しく設定されていません");
	class_symbol_table_.Define(var_name, var_type, kind);

	while (TryConsumeExpectedSymbol(","))
	{
		var_name = ConsumeExpectedToken({ TokenType::IDENTIFIER }, "classVarDecの連続した変数定義が正しい構造になっていません");
		class_symbol_table_.Define(var_name, var_type, kind);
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
	
	const std::string_view subroutine_name = ConsumeExpectedToken({ TokenType::IDENTIFIER }, "subroutineの名前が正しく設定されていません");
	ConsumeExpectedSymbol("(", "subroutineの名前の次にパラメータリストの'('が見つかりません");
	CompileParameterList();
	ConsumeExpectedSymbol(")", "subroutineのパラメータリストを閉じる')'が見つかりません");
	const std::string  full_subroutine_name = current_class_name_ + "." + std::string(subroutine_name);
	CompileSubroutineBody(subroutine_type.value(), full_subroutine_name);

	CompileSubroutine();//再帰的に呼び出して、連続するsubroutineを処理する
}

void CompilationEngine::CompileParameterList()
{
	if (tokenizer_.GetCurrentTokenType() == TokenType::SYMBOL && tokenizer_.GetCurrentSymbol() == ")")
	{
		return;
	}

	std::string_view var_type = ConsumeExpectedVarType("parameterListの型が正しく設定されていません");
	std::string_view var_name = ConsumeExpectedToken({ TokenType::IDENTIFIER }, "parameterListの変数名が正しく設定されていません");
	subroutine_symbol_table_.Define(var_name, var_type, SymbolKind::ARG);

	while (TryConsumeExpectedSymbol(","))
	{
		var_type = ConsumeExpectedVarType("parameterListの型が正しく設定されていません");

		var_name = ConsumeExpectedToken({ TokenType::IDENTIFIER }, "parameterListの変数名が正しく設定されていません");
		subroutine_symbol_table_.Define(var_name, var_type, SymbolKind::ARG);
	}
}

void CompilationEngine::CompileSubroutineBody(KeywordType subroutine_type, std::string_view subroutine_name)
{
	ConsumeExpectedSymbol("{", "subroutineBodyの始まりが'{'になっていません");
	CompileVarDec();
	std::size_t var_count = subroutine_symbol_table_.VarCount(SymbolKind::VAR);
	
	vm_writer_.WriteFunction(subroutine_name, var_count);
	switch (subroutine_type)
	{
	case KeywordType::CONSTRUCTOR:
	{
		std::size_t field_count = class_symbol_table_.VarCount(SymbolKind::FIELD);
		vm_writer_.WritePush(SegmentType::CONSTANT, field_count);//確保するメモリブロックの数
		vm_writer_.WriteCall("Memory.alloc", 1);
		vm_writer_.WritePop(SegmentType::POINTER, 0);//確保したメモリのベースアドレスをthisに設定
	}
	break;
	case KeywordType::METHOD:
		vm_writer_.WritePush(SegmentType::ARGUMENT, 0);
		vm_writer_.WritePop(SegmentType::POINTER, 0);
		break;
	default:
		break;
	}
	CompileStatements();
	ConsumeExpectedSymbol("}", "subroutineBodyを閉じる'{'が正しい位置に設定されていません");
}

void CompilationEngine::CompileVarDec()
{
	if(TryConsumeExpectedKeyword({ KeywordType::VAR })==std::nullopt)
	{
		return;
	}

	std::string_view var_type =ConsumeExpectedVarType("varDecの型が正しく設定されていません");
	std::string_view var_name = ConsumeExpectedToken({ TokenType::IDENTIFIER }, "varDecの変数名が正しく設定されていません");
	subroutine_symbol_table_.Define(var_name, var_type, SymbolKind::VAR);
	

	while (TryConsumeExpectedSymbol(","))
	{
		std::string_view var_name = ConsumeExpectedToken({ TokenType::IDENTIFIER }, "varDecの連続した変数定義が正しい構造になっていません");
		subroutine_symbol_table_.Define(var_name, var_type, SymbolKind::VAR);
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
	//一応事前にCompileStatementsでLETキーワードが来ているのは確認している前提
	ConsumeExpectedKeyword({ KeywordType::LET }, "letStatementの先頭がLETキーワードではありません");
	const std::string_view var_name =  ConsumeExpectedToken({ TokenType::IDENTIFIER }, "letStatementの変数名が正しく設定されていません");
	
	if (TryConsumeExpectedSymbol("["))
	{

		if (SymbolKind kind = subroutine_symbol_table_.KindOf(var_name); kind != SymbolKind::NONE)
		{
			vm_writer_.WritePush(ConvertSymbolKindToSegment(kind), subroutine_symbol_table_.IndexOf(var_name));
		}
		else if (SymbolKind kind = class_symbol_table_.KindOf(var_name); kind != SymbolKind::NONE)
		{
			vm_writer_.WritePush(ConvertSymbolKindToSegment(kind), class_symbol_table_.IndexOf(var_name));
		}
		else
		{
			throw std::runtime_error("未定義の配列変数がletStatementで使用されています");
		}
		CompileExpression();
		vm_writer_.WriteArithmetic(VMArithmeticCommand::ADD);

		ConsumeExpectedSymbol("]", "letStatementで配列のインデックス指定が']'で閉じられていません");
		ConsumeExpectedSymbol("=", "letStatementに'='が正しく設定されていません");
		CompileExpression();

		vm_writer_.WritePop(SegmentType::TEMP, 0);//右辺の値を保存
		vm_writer_.WritePop(SegmentType::POINTER, 1);//右辺値をpopしているため左辺値のアドレスがスタックの一番上にある　これを設定
		vm_writer_.WritePush(SegmentType::TEMP, 0);
		vm_writer_.WritePop(SegmentType::THAT, 0);
	}
	else//左辺が非配列としての処理
	{
		ConsumeExpectedSymbol("=", "letStatementに'='が正しく設定されていません");
		CompileExpression();
		if (SymbolKind kind = subroutine_symbol_table_.KindOf(var_name); kind != SymbolKind::NONE)
		{
			vm_writer_.WritePop(ConvertSymbolKindToSegment(kind), subroutine_symbol_table_.IndexOf(var_name));
		}
		else if (SymbolKind kind = class_symbol_table_.KindOf(var_name); kind != SymbolKind::NONE)
		{
			vm_writer_.WritePop(ConvertSymbolKindToSegment(kind), class_symbol_table_.IndexOf(var_name));
		}
		else
		{
			throw std::runtime_error("未定義の変数がletStatementで使用されています");
		}
	}

	ConsumeExpectedSymbol(";", "letStatementの最後が';'になっていません");
}

void CompilationEngine::CompileIf()
{
	//事前にCompileStatementsでIFキーワードが来ているのは確認している前提
	ConsumeExpectedKeyword({ KeywordType::IF }, "ifStatementの先頭がIFキーワードではありません");
	ConsumeExpectedSymbol("(", "ifStatementの条件式を括る'('が見つかりません");
	CompileExpression();
	vm_writer_.WriteArithmetic(VMArithmeticCommand::NOT);
	const std::string save_count = std::to_string(label_count_);//ネスト時に対応がおかしくならないようにこのスコープで使う値は保存しておく
	label_count_++;
	vm_writer_.WriteIf("IF_FALSE_" + save_count);
	ConsumeExpectedSymbol(")", "ifStatementの条件式を括る')'が見つかりません");
	ConsumeExpectedSymbol("{", "ifStatementの条件式の次が'{'になっていません");
	CompileStatements();
	vm_writer_.WriteGoto("IF_END_" + save_count);
	ConsumeExpectedSymbol("}", "ifStatementで条件式がtrueだった時の処理を閉じる'}'が見つかりません");
	vm_writer_.WriteLabel("IF_FALSE_" + save_count);//elseの処理があろうとなかろうとラベルは必要
	if (TryConsumeExpectedKeyword({ KeywordType::ELSE }))
	{
		ConsumeExpectedSymbol("{", "ifStatementのelseの次が'{'になっていません");
		CompileStatements();
		ConsumeExpectedSymbol("}", "ifStatementでelseだった時の処理を閉じる'}'が見つかりません");
	}
	vm_writer_.WriteLabel("IF_END_" + save_count);
}

void CompilationEngine::CompileWhile()
{
	//事前にCompileStatementsでWHILEキーワードが来ているのは確認している前提
	ConsumeExpectedKeyword({ KeywordType::WHILE }, "whileStatementの先頭がWHILEキーワードではありません");
	ConsumeExpectedSymbol("(", "whileStatementの条件式を括る'('が見つかりません");
	const std::string save_count = std::to_string(label_count_);//ネスト時に対応がおかしくならないようにこのスコープで使う値は保存しておく
	label_count_++;
	vm_writer_.WriteLabel("WHILE_START_" + save_count);
	CompileExpression();
	vm_writer_.WriteArithmetic(VMArithmeticCommand::NOT);
	vm_writer_.WriteIf("WHILE_END_" + save_count);
	ConsumeExpectedSymbol(")", "whileStatementの条件式を括る')'が見つかりません");
	ConsumeExpectedSymbol("{", "whileStatementの条件式の次が'{'になっていません");
	CompileStatements();
	vm_writer_.WriteGoto("WHILE_START_" + save_count);
	vm_writer_.WriteLabel("WHILE_END_" + save_count);
	ConsumeExpectedSymbol("}", "whileStatementの繰り返し処理を閉じる'}'が見つかりません");
}

void CompilationEngine::CompileDo()
{
	//事前にCompileStatementsでDOキーワードが来ているのは確認している前提
	ConsumeExpectedKeyword({ KeywordType::DO }, "doStatementの先頭がDOキーワードではありません");
	CompileExpression();
	
	vm_writer_.WritePop(SegmentType::TEMP, 0);//doStatementのサブルーチン呼び出しの戻り値は破棄する
	ConsumeExpectedSymbol(";", "doStatementの最後が';'になっていません");
}

void CompilationEngine::CompileReturn()
{
	//事前にCompileStatementsでRETURNキーワードが来ているのは確認している前提
	ConsumeExpectedKeyword({ KeywordType::RETURN }, "returnStatementの先頭がRETURNキーワードではありません");
	
	if (tokenizer_.GetCurrentTokenType() != TokenType::SYMBOL || tokenizer_.GetCurrentSymbol() != ";")
	{
		CompileExpression();
	}
	else
	{
		vm_writer_.WritePush(SegmentType::CONSTANT, 0);//return文の式がない場合は0を返す
	}
	vm_writer_.WriteReturn();
	ConsumeExpectedSymbol(";", "returnStatementの最後が';'になっていません");
}

void CompilationEngine::CompileExpression()
{
	CompileTerm();
	while (tokenizer_.GetCurrentTokenType() == TokenType::SYMBOL && OPERATOR_SYMBOLS.contains(tokenizer_.GetCurrentSymbol()))
	{
		std::string_view op = tokenizer_.GetCurrentSymbol();
		tokenizer_.ReadNextToken();
		CompileTerm();
		WriteOperator(op);
	}
}

void CompilationEngine::CompileTerm()
{
	switch (tokenizer_.GetCurrentTokenType())
	{
	case TokenType::INT_CONST:
		CompileIntConstant();
		break;
	case TokenType::STRING_CONST:
		CompileStringConstant();
		break;
	case TokenType::KEYWORD:
		CompileKeywordConstant();
		break;
	case TokenType::SYMBOL:
		{
			std::string_view symbol = tokenizer_.GetCurrentSymbol();
			if (symbol == "-" || symbol == "~")
			{
				tokenizer_.ReadNextToken();
				CompileTerm();
				if (symbol == "-")
				{
					vm_writer_.WriteArithmetic(VMArithmeticCommand::NEG);
				}
				else
				{
					vm_writer_.WriteArithmetic(VMArithmeticCommand::NOT);
				}
			}
			else
			{
				ConsumeExpectedSymbol("(", "termの構文が'('以外のシンボルで始まっています");
				CompileExpression();
				ConsumeExpectedSymbol(")", "termでexpressionを囲む')'が見つかりません");
			}
		}
		break;
	case TokenType::IDENTIFIER:
		//varName || varName[] || subroutineCall( subroutineName | varName.subroutineName )
		{
			//変数名の場合もサブルーチン名の場合もあるのでここではあいまいな命名にしておく
			const std::string_view first_identifier = ConsumeExpectedToken({ TokenType::IDENTIFIER }, "termの構文がIdentifier以外のトークンで始まっています");

			if (tokenizer_.GetCurrentTokenType() != TokenType::SYMBOL)
			{
				throw std::runtime_error("Identifierから始まるtermで、Identifierの次がシンボルではありません");
			}

			if (TryConsumeExpectedSymbol("["))//配列の場合はここで処理して終わり
			{
				const std::string_view var_name = first_identifier;
				if (SymbolKind kind = subroutine_symbol_table_.KindOf(var_name); kind != SymbolKind::NONE)
				{
					vm_writer_.WritePush(ConvertSymbolKindToSegment(kind), subroutine_symbol_table_.IndexOf(var_name));
				}
				else if (SymbolKind kind = class_symbol_table_.KindOf(var_name); kind != SymbolKind::NONE)
				{
					vm_writer_.WritePush(ConvertSymbolKindToSegment(kind), class_symbol_table_.IndexOf(var_name));
				}
				else
				{
					throw std::runtime_error("未定義の配列変数がtermで使用されています");
				}
				CompileExpression();
				vm_writer_.WriteArithmetic(VMArithmeticCommand::ADD);//アドレスを計算
				vm_writer_.WritePop(SegmentType::POINTER, 1);//アドレスを合わせて
				vm_writer_.WritePush(SegmentType::THAT, 0);//中の値を読む
				ConsumeExpectedSymbol("]", "termで配列のインデックス指定が']'で閉じられていません");
				break;
			}
			
			//サブルーチンの呼び出しはルーチン内で処理するという書籍の方針に沿うために少しややこしい構造になっている
			std::string subroutine_name="";
			std::size_t n_args = 0;
			bool is_this_method = false;
			if (TryConsumeExpectedSymbol("."))//.がある場合は.の前のvarNameに位置する部分のトークンを使った処理 実態はclassNameの可能性もある
			{
				if (subroutine_symbol_table_.KindOf(first_identifier) != SymbolKind::NONE)
				{
					const std::string_view var_name = first_identifier;
					vm_writer_.WritePush(ConvertSymbolKindToSegment(subroutine_symbol_table_.KindOf(var_name)), subroutine_symbol_table_.IndexOf(var_name));
					n_args++;
					const std::string symbol_class_name = std::string(subroutine_symbol_table_.TypeOf(var_name));
					subroutine_name = symbol_class_name + "." + std::string(ConsumeExpectedToken({ TokenType::IDENTIFIER }, "subroutineCallの'.'の次がIdentifierタイプのトークンになっていません"));
				}
				else if (class_symbol_table_.KindOf(first_identifier) != SymbolKind::NONE)
				{
					const std::string_view var_name = first_identifier;
					vm_writer_.WritePush(ConvertSymbolKindToSegment(class_symbol_table_.KindOf(var_name)), class_symbol_table_.IndexOf(var_name));
					n_args++;
					const std::string symbol_class_name = std::string(class_symbol_table_.TypeOf(var_name));
					subroutine_name = symbol_class_name + "." + std::string(ConsumeExpectedToken({ TokenType::IDENTIFIER }, "subroutineCallの'.'の次がIdentifierタイプのトークンになっていません"));
				}
				else
				{
					const std::string class_name = std::string(first_identifier);
					subroutine_name = class_name + "." + std::string(ConsumeExpectedToken({ TokenType::IDENTIFIER }, "subroutineCallの'.'の次がIdentifierタイプのトークンになっていません"));;
				}
			}
			else
			{
				//'.'がない場合のサブルーチン呼び出しは、thisを使ったメソッド呼び出しとして処理するが、
				// ただのvarNameの可能性も除外できないので、一旦フラグだけ立てて、サブルーチン呼び出しの(expression)の部分が続く場合に改めて処理する
				is_this_method = true;
				
			}

			if (TryConsumeExpectedSymbol("("))//サブルーチンの(expression)の部分が続くならsubroutineNameから処理していく
			{
				if (is_this_method)
				{
					vm_writer_.WritePush(SegmentType::POINTER, 0);
					n_args++;
					subroutine_name = current_class_name_ + "." + std::string(first_identifier);
				}
				n_args += CompileExpressionList();
				vm_writer_.WriteCall(subroutine_name, n_args);
				ConsumeExpectedSymbol(")", "subroutineCallのExpressionListの次にあるべき')'が見つかりません");
				break;
			}

			//配列でもサブルーチン呼び出しでもない場合は、変数の使用として処理
			const std::string_view var_name = first_identifier;
			if (subroutine_symbol_table_.KindOf(var_name) != SymbolKind::NONE)
			{
				vm_writer_.WritePush(ConvertSymbolKindToSegment(subroutine_symbol_table_.KindOf(var_name)), subroutine_symbol_table_.IndexOf(var_name));
			}
			else if (class_symbol_table_.KindOf(var_name) != SymbolKind::NONE)
			{
				vm_writer_.WritePush(ConvertSymbolKindToSegment(class_symbol_table_.KindOf(var_name)), class_symbol_table_.IndexOf(var_name));
			}
			else
			{
				throw std::runtime_error("未定義の変数がtermで使用されています");
			}
		}
		break;
	default:
		break;
	}
}

std::size_t CompilationEngine::CompileExpressionList()
{
	std::size_t	expression_count = 0;
	if (tokenizer_.GetCurrentTokenType() != TokenType::SYMBOL || tokenizer_.GetCurrentSymbol() != ")")
	{
		CompileExpression();
		expression_count++;

		while (TryConsumeExpectedSymbol(","))
		{
			CompileExpression();
			expression_count++;
		}
	}
	return expression_count;
}

void CompilationEngine::CompileIntConstant()
{
	vm_writer_.WritePush(SegmentType::CONSTANT, tokenizer_.GetCurrentIntVal());
	tokenizer_.ReadNextToken();
}

void CompilationEngine::CompileStringConstant()
{
	std::string_view string_val = tokenizer_.GetCurrentStringVal();
	vm_writer_.WritePush(SegmentType::CONSTANT, string_val.size());
	vm_writer_.WriteCall("String.new", 1);
	for (std::size_t i = 0; i < string_val.size(); ++i)
	{
		std::size_t code = static_cast<std::size_t>(static_cast<unsigned char>(string_val[i]));//jackの文字列はASCIIコードの範囲内らしいので
		if (code < 32 || code > 126)
		{
			throw std::runtime_error("jackの文字列定数に使用出来ない文字が含まれています");
		}
		vm_writer_.WritePush(SegmentType::CONSTANT, code);
		vm_writer_.WriteCall("String.appendChar", 2);
	}
	tokenizer_.ReadNextToken();
}

void CompilationEngine::CompileKeywordConstant()
{
	KeywordType	keyword_type = tokenizer_.GetCurrentKeywordType();
	if (KEYWORD_CONSTANTS.contains(keyword_type))
	{
		switch (keyword_type)
		{
		case KeywordType::FALSE:
		case KeywordType::NULL_KEYWORD:
			vm_writer_.WritePush(SegmentType::CONSTANT, 0);
			break;
		case KeywordType::TRUE:
			vm_writer_.WritePush(SegmentType::CONSTANT, 1);
			vm_writer_.WriteArithmetic(VMArithmeticCommand::NEG);
			break;
		case KeywordType::THIS:
			vm_writer_.WritePush(SegmentType::POINTER, 0);
			break;
		default:
			break;
		}
		tokenizer_.ReadNextToken();
	}
	else
	{
		throw std::runtime_error("termの構文が指定のキーワード定数以外のキーワードで始まっています");
	}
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
void CompilationEngine::ConsumeExpectedSymbol(std::string_view expected_symbol, std::string_view error_message)
{
	if (tokenizer_.GetCurrentTokenType() != TokenType::SYMBOL || tokenizer_.GetCurrentSymbol() != expected_symbol)
	{
		throw std::runtime_error(std::string(error_message));
	}
	tokenizer_.ReadNextToken();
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

void CompilationEngine::WriteOperator(std::string_view symbol)
{
	JackBinaryOperator op = OPERATOR_SYMBOLS.at(symbol);

	switch (op)
	{
	case JackBinaryOperator::ADD:
		vm_writer_.WriteArithmetic(VMArithmeticCommand::ADD);
		break;
	case JackBinaryOperator::SUB:
		vm_writer_.WriteArithmetic(VMArithmeticCommand::SUB);
		break;
	case JackBinaryOperator::MUL:
		vm_writer_.WriteCall("Math.multiply", 2);
		break;
	case JackBinaryOperator::DIV:
		vm_writer_.WriteCall("Math.divide", 2);
		break;
	case JackBinaryOperator::AND:
		vm_writer_.WriteArithmetic(VMArithmeticCommand::AND);
		break;
	case JackBinaryOperator::OR:
		vm_writer_.WriteArithmetic(VMArithmeticCommand::OR);
		break;
	case JackBinaryOperator::LT:
		vm_writer_.WriteArithmetic(VMArithmeticCommand::LT);
		break;
	case JackBinaryOperator::GT:
		vm_writer_.WriteArithmetic(VMArithmeticCommand::GT);
		break;
	case JackBinaryOperator::EQ:
		vm_writer_.WriteArithmetic(VMArithmeticCommand::EQ);
		break;
	default:
		break;
	}
}

SegmentType CompilationEngine::ConvertSymbolKindToSegment(SymbolKind kind)
{
	switch (kind)
	{
	case SymbolKind::STATIC:
		return SegmentType::STATIC;
	case SymbolKind::FIELD:
		return SegmentType::THIS;
	case SymbolKind::ARG:
		return SegmentType::ARGUMENT;
	case SymbolKind::VAR:
		return SegmentType::LOCAL;
	default:
		throw std::invalid_argument("Invalid SymbolKind");
	}
}


