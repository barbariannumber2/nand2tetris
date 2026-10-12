#pragma once
#include <string>
#include  <string_view>
#include <tuple>
#include <unordered_map>
#include "SymbolKind.h"

class SymbolTable
{
public:
	SymbolTable();
	~SymbolTable();

	void Reset();
	void Define(std::string_view var_name, std::string_view var_data_type, SymbolKind kind);
	std::size_t VarCount(SymbolKind kind);
	SymbolKind KindOf(std::string_view var_name);
	std::string_view TypeOf(std::string_view var_name);
	std::size_t IndexOf(std::string_view var_name);
private:
	std::unordered_map<SymbolKind, std::size_t>index_map_;
	std::unordered_map<std::string, std::tuple<std::string, SymbolKind,std::size_t>> table_;
};

