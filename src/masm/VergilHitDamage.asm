.DATA
EXTERN g_VergilHitDamage_ReturnAddr:QWORD
EXTERN g_VergilHitDamage_Call:QWORD

.CODE
VergilHitDamageDetour PROC
    call qword ptr [g_VergilHitDamage_Call]
    lea rcx, [rbx+0D0h]
    jmp qword ptr [g_VergilHitDamage_ReturnAddr]
VergilHitDamageDetour ENDP
END
