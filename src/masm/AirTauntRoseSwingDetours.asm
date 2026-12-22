INCLUDE CommonMacros.inc

.DATA
EXTERN g_SwingRoseAirTauntInertiaAndSpawnShl_ReturnAddr:QWORD
EXTERN g_SwingRoseAirTauntInertiaAndSpawnShlCheckCall:QWORD       
EXTERN g_SwingRoseAirTauntInertiaAndSpawnShl_ActiveModelIndexCall:QWORD
EXTERN g_SwingRoseAirTauntInertiaAndSpawnShl_ShlSpawnCall:QWORD
EXTERN g_SwingRoseAirTauntInertiaAndSpawnShl_SpawnDelayStartCall:QWORD
EXTERN g_SwingRoseAirTauntInertiaAndSpawnShl_StartXCall:QWORD
EXTERN g_SwingRoseAirTauntInertiaAndSpawnShl_Call:QWORD

.CODE
; From ExecuteCerberusSwingMove_sub_140206F70:
; dmc3.exe+2070B6 - F3 0F 10 90 CC 03 00 00 - movss xmm2,[rax+000003CC] { x inertia mult }
; dmc3.exe+2070BE - F3 0F 10 88 C8 03 00 00 - movss xmm1,[rax+000003C8] { x inertia }
; dmc3.exe+2070C6 - E8 85 5F FF FF - call ApplyNewXInertiaCPl_sub_1401FD050

SwingRoseAirTauntInertiaAndSpawnShlDetour PROC
; player in rbx & rcx

CheckIfInAirTauntRoseState:
    PushAllRegs
    PushAllXmm
    mov r12, rsp
    and rsp, -16
    sub rsp, 20h
    mov rcx, rbx
    call qword ptr [g_SwingRoseAirTauntInertiaAndSpawnShlCheckCall]  ; check if in Air Taunt Rose state
    mov rsp, r12
    PopAllXmm
    cmp al, 1
    jne OriginalCode
    PopAllRegs

