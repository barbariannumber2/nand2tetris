#pragma once
#include <string>
#include <filesystem>
#include <vector>
#include <optional>


enum class CommandType;

class Parser
{
public:
	Parser(const std::filesystem::path& file_path);
	~Parser() {};

	bool HasMoreLines() const;
	void NextLineRead() { current_line_index_++; }
	void ResetLineRead() { current_line_index_ = 0; }

	CommandType GetCurrentCommandType() const;
	std::string GetCurrentCommandArg1() const;
	std::size_t GetCurrentCommandArg2() const;

private:
	struct FileContent
	{
	public:
		std::optional<CommandType> command_type = std::nullopt;//必ず何かが入る想定
		std::string arg1 = "";
		std::optional <std::size_t> arg2 = std::nullopt;//コマンド次第ではnullloptのまま
	};

private:
	bool IsOutOfRange() const { return current_line_index_ >= file_contents_.size() || current_line_index_ < 0; }

private:
	std::vector<FileContent> file_contents_;
	std::size_t current_line_index_=0;
};

