#pragma once

enum class CommandType
{
	C_ARITHMETIC,
	C_PUSH,
	C_POP,
	//一旦以下は未使用
	C_LABEL,
	C_GOTO,
	C_IF,
	C_FUNCTION,
	C_RETURN,
	C_CALL
};