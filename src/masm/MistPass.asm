INCLUDE CommonMacros.inc
.DATA
extern g_MistPass_ReturnAddr:QWORD
extern g_MistPass_SkipAddr:QWORD
extern g_MistPass_MaskAddr:QWORD
extern g_MistPass_Disable:BYTE

.CODE
MistPassDetour PROC
    cmp byte ptr [g_MistPass_Disable], 0
    jne skip
    push rax
    mov rax, qword ptr [g_MistPass_MaskAddr]
    test byte ptr [rax], 20h
    pop rax
    jz skip
    jmp qword ptr [g_MistPass_ReturnAddr]   ; +3FCBB
skip:
    jmp qword ptr [g_MistPass_SkipAddr]     ; +4013F
MistPassDetour ENDP

END
