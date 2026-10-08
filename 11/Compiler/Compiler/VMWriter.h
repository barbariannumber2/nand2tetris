#pragma once
#include <filesystem>
#include <fstream>

enum class SegmentType;
enum class VMArithmeticCommand;
class VMWriter
{
public:
	VMWriter(const std::filesystem::path& output_file_path);
	~VMWriter();
	void WritePush(SegmentType segment, std::size_t index);
	void WritePop(SegmentType segment, std::size_t index);
	void WriteArithmetic(VMArithmeticCommand command);
	void WriteLabel(std::string_view label_name);
	void WriteGoto(std::string_view label_name);
	void WriteIf(std::string_view label_name);

	void WriteFunction(std::string_view function_name, std::size_t n_vars);
	void WriteCall(std::string_view function_name, std::size_t n_args);
	void WriteReturn();
	void close();
private:
	std::ofstream output_stream_;
};

