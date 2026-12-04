.DATA
extern g_FixShadowDepthCopyQuad_ReturnAddr:QWORD
extern g_FixShadowDepthCopyQuadAddr:QWORD

.CODE
FixShadowDepthCopyQuadDetour PROC
    mov rax, qword ptr [g_FixShadowDepthCopyQuadAddr]
    jmp qword ptr [g_FixShadowDepthCopyQuad_ReturnAddr]
FixShadowDepthCopyQuadDetour ENDP

END
