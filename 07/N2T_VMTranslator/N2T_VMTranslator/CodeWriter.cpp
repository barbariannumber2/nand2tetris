#include "CodeWriter.h"
#include "CommandType.h"
namespace
{
	const std::string SP_SYMBOL = "SP";
	const std::string LOCAL_SYMBOL = "LCL";
	const std::string ARGUMENT_SYMBOL = "ARG";
	const std::string THIS_SYMBOL = "THIS";
	const std::string THAT_SYMBOL = "THAT";

	//書き間違いでoutofrangeになる可能性を消したい　ループして一次記憶３つをフル活用したいときが出たら変更を考える
	const std::string TEMPORARY_MEMORY_1 = "R13";
	const std::string TEMPORARY_MEMORY_2 = "R14";
	const std::string TEMPORARY_MEMORY_3 = "R15";

	//リファクタのため構造体をvalueとするマップとしてメンバに移動
	//const std::string EQ_TRUE_LABEL = "EQ_TRUE";
	//const std::string EQ_END_LABEL = "EQ_END";

	//const std::string GT_TRUE_LABEL = "GT_TRUE";
	//const std::string GT_END_LABEL = "GT_END";

	//const std::string LT_TRUE_LABEL = "LT_TRUE";
	//const std::string LT_END_LABEL = "LT_END";
}

CodeWriter::CodeWriter(const std::filesystem::path& input_file_path)
	:output_stream_(input_file_path)
{}

CodeWriter::~CodeWriter()
{
	output_stream_.close();
}

void CodeWriter::WriteArithmetic(const std::string & command)
{
	if (command == "add")
	{
		WritePrepareBinaryOperands();
		output_stream_ << "D=D+M" << std::endl;
		WritePushD();
	}
	else if (command == "sub")
	{
		WritePrepareBinaryOperands();
		output_stream_ << "D=D-M" << std::endl;
		WritePushD();
	}
	else if (command == "neg")
	{
		WritePopToD();
		output_stream_ << "D=-D" << std::endl;
		WritePushD();
	}
	else if (command == "eq")
	{
		WriteBranch(CompareType::EQ);
	}
	else if (command == "gt")
	{
		WriteBranch(CompareType::GT);
	}
	else if (command == "lt")
	{
		WriteBranch(CompareType::LT);
	}
	else if (command == "and")
	{
		WritePrepareBinaryOperands();
		output_stream_ << "D=D&M" << std::endl;
		WritePushD();
	}
	else if (command == "or")
	{
		WritePrepareBinaryOperands();
		output_stream_ << "D=D|M" << std::endl;
		WritePushD();
	}
	else if (command == "not")
	{
		WritePopToD();
		output_stream_ << "D=!D" << std::endl;
		WritePushD();
	}
	else
	{
		throw std::runtime_error("存在しない演算が指定されました");
	}
}

void CodeWriter::WritePush(const std::string& segment, std::size_t index)
{
	//pushするデータをDレジスタに準備
	if (segment == "local")
	{
		WriteAInstruction(std::to_string(index));
		output_stream_ << "D=A" << std::endl;
		WriteLoadAFromMemoryAtSymbol(LOCAL_SYMBOL);
		output_stream_ << "A=D+A" << std::endl;
		WriteMemoryToData();
	}
	else if (segment == "argument")
	{
		WriteAInstruction(std::to_string(index));
		output_stream_ << "D=A" << std::endl;
		WriteLoadAFromMemoryAtSymbol(ARGUMENT_SYMBOL);
		output_stream_ << "A=D+A" << std::endl;
		WriteMemoryToData();
	}
	else if (segment == "this")
	{
		WriteAInstruction(std::to_string(index));
		output_stream_ << "D=A" << std::endl;
		WriteLoadAFromMemoryAtSymbol(THIS_SYMBOL);
		output_stream_ << "A=D+A" << std::endl;
		WriteMemoryToData();
	}
	else if (segment == "that")
	{
		WriteAInstruction(std::to_string(index));
		output_stream_ << "D=A" << std::endl;
		WriteLoadAFromMemoryAtSymbol(THAT_SYMBOL);
		output_stream_ << "A=D+A" << std::endl;
		WriteMemoryToData();
	}
	else if (segment == "pointer")
	{

	}
	else if (segment == "temp")
	{
		WriteAInstruction(std::to_string(index));
		output_stream_ << "D=A" << std::endl;
		WriteAInstruction("5");
		output_stream_ << "A=D+A" << std::endl;
		WriteMemoryToData();
	}
	else if (segment == "constant")
	{
		WriteAInstruction(std::to_string(index));
		output_stream_ << "D=A" << std::endl;
	}
	else if (segment == "static")
	{

	}
	WritePushD();
}

