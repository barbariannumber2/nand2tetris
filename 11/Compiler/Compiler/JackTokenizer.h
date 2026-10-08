#pragma once
#include "IJackTokenizer.h"
#include <string>

class JackTokenizer : public IJackTokenizer
{
public:
	JackTokenizer(const std::filesystem::path& source_file_path);
	~JackTokenizer() {};

	bool HasMoreTokens()const override;
	void ReadNextToken() override { current_token_index_++; } ;
	void ResetReadToken() override { current_token_index_ = 0; } ;

	std::filesystem::path GetSourceFilePath() const override;

	TokenType GetCurrentTokenType()const override;
	KeywordType GetCurrentKeywordType()const override;
	std::string_view GetCurrentKeywordString()const override;
	//書籍だとここの戻り値は文字だが、まとめて文字列として扱った方が楽なので文字列で返す
	std::string_view	GetCurrentSymbol()const override;
	std::string_view GetCurrentIdentifier()const override;
	//書籍ほぼそのままの命名でintとしているが、仕様上は0~32767までの範囲であることが保証されているので、std::size_tで返す
	//結局後々ファイルに文字として出力するのでこれも文字列で返した方が良いかもしれない
	std::size_t GetCurrentIntVal()const override;
	std::string_view GetCurrentStringVal()const override;

	//コードを整理するうえで結局固定の戻り値で種類問わずトークンを返す関数があった方が整理しやすそうだったので作成
	std::string_view GetCurrentToken()const override;
private:
	struct FileContent
	{
	public:
		std::optional<TokenType> token_type = std::nullopt;//必ず何かが入る想定
		std::string token = "";
		std::optional<KeywordType> keyword_type = std::nullopt;//command_typeがKEYWORDのときのみ有効
		FileContent(std::string s, TokenType ttype, std::optional<KeywordType> ktype = std::nullopt);
	};

private:
	bool IsOutOfRange() const { return current_token_index_ >= file_contents_.size() || current_token_index_ < 0; }
	bool SkipLineComment(std::ifstream& file);
	bool SkipBlockComment(std::ifstream& file);
	std::string ExtractStringConstant(std::ifstream& file);
	std::string ExtractIntConstant(std::ifstream& file, char first_char);
	std::string ExtractIdentifier(std::ifstream& file, char first_char);

private:
	const std::filesystem::path source_file_path_;
	std::vector<FileContent> file_contents_;
	std::size_t current_token_index_ = 0;
};

