#pragma once
#include <string>

class Code
{
public:
	Code() {};
	~Code() {};

	/// <param name="mnemonic">変換したいDest文字列</param>
	/// <returns>変換に成功した場合は3ビット文字列　失敗した場合は例外を投げる</returns>
	static std::string ConvertDestToBinary(const std::string& mnemonic);

	/// <param name="mnemonic">変換したいComp文字列</param>
	/// <returns>変換に成功した場合は7ビット文字列　失敗した場合は例外を投げる</returns>
	static std::string ConvertCompToBinary(const std::string& mnemonic);

	/// <param name="mnemonic">変換したいJump文字列</param>
	/// <returns>変換に成功した場合は3ビット文字列　失敗した場合は例外を投げる</returns>
	static std::string ConvertJumpToBinary(const std::string& mnemonic);
private:
};

