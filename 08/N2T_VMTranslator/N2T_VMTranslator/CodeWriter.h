#pragma once
#include <filesystem>
#include <fstream>
#include <string>
#include <unordered_map>

enum class CommandType;

class	CodeWriter
{
public:
	CodeWriter(const std::filesystem::path& output_file_path);
	~CodeWriter() ;

	/// <summary>
	/// 算術論理コマンド用の書き込み処理
	/// コマンドを名乗っているだけの仕様外の文字列が渡されると例外を送出する
	/// </summary>
	/// <param name="command"></param>
	void WriteArithmetic(std::string_view command);

	void WritePush(std::string_view segment, std::size_t index, std::string_view source_file_name);
	void WritePop(std::string_view segment, std::size_t index, std::string_view source_file_name);

	/// <summary>
	/// VMのlabelコマンド用の書き込み処理
	/// VMのラベルは関数内でのみ有効なので、現在の関数名で修飾した(関数名$label_name)の形式でラベルとして書き込む
	/// </summary>
	/// <param name="label_name"></param>
	void WriteLabel(std::string_view label_name);
	void WriteGoto(std::string_view label_name);
	void WriteIf(std::string_view label_name);

	void WriteFunction(std::string_view function_name, std::size_t n_vars);
	void WriteCall(std::string_view function_name, std::size_t n_args);
	void WriteReturn();

	/// <summary>
	/// SPの初期化とSys.initの呼び出しを書き込む
	/// Sys.initが存在するプログラムの場合のみ、他のアセンブリ生成より前に一度だけ呼ぶのを想定
	/// </summary>
	void WriteBootstrap();

	/// <summary>
	/// プログラム終了時用無限ループを作成する　他のアセンブリ生成が全て終わった後に一度だけ呼ぶのを想定
	/// </summary>
	void WriteEndLoop();

	/// <summary>
	/// 書き込み先ファイルを明示的に閉じる
	/// デストラクタでも勝手に呼ばれるので呼ばなくてもよい
	/// </summary>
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

	void WriteLoadAFromMemoryAtSymbol(std::string_view symbol);
	void WriteLoadConstantToD(std::size_t index);
	void WriteAInstruction(std::string_view symbol);
	
	//本やアセンブリの表記に近いWriteDToMも考えたが、結局Dをデータレジスタと読み替えて考えることが多かったのでこちらにしてみた
	//が他と比較して少し浮いているような気もしてきた 
	void WriteDataToMemory();
	void WriteMemoryToData();
	
	void WriteJumpLabel(std::string_view label_name);
	void WriteLabelDefinition(std::string_view label_name);
	std::string MakeScopedLabel(std::string_view label_name) const;
	static std::string MakeStaticSymbol(std::string_view source_file_name, std::size_t index);
private:
	std::ofstream output_stream_;
	std::unordered_map<CompareType, std::size_t> branch_counters_
	{
		{CompareType::EQ,0},
		{CompareType::GT,0},
		{CompareType::LT,0},
	};
	std::size_t return_label_counter_=0;
	std::string current_function_name_;//直近のfunctionコマンドの関数名　ラベルの修飾に使う

	inline static const std::unordered_map<CompareType, BranchLabel> BRANCH_LABELS
	{
		{CompareType::EQ,BranchLabel("EQ_TRUE","EQ_END")},
		{CompareType::GT,BranchLabel("GT_TRUE","GT_END")},
		{CompareType::LT,BranchLabel("LT_TRUE","LT_END")},
	};
};

