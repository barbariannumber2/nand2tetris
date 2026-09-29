#include "SymbolTable.h"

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

void SymbolTable::Define(std::string_view name, std::string_view type, SymbolKind kind)
{}

std::size_t SymbolTable::VarCount(SymbolKind kind)
{
	return std::size_t();
}

SymbolKind SymbolTable::KindOf(std::string_view name)
{
	return SymbolKind();
}

std::string_view SymbolTable::TypeOf(std::string_view name)
{
	return std::string_view();
}

std::size_t SymbolTable::IndexOf(std::string_view name)
{
	return std::size_t();
}
