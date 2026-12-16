.DATA
extern g_FixMovieExtension_ReturnAddr:QWORD
extern g_FixMovieExtension_ExtTail:QWORD

.CODE
FixMovieExtensionDetour PROC
    mov [rax], ecx
    mov rcx, [g_FixMovieExtension_ExtTail]
    movzx ecx, word ptr [rcx]
    mov word ptr [rax+4], cx
    jmp qword ptr [g_FixMovieExtension_ReturnAddr]

FixMovieExtensionDetour ENDP

END
