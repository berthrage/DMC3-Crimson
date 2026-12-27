INCLUDE CommonMacros.inc
.DATA
EXTERN g_DarkslayerJdcVergilCharSettings:QWORD
EXTERN g_DarkslayerJdcSpawnSettings:QWORD
EXTERN g_DarkslayerJdcRadius_ReturnAddr:QWORD
EXTERN g_DarkslayerJdcStartupDelay_ReturnAddr:QWORD
EXTERN g_DarkslayerJdcActiveDelay_ReturnAddr:QWORD
EXTERN g_DimensionSlashInvulnCall:QWORD
EXTERN g_DimensionSlashInvuln_ReturnAddr:QWORD
EXTERN g_DimensionSlashCancel_RouteCall:QWORD
EXTERN g_DimensionSlashCancel_ReturnAddr:QWORD
EXTERN g_DimensionSlashCancel_NeutralAddr:QWORD
EXTERN g_DimensionSlashCancel_SkipAddr:QWORD
EXTERN g_DimensionSlashCancel_TryMoveAddr:QWORD
EXTERN g_DimensionSlashLedge_ReturnAddr:QWORD
EXTERN g_DimensionSlashLedge_TakenAddr:QWORD
EXTERN g_DimensionSlashImpactCall:QWORD
EXTERN g_DimensionSlashImpact_ReturnAddr:QWORD

.CODE

DarkslayerJdcSettingsDetour MACRO detourName, returnAddr
    LOCAL OriginalCode
detourName PROC
    pushfq
    cmp dword ptr [rax+78h], 0
    jne OriginalCode
    mov rcx, qword ptr [g_DarkslayerJdcVergilCharSettings]
    test rcx, rcx
    jz OriginalCode
    popfq
    jmp qword ptr [returnAddr]
OriginalCode:
    mov rcx, qword ptr [rax+3DF8h]
    popfq
    jmp qword ptr [returnAddr]
detourName ENDP
ENDM

DarkslayerJdcSpawnSettingsDetour MACRO detourName, returnAddr
    LOCAL OriginalCode, UseSettings
detourName PROC
    pushfq
    cmp dword ptr [rax+78h], 0
    jne OriginalCode
    mov rcx, qword ptr [g_DarkslayerJdcSpawnSettings]
    test rcx, rcx
    jnz UseSettings
    mov rcx, qword ptr [g_DarkslayerJdcVergilCharSettings]
    test rcx, rcx
    jz OriginalCode
UseSettings:
    popfq
    jmp qword ptr [returnAddr]
OriginalCode:
    mov rcx, qword ptr [rax+3DF8h]
    popfq
    jmp qword ptr [returnAddr]
detourName ENDP
ENDM

; dmc3.exe+1DC423 - 48 8B 88 F8 3D 00 00 - mov rcx,[rax+3DF8h] - radius
DarkslayerJdcSpawnSettingsDetour DarkslayerJdcRadiusDetour, g_DarkslayerJdcRadius_ReturnAddr

; dmc3.exe+1DC4A8 - 48 8B 88 F8 3D 00 00 - mov rcx,[rax+3DF8h] - startup delay
DarkslayerJdcSpawnSettingsDetour DarkslayerJdcStartupDelayDetour, g_DarkslayerJdcStartupDelay_ReturnAddr

; dmc3.exe+1DC181 - 48 8B 88 F8 3D 00 00 - mov rcx,[rax+3DF8h] - active delay
DarkslayerJdcSettingsDetour DarkslayerJdcActiveDelayDetour, g_DarkslayerJdcActiveDelay_ReturnAddr

; dmc3.exe+1EC380 - 48 89 5C 24 18 - mov [rsp+18h],rbx - shared player incoming-hit callback
DarkslayerInvulnDetour PROC
    PushAllRegs
    PushAllXmm
    sub rsp, 28h
    sub rcx, 60h
    call qword ptr [g_DimensionSlashInvulnCall]
    add rsp, 28h
    test al, al
    jnz Protected
    PopAllXmm
    PopAllRegs
    mov qword ptr [rsp+18h], rbx
    jmp qword ptr [g_DimensionSlashInvuln_ReturnAddr]
Protected:
    PopAllXmm
    PopAllRegs
    ret
DarkslayerInvulnDetour ENDP

; dmc3.exe+1E5D4D - F7 83 64 3E 00 00 00 00 01 00 - test dword ptr [rbx+3E64h], 10000h
; dmc3.exe+1E5D57 - 74 6B - jz dmc3.exe+1E5DC4
DarkslayerDimensionSlashCancelDetour PROC
    cmp dword ptr [rbx+78h], 0
    jne DimensionSlashCancelCheckVergil
    ; 0xDC ground Dimension Slash, 0xDD air Dimension Slash
    cmp byte ptr [rbx+3FA4h], 0DCh
    je DimensionSlashCancelRoute
    cmp byte ptr [rbx+3FA4h], 0DDh
    je DimensionSlashCancelRoute
    jmp DimensionSlashCancelOriginal
