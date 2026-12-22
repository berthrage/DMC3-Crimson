INCLUDE CommonMacros.inc

.DATA
EXTERN g_ShootingStarRavePerFrame_ReturnAddr:QWORD
EXTERN g_ShootingStarRavePerFrame_SkipAddr:QWORD
EXTERN g_ShootingStarRavePerFrameCheckCall:QWORD
EXTERN g_ShootingStarYamatoCall_Trampoline:QWORD
EXTERN g_ShootingStarYamatoCall_ContinueAddr:QWORD
EXTERN g_ShootingStarYamatoCallCheckCall:QWORD
EXTERN g_ShootingStarRaveVfx_ReturnAddr:QWORD
EXTERN g_ShootingStarRaveVfx_Call:QWORD
EXTERN g_ShootingStarRaveVfxCheckCall:QWORD
EXTERN g_ShootingStarFall_ReturnAddr:QWORD
EXTERN g_ShootingStarFall_Call:QWORD
EXTERN g_ShootingStarFallPrepareCall:QWORD
EXTERN g_ShootingStarRaveAnim_ReturnAddr:QWORD
EXTERN g_ShootingStarRaveAnim_Call:QWORD
EXTERN g_ShootingStarRaveAnimCheckCall:QWORD
EXTERN g_ShootingStarStartX_ReturnAddr:QWORD
EXTERN g_ShootingStarStartX_Call:QWORD
EXTERN g_ShootingStarStartXCheckCall:QWORD
EXTERN g_ShootingStarStartY_ReturnAddr:QWORD
EXTERN g_ShootingStarStartY_Call:QWORD
EXTERN g_ShootingStarStartYCheckCall:QWORD
EXTERN g_ShootingStarTravel_ReturnAddr:QWORD
EXTERN g_ShootingStarTravelCheckCall:QWORD
EXTERN g_ShootingStarCollisionSpawn_ReturnAddr:QWORD
EXTERN g_ShootingStarCollisionSpawnCheckCall:QWORD
EXTERN g_ShootingStarInertiaZero_ReturnAddr:QWORD
EXTERN g_ShootingStarInertiaZero_SkipAddr:QWORD
EXTERN g_ShootingStarInertiaZeroCheckCall:QWORD

.CODE
; From ExecuteYamatoRave1Move_sub_14021BDE0:
; dmc3.exe+21BF54 - 0F B6 83 C6 39 00 00 - movzx eax, byte ptr [rbx+39C6h]
ShootingStarRavePerFrameDetour PROC
; player in rbx
    PushAllRegsNoFlags
    PushAllXmm
    mov rbp, rsp
    and rsp, -16
    sub rsp, 20h
    mov rcx, rbx
    call qword ptr [g_ShootingStarRavePerFrameCheckCall]
    mov rsp, rbp
    PopAllXmm
    cmp al, 1
    PopAllRegsNoFlags
    je Handled

    movzx eax, byte ptr [rbx+39C6h]
    jmp qword ptr [g_ShootingStarRavePerFrame_ReturnAddr]

Handled:
    jmp qword ptr [g_ShootingStarRavePerFrame_SkipAddr]

ShootingStarRavePerFrameDetour ENDP

; From ExecuteYamatoRave1Move_sub_14021BDE0:
; dmc3.exe+21C0C6 - 48 8B 07 - mov rax, [rdi]
; dmc3.exe+21C0C9 - 41 B0 01 - mov r8b, 1
ShootingStarYamatoCallDetour PROC
; player in rbx, weapon lookup base in rdi (can be null)
    PushAllRegsNoFlags
    PushAllXmm
    mov rbp, rsp
    and rsp, -16
    sub rsp, 20h
    mov rcx, rbx
    call qword ptr [g_ShootingStarYamatoCallCheckCall]
    mov rsp, rbp
    PopAllXmm
    cmp al, 1
    PopAllRegsNoFlags
    je Handled

    jmp qword ptr [g_ShootingStarYamatoCall_Trampoline]

Handled:
    ; original movzx at 21C0D4, resume at the unpatched 21C0DB
    movzx eax, byte ptr [rbx+3A15h]
    jmp qword ptr [g_ShootingStarYamatoCall_ContinueAddr]

ShootingStarYamatoCallDetour ENDP

; From ExecuteYamatoRave1Move_sub_14021BDE0:
; dmc3.exe+21C167 - E8 C4 FD E6 FF - call PlayVFX2_sub_14008BF30
ShootingStarRaveVfxDetour PROC
; player in rbx
    PushAllRegsNoFlags
    PushAllXmm
    mov rbp, rsp
    and rsp, -16
    sub rsp, 20h
    mov rcx, rbx
    call qword ptr [g_ShootingStarRaveVfxCheckCall]
    mov rsp, rbp
    PopAllXmm
    cmp al, 1
    PopAllRegsNoFlags
    je Handled

    call qword ptr [g_ShootingStarRaveVfx_Call]
    jmp qword ptr [g_ShootingStarRaveVfx_ReturnAddr]

Handled:
    jmp qword ptr [g_ShootingStarRaveVfx_ReturnAddr]

ShootingStarRaveVfxDetour ENDP

; From ExecuteYamatoRave1Move_sub_14021BDE0:
; dmc3.exe+21BF3F - E8 5C 3E FC FF - call CPlFallTransition_sub_1401DFDA0
ShootingStarFallTransitionDetour PROC
; player in rbx, fall speed is the 5th arg at [rsp+20h]
    mov r10, rsp
    PushAllRegsNoFlags
    PushAllXmm
    mov rbp, rsp
    and rsp, -16
    sub rsp, 20h
    mov rcx, rbx
    lea rdx, [r10+20h]
    call qword ptr [g_ShootingStarFallPrepareCall]
    mov rsp, rbp
    PopAllXmm
    PopAllRegsNoFlags

    call qword ptr [g_ShootingStarFall_Call]
    jmp qword ptr [g_ShootingStarFall_ReturnAddr]

