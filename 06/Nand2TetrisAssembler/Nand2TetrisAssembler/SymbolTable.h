#pragma once
#include <string>
#include <unordered_map>
class SymbolTable {
public:
    SymbolTable();

    void AddLabel(const std::string& symbol, std::size_t address);
	void AddVariable(const std::string& symbol);
    bool Contains(const std::string& symbol) const;
    std::size_t GetAddress(const std::string& symbol) const;

private:
    std::unordered_map<std::string, std::size_t> table_;
    std::size_t next_variable_address_ = 16; //次に使用可能な変数用アドレス
};