DimensionSlashCancelCheckVergil:
    cmp dword ptr [rbx+78h], 3
    jne DimensionSlashCancelOriginal
    ; 0x26 Stinger level 1, 0x27 Stinger level 2
    cmp byte ptr [rbx+3FA4h], 26h
    je DimensionSlashCancelRoute
    cmp byte ptr [rbx+3FA4h], 27h
    jne DimensionSlashCancelOriginal
DimensionSlashCancelRoute:

    PushAllRegs
    PushAllXmm
    sub rsp, 20h
    mov rcx, rbx
    lea rdx, [rdi-4] ; MoveRecord base
    call qword ptr [g_DimensionSlashCancel_RouteCall]
    add rsp, 20h
    cmp al, 1 ; Neutral
    je DimensionSlashCancelNeutral
    cmp al, 2 ; Skip
    je DimensionSlashCancelSkip
    cmp al, 3 ; Buffer
    je DimensionSlashCancelBuffer
    cmp al, 4 ; TryMove
    je DimensionSlashCancelTryMove

    PopAllXmm
    PopAllRegs
DimensionSlashCancelOriginal:
    test dword ptr [rbx+3E64h], 10000h
    jz DimensionSlashCancelOriginalNeutral
    jmp qword ptr [g_DimensionSlashCancel_ReturnAddr]
DimensionSlashCancelOriginalNeutral:
    jmp qword ptr [g_DimensionSlashCancel_NeutralAddr]
DimensionSlashCancelNeutral:
    PopAllXmm
    PopAllRegs
    jmp qword ptr [g_DimensionSlashCancel_NeutralAddr]
DimensionSlashCancelSkip:
    PopAllXmm
    PopAllRegs
    jmp qword ptr [g_DimensionSlashCancel_SkipAddr]
; dmc3.exe+1E5E18 - 44 0F B6 44 24 30 - movzx r8d,byte ptr [rsp+30h] - flag 1 buffers in the native TryTriggerMove
DimensionSlashCancelBuffer:
    PopAllXmm
    PopAllRegs
    mov byte ptr [rsp+30h], 1
    jmp qword ptr [g_DimensionSlashCancel_TryMoveAddr]
DimensionSlashCancelTryMove:
    PopAllXmm
    PopAllRegs
    jmp qword ptr [g_DimensionSlashCancel_TryMoveAddr]
DarkslayerDimensionSlashCancelDetour ENDP

; dmc3.exe+1E2610 - 84 C0 - test al,al
; dmc3.exe+1E2612 - 0F 85 C5 01 00 00 - jnz dmc3.exe+1E27DD
DarkslayerDimensionSlashLedgeDetour PROC
    test al, al
    jz DimensionSlashLedgeContinue
    test dword ptr [rbx+3E64h], 2 ; IN_AIR
    jz DimensionSlashLedgeOriginal
    cmp dword ptr [rbx+3E00h], 11h ; ATTACK
    jne DimensionSlashLedgeOriginal
    cmp dword ptr [rbx+78h], 0
    jne DimensionSlashLedgeCheckVergil
    cmp byte ptr [rbx+3FA4h], 0DDh ; air Dimension Slash
    jne DimensionSlashLedgeOriginal
    jmp DimensionSlashLedgeClear
DimensionSlashLedgeCheckVergil:
    cmp dword ptr [rbx+78h], 3
    jne DimensionSlashLedgeOriginal
    ; A ledge hit here skips the move selector, so Air Stinger never gets its sword shots
    cmp byte ptr [rbx+3FA4h], 26h
    je DimensionSlashLedgeClear
    cmp byte ptr [rbx+3FA4h], 27h
    jne DimensionSlashLedgeOriginal
DimensionSlashLedgeClear:
    xor al, al
DimensionSlashLedgeContinue:
    jmp qword ptr [g_DimensionSlashLedge_ReturnAddr]
DimensionSlashLedgeOriginal:
    test al, al
    jmp qword ptr [g_DimensionSlashLedge_TakenAddr]
DarkslayerDimensionSlashLedgeDetour ENDP

; dmc3.exe+1DC5F2 - F3 0F 10 57 14 - movss xmm2,[rdi+14h] - JDC collision
DarkslayerDimensionSlashImpactDetour PROC
    PushAllRegs
    PushAllXmm
    sub rsp, 20h
    mov rcx, rdi
    call qword ptr [g_DimensionSlashImpactCall]
    add rsp, 20h
    PopAllXmm
    PopAllRegs
    movss xmm2, dword ptr [rdi+14h]
    jmp qword ptr [g_DimensionSlashImpact_ReturnAddr]
DarkslayerDimensionSlashImpactDetour ENDP

END
