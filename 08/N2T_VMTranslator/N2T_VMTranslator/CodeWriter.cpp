#include "CodeWriter.h"
#include "CommandType.h"
namespace
{
	const std::string SP_SYMBOL = "SP";
	const std::string LOCAL_SYMBOL = "LCL";
	const std::string ARGUMENT_SYMBOL = "ARG";
	const std::string THIS_SYMBOL = "THIS";
	const std::string THAT_SYMBOL = "THAT";

	const std::string END_LOOP_SYMBOL = "PROG_END";

	//書き間違いでoutofrangeになる可能性を消したい　ループして一次記憶３つをフル活用したいときが出たら変更を考える
	const std::string TEMPORARY_MEMORY_1 = "R13";
	const std::string TEMPORARY_MEMORY_2 = "R14";
	const std::string TEMPORARY_MEMORY_3 = "R15";
}

CodeWriter::CodeWriter(const std::filesystem::path& output_file_path)
	:output_stream_(output_file_path)
{
}

CodeWriter::~CodeWriter()
{
	output_stream_.close();
}

// 仕様内算術論理コマンドの文字列を一か所にまとめて、Parserのコマンドタイプ判定処理と整合性を取りたいと感じている
// が、書籍の構造サンプルからあまり崩すのも良くないと思うので、気をつけつつ直書き
// セグメントの詳細まではparserが把握しなくてよいpush,popのように、算術論理コマンドも○○ add,○○  subとかになっていたなら楽だったのだが...
void CodeWriter::WriteArithmetic(std::string_view command)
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
void CodeWriter::WritePush(std::string_view segment, std::size_t index, std::string_view source_file_name)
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
		const std::string static_symbol = MakeStaticSymbol(source_file_name, index);
		WriteAInstruction(static_symbol);
		WriteMemoryToData();
	}
	else
	{
		throw std::runtime_error("pushコマンドに存在しないセグメントが指定されました");
	}
	WritePushD();
}

void CodeWriter::WritePop(std::string_view segment, std::size_t index, std::string_view source_file_name)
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
		const std::string static_symbol = MakeStaticSymbol(source_file_name, index);
		WriteAInstruction(static_symbol);
		WriteDataToMemory();
	}
	else
	{
		throw std::runtime_error("popコマンドに存在しないセグメントが指定されました");
	}
}

void CodeWriter::WriteLabel(std::string_view label_name)
{
	WriteLabelDefinition(MakeScopedLabel(label_name));
}

void CodeWriter::WriteGoto(std::string_view label_name)
{
	WriteJumpLabel(MakeScopedLabel(label_name));
}

void CodeWriter::WriteIf(std::string_view label_name)
{
	WritePopToD();
	WriteAInstruction(MakeScopedLabel(label_name));
	output_stream_ << "D;JNE" << std::endl;
}

void CodeWriter::WriteFunction(std::string_view function_name, std::size_t n_vars)
{
	current_function_name_ = function_name;//以降のlabel/goto/if-gotoのラベルはこの関数名で修飾する
	WriteLabelDefinition(function_name);

	for (std::size_t i = 0; i < n_vars; i++)
	{
		WriteLoadConstantToD(0);
		WritePushD();
	}
}

void CodeWriter::WriteCall(std::string_view function_name, std::size_t n_args)
{
	//labelは、定義された位置から見て次の命令がある行を示す定数へと置き換えられる
	//ので、戻ってくる場所としてその行を記録
	const std::string return_label = std::string(function_name) + "$ret." + std::to_string(return_label_counter_);
	WriteAInstruction(return_label);
	output_stream_ << "D=A" << std::endl;
	WritePushD();

	WriteAInstruction(LOCAL_SYMBOL);
	WriteMemoryToData();
	WritePushD();

	WriteAInstruction(ARGUMENT_SYMBOL);
	WriteMemoryToData();
	WritePushD();

	WriteAInstruction(THIS_SYMBOL);
	WriteMemoryToData();
	WritePushD();

	WriteAInstruction(THAT_SYMBOL);
	WriteMemoryToData();
	WritePushD();

	WriteAInstruction(SP_SYMBOL);
	WriteMemoryToData();
	WriteAInstruction("5");
	output_stream_ << "D=D-A" << std::endl;
	WriteAInstruction(std::to_string(n_args));
	output_stream_ << "D=D-A" << std::endl;
	WriteAInstruction(ARGUMENT_SYMBOL);
	WriteDataToMemory();

	WriteAInstruction(SP_SYMBOL);
	WriteMemoryToData();
	WriteAInstruction(LOCAL_SYMBOL);
	WriteDataToMemory();

	WriteAInstruction(function_name);
	output_stream_ << "0;JMP" << std::endl;

	WriteLabelDefinition(return_label);

	return_label_counter_++;
}

