// This file is part of www.nand2tetris.org
// and the book "The Elements of Computing Systems"
// by Nisan and Schocken, MIT Press.
// File name: projects/4/Mult.asm

// Multiplies R0 and R1 and stores the result in R2.
// (R0, R1, R2 refer to RAM[0], RAM[1], and RAM[2], respectively.)
// The algorithm is based on repetitive addition.

//// Replace this comment with your code.

//*の命令はないので+を繰り返して行う
// R2=0
// i=0
//LOOP:
// if(i == R1) goto END
// R2 = R2 + R0 
// i = i + 1
// goto LOOP
//END:

// R2=0
@R2
M=0
// i=0
@i
M=0
//LOOP:
// if(i == R1) goto END
(LOOP)
@i
D=M
@R1
D=D-M
D;JEQ
// R2 = R2 + R0
// M+Dの順だとエラーなのでD+M(R0 + R2)にしておく 
@R0
D=M
@R2
M=D+M
// i = i + 1
@i
M=M+1
// goto LOOP
@LOOP
0;JMP
//END:
(END)
@END
0;JMP