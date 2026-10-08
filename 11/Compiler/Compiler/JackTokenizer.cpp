#include "JackTokenizer.h"
#include "MyUtility.h"
#include "TokenType.h"
#include "KeywordType.h"
#include <iostream>
#include <fstream>
#include <unordered_set>
#include <unordered_map>
#include <stdexcept>


namespace
{
	const std::unordered_map<std::string, KeywordType> KEYWORDS_MAP = {
		{"class", KeywordType::CLASS},
		{"constructor", KeywordType::CONSTRUCTOR},
		{"function", KeywordType::FUNCTION},
		{"method", KeywordType::METHOD},
		{"field", KeywordType::FIELD},
		{"static", KeywordType::STATIC},
		{"var", KeywordType::VAR},
		{"int", KeywordType::INT},
		{"char", KeywordType::CHAR},
		{"boolean", KeywordType::BOOLEAN},
		{"void", KeywordType::VOID},
		{"true", KeywordType::TRUE},
		{"false", KeywordType::FALSE},
		{"null", KeywordType::NULL_KEYWORD},
		{"this", KeywordType::THIS},
		{"let", KeywordType::LET},
		{"do", KeywordType::DO},
		{"if", KeywordType::IF},
		{"else", KeywordType::ELSE},
		{"while", KeywordType::WHILE},
		{"return", KeywordType::RETURN}
	};
	const std::unordered_set<char> SYMBOLS_SET = {
		'{', '}', '(', ')', '[', ']', '.', ',', ';', '+', '-', '*', '/',
		'&', '|', '<', '>', '=', '~'
	};
}

JackTokenizer::JackTokenizer(const std::filesystem::path& file_path)
	: source_file_path_(file_path)
	, file_contents_()
{
	std::ifstream file(file_path);
	if (!file)
	{
		std::cerr << "ファイルを開くのに失敗しました。　ファイルパス: " << file_path << std::endl;
		throw std::runtime_error("ファイルを開くのに失敗しました。");
	}
    std::cout << "ファイルの内容を読み込みます。" << std::endl;
	
    for (char ch; file.get(ch);)
    {
        if (IsSpaceSafe(ch))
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
       
        if (ch == '"')
        {
            std::string str_val = ExtractStringConstant(file);
            FileContent content(str_val, TokenType::STRING_CONST);
			file_contents_.push_back(content);
			continue;
        }

		if (SYMBOLS_SET.contains(ch))
		{
			FileContent content(std::string{ ch }, TokenType::SYMBOL);
			file_contents_.push_back(content);
			continue;
		}

		if (IsDigitSafe(ch))
		{
			std::string int_val = ExtractIntConstant(file, ch);
			FileContent content(int_val, TokenType::INT_CONST);
			file_contents_.push_back(content);
            continue;
		}

		if (IsAlphaSafe(ch) || ch == '_')
		{
			std::string identifier = ExtractIdentifier(file, ch);
			if(KEYWORDS_MAP.contains(identifier))
			{
				FileContent content(identifier, TokenType::KEYWORD, KEYWORDS_MAP.at(identifier));
				file_contents_.push_back(content);
			}
			else
			{
				FileContent content(identifier, TokenType::IDENTIFIER);
				file_contents_.push_back(content);
			}
			continue;
		}
		throw std::runtime_error(std::string("不正な文字が見つかりました: ") + ch);
	}

	//実装途中のロジックの確認も兼ねて、読み込んで保存した内容を出力
	std::cout << "読み込んだ内容は以下の通りです。" << std::endl;
	std::cout << "----------------------------------------" << std::endl;
	for (auto& content : file_contents_)
	{
		std::cout << content.token << std::endl;
	}
	std::cout << "----------------------------------------" << std::endl;

    file.close();
}

bool JackTokenizer::HasMoreTokens() const
{
    return current_token_index_ < file_contents_.size();
}

std::filesystem::path JackTokenizer::GetSourceFilePath() const
{
    return source_file_path_;
}

TokenType JackTokenizer::GetCurrentTokenType() const
{
    if (IsOutOfRange())
    {
        throw std::out_of_range("indexが正しく設定されていない状態でCurrentTokenType()が呼び出されました。");
    }
    return  file_contents_[current_token_index_].token_type.value();
}

KeywordType JackTokenizer::GetCurrentKeywordType() const
{
    if (IsOutOfRange())
    {
        throw std::out_of_range("indexが正しく設定されていない状態でGetCurrentKeywordType()が呼び出されました。");
    }

    return file_contents_[current_token_index_].keyword_type.value();
}
//---------------------------
//ここから
std::string_view JackTokenizer::GetCurrentKeywordString() const
{
	if (IsOutOfRange())
	{
		throw std::out_of_range("indexが正しく設定されていない状態でGetCurrentKeywordString()が呼び出されました。");
	}
	return std::string_view(file_contents_[current_token_index_].token);
}

std::string_view JackTokenizer::GetCurrentSymbol() const
{
    if (IsOutOfRange())
    {
        throw std::out_of_range("indexが正しく設定されていない状態でGetCurrentSymbol()が呼び出されました。");
    }
    return std::string_view(file_contents_[current_token_index_].token);
}

std::string_view JackTokenizer::GetCurrentIdentifier() const
{
    if (IsOutOfRange())
    {
        throw std::out_of_range("indexが正しく設定されていない状態でGetCurrentIdentifier()が呼び出されました。");
    }
    return std::string_view(file_contents_[current_token_index_].token);
}

std::size_t JackTokenizer::GetCurrentIntVal() const
{
    if (IsOutOfRange())
    {
        throw std::out_of_range("indexが正しく設定されていない状態でGetCurrentIntVal()が呼び出されました。");
    }
    return SToSt(file_contents_[current_token_index_].token);
}

