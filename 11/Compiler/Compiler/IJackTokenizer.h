#pragma once
#include <filesystem>
enum class TokenType;
enum class KeywordType;

class IJackTokenizer
{
public:
	virtual ~IJackTokenizer() = default;

	virtual bool HasMoreTokens()const = 0;
	virtual void ReadNextToken() = 0;
	virtual void ResetReadToken() = 0;

	virtual std::filesystem::path GetSourceFilePath() const = 0;

	virtual TokenType GetCurrentTokenType()const = 0;
	virtual KeywordType GetCurrentKeywordType()const = 0;
	virtual std::string_view GetCurrentKeywordString()const = 0;
	//書籍だとここの戻り値は文字だが、まとめて文字列として扱った方が楽なので文字列で返す
	virtual std::string_view GetCurrentSymbol()const = 0;
	virtual std::string_view GetCurrentIdentifier()const = 0;
	//書籍ほぼそのままの命名でintとしているが、仕様上は0~32767までの範囲であることが保証されているので、std::size_tで返す
	//結局後々ファイルに文字として出力するのでこれも文字列で返した方が良いかもしれない
	virtual std::size_t GetCurrentIntVal()const = 0;
	virtual std::string_view GetCurrentStringVal()const = 0;

	//コードを整理するうえで結局固定の戻り値で種類問わずトークンを返す関数があった方が整理しやすそうだったので作成
	virtual std::string_view GetCurrentToken()const = 0;
};