#include "CodeWriter.h"
#include "CommandType.h"
namespace
{
	const std::string SP_SYMBOL = "SP";
	const std::string LOCAL_SYMBOL = "LCL";
	const std::string ARGUMENT_SYMBOL = "ARG";
	const std::string THIS_SYMBOL = "THIS";
	const std::string THAT_SYMBOL = "THAT";

	const std::string END_LOOP_SYMBOL = "END";

	//書き間違いでoutofrangeになる可能性を消したい　ループして一次記憶３つをフル活用したいときが出たら変更を考える
	const std::string TEMPORARY_MEMORY_1 = "R13";
	const std::string TEMPORARY_MEMORY_2 = "R14";
	const std::string TEMPORARY_MEMORY_3 = "R15";
}

CodeWriter::CodeWriter(const std::filesystem::path& output_file_path)
	:output_stream_(output_file_path)
	, static_symbol_base_(output_file_path.stem().string())
{}

CodeWriter::~CodeWriter()
{
	output_stream_.close();
}

// 仕様内算術論理コマンドの文字列を一か所にまとめて、Parserのコマンドタイプ判定処理と整合性を取りたいと感じている
// が、書籍の構造サンプルからあまり崩すのも良くないと思うので、気をつけつつ直書き
// セグメントの詳細まではparserが把握しなくてよいpush,popのように、算術論理コマンドも○○ add,○○  subとかになっていたなら楽だったのだが...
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

//コマンドの各種セグメント指定用文字列は定数化するべき
//サボってる 定数用意したらpopと一緒に修正
//文字列そのまま比較してるからswitchじゃなく長いif/else ifになってるのが個人的にはちょっと気に食わない
void CodeWriter::WritePush(const std::string& segment, std::size_t index)
{
	//pushするデータをDレジスタに準備

	//local / argument / this / thatは参照するベースアドレスの格納先が違うだけでやっていることは同じなので共通化した方が良いと思うが、良い関数名が思い浮かばない
	//WritePushFromPointer(base_symbol, index)とかは一応の案
	if (segment == "local")
	{
		WriteLoadConstantToD(index);
		WriteLoadAFromMemoryAtSymbol(LOCAL_SYMBOL);
		output_stream_ << "A=D+A" << std::endl;
		WriteMemoryToData();
	}
	else if (segment == "argument")
	{
		WriteLoadConstantToD(index);
		WriteLoadAFromMemoryAtSymbol(ARGUMENT_SYMBOL);
		output_stream_ << "A=D+A" << std::endl;
		WriteMemoryToData();
	}
	else if (segment == "this")
	{
		WriteLoadConstantToD(index);
		WriteLoadAFromMemoryAtSymbol(THIS_SYMBOL);
		output_stream_ << "A=D+A" << std::endl;
		WriteMemoryToData();
	}
	else if (segment == "that")
	{
		WriteLoadConstantToD(index);
		WriteLoadAFromMemoryAtSymbol(THAT_SYMBOL);
		output_stream_ << "A=D+A" << std::endl;
		WriteMemoryToData();
	}
	else if (segment == "pointer")
	{
		if (index == 0)
		{
			WriteAInstruction(THIS_SYMBOL);
			WriteMemoryToData();
		}
		else if (index == 1)
		{
			WriteAInstruction(THAT_SYMBOL);
			WriteMemoryToData();
		}
		else
		{
			throw std::runtime_error("pointerセグメントのindexに不正な値が使用されました");
		}
	}
	else if (segment == "temp")
	{
		WriteLoadConstantToD(index);
		WriteAInstruction("5");//固定でRAM[5]がセグメント開始位置という仕様
		output_stream_ << "A=D+A" << std::endl;
		WriteMemoryToData();
	}
	else if (segment == "constant")
	{
		WriteLoadConstantToD(index);
	}
	else if (segment == "static")
	{
		const std::string static_symbol = MakeStaticSymbol(index);
		WriteAInstruction(static_symbol);
		WriteMemoryToData();
	}
	else
	{
		throw std::runtime_error("pushコマンドに存在しないセグメントが指定されました");
	}
	WritePushD();
}

void CodeWriter::WritePop(const std::string& segment, std::size_t index)
{
	//Push同様、local / argument / this / thatは参照するベースアドレスの格納先が違うだけでやっていることは同じなので共通化した方が良いと思うが、良い関数名が思い浮かばない
	//WritePopToBasePointer(base_symbol, index)とかは一応の案
	if (segment == "local")
	{
		//保存先アドレス計算・一時保存
		WriteLoadConstantToD(index);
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
		WriteLoadConstantToD(index);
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
		WriteLoadConstantToD(index);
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
		WriteLoadConstantToD(index);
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
		if (index == 0)
		{
			WritePopToD();
			WriteAInstruction(THIS_SYMBOL);
			WriteDataToMemory();
		}
		else if (index == 1)
		{
			WritePopToD();
			WriteAInstruction(THAT_SYMBOL);
			WriteDataToMemory();
		}
		else
		{
			throw std::runtime_error("pointerセグメントのindexに不正な値が使用されました");
		}
	}
	else if (segment == "temp")
	{
		//保存先アドレス計算・一時保存
		WriteLoadConstantToD(index);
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
		//仕様上constantのpopは無い
		throw std::runtime_error("popコマンドに、非対応のセグメントであるconstantが指定されました");
	}
	else if (segment == "static")
	{
		WritePopToD();
		const std::string static_symbol = MakeStaticSymbol(index);
		WriteAInstruction(static_symbol);
		WriteDataToMemory();
	}
	else
	{
		throw std::runtime_error("popコマンドに存在しないセグメントが指定されました");
	}
}

void CodeWriter::WriteEndLoop()
{	
	WriteLabel(END_LOOP_SYMBOL);
	WriteAInstruction(END_LOOP_SYMBOL);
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

void CodeWriter::WriteLoadAFromMemoryAtSymbol(const std::string& symbol)
{
	WriteAInstruction(symbol);
	output_stream_ << "A=M" << std::endl;
}

void CodeWriter::WriteLoadConstantToD(std::size_t index)
{
	WriteAInstruction(std::to_string(index));
	output_stream_ << "D=A" << std::endl;
}

void CodeWriter::WriteAInstruction(const std::string & symbol)
{
	output_stream_ << "@"+symbol << std::endl;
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

/// <summary>
/// staticセグメントの変数に対応するアセンブリシンボルを、書籍の仕様通り「ファイル名.番号」の形式で生成する
/// 区切りの'.'がないと、ファイルFooの12番とファイルFoo1の2番が同じ「Foo12」になって衝突する
/// </summary>
std::string CodeWriter::MakeStaticSymbol(std::size_t index) const
{
	return static_symbol_base_ + "." + std::to_string(index);
}
