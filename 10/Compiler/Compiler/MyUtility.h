#pragma once
#include <iostream>
#include <string>
#include <charconv>
#include <cctype>

inline void Trim(std::string& str)
{
    const auto first = str.find_first_not_of(" \t\r");
    if (first == std::string::npos)
    {
        str.clear();
        return;
    }

    const auto last = str.find_last_not_of(" \t\r");
    str = str.substr(first, last - first + 1);
}

inline void RemoveComment(std::string& str)
{
    const auto comment_pos = str.find("//");
    if (comment_pos == std::string::npos)
    {
		return;
    }
    str.erase(comment_pos);
}

inline bool IsNotFound(const std::size_t& check)
{
	return check == std::string::npos;
}

inline std::size_t SToSt(const std::string& str)
{
    std::size_t value;
    auto [ptr, ec] = std::from_chars
    (
        str.data(),
        str.data() + str.size(),
        value
    );
    if (ec == std::errc())
    {
        return value;
    }
    else
    {
        std::cout << "数値への変換が失敗しました" << std::endl;
        return 0;
    }
}

inline bool IsDigitSafe(char ch)
{
	return std::isdigit(static_cast<unsigned char>(ch));
}

inline bool IsAlphaSafe(char ch)
{
	return std::isalpha(static_cast<unsigned char>(ch));
}

inline bool IsSpaceSafe(char ch)
{
	return std::isspace(static_cast<unsigned char>(ch));
}

inline bool IsAlnumSafe(char ch)
{
	return std::isalnum(static_cast<unsigned char>(ch));
}