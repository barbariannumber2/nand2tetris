#pragma once
#include <filesystem>
#include <fstream>
#include <string>
#include <unordered_map>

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
	enum class CompareType
	{
		EQ,
		GT,
		LT,
	};

	struct BranchLabel
	{
		const std::string true_label;
		const std::string end_label;
		BranchLabel(std::string t_label, std::string e_label)
			: true_label(t_label)
			, end_label(e_label)
		{}
	};

private:
	void WritePrepareBinaryOperands();
	
	void WriteBranch(CompareType type);

	void WritePushD();
	void WritePopToD();

	void WriteAInstruction(const std::string& symbol);
	void WriteLoadAFromMemoryAtSymbol(const std::string& symbol);
	void WriteDataToMemory();//本やアセンブリの表記に近いWriteDToMも考えたが、結局Dをデータレジスタと読み替えて考えることが多かったのでこちらに
	void WriteMemoryToData();

	void WriteLabel(const std::string& symbol);
private:
	std::ofstream output_stream_;
	std::unordered_map<CompareType, std::size_t> branch_counters_
	{
		{CompareType::EQ,0},
		{CompareType::GT,0},
		{CompareType::LT,0},
	};
	//リファクタのためmap化
	//std::size_t eq_counter_ = 0;
	//std::size_t gt_counter_ = 0;
	//std::size_t lt_counter_ = 0;

	inline static const std::unordered_map<CompareType, BranchLabel> BRANCH_LABELS
	{
		{CompareType::EQ,BranchLabel("EQ_TRUE","EQ_END")},
		{CompareType::GT,BranchLabel("GT_TRUE","GT_END")},
		{CompareType::LT,BranchLabel("LT_TRUE","LT_END")},
	};
};

