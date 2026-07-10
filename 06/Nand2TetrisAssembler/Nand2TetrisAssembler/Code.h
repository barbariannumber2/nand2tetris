#pragma once
#include <string>

class Code
{
public:
	Code() {};
	~Code() {};

	/// <summary>
	/// A命令の数値をバイナリに変換する
	/// シンボルの解決はここでは行わず、この関数の呼び出し前に行われていることを前提としている
	/// </summary>
	/// <param name="symbol_value"></param>
	/// <returns></returns>
	static std::string ConvertAValueToBinary(const std::size_t symbol_value);

	static std::string ConvertCInstructionToBinary(const std::string& dest, const std::string& comp, const std::string& jump);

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
	static bool IsValidAInstructionValue(const std::size_t& value){	return value >= 0 && value <= 32767; }
};