ShootingStarFallTransitionDetour ENDP

; From ExecuteYamatoRave1Move_sub_14021BDE0:
; dmc3.exe+21BFF1 - call PlayAnimation_sub_1401EFB90
ShootingStarRaveAnimDetour PROC
; player in rbx, stack args already set
    PushAllRegsNoFlags
    PushAllXmm
    mov rbp, rsp
    and rsp, -16
    sub rsp, 20h
    mov rcx, rbx
    call qword ptr [g_ShootingStarRaveAnimCheckCall]
    mov rsp, rbp
    PopAllXmm
    PopAllRegsNoFlags

    call qword ptr [g_ShootingStarRaveAnim_Call]
    jmp qword ptr [g_ShootingStarRaveAnim_ReturnAddr]

ShootingStarRaveAnimDetour ENDP

; From ExecuteYamatoRave1Move_sub_14021BDE0:
; dmc3.exe+21C040 - E8 0B 10 FE FF - call ApplyNewXInertiaCPl_sub_1401FD050
ShootingStarStartXDetour PROC
; player in rbx & rcx, xmm1/xmm2 already loaded
    PushAllRegsNoFlags
    PushAllXmm
    mov rbp, rsp
    and rsp, -16
    sub rsp, 20h
    mov rcx, rbx
    call qword ptr [g_ShootingStarStartXCheckCall]
    mov rsp, rbp
    PopAllXmm
    cmp al, 1
    PopAllRegsNoFlags
    je Handled

    call qword ptr [g_ShootingStarStartX_Call]
    jmp qword ptr [g_ShootingStarStartX_ReturnAddr]

Handled:
    jmp qword ptr [g_ShootingStarStartX_ReturnAddr]

ShootingStarStartXDetour ENDP

; From ExecuteYamatoRave1Move_sub_14021BDE0:
; dmc3.exe+21C062 - E8 A9 10 FE FF - call ApplyNewYInertiaCPl_sub_1401FD110
ShootingStarStartYDetour PROC
; player in rbx & rcx, edx/xmm2/xmm3 already loaded
    PushAllRegsNoFlags
    PushAllXmm
    mov rbp, rsp
    and rsp, -16
    sub rsp, 20h
    mov rcx, rbx
    call qword ptr [g_ShootingStarStartYCheckCall]
    mov rsp, rbp
    PopAllXmm
    cmp al, 1
    PopAllRegsNoFlags
    je Handled

    call qword ptr [g_ShootingStarStartY_Call]
    jmp qword ptr [g_ShootingStarStartY_ReturnAddr]

Handled:
    jmp qword ptr [g_ShootingStarStartY_ReturnAddr]

ShootingStarStartYDetour ENDP

; dmc3.exe+1DB6A0 - 48 89 5C 24 08 - mov [rsp+08h], rbx
; CPl021Shl01SummonedSwordTravel_sub_1401DB6A0(shl, player)
ShootingStarTravelDetour PROC
; shl in rcx, player in rdx
    PushAllRegsNoFlags
    PushAllXmm
    mov rbp, rsp
    and rsp, -16
    sub rsp, 20h
    call qword ptr [g_ShootingStarTravelCheckCall]
    mov rsp, rbp
    PopAllXmm
    cmp al, 1
    PopAllRegsNoFlags
    je Handled

    jmp qword ptr [g_ShootingStarTravel_ReturnAddr]

Handled:
    ret

ShootingStarTravelDetour ENDP

; dmc3.exe+5C630 - CollisionSpawnSlotJoints_sub_14005C630
; Only attack spheres are dropped, Vergil's body/stage records must still spawn.
ShootingStarCollisionSpawnDetour PROC
; collision data in rcx, record index in edx, lifetime in r8d, joints in r9
    PushAllRegsNoFlags
    PushAllXmm
    mov rbp, rsp
    and rsp, -16
    sub rsp, 20h
    call qword ptr [g_ShootingStarCollisionSpawnCheckCall]
    mov rsp, rbp
    PopAllXmm
    cmp al, 1
    PopAllRegsNoFlags
    je Suppressed

    jmp qword ptr [g_ShootingStarCollisionSpawn_ReturnAddr]

Suppressed:
    xor eax, eax
    ret

ShootingStarCollisionSpawnDetour ENDP

; From ExecuteYamatoRave1Move_sub_14021BDE0:
; dmc3.exe+21BFB6 - 0F 28 74 24 40 - movaps xmm6, [rsp+40h]
; abs(horizontalPull) > 10 zeroes [rbx+1C4h] right after this; keep the tuned multiplier while Shooting Star runs.
ShootingStarInertiaZeroDetour PROC
; player in rbx
    PushAllRegsNoFlags
    PushAllXmm
    mov rbp, rsp
    and rsp, -16
    sub rsp, 20h
    mov rcx, rbx
    call qword ptr [g_ShootingStarInertiaZeroCheckCall]
    mov rsp, rbp
    PopAllXmm
    cmp al, 1
    PopAllRegsNoFlags
    je Preserve

    movaps xmm6, [rsp+40h]
    jmp qword ptr [g_ShootingStarInertiaZero_ReturnAddr]

Preserve:
    jmp qword ptr [g_ShootingStarInertiaZero_SkipAddr]

ShootingStarInertiaZeroDetour ENDP
END
