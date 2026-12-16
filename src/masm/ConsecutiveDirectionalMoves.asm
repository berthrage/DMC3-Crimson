INCLUDE CommonMacros.inc
.DATA
extern g_ConsecutiveDirectionalMoves_ReturnAddr:QWORD
extern g_ConsecutiveDirectionalMoves_SkipAddr:QWORD
extern g_ConsecutiveDirectionalMoves_Full:BYTE
extern g_ConsecutiveDirectionalMoves_Bypassed:BYTE

.CODE
ConsecutiveDirectionalMovesDetour PROC
    movzx eax, byte ptr [rdi+4]          ; rdi = record+4, rsi = current action's record
    cmp [rsi+8], al
    jne pass
    cmp byte ptr [g_ConsecutiveDirectionalMoves_Full], 0
    je skip
    cmp byte ptr [rdi-4], 2              ; kind 2, melee
    jne skip
    cmp byte ptr [rdi+0Ch], 1            ; inputSource command
    jne skip
    cmp byte ptr [rdi+0Dh], 2            ; lock-on forward/back, Gun Stinger
    ja skip
    mov byte ptr [g_ConsecutiveDirectionalMoves_Bypassed], 1
pass:
    jmp qword ptr [g_ConsecutiveDirectionalMoves_ReturnAddr]
skip:
    jmp qword ptr [g_ConsecutiveDirectionalMoves_SkipAddr]
ConsecutiveDirectionalMovesDetour ENDP

END