void CodeWriter::WritePop(const std::string& segment, std::size_t index)
{
	if (segment == "local")
	{
		//保存先アドレス計算・一時保存
		WriteAInstruction(std::to_string(index));
		output_stream_ << "D=A" << std::endl;
		WriteLoadAFromMemoryAtSymbol(LOCAL_SYMBOL);
		output_stream_ << "D=D+A" << std::endl;
		WriteAInstruction(TEMPORARY_MEMORY_1);
		WriteDataToMemory();

		//popしたデータを保存先に
		WritePopToD();
		WriteLoadAFromMemoryAtSymbol(TEMPORARY_MEMORY_1);
		WriteDataToMemory();
	}
	else if (segment == "argument")
	{
		//保存先アドレス計算・一時保存
		WriteAInstruction(std::to_string(index));
		output_stream_ << "D=A" << std::endl;
		WriteLoadAFromMemoryAtSymbol(ARGUMENT_SYMBOL);
		output_stream_ << "D=D+A" << std::endl;
		WriteAInstruction(TEMPORARY_MEMORY_1);
		WriteDataToMemory();

		//popしたデータを保存先に
		WritePopToD();
		WriteLoadAFromMemoryAtSymbol(TEMPORARY_MEMORY_1);
		WriteDataToMemory();
	}
	else if (segment == "this")
	{
		//保存先アドレス計算・一時保存
		WriteAInstruction(std::to_string(index));
		output_stream_ << "D=A" << std::endl;
		WriteLoadAFromMemoryAtSymbol(THIS_SYMBOL);
		output_stream_ << "D=D+A" << std::endl;
		WriteAInstruction(TEMPORARY_MEMORY_1);
		WriteDataToMemory();

		//popしたデータを保存先に
		WritePopToD();
		WriteLoadAFromMemoryAtSymbol(TEMPORARY_MEMORY_1);
		WriteDataToMemory();
	}
	else if (segment == "that")
	{
		//保存先アドレス計算・一時保存
		WriteAInstruction(std::to_string(index));
		output_stream_ << "D=A" << std::endl;
		WriteLoadAFromMemoryAtSymbol(THAT_SYMBOL);
		output_stream_ << "D=D+A" << std::endl;
		WriteAInstruction(TEMPORARY_MEMORY_1);
		WriteDataToMemory();

		//popしたデータを保存先に
		WritePopToD();
		WriteLoadAFromMemoryAtSymbol(TEMPORARY_MEMORY_1);
		WriteDataToMemory();
	}
	else if (segment == "pointer")
	{

	}
	else if (segment == "temp")
	{
		//保存先アドレス計算・一時保存
		WriteAInstruction(std::to_string(index));
		output_stream_ << "D=A" << std::endl;
		WriteAInstruction("5");
		output_stream_ << "D=D+A" << std::endl;
		WriteAInstruction(TEMPORARY_MEMORY_1);
		WriteDataToMemory();

		//popしたデータを保存先に
		WritePopToD();
		WriteLoadAFromMemoryAtSymbol(TEMPORARY_MEMORY_1);
		WriteDataToMemory();
	}
	else if (segment == "constant")
	{
		WriteAInstruction(std::to_string(index));
		output_stream_ << "D=A" << std::endl;
	}
	else if (segment == "static")
	{

	}
}