SpawmCPl000Shl10e: ; (NevanShl, that's going to become Rose)
    PushAllRegs
    PushAllXmm
    mov r12, rsp
    and rsp, -16
    sub rsp, 20h
    mov rcx, rbx
    call qword ptr [g_SwingRoseAirTauntInertiaAndSpawnShl_SpawnDelayStartCall]  ; start the delayed spawn instead of spawning immediately
    mov rsp, r12
    PopAllXmm
    PopAllRegs

AdjustRoseThrowInertia:
    PushAllRegs
    PushAllXmm
    mov r12, rsp
    and rsp, -16
    sub rsp, 20h
    mov rcx, rbx
    call qword ptr [g_SwingRoseAirTauntInertiaAndSpawnShl_StartXCall]  ; apply X inertia through CrimsonGameplay
    mov rsp, r12
    PopAllXmm
    PopAllRegs
    jmp qword ptr [g_SwingRoseAirTauntInertiaAndSpawnShl_ReturnAddr]

OriginalCode:
    PopAllRegs
    movss xmm2, dword ptr [rax + 03CCh]
    movss xmm1, dword ptr [rax + 03C8h]
    call qword ptr [g_SwingRoseAirTauntInertiaAndSpawnShl_Call]
    jmp qword ptr [g_SwingRoseAirTauntInertiaAndSpawnShl_ReturnAddr]

SwingRoseAirTauntInertiaAndSpawnShlDetour ENDP

.DATA
EXTERN g_SwingRoseAirTauntYInertia_ReturnAddr:QWORD
EXTERN g_SwingRoseAirTauntYInertia_CheckCall:QWORD
EXTERN g_SwingRoseAirTauntYInertia_Call:QWORD
EXTERN g_EcstasyGravity_ReturnAddr:QWORD
EXTERN g_EcstasyGravity_Call:QWORD
EXTERN g_EcstasyGravity_UpdateCall:QWORD
EXTERN g_EcstasyFall_ReturnAddr:QWORD
EXTERN g_EcstasyFall_Call:QWORD
EXTERN g_EcstasyFall_PrepareCall:QWORD

.CODE
; From ExecuteCerberusSwingMove_sub_140206F70:
; dmc3.exe+2070DA - F3 0F 10 98 D4 03 00 00 - movss xmm3,[rax+000003D4] { y inertia mult }
; dmc3.exe+2070E2 - F3 0F 10 90 D0 03 00 00 - movss xmm2,[rax+000003D0] { y inertia }
; dmc3.exe+2070EA - E8 21 60 FF FF - call ApplyNewYInertiaCPl_sub_1401FD110
SwingRoseAirTauntYInertiaDetour PROC
; player in rbx & rcx

    PushAllRegs
    PushAllXmm
    mov r12, rsp
    and rsp, -16
    sub rsp, 20h
    mov rcx, rbx
    call qword ptr [g_SwingRoseAirTauntYInertia_CheckCall]  ; classifier + gameplay startup; applies Y when positive
    mov rsp, r12
    PopAllXmm
    cmp al, 1
    jne OriginalCode
    PopAllRegs
    jmp qword ptr [g_SwingRoseAirTauntYInertia_ReturnAddr]

OriginalCode:
    PopAllRegs
    movss xmm3, dword ptr [rax + 03D4h]
    movss xmm2, dword ptr [rax + 03D0h]
    call qword ptr [g_SwingRoseAirTauntYInertia_Call]
    jmp qword ptr [g_SwingRoseAirTauntYInertia_ReturnAddr]

SwingRoseAirTauntYInertiaDetour ENDP

; From ExecuteCerberusSwingMove_sub_140206F70:
; dmc3.exe+20702B - E8 D0 42 FF FF - call TriggerCPlayerGravity_sub_1401FB300
EcstasyGravityDetour PROC
; player in rbx
    PushAllRegs
    PushAllXmm
    mov rbp, rsp
    and rsp, -16
    sub rsp, 20h
    mov rcx, rbx
    call qword ptr [g_EcstasyGravity_UpdateCall]
    mov rsp, rbp
    PopAllXmm
    PopAllRegs

    call qword ptr [g_EcstasyGravity_Call]
    jmp qword ptr [g_EcstasyGravity_ReturnAddr]

EcstasyGravityDetour ENDP

; From ExecuteCerberusSwingMove_sub_140206F70:
; dmc3.exe+206FF3 - E8 A8 8D FD FF - call CPlFallTransition_sub_1401DFDA0
EcstasyFallTransitionDetour PROC
; player in rbx, fall speed is the 5th arg at [rsp+20h]
    mov r10, rsp
    PushAllRegsNoFlags
    PushAllXmm
    mov rbp, rsp
    and rsp, -16
    sub rsp, 20h
    mov rcx, rbx
    lea rdx, [r10+20h]
    call qword ptr [g_EcstasyFall_PrepareCall]
    mov rsp, rbp
    PopAllXmm
    PopAllRegsNoFlags

    call qword ptr [g_EcstasyFall_Call]
    jmp qword ptr [g_EcstasyFall_ReturnAddr]

EcstasyFallTransitionDetour ENDP

; Called from C++ once the spawn delay elapses. Restores the register state the
; spawn call used to see from the detour above (player in rcx, rbx and rdi).
SpawnNevanShlRose PROC
    push rbx
    push rdi
    sub rsp, 28h
    mov rdi, rcx
    mov rbx, rcx
    call qword ptr [g_SwingRoseAirTauntInertiaAndSpawnShl_ShlSpawnCall]  ; CPlNevanShlSpawnType1_sub_1402127F0
    add rsp, 28h
    pop rdi
    pop rbx
    ret
SpawnNevanShlRose ENDP

.DATA
EXTERN g_NevanShlMarkRoseMode_ReturnAddr:QWORD
EXTERN g_NevanShlMarkRoseMode_CheckCall:QWORD

.CODE
; From CPl000Shl10eNevanShlSetSpawn_sub_1401D6520:
; dmc3.exe+1D666C - 88 88 3C 04 00 00 - mov [rax+0000043C],cl
NevanShlMarkRoseModeDetour PROC

CheckIfShouldMarkRose:
    PushAllRegs
    mov rcx, rax ; rax holds the Shl actor here; the check resolves the owner player from the Shl's playerActorAddr
    mov r12, rsp
    and rsp, -16
    sub rsp, 20h
    call qword ptr [g_NevanShlMarkRoseMode_CheckCall]  ; mark as Rose if in Air Taunt Rose state or delayed spawn in progress
    mov rsp, r12
    cmp al, 1
    jne OriginalCode
    PopAllRegs
    mov [rax + 043Ch], cl 
    mov r8d, 1
    mov [rax + 0E0h], r8d ; mark as Rose mode
    jmp qword ptr [g_NevanShlMarkRoseMode_ReturnAddr]

OriginalCode:
    PopAllRegs
    mov [rax + 043Ch], cl
    jmp qword ptr [g_NevanShlMarkRoseMode_ReturnAddr]

NevanShlMarkRoseModeDetour ENDP

.DATA
EXTERN g_NevanShlSetToTravel_ReturnAddr:QWORD

.CODE
; From CPl000Shl10eNevanShlSetTrajectory_sub_1401D6E70:
; dmc3.exe+1D6E80 - 48 89 44 24 30 - mov [rsp+30],rax
NevanShlSetToTravelDetour PROC
    PushAllRegs
    mov rdx, [rcx + 01A0h] ; NevanShl's collision data start
    test rdx, rdx ; we check if collision has started before it's set to travel, 
                  ; otherwise it will be set to travel before collision sets in
    je OriginalCode
    cmp byte ptr [rcx + 0E0h], 1 ; check if Rose mode
    je SetToTravelForRose
    jmp OriginalCode

SetToTravelForRose:
    mov r8d, 2
    mov [rcx + 09h], r8d ; set Rose to Travel
    jmp OriginalCode

OriginalCode:
    PopAllRegs
    mov [rsp + 30h], rax
    jmp qword ptr [g_NevanShlSetToTravel_ReturnAddr]

NevanShlSetToTravelDetour ENDP

.DATA
EXTERN g_KillNevanRoseShlFX1_ReturnAddr:QWORD

.CODE
; From CPl000Shl10eNevanShlUpdate_sub_1401D6C00:
; dmc3.exe+1D6C28 - FF 90 E8 00 00 00 - call qword ptr [rax+000000E8]{ NevanShlTravelFX }
KillNevanRoseShlFX1Detour PROC
; NevanShlActor in rbx
CheckIfRoseShl:
    cmp byte ptr [rbx + 0E0h], 1 ; check if RoseMode
    jne OriginalCode
    jmp qword ptr [g_KillNevanRoseShlFX1_ReturnAddr]
    
OriginalCode:
    call qword ptr [rax + 0E8h] ; NevanShlTravelFX
    jmp qword ptr [g_KillNevanRoseShlFX1_ReturnAddr]

KillNevanRoseShlFX1Detour ENDP

.DATA
EXTERN g_KillNevanRoseShlFX2_ReturnAddr:QWORD
EXTERN g_KillNevanRoseShlFX2_SFXCall:QWORD 
EXTERN g_NevanRoseShl_ScaleTravelVelocityCall:QWORD

.CODE
; From CPl000Shl10eNevanShlTravel_sub_1401D6C40:
; dmc3.exe+1D6DFC - E8 2F 2B 16 00 - call dmc3.PlaySFXWithPos_ByType_sub_140339930
KillNevanRoseShlFX2Detour PROC
; NevanShlActor in rdi
CheckIfRoseShl:
    cmp byte ptr [rdi + 0E0h], 1 ; check if RoseMode
    jne OriginalCode
    PushAllRegs
    PushAllXmm
    mov rbp, rsp
    and rsp, -16
    sub rsp, 20h
    mov rcx, rdi
    call qword ptr [g_NevanRoseShl_ScaleTravelVelocityCall]  ; scale the normalized travel vector once
    mov rsp, rbp
    PopAllXmm
    PopAllRegs
    jmp qword ptr [g_KillNevanRoseShlFX2_ReturnAddr]

OriginalCode:
    call qword ptr [g_KillNevanRoseShlFX2_SFXCall]
    jmp qword ptr [g_KillNevanRoseShlFX2_ReturnAddr]

KillNevanRoseShlFX2Detour ENDP

.DATA
EXTERN g_KillNevanRoseShlEnemyTracking_ReturnAddr:QWORD
EXTERN g_KillNevanRoseShlEnemyTracking_JumpAddr:QWORD     

.CODE
; From CPl000Shl10eNevanShlTravel_sub_1401D6C40:
; dmc3.exe+1D6D74 - 80 BF 39 04 00 00 00 - cmp byte ptr [rdi+00000439],00 { 0 }
KillNevanRoseShlEnemyTrackingDetour PROC
; NevanShlActor in rdi
CheckIfRoseShl:
    cmp byte ptr [rdi + 0E0h], 1 ; check if RoseMode
    jne OriginalCode
    jmp g_KillNevanRoseShlEnemyTracking_JumpAddr

OriginalCode:
    cmp byte ptr [rdi + 0439h], 00
    jmp qword ptr [g_KillNevanRoseShlEnemyTracking_ReturnAddr]

KillNevanRoseShlEnemyTrackingDetour ENDP

.DATA
EXTERN g_FireNevanRoseShlVFX_ReturnAddr:QWORD
EXTERN g_NevanRoseShl_RoseEfkVFXCall:QWORD

.CODE
; From CPl000Shl10eNevanShlUpdate_sub_1401D6C00:
; dmc3.exe+1D6C06 - 0F B6 51 08 - movzx edx,byte ptr [rcx+08]
; dmc3.exe+1D6C0A - 48 8B D9 - mov rbx,rcx
FireNevanRoseShlVFXDetour PROC
; NevanShlActor in rcx
CheckIfRoseShl:
    cmp byte ptr [rcx + 0E0h], 1 ; check if RoseMode
    jne OriginalCode
    PushAllRegs
    sub rsp, 20h
    call qword ptr [g_NevanRoseShl_RoseEfkVFXCall]
    add rsp, 20h
    PopAllRegs

OriginalCode:
    movzx edx, byte ptr [rcx + 08h]
    mov rbx, rcx
    jmp qword ptr [g_FireNevanRoseShlVFX_ReturnAddr]

FireNevanRoseShlVFXDetour ENDP

.DATA
EXTERN g_FireNevanRoseShlDestroyFX_ReturnAddr:QWORD
EXTERN g_FireNevanRoseShlDestroyFX_OgCall:QWORD     
EXTERN g_NevanRoseShl_RoseEfkHitFXCall:QWORD
.CODE
; From CPl000Shl10eNevanShlPreTrajectory_sub_1401D69C0:
; dmc3.exe+1D6ABE - E8 4D FD FF FF - call dmc3.CPl000Shl10eNevanShlDestroyFX_sub_1401D6810
FireNevanRoseShlDestroyFXDetour PROC
; NevanShlActor in rcx
CheckIfRoseShl:
    cmp byte ptr [rcx + 0E0h], 1 ; check if RoseMode
    jne OriginalCode
    PushAllRegs
    sub rsp, 20h
    call qword ptr [g_NevanRoseShl_RoseEfkHitFXCall]
    add rsp, 20h
    PopAllRegs
    jmp qword ptr [g_FireNevanRoseShlDestroyFX_ReturnAddr]

OriginalCode:
    call qword ptr [g_FireNevanRoseShlDestroyFX_OgCall]
    jmp qword ptr [g_FireNevanRoseShlDestroyFX_ReturnAddr]

FireNevanRoseShlDestroyFXDetour ENDP

.DATA
EXTERN g_NevanRoseShlExpireFX_ReturnAddr:QWORD
EXTERN g_NevanRoseShlExpireFX_HitFXCall:QWORD

.CODE
; From CPl000Shl10eNevanShlTravelUpdate_sub_1401D6450:
; dmc3.exe+1D647A - E8 91 03 00 00 - call dmc3.CPl000Shl10eNevanShlDestroyFX_sub_1401D6810
NevanRoseShlExpireFXDetour PROC
; NevanShlActor in rbx
CheckIfRoseShl:
    cmp byte ptr [rbx + 0E0h], 1 ; check if RoseMode
    jne OriginalCode
    PushAllRegs
    sub rsp, 20h
    call qword ptr [g_NevanRoseShlExpireFX_HitFXCall]
    add rsp, 20h
    PopAllRegs
    jmp qword ptr [g_NevanRoseShlExpireFX_ReturnAddr]

OriginalCode:
    call qword ptr [g_FireNevanRoseShlDestroyFX_OgCall]
    jmp qword ptr [g_NevanRoseShlExpireFX_ReturnAddr]

NevanRoseShlExpireFXDetour ENDP

.DATA
EXTERN g_NevanRoseShlBoneOverride_ReturnAddr:QWORD
EXTERN g_NevanRoseShlBoneOverrideY_ReturnAddr:QWORD
roseShlYliftActive db 0
roseShlYliftAmount dd 20.0f

.CODE
; From CPl000Shl10eNevanShlSetInitialPos_sub_1401D66A0:
; dmc3.exe+1D66A0 - 48 89 5C 24 08 - mov [rsp+08],rbx
NevanRoseShlBoneOverrideDetour PROC
; NevanShlActor in rcx, spawn bone in dl
CheckIfRoseShl:
    cmp byte ptr [rcx + 0E0h], 1 ; check if RoseMode
    jne NotRose
    mov dl, 9 ; force Rose shl to spawn on bone 9 (right hand)
    mov byte ptr [roseShlYliftActive], 1
    jmp OriginalCode

NotRose:
    mov byte ptr [roseShlYliftActive], 0

OriginalCode:
    mov [rsp + 08h], rbx
    jmp qword ptr [g_NevanRoseShlBoneOverride_ReturnAddr]

NevanRoseShlBoneOverrideDetour ENDP

; From CPl000Shl10eNevanShlSetInitialPos_sub_1401D66A0:
; dmc3.exe+1D67C5 - F3 0F 11 4E 04 - movss [rsi+04],xmm1 { final spawn Y }
NevanRoseShlBoneOverrideYDetour PROC
CheckIfRoseShl:
    cmp byte ptr [roseShlYliftActive], 1
    jne OriginalCode
    addss xmm1, dword ptr [roseShlYliftAmount] ; lift spawn +100 on Y

OriginalCode:
    movss dword ptr [rsi + 04h], xmm1
    jmp qword ptr [g_NevanRoseShlBoneOverrideY_ReturnAddr]

NevanRoseShlBoneOverrideYDetour ENDP
END