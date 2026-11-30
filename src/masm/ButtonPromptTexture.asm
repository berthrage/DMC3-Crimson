INCLUDE CommonMacros.inc
.DATA
extern g_ButtonPromptTexture_ReturnAddr:QWORD
extern g_ButtonPromptTexture_Fixup:QWORD
extern g_ButtonPromptTexture_Callback:QWORD

.CODE
ButtonPromptTextureDetour PROC
    call qword ptr [g_ButtonPromptTexture_Fixup]
    PushAllXmm
    PushAllRegs
    mov rcx, rax
    sub rsp, 20h
    call qword ptr [g_ButtonPromptTexture_Callback]
    add rsp, 20h
    PopAllRegs
    PopAllXmm
    jmp qword ptr [g_ButtonPromptTexture_ReturnAddr]
ButtonPromptTextureDetour ENDP
END
