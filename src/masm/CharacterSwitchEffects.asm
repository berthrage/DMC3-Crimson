INCLUDE CommonMacros.inc

.DATA
EXTERN g_CharacterSwitchEffects_NevanGlow_ReturnAddr:QWORD
EXTERN g_CharacterSwitchEffects_NevanMotion_ReturnAddr:QWORD
EXTERN g_CharacterSwitchEffects_NevanMotion_Pose1Addr:QWORD
EXTERN g_CharacterSwitchEffects_NevanMotion_InactiveAddr:QWORD
EXTERN g_CharacterSwitchEffects_DTFluxVisibility_ReturnAddr:QWORD
EXTERN g_CharacterSwitchEffects_DTFluxVisibility_SkipAddr:QWORD
EXTERN g_CharacterSwitchEffects_DTInitialMatrix_ReturnAddr:QWORD
EXTERN g_CharacterSwitchEffects_IsInactiveOwner_Call:QWORD

.CODE
CharacterSwitchNevanGlowDetour PROC
    ; stow skips the glow latch, redo the original test flags after PopAllRegsAndXmm
    mov rax, qword ptr [rbx+0B58h]
    test rax, rax
    jz NevanGlowDone
    PushAllRegsAndXmm
    sub rsp, 20h
    mov rcx, qword ptr [rbx+120h]
    call qword ptr [g_CharacterSwitchEffects_IsInactiveOwner_Call]
    add rsp, 20h
    test al, al
    jnz NevanGlowInactive
    PopAllRegsAndXmm
    mov rax, qword ptr [rbx+0B58h]
    test rax, rax
    mov byte ptr [rax+70h], 1
    jmp qword ptr [g_CharacterSwitchEffects_NevanGlow_ReturnAddr]
NevanGlowInactive:
    PopAllRegsAndXmm
    mov rax, qword ptr [rbx+0B58h]
    test rax, rax
    jmp qword ptr [g_CharacterSwitchEffects_NevanGlow_ReturnAddr]
NevanGlowDone:
    jmp qword ptr [g_CharacterSwitchEffects_NevanGlow_ReturnAddr]
CharacterSwitchNevanGlowDetour ENDP

CharacterSwitchNevanMotionDetour PROC
    ; rcx is already the owning player, redo the cmp after PopAllRegsAndXmm
    PushAllRegsAndXmm
    sub rsp, 20h
    call qword ptr [g_CharacterSwitchEffects_IsInactiveOwner_Call]
    add rsp, 20h
    test al, al
    jnz NevanMotionInactive
    PopAllRegsAndXmm
    cmp byte ptr [rbx+118h], 1
    je NevanMotionPose1
    jmp qword ptr [g_CharacterSwitchEffects_NevanMotion_ReturnAddr]
NevanMotionPose1:
    jmp qword ptr [g_CharacterSwitchEffects_NevanMotion_Pose1Addr]
NevanMotionInactive:
    PopAllRegsAndXmm
    cmp byte ptr [rbx+118h], 1
    jmp qword ptr [g_CharacterSwitchEffects_NevanMotion_InactiveAddr]
CharacterSwitchNevanMotionDetour ENDP

CharacterSwitchDTFluxVisibilityDetour PROC
    ; hide both flux children for a stowed owner, rax goes back to child A at +90C9D
    PushAllRegsAndXmm
    sub rsp, 20h
    mov rcx, r14
    call qword ptr [g_CharacterSwitchEffects_IsInactiveOwner_Call]
    add rsp, 20h
    test al, al
    jnz DTFluxInactive
    PopAllRegsAndXmm
    mov rax, qword ptr [rsi]
    test rax, rax
    jz DTFluxNull
    jmp qword ptr [g_CharacterSwitchEffects_DTFluxVisibility_ReturnAddr]
DTFluxNull:
    jmp qword ptr [g_CharacterSwitchEffects_DTFluxVisibility_SkipAddr]
DTFluxInactive:
    PopAllRegsAndXmm
    mov rax, qword ptr [rsi]
    test rax, rax
    jz DTFluxSecond
    mov byte ptr [rax+66h], 1
DTFluxSecond:
    mov rax, qword ptr [rdi+0B0h]
    test rax, rax
    jz DTFluxRestore
    mov byte ptr [rax+66h], 1
DTFluxRestore:
    mov rax, qword ptr [rsi]
    test rax, rax
    jmp qword ptr [g_CharacterSwitchEffects_DTFluxVisibility_SkipAddr]
CharacterSwitchDTFluxVisibilityDetour ENDP

CharacterSwitchDTInitialMatrixDetour PROC
    ; prefer the publisher's explicit actor, fall back to pool[3] when null
    pushfq
    mov rcx, qword ptr [rcx+18h]
    cmp qword ptr [rbx+0C0h], 0
    cmovne rcx, qword ptr [rbx+0C0h]
    lea rsi, [rbx+60h]
    popfq
    jmp qword ptr [g_CharacterSwitchEffects_DTInitialMatrix_ReturnAddr]
CharacterSwitchDTInitialMatrixDetour ENDP

END