std::string_view JackTokenizer::GetCurrentStringVal() const
{
    if (IsOutOfRange())
    {
        throw std::out_of_range("indexが正しく設定されていない状態でGetCurrentStringVal()が呼び出されました。");
    }
    return std::string_view(file_contents_[current_token_index_].token);
}

std::string_view JackTokenizer::GetCurrentToken() const
{
	if (IsOutOfRange())
	{
		throw std::out_of_range("indexが正しく設定されていない状態でGetCurrentToken()が呼び出されました。");
	}
	return std::string_view(file_contents_[current_token_index_].token);
}
//ここまでの関数群に関して、やってることは同じ(GetCurrentIntValの戻り値も文字列にしようと思えばできる)なので、正直分ける意味はあまりないが、
//書籍のAPI例に近づけるためにこの形とした 
//---------------------------

/// <summary>
/// <para>getで読み込んだ1文字が'/'のときに呼ばれる想定。</para>
/// 続く文字を基に行コメントかを確認し、コメントなら改行文字が現れるまで
/// ファイルの読み込み位置を進める。
/// <para>この関数でtrueが返っている場合、引数に渡されたifstreamの次のgetは、次の行の一文字目となる。</para>
/// </summary>
/// <returns>スキップ処理を行ったらtrue</returns>
///ブロックコメント除去の関数化に伴い、扱いを同じにするためこちらも関数化した
bool JackTokenizer::SkipLineComment(std::ifstream& file)
{
    if (file.peek() != '/')
    {
		return false;//スキップする必要がなかった
    }

    for (char ch; file.get(ch) && ch != '\n';)
    {
        // 改行まで読み捨てる
    }
    return true;
}

/// <summary>
/// <para>getで読み込んだ1文字が'/'のときに呼ばれる想定。</para>
/// 続く文字を基にブロックコメントかを確認し、ブロックコメントなら、*の直後に/が現れるまで、
/// ファイルの読み込み位置を進める。
/// <para>この関数でtrueが返っている場合、引数に渡されたifstreamの次のgetは、ブロックコメント終了直後の文字となる。</para>
/// </summary>
/// <returns>スキップ処理を行ったらtrue</returns>
/// 現状使用箇所は一か所だけだが、分けずに書いた場合、ただブロックコメントを除外しているだけのわりに長くなって読んだ時の流れが悪いので分けた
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

/// <summary>
/// <para>getで読み込んだ1文字がダブルクォーテーションのときに呼ばれる想定。</para>
/// ""で囲まれた文字列定数を読み込み、閉じの"までの文字列を返す。
/// この関数使用後、引数に渡されたifstreamの次のgetは、閉じの"の次の文字となる。
/// </summary>
/// 主となる読み込み処理と文字列定数専用の読み込み処理とで使用する変数スコープをはっきり分けたいので用意した
std::string JackTokenizer::ExtractStringConstant(std::ifstream& file)
{
    std::string str_val="";
	for (char ch; file.get(ch) && ch != '"';)
	{
		if(ch == '\n')
		{
			throw std::runtime_error("文字列定数の中に改行が含まれています。");
		}
		str_val += ch;
	}
	return str_val;
}

/// <summary>
/// <para>getで読み込んだ1文字が数字のときに呼ばれる想定。</para>
/// 数字が連続している限り読み進め、読み込んだひとまとまりを文字列として返す。
/// この関数使用後、引数に渡されたifstreamの次のgetは、数字の連続が終わった直後の文字となる。
/// </summary>
/// <param name="file">読み込み対象のifstream</param>
/// <param name="first_char">直前にgetで読んだ数字　戻り値の最初の1文字となる</param>
std::string JackTokenizer::ExtractIntConstant(std::ifstream& file, char first_char)
{
	std::string int_val{ first_char };
	for (char ch; file.get(ch);)
	{
		if (IsDigitSafe(ch) == false)
		{
            //定数の範囲以上に読み込んでしまったので、次のgetで正しい文字が取得できるようにungetする
            // (文字列定数と違って対象範囲を明確にする区切り文字がない為に必要)
            //ちゃんと処理するならここに英字や_が来た場合は不正なIdentifierとして扱ってエラーを出すべきではあるが一旦無視
			file.unget();
			break;
		}
		int_val += ch;
	}
	return int_val;
}

/// <summary>
/// <para>getで読み込んだ1文字が英字や_のときに呼ばれる想定。</para>
/// 英字、数字_が連続している限り読み進め、読み込んだひとまとまりを文字列として返す。
/// <para>なお、keywordも英字で構成されているため、この関数で読み込んだトークンがIdentifierでなくkeywordの可能性もあるが、
/// その判定は戻り値を受け取った呼び出し元にゆだねる</para>
/// この関数使用後、引数に渡されたifstreamの次のgetは、英字、数字_の連続が終わった直後の文字となる。
/// </summary>
/// <param name="file">読み込み対象のifstream</param>
/// <param name="first_char">直前にgetで読んだ英字または_　戻り値の最初の1文字となる</param>
std::string JackTokenizer::ExtractIdentifier(std::ifstream& file, char first_char)
{
	std::string identifier{ first_char };
	for (char ch; file.get(ch);)
	{
		if (IsAlphaSafe(ch) || IsDigitSafe(ch) || ch == '_')
		{
			identifier += ch;
		}
		else
		{
			file.unget();
			break;
		}
	}
	return identifier;
}

JackTokenizer::FileContent::FileContent(std::string s, TokenType ttype, std::optional<KeywordType> ktype)
    : token(s), token_type(ttype), keyword_type(ktype)
{}