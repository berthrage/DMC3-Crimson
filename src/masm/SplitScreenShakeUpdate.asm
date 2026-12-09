.DATA
EXTERN g_SplitScreenShakeUpdate_ReturnAddr:QWORD
EXTERN g_SplitScreenShakeUpdate_Call:QWORD

.CODE
SplitScreenShakeUpdateDetour PROC
    call qword ptr [g_SplitScreenShakeUpdate_Call]
    jmp qword ptr [g_SplitScreenShakeUpdate_ReturnAddr]
SplitScreenShakeUpdateDetour ENDP
END
