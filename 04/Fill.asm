// This file is part of www.nand2tetris.org
// and the book "The Elements of Computing Systems"
// by Nisan and Schocken, MIT Press.
// File name: projects/4/Fill.asm

// Runs an infinite loop that listens to the keyboard input. 
// When a key is pressed (any key), the program blackens the screen,
// i.e. writes "black" in every pixel. When no key is pressed, 
// the screen should be cleared.

//// Replace this comment with your code.





//ylength=256
//行数forループの最大数
@256
D=A
@ylength
M=D

//xlength=32
//列数forループの最大数
//512pxを16bitレジスタ32個分で管理している
@32
D=A
@xlength
M=D

//　入力を受け付け続ける必要があるので無限ループ用ラベルを定義
//　while(true)みたいなもの
//　定数は再設定しても無駄なので無限ループ外
(RUNLOOP)

//　色の決定 入力があるなら黒、ないなら白
//　if(M[KBD]==0)goto WHITE　else goto BLACK
@KBD
D=M
@WHITE
D;JEQ 
@BLACK
0;JMP

// color=0
(WHITE)
@color
M=0
//　白を入れた後で黒代入の処理を通らないようにJMP
@ENDIF 
0;JMP

// color=-1
(BLACK)
@color
M=-1
(ENDIF)

// 左端と右下から同時に埋めてループ数減らすとかは考えず
// シンプルに左上から順番に埋めていく
// draw_addr=SCREEN 
// for(y=0;y<256;y++)
//  for(x=0;x<32;x++)
//   M[draw_addr]=color
//   draw_addr++
//  endfor
// endfor

// draw_addr=SCREEN 
@SCREEN
D=A
@draw_addr
M=D

// for(y=0;~;~)
@y
M=0
(DRAWYLOOP)

// for(x=0;~;~)
@x
M=0
(DRAWXLOOP)

// M[draw_addr]=color
@color
D=M
@draw_addr
A=M
M=D

// draw_addr=draw_addr++
@draw_addr
M=M+1

// for(~;x<32;x++)
@x
M=M+1
D=M
@xlength
D=M-D
@DRAWXLOOP
D;JGT

// for(~;y<256;y++)
@y
M=M+1
D=M
@ylength
D=M-D
@DRAWYLOOP
D;JGT

// 無限ループ開始位置へ
@RUNLOOP
0;JMP