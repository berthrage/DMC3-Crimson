INCLUDE CommonMacros.inc

.DATA
EXTERN g_MouseButtons_Call:QWORD
EXTERN g_MouseButtons_ReturnAddr:QWORD

.CODE
; From XinputSomeUpdate_sub_140041BC0, the common exit after the keyboard merge (8 bytes):
; dmc3.exe+41FEE - 4C 8B AC 24 58 01 00 00 - mov r13,[rsp+158]
; rbx is still the 0x2C record, al = the merge ran and it's also the function's return value.
MouseButtonsDetour PROC

    mov r13, qword ptr [rsp+158h]
    test al, al
    jz MouseButtonsReturn

    PushAllRegs
    mov r12, rsp
    sub rsp, 100h
    and rsp, -16

    movdqu [rsp+20h], xmm0
    movdqu [rsp+30h], xmm1
    movdqu [rsp+40h], xmm2
    movdqu [rsp+50h], xmm3
    movdqu [rsp+60h], xmm4
    movdqu [rsp+70h], xmm5

    mov rcx, rbx
    call qword ptr [g_MouseButtons_Call]

    movdqu xmm0, [rsp+20h]
    movdqu xmm1, [rsp+30h]
    movdqu xmm2, [rsp+40h]
    movdqu xmm3, [rsp+50h]
    movdqu xmm4, [rsp+60h]
    movdqu xmm5, [rsp+70h]

    mov rsp, r12
    PopAllRegs

MouseButtonsReturn:
    jmp qword ptr [g_MouseButtons_ReturnAddr]

MouseButtonsDetour ENDP

END