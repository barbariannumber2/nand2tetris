#include "SymbolTable.h"


const std::unordered_map<std::string, std::size_t> PREDEFINED_SYMBOLS = {
	{"SP", 0},
	{"LCL", 1},
	{"ARG", 2},
	{"THIS", 3},
	{"THAT", 4},
	{"R0", 0},
	{"R1", 1},
	{"R2", 2},
	{"R3", 3},
	{"R4", 4},
	{"R5", 5},
	{"R6", 6},
	{"R7", 7},
	{"R8", 8},
	{"R9", 9},
	{"R10", 10},
	{"R11", 11},
	{"R12", 12},
	{"R13", 13},
	{"R14", 14},
	{"R15", 15},
	{"SCREEN", 16384},
	{"KBD", 24576}
};

SymbolTable::SymbolTable()
	: table_(PREDEFINED_SYMBOLS)
{
}

void SymbolTable::AddLabel(const std::string& symbol, std::size_t address)
{
	table_[symbol] = address;
}

void SymbolTable::AddVariable(const std::string& symbol)
{
	table_[symbol] = next_variable_address_;
	next_variable_address_++;
}

bool SymbolTable::Contains(const std::string& symbol) const
{
	return table_.contains(symbol);
}

std::size_t SymbolTable::GetAddress(const std::string& symbol) const
{
	return table_.at(symbol);
}
