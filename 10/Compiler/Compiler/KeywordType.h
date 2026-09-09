#pragma once

enum class KeywordType
{
	CLASS,
	METHOD,
	FUNCTION,
	CONSTRUCTOR,
	INT,
	BOOLEAN,
	CHAR,
	VOID,
	VAR,
	STATIC,
	FIELD,
	LET,
	DO,
	IF,
	ELSE,
	WHILE,
	RETURN,
	TRUE,
	FALSE,
	NUL,//書籍の「NULL」そのままだとC++の標準のNULLマクロと衝突するのでNULに変更
	THIS
};