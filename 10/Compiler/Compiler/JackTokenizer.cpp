#include "JackTokenizer.h"
#include "MyUtility.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include "TokenType.h"
#include "KeywordType.h"


bool JackTokenizer::HasMoreTokens()
{
    // TODO: ここに実装コードを追加します.
    return false;
}

void JackTokenizer::NextTokenRead()
{
    // TODO: ここに実装コードを追加します.
}

TokenType JackTokenizer::CurrentTokenType()
{
    // TODO: ここに実装コードを追加します.
    return TokenType();
}

KeywordType JackTokenizer::CurrentKeyword()
{
    // TODO: ここに実装コードを追加します.
    return KeywordType();
}

std::string JackTokenizer::CurrentSymbol()
{
    // TODO: ここに実装コードを追加します.
    return std::string();
}

std::string JackTokenizer::CurrentIdentifier()
{
    // TODO: ここに実装コードを追加します.
    return std::string();
}

int JackTokenizer::CurrentIntVal()
{
    // TODO: ここに実装コードを追加します.
    return 0;
}

std::string JackTokenizer::CurrentStringVal()
{
    // TODO: ここに実装コードを追加します.
    return std::string();
}
