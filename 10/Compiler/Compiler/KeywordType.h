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
	NULL_KEYWORD,//書籍の「NULL」そのままだとC++の標準のNULLマクロと衝突するのでNULL_KEYWORDに変更
	THIS
};