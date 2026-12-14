.DATA
EXTERN g_BossHUD2Capture_ReturnAddr:QWORD
EXTERN g_BossHUD2Capture_Call:QWORD

.CODE
BossHUD2CaptureDetour PROC
    call qword ptr [g_BossHUD2Capture_Call]
    jmp qword ptr [g_BossHUD2Capture_ReturnAddr]
BossHUD2CaptureDetour ENDP
END
