#include "VMWriter.h"
#include "SegmentType.h"
#include "VMCommand.h"
#include <unordered_map>

namespace
{
	const std::unordered_map<SegmentType, std::string_view> SEGMENT_TYPE_TO_STRING = {
		{ SegmentType::CONSTANT, "constant" },
		{ SegmentType::ARGUMENT, "argument" },
		{ SegmentType::LOCAL, "local" },
		{ SegmentType::STATIC, "static" },
		{ SegmentType::THIS, "this" },
		{ SegmentType::THAT, "that" },
		{ SegmentType::POINTER, "pointer" },
		{ SegmentType::TEMP, "temp" }
	};

	const std::unordered_map<VMArithmeticCommand, std::string_view> ARITHMETIC_COMMAND_TO_STRING = {
		{ VMArithmeticCommand::ADD, "add" },
		{ VMArithmeticCommand::SUB, "sub" },
		{ VMArithmeticCommand::NEG, "neg" },
		{ VMArithmeticCommand::EQ, "eq" },
		{ VMArithmeticCommand::GT, "gt" },
		{ VMArithmeticCommand::LT, "lt" },
		{ VMArithmeticCommand::AND, "and" },
		{ VMArithmeticCommand::OR, "or" },
		{ VMArithmeticCommand::NOT, "not" }
	};
}

VMWriter::VMWriter(const std::filesystem::path& output_file_path)
	:output_stream_(output_file_path)
{}

VMWriter::~VMWriter()
{
	close();
}

void VMWriter::WritePush(SegmentType segment, std::size_t index)
{
	output_stream_ << "push " << SEGMENT_TYPE_TO_STRING.at(segment) << " " << index << std::endl;
}

void VMWriter::WritePop(SegmentType segment, std::size_t index)
{
	output_stream_ << "pop " << SEGMENT_TYPE_TO_STRING.at(segment) << " " << index << std::endl;
}

void VMWriter::WriteArithmetic(VMArithmeticCommand command)
{
	output_stream_ << ARITHMETIC_COMMAND_TO_STRING.at(command) << std::endl;
}

void VMWriter::WriteLabel(std::string_view label_name)
{
	output_stream_ << "label " << label_name << std::endl;
}

void VMWriter::WriteGoto(std::string_view label_name)
{
	output_stream_ << "goto " << label_name << std::endl;
}

void VMWriter::WriteIf(std::string_view label_name)
{
	output_stream_ << "if-goto " << label_name << std::endl;
}

void VMWriter::WriteFunction(std::string_view function_name, std::size_t n_vars)
{
	output_stream_ << "function " << function_name << " " << n_vars << std::endl;
}

void VMWriter::WriteCall(std::string_view function_name, std::size_t n_args)
{
	output_stream_ << "call " << function_name << " " << n_args << std::endl;
}

void VMWriter::WriteReturn()
{
	output_stream_ << "return" << std::endl;
}

void VMWriter::close()
{
	output_stream_.close();
}
