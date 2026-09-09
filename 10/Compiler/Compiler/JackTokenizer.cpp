#include "JackTokenizer.h"
#include "MyUtility.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <unordered_set>
#include <cctype>
#include <stdexcept>
#include "TokenType.h"
#include "KeywordType.h"

namespace
{
	const std::unordered_set<std::string> KEYWORDS_SET = {
		"class", "constructor", "function", "method", "field", "static",
		"var", "int", "char", "boolean", "void", "true", "false",
		"null", "this", "let", "do", "if", "else", "while", "return"
	};
	const std::unordered_set<char> SYMBOLS_SET = {
		'{', '}', '(', ')', '[', ']', '.', ',', ';', '+', '-', '*', '/',
		'&', '|', '<', '>', '=', '~'
	};
}

JackTokenizer::JackTokenizer(const std::filesystem::path& file_path)
	: source_file_stem_(file_path.stem().string())//string()はC++26で非推奨となる
	, file_contents_()
{
	std::ifstream file(file_path);
	if (!file)
	{
		std::cerr << "ファイルを開くのに失敗しました。　ファイルパス: " << file_path << std::endl;
		throw std::runtime_error("ファイルを開くのに失敗しました。");
	}
    //実装途中のロジックの確認も兼ねて、読み込んで保存した内容を出力
    std::cout << "ファイルの内容を読み込みます。" << std::endl;
    std::cout << "読み込んだ内容は以下の通りです。" << std::endl;
    std::cout << "----------------------------------------" << std::endl;

    for (char ch; file.get(ch);)
    {
        if (std::isspace(static_cast<unsigned char>(ch)))
        {
            continue;
        }
        if (ch == '/')
        {
            if (SkipLineComment(file))
            {
                continue;
            }
            if (SkipBlockComment(file))
            {
                continue;
            }
            // '/'がコメントではない場合は、シンボルとして処理する
            FileContent content(std::string{ch}, TokenType::SYMBOL);
			file_contents_.push_back(content);
            continue;
        }
       
    }


    std::cout << "----------------------------------------" << std::endl;

    file.close();
}

bool JackTokenizer::HasMoreTokens() const
{
    return current_token_index_ < file_contents_.size();
}

std::string JackTokenizer::GetFileNameStem() const
{
    return source_file_stem_;
}

TokenType JackTokenizer::CurrentTokenType()
{
    if (IsOutOfRange())
    {
        throw std::out_of_range("indexが正しく設定されていない状態でCurrentTokenType()が呼び出されました。");
    }
    return  file_contents_[current_token_index_].token_type.value();
}

KeywordType JackTokenizer::CurrentKeyword()
{
    if (IsOutOfRange())
    {
        throw std::out_of_range("indexが正しく設定されていない状態でCurrentKeyword()が呼び出されました。");
    }

    return file_contents_[current_token_index_].keyword_type.value();
}


std::string_view JackTokenizer::CurrentSymbol()
{
    if (IsOutOfRange())
    {
        throw std::out_of_range("indexが正しく設定されていない状態でCurrentSymbol()が呼び出されました。");
    }
    return std::string_view(file_contents_[current_token_index_].token);
}

std::string_view JackTokenizer::CurrentIdentifier()
{
    if (IsOutOfRange())
    {
        throw std::out_of_range("indexが正しく設定されていない状態でCurrentIdentifier()が呼び出されました。");
    }
    return std::string_view(file_contents_[current_token_index_].token);
}

std::size_t JackTokenizer::CurrentIntVal()
{
    if (IsOutOfRange())
    {
        throw std::out_of_range("indexが正しく設定されていない状態でCurrentIntVal()が呼び出されました。");
    }
    return SToSt(file_contents_[current_token_index_].token);
}

std::string_view JackTokenizer::CurrentStringVal()
{
    if (IsOutOfRange())
    {
        throw std::out_of_range("indexが正しく設定されていない状態でCurrentStringVal()が呼び出されました。");
    }
    return std::string_view(file_contents_[current_token_index_].token);
}



bool JackTokenizer::SkipLineComment(std::ifstream& file)
{
    if (file.peek() != '/')
    {
		return false;//スキップする必要がなかった
    }
    // 行コメント: // ～ 改行
    for (char ch; file.get(ch) && ch != '\n';)
    {
        // 改行まで読み捨てる
    }
    return true;
}

bool JackTokenizer::SkipBlockComment(std::ifstream& file)
{
    if (file.peek() != '*')
    {
		return false;//スキップする必要がなかった
    }

    file.get(); //peekで確認した'*'は飛ばす。これを行わずそのまま以下のロジックに入ると、/*/のようなケースで誤認する

    bool closed = false;
    for (char previous = '\0', ch ; file.get(ch);)
    {
        if (previous == '*' && ch == '/')
        {
            closed = true;
            break;
        }
        previous = ch;
    }

    if (closed == false)
    {
        throw std::runtime_error("閉じられていないブロックコメントがあります。");
    }
	return true;
}

JackTokenizer::FileContent::FileContent(std::string s, TokenType ttype, std::optional<KeywordType> ktype)
    : token(s), token_type(ttype), keyword_type(ktype)
{}