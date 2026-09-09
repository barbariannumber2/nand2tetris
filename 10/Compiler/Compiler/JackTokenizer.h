#pragma once
#include <string>
#include <filesystem>

enum class TokenType;
enum class KeywordType;

class JackTokenizer
{
public:
	JackTokenizer(const std::filesystem::path& filePath);
	~JackTokenizer() {};

	bool HasMoreTokens()const;
	void ReadNextToken() { current_token_index_++; }
	void ResetReadToken() { current_token_index_ = 0; }

	std::string GetFileNameStem() const;

	TokenType CurrentTokenType();
	KeywordType CurrentKeyword();
	//書籍だとここの戻り値は文字だが、まとめて文字列として扱った方が楽なので文字列で返す
	std::string_view CurrentSymbol();
	std::string_view CurrentIdentifier();
	//書籍ほぼそのままの命名でintとしているが、仕様上は0~32767までの範囲であることが保証されているので、std::size_tで返す
	std::size_t CurrentIntVal();
	std::string_view CurrentStringVal();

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
	/// <summary>
	/// getで読み込んだ1文字が'/'のときに呼ばれる想定。
	/// 続く文字を基に行コメントかを確認し、コメントなら改行文字まで(次のgetが次の行の一文字目となる状態まで)スキップする。
	/// </summary>
	/// <param name="file"></param>
	/// <returns>スキップ処理を行ったらtrue</returns>
	bool SkipLineComment(std::ifstream& file);
	/// <summary>
	/// getで読み込んだ1文字が'/'のときに呼ばれる想定。
	/// 続く文字を基にブロックコメントかを確認し、コメントなら*/が現れるまでスキップする。
	/// </summary>
	/// <param name="file"></param>
	/// <returns>スキップ処理を行ったらtrue</returns>
	bool SkipBlockComment(std::ifstream& file);

private:
	const std::string source_file_stem_;
	std::vector<FileContent> file_contents_;
	std::size_t current_token_index_ = 0;
};

