#include "SymbolTable.h"
#include <stdexcept>

SymbolTable::SymbolTable()
	:index_map_()
	,table_()
{
	index_map_[SymbolKind::STATIC] = 0;
	index_map_[SymbolKind::FIELD] = 0;
	index_map_[SymbolKind::ARG] = 0;
	index_map_[SymbolKind::VAR] = 0;
}

SymbolTable::~SymbolTable()
{}

void SymbolTable::Reset()
{
	table_.clear();
	for (auto& item : index_map_)
	{
		item.second = 0;
	}
}

void SymbolTable::Define(std::string_view var_name, std::string_view var_data_type, SymbolKind kind)
{
	table_[std::string(var_name)] = { std::string(var_data_type), kind, index_map_[kind] };
	index_map_[kind]++;
}

std::size_t SymbolTable::VarCount(SymbolKind kind)
{
	return index_map_[kind];//indexの数=テーブルに追加された数
}

SymbolKind SymbolTable::KindOf(std::string_view var_name)
{
	std::string str_name(var_name);
	if (table_.contains(str_name)==false)
	{
		return SymbolKind::NONE;
	}
	
	return std::get<1>(table_[str_name]);
}

std::string_view SymbolTable::TypeOf(std::string_view var_name)
{
	std::string str_name(var_name);
	if (table_.contains(str_name)==false)
	{
		throw std::logic_error("SymbolTable::TypeOf: 不正なkeyへの参照が発生");
	}
	return std::get<0>(table_[str_name]);
}

std::size_t SymbolTable::IndexOf(std::string_view var_name)
{
	std::string str_name(var_name);
	if (table_.contains(str_name)==false)
	{
		throw std::logic_error("SymbolTable::IndexOf: 不正なkeyへの参照が発生");
	}
	return std::get<2>(table_[str_name]);
}
