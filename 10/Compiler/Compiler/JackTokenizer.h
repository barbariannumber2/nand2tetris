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

	bool HasMoreTokens();
	void NextTokenRead();

	TokenType CurrentTokenType();
	KeywordType CurrentKeyword();
	std::string CurrentSymbol();
	std::string CurrentIdentifier();
	int CurrentIntVal();
	std::string CurrentStringVal();
};

