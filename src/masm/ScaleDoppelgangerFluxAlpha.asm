INCLUDE CommonMacros.inc

.DATA
EXTERN g_ScaleDoppelgangerFluxAlpha_ReturnAddr:QWORD
EXTERN g_ScaleDoppelgangerFluxAlpha_Call:QWORD

.CODE
ScaleDoppelgangerFluxAlphaDetour PROC
    cmp dword ptr [rbx+0DCh], 2
    jne ReplayOriginal

    PushAllRegsAndXmm
    sub rsp, 20h
    mov rcx, qword ptr [rbx+78h]
    mov edx, esi
    movzx r8d, word ptr [rbx+6Ch]
    call qword ptr [g_ScaleDoppelgangerFluxAlpha_Call]
    add rsp, 20h
    mov dword ptr [rsp+48h], eax ; saved RSI
    PopAllRegsAndXmm

ReplayOriginal:
    mov r8, qword ptr [rdi]
    mov rcx, rdi
    jmp qword ptr [g_ScaleDoppelgangerFluxAlpha_ReturnAddr]
ScaleDoppelgangerFluxAlphaDetour ENDP

END
