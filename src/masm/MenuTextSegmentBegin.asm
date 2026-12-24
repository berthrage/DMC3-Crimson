INCLUDE CommonMacros.inc

.DATA
EXTERN g_MenuTextSegmentBegin_Call:QWORD
EXTERN g_MenuTextSegmentBegin_ReturnAddr:QWORD

.CODE
; From FlushMenuTextSegment_sub_1402F0EA0 function entry (9 bytes):
; dmc3.exe+2F0EA0 - 40 56 - push rsi
; dmc3.exe+2F0EA2 - 57 - push rdi
; dmc3.exe+2F0EA3 - 41 54 - push r12
; dmc3.exe+2F0EA5 - 48 83 EC 20 - sub rsp,20h
; rdx is the segment text, r8 the end pointer. rsp is 8 mod 16 at function entry,
; PushAllRegs (16 pushes) keeps it there, so sub 88h aligns the call and still fits xmm0-5.
MenuTextSegmentBeginDetour PROC

    PushAllRegs
    sub rsp, 88h

    movdqu [rsp+20h], xmm0
    movdqu [rsp+30h], xmm1
    movdqu [rsp+40h], xmm2
    movdqu [rsp+50h], xmm3
    movdqu [rsp+60h], xmm4
    movdqu [rsp+70h], xmm5

    mov rcx, rdx
    mov rdx, r8
    call qword ptr [g_MenuTextSegmentBegin_Call]

    movdqu xmm0, [rsp+20h]
    movdqu xmm1, [rsp+30h]
    movdqu xmm2, [rsp+40h]
    movdqu xmm3, [rsp+50h]
    movdqu xmm4, [rsp+60h]
    movdqu xmm5, [rsp+70h]

    add rsp, 88h
    PopAllRegs

    push rsi
    push rdi
    push r12
    sub rsp, 20h
    jmp qword ptr [g_MenuTextSegmentBegin_ReturnAddr]

MenuTextSegmentBeginDetour ENDP

END
