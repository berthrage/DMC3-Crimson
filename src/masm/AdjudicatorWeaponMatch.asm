.DATA
EXTERN g_AdjudicatorWeaponMatch_ReturnAddr:QWORD
EXTERN g_AdjudicatorWeaponMatch_Call:QWORD

.CODE
AdjudicatorWeaponMatchDetour PROC
    mov rdx, rdi
    mov r8, rbx
    call qword ptr [g_AdjudicatorWeaponMatch_Call]
    jmp qword ptr [g_AdjudicatorWeaponMatch_ReturnAddr]
AdjudicatorWeaponMatchDetour ENDP
END
