INCLUDE CommonMacros.inc

.DATA
EXTERN g_SyncShotgunChargeFlash_ReturnAddr:QWORD
EXTERN g_SyncShotgunChargeFlash_SkipAddr:QWORD
EXTERN g_SyncShotgunChargeFlashCall:QWORD

.CODE
; dmc3.exe+9050F - 0F 83 2E 24 00 00 - jnb dmc3.exe+92943
; dmc3.exe+90515 - BB 01 00 00 00 - mov ebx,1
SyncShotgunChargeFlashDetour PROC
    jnb NoRestart

    mov ebx, 1
    jmp qword ptr [g_SyncShotgunChargeFlash_ReturnAddr]

NoRestart:
    pushfq
    cmp dword ptr [rdi+0D0h], 19h
    je CallHelper
    cmp dword ptr [rdi+0D0h], 6Bh
    je CallHelper
    popfq
    jmp qword ptr [g_SyncShotgunChargeFlash_SkipAddr]

CallHelper:
    popfq
    PushAllRegs
    PushAllXmm
    sub rsp, 20h
    mov rcx, rdi ; pub in rdi
    call qword ptr [g_SyncShotgunChargeFlashCall]
    add rsp, 20h
    PopAllXmm
    PopAllRegs
    jmp qword ptr [g_SyncShotgunChargeFlash_SkipAddr]
SyncShotgunChargeFlashDetour ENDP

END
