#pragma once
#include <string>
#include <filesystem>
#include <vector>
#include <optional>
#include <utility>

enum class InstructionType;

class Parser
{
public:
	Parser(const std::filesystem::path& file_path);
	~Parser() {};

	bool HasMoreLines() const;
	void NextLineRead() { ++index_; }
	void ResetLineRead() { index_ = 0; }

	/// <summary>
	/// 現在の行の命令タイプと、命令タイプに応じた情報をpairで返す。
	/// </summary>
	/// <returns>
	/// pairの1つ目:命令タイプ <para></para>
	/// 2つ目:対応するsymbol又はdest,comp,jump なお、dest,comp,jumpの場合0,1,2番目にそれぞれの文字列が入る
	/// </returns>
	std::pair<InstructionType, std::vector<std::string>> GetCurrentLineInfo() const;

	/// <summary>
	/// indexが正しく設定されていない状態で呼び出された場合は例外を投げる。
	/// </summary>
	/// <returns>現在の行の命令タイプとして解釈されているInstructionType</returns>
	InstructionType GetCurrentInstructionType() const;
	
	/// <summary>
	/// 現在の行のシンボルを返す。
	/// C命令の行で呼び出された場合は例外を投げる。
	/// </summary>
	/// <returns>A命令の場合は@の後の文字列、L命令の場合は()内の文字列を返す</returns>
	std::string GetCurrentSymbol() const;
	
	/// <summary>
	/// 現在の行のdest部を返す。
	/// C命令以外の行で呼び出された場合は例外を投げる。
	/// </summary>
	/// <returns>dest部がない場合は空文字を返す</returns>
	std::string GetCurrentDest()const;

	/// <summary>
	/// 現在の行のcomp部を返す。
	/// C命令以外の行で呼び出された場合は例外を投げる。
	/// </summary>
	std::string GetCurrentComp()const;

	/// <summary>
	/// 現在の行のjump部を返す。
	/// C命令以外の行で呼び出された場合は例外を投げる。
	/// </summary>
	/// <returns>jump部がない場合は空文字を返す</returns>
	std::string GetCurrentJump()const;

private:
	//文字列に対応するInstructionTypeを判定して返す関数
	InstructionType DetermineInstructionType(const std::string& line) const;
	bool IsOutOfRange() const { return index_ >= file_contents_.size() || index_ < 0; }

private:
	struct FileContent
	{
	public:
		std::string line = "";
		std::optional<InstructionType> instruction_type;
	};

	std::vector<FileContent> file_contents_;
	std::size_t index_ = 0;
};

