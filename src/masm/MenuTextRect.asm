INCLUDE CommonMacros.inc

.DATA
EXTERN g_MenuTextRect_Call:QWORD
EXTERN g_MenuTextRect_ReturnAddr:QWORD

.CODE
; From FlushMenuTextSegment_sub_1402F0EA0, right after FontPrintf_sub_1402EB1F0 returns (10 bytes):
; dmc3.exe+2F0F76 - 4C 8B 7C 24 58 - mov r15,[rsp+58h]
; dmc3.exe+2F0F7B - 4C 8B 74 24 50 - mov r14,[rsp+50h]
; r14d/r15d still hold the segment start x/y here. DrawMenuText_sub_1402F0B20 called this function,
; so the menu caller sits at [rsp+248h], and rsp is 16-byte aligned at this point.
MenuTextRectDetour PROC

    PushAllRegs
    sub rsp, 80h

    movdqu [rsp+20h], xmm0
    movdqu [rsp+30h], xmm1
    movdqu [rsp+40h], xmm2
    movdqu [rsp+50h], xmm3
    movdqu [rsp+60h], xmm4
    movdqu [rsp+70h], xmm5

    mov ecx, r14d
    mov edx, r15d
    mov r8, qword ptr [rsp+348h]
    call qword ptr [g_MenuTextRect_Call]

    movdqu xmm0, [rsp+20h]
    movdqu xmm1, [rsp+30h]
    movdqu xmm2, [rsp+40h]
    movdqu xmm3, [rsp+50h]
    movdqu xmm4, [rsp+60h]
    movdqu xmm5, [rsp+70h]

    add rsp, 80h
    PopAllRegs

    mov r15, [rsp+58h]
    mov r14, [rsp+50h]
    jmp qword ptr [g_MenuTextRect_ReturnAddr]

MenuTextRectDetour ENDP

END
