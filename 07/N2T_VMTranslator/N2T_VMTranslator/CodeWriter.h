#pragma once
#include <filesystem>
#include <fstream>
#include <string>

enum class CommandType;

class	CodeWriter
{
public:
	CodeWriter(const std::filesystem::path& input_file_path);
	~CodeWriter() ;

	void WriteArithmetic(const std::string& command);
	void WritePush(const std::string& segment, std::size_t index);
	void WritePop(const std::string& segment, std::size_t index);
	void WriteEndLoop();
	void close();
private:
	void WritePrepareBinaryOperands();

	void WritePushD();
	void WritePopToD();

	void WriteAInstruction(const std::string& symbol);
	void WriteLoadAFromMemoryAtSymbol(const std::string& symbol);
	void WriteDataToMemory();//本やアセンブリの表記に近いWriteDToMも考えたが、結局Dをデータレジスタと読み替えて考えることが多かったのでこちらに
	void WriteMemoryToData();

	void WriteLabel(const std::string& symbol);
private:

	std::ofstream output_stream_;
	std::size_t eq_counter_ = 0;
	std::size_t gt_counter_ = 0;
	std::size_t lt_counter_ = 0;
};

