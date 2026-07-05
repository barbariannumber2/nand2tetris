#pragma once
#include <string>

void Trim(std::string& str)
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

bool IsNotFound(const std::size_t& check)
{
	return check == std::string::npos;
}