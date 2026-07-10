#include "Code.h"
#include <unordered_map>
#include <bitset>
#include <stdexcept>

//unordered_mapのconstexpr化はC++26から可能らしい
const std::unordered_map<std::string, std::string> DEST_TO_BINARY_MAP
{
	{"", "000"},
	{"M", "001"},
	{"D", "010"},
	{"DM", "011"},
	{"A", "100"},
	{"AM", "101"},
	{"AD", "110"},
	{"ADM", "111"},

	//本には載っていないが、Pongのアセンブリコードに出てくるので追加 単純な組み合わせなので多分これで良いはず...
	{"MD", "011"},
	{"MA", "101"},
	{"DA", "110"},
	{"MAD", "111"},
};

const std::unordered_map<std::string, std::string> COMP_TO_BINARY_MAP
{
	// aビット+cビットの7ビットで表現する
	// Aが使われているコマンドにはAの代わりにMが使われる版もある
	// aビットは基本的に0だが、Aの代わりにMを使う場合は1になる
	{"0", "0101010"},
	{"1", "0111111"},
	{"-1", "0111010"},
	{"D", "0001100"},
	{"A", "0110000"},
	{"!D", "0001101"},
	{"!A", "0110001"},
	{"-D", "0001111"},
	{"-A", "0110011"},
	{"D+1", "0011111"},
	{"A+1", "0110111"},
	{"D-1", "0001110"},
	{"A-1", "0110010"},
	{"D+A", "0000010"},
	{"D-A", "0010011"},
	{"A-D", "0000111"},
	{"D&A", "0000000"},
	{"D|A", "0010101"},
	// Mを使う版
	{"M", "1110000"},
	{"!M", "1110001"},
	{"-M", "1110011"},
	{"M+1", "1110111"},
	{"M-1", "1110010"},
	{"D+M", "1000010"},
	{"D-M", "1010011"},
	{"M-D", "1000111"},
	{"D&M", "1000000"},
	{"D|M", "1010101"}
};

const std::unordered_map<std::string, std::string> JUMP_TO_BINARY_MAP
{
	{"", "000"},
	{"JGT", "001"},
	{"JEQ", "010"},
	{"JGE", "011"},
	{"JLT", "100"},
	{"JNE", "101"},
	{"JLE", "110"},
	{"JMP", "111"}
};

std::string Code::ConvertAValueToBinary(const std::size_t symbol_value)
{
	std::string binary_instruction = "0"; // A命令の先頭ビットは0
	if (IsValidAInstructionValue(symbol_value))
	{
		return binary_instruction + std::bitset<15>(symbol_value).to_string();
	}
	else
	{
		throw std::out_of_range("A命令の値が0~32767の範囲外です。");
	}
}

std::string Code::ConvertCInstructionToBinary(const std::string& dest, const std::string& comp, const std::string& jump)
{
	std::string binary_instruction = "111"; // C命令の先頭ビットは111
	return binary_instruction + Code::ConvertCompToBinary(comp) + Code::ConvertDestToBinary(dest) + Code::ConvertJumpToBinary(jump);
}

std::string Code::ConvertDestToBinary(const std::string& mnemonic)
{
	return DEST_TO_BINARY_MAP.at(mnemonic);
	//return DEST_TO_BINARY_MAP[mnemonic];//[]はkeyが存在しない場合に新しい要素を追加してしまうので、constテーブルでは使えない
}

std::string Code::ConvertCompToBinary(const std::string& mnemonic)
{
	return COMP_TO_BINARY_MAP.at(mnemonic);
}

std::string Code::ConvertJumpToBinary(const std::string& mnemonic)
{
	return JUMP_TO_BINARY_MAP.at(mnemonic);
}