void CodeWriter::WriteEndLoop()
{	
	WriteLabel("END");
	WriteAInstruction("END");
	output_stream_ << "0;JMP" << std::endl;
}

void CodeWriter::close()
{
	output_stream_.close(); 
}

/// <summary>
	/// 二項演算の準備をするアセンブリを書き込む
	/// これを実行後の状態は 
	/// D = x, 
	/// A = TEMPORARY_MEMORY_1(R13), 
	/// M = y
	/// </summary>
void CodeWriter::WritePrepareBinaryOperands()
{
	WritePopToD();
	WriteAInstruction(TEMPORARY_MEMORY_1);
	WriteDataToMemory();

	WritePopToD();
	WriteAInstruction(TEMPORARY_MEMORY_1);
}

	/// <summary>
	/// eqやgtのような分岐処理の作成
	/// 種類に応じて使用するラベル用文字列やカウンタを変更する
	/// 呼ぶたびに次回用のカウンタの加算まで行っていくので少し注意
	/// </summary>
	/// <param name="type">eq,gt,ltなどの比較の種類</param>
void CodeWriter::WriteBranch(CompareType type)
{
	WritePrepareBinaryOperands();
	output_stream_ << "D=D-M" << std::endl;

	const std::string true_label = BRANCH_LABELS.at(type).true_label + std::to_string(branch_counters_.at(type));
	WriteAInstruction(true_label);
	switch (type)
	{
	case CompareType::EQ:
		output_stream_ << "D;JEQ" << std::endl;
		break;
	case CompareType::GT:
		output_stream_ << "D;JGT" << std::endl;
		break;
	case CompareType::LT:
		output_stream_ << "D;JLT" << std::endl;
		break;
	default:
		break;
	}

	//false用処理
	output_stream_ << "D=0" << std::endl;
	WritePushD();
	const std::string end_label = BRANCH_LABELS.at(type).end_label + std::to_string(branch_counters_.at(type));
	WriteAInstruction(end_label);
	output_stream_ << "0;JMP" << std::endl;

	//jmpしてきたtrue用処理
	WriteLabel(true_label);
	output_stream_ << "D=-1" << std::endl;
	WritePushD();

	WriteLabel(end_label);

	branch_counters_.at(type)++;
}



void CodeWriter::WritePushD()
{
	//@SP
	// A=M//現在のスタックの先頭+1(Push可能位置)を示すアドレスを取得
	WriteLoadAFromMemoryAtSymbol(SP_SYMBOL);
	//M=D//スタックの先頭に値反映
	WriteDataToMemory();

	//@SP
	WriteAInstruction(SP_SYMBOL);
	//M=M+1//スタックの先頭+1アドレス更新
	output_stream_ << "M=M+1" << std::endl;
}

void CodeWriter::WritePopToD()
{
	//@SP
	//M=M-1
	WriteAInstruction(SP_SYMBOL);
	output_stream_ << "M=M-1" << std::endl;

	//@SP
	// A=M
	WriteLoadAFromMemoryAtSymbol(SP_SYMBOL);
	//D=M
	WriteMemoryToData();
}

void CodeWriter::WriteAInstruction(const std::string & symbol)
{
	output_stream_ << "@"+symbol << std::endl;
}

void CodeWriter::WriteLoadAFromMemoryAtSymbol(const std::string& symbol)
{
	WriteAInstruction(symbol);
	output_stream_ << "A=M" << std::endl;
}

void CodeWriter::WriteDataToMemory()
{
	output_stream_ << "M=D" << std::endl;
}

void CodeWriter::WriteMemoryToData()
{
	output_stream_ << "D=M" << std::endl;
}

void CodeWriter::WriteLabel(const std::string& symbol)
{
	output_stream_ << "(" << symbol << ")" << std::endl;
}