void CodeWriter::WriteReturn()
{
	//以下、210ページの疑似アセンブリの内容をそのまま書いてるだけ

	WriteAInstruction(LOCAL_SYMBOL);
	WriteMemoryToData();
	WriteAInstruction(TEMPORARY_MEMORY_1);
	WriteDataToMemory();
	
	//まだ一時変数の値はDに残っているので、WriteLoadConstantToDを使わずAにだけ読み込んで計算を行う
	WriteAInstruction("5");
	output_stream_ << "A=D-A" << std::endl;
	WriteMemoryToData();
	WriteAInstruction(TEMPORARY_MEMORY_2);
	WriteDataToMemory();

	WritePopToD();
	WriteLoadAFromMemoryAtSymbol(ARGUMENT_SYMBOL);
	WriteDataToMemory();

	WriteAInstruction(ARGUMENT_SYMBOL);
	output_stream_ << "D=M+1" << std::endl;
	WriteAInstruction(SP_SYMBOL);
	WriteDataToMemory();

	//以下の処理たちを関数化するならM-1の形じゃなくWriteLoadConstantToD(1);とM-Dの形でも良い
	//誤差だけど一応こっちの方が命令数は少ない
	WriteAInstruction(TEMPORARY_MEMORY_1);
	output_stream_ << "A=M-1" << std::endl;
	WriteMemoryToData();
	WriteAInstruction(THAT_SYMBOL);
	WriteDataToMemory();

	WriteLoadConstantToD(2);
	WriteAInstruction(TEMPORARY_MEMORY_1);
	output_stream_ << "A=M-D" << std::endl;
	WriteMemoryToData();
	WriteAInstruction(THIS_SYMBOL);
	WriteDataToMemory();

	WriteLoadConstantToD(3);
	WriteAInstruction(TEMPORARY_MEMORY_1);
	output_stream_ << "A=M-D" << std::endl;
	WriteMemoryToData();
	WriteAInstruction(ARGUMENT_SYMBOL);
	WriteDataToMemory();

	WriteLoadConstantToD(4);
	WriteAInstruction(TEMPORARY_MEMORY_1);
	output_stream_ << "A=M-D" << std::endl;
	WriteMemoryToData();
	WriteAInstruction(LOCAL_SYMBOL);
	WriteDataToMemory();

	WriteLoadAFromMemoryAtSymbol(TEMPORARY_MEMORY_2);
	output_stream_ << "0;JMP" << std::endl;
}

void CodeWriter::WriteEndLoop()
{	
	WriteLabelDefinition(END_LOOP_SYMBOL);
	WriteJumpLabel(END_LOOP_SYMBOL);
}

void CodeWriter::close()
{
	output_stream_.close(); 
}

void CodeWriter::WriteBootstrap()
{
	WriteLoadConstantToD(256);
	WriteAInstruction(SP_SYMBOL);
	WriteDataToMemory();
	WriteCall("Sys.init", 0);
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
	/// 算術論理コマンドのeqやgtのような比較分岐処理の作成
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
	WriteLabelDefinition(true_label);
	output_stream_ << "D=-1" << std::endl;
	WritePushD();

	WriteLabelDefinition(end_label);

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

void CodeWriter::WriteLoadAFromMemoryAtSymbol(std::string_view symbol)
{
	WriteAInstruction(symbol);
	output_stream_ << "A=M" << std::endl;
}

void CodeWriter::WriteLoadConstantToD(std::size_t index)
{
	WriteAInstruction(std::to_string(index));
	output_stream_ << "D=A" << std::endl;
}

void CodeWriter::WriteAInstruction(std::string_view symbol)
{
	output_stream_ << "@" << symbol << std::endl;
}

void CodeWriter::WriteDataToMemory()
{
	output_stream_ << "M=D" << std::endl;
}

void CodeWriter::WriteMemoryToData()
{
	output_stream_ << "D=M" << std::endl;
}

void CodeWriter::WriteJumpLabel(std::string_view label_name)
{
	WriteAInstruction(label_name);
	output_stream_ << "0;JMP" << std::endl;
}

/// <summary>
/// 受け取った文字列を修飾せずにそのまま(label_name)の形式でラベルとして書き込む
/// 関数名や戻りアドレス、比較処理用など、この変換器が内部で生成するラベル用
/// </summary>
void CodeWriter::WriteLabelDefinition(std::string_view label_name)
{
	output_stream_ << "(" << label_name << ")" << std::endl;
}

std::string CodeWriter::MakeScopedLabel(std::string_view label_name) const
{
	//VMのラベルは関数内でのみ有効だが、アセンブリのラベルはプログラム全体で共通なので、
	//書籍の仕様通り「関数名$ラベル名」に変換して関数間で衝突しないようにする
	//functionコマンドより前(どの関数にも属さない位置)のラベルはそのまま使う
	if (current_function_name_.empty())
	{
		return std::string(label_name);
	}
	return current_function_name_ + "$" + std::string(label_name);
}

/// <summary>
/// staticセグメントの変数に対応するアセンブリシンボルを、書籍の仕様通り「ファイル名.番号」の形式で生成する
/// 区切りの'.'がないと、ファイルFooの12番とファイルFoo1の2番が同じ「Foo12」になって衝突する
/// </summary>
std::string CodeWriter::MakeStaticSymbol(std::string_view source_file_name, std::size_t index)
{
	return std::string(source_file_name) + "." + std::to_string(index);
}
