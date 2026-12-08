INCLUDE CommonMacros.inc

.DATA
EXTERN g_cameraUpdateSteps:DWORD

EXTERN g_CameraFollowUpEye_ReturnAddr:QWORD
EXTERN g_CameraFollowUpLookAt_ReturnAddr:QWORD

zeroF dd 0.0f

.CODE

; Runs g_cameraUpdateSteps vanilla easing steps so a view that only updates every N ticks follows like single player.
EASE_STEPS MACRO dist, inv
    LOCAL stepped, steploop, restore

    sub rsp, 28h
    mov [rsp+20h], rax
    mov eax, dword ptr [g_cameraUpdateSteps]
    cmp eax, 1
    jg stepped

    mulss inv, dist                             ; vanilla, d * inv then d * (d * inv)
    mulss dist, inv
    jmp restore

stepped:
    movdqu [rsp], xmm3
    movdqu [rsp+10h], xmm4
    movss xmm3, dist                            ; d0, the full distance to travel
    movss xmm4, dist                            ; d, walked down one step at a time

steploop:
    movss dist, xmm4
    mulss dist, xmm4
    mulss dist, inv
    subss xmm4, dist
    maxss xmm4, dword ptr [zeroF]               ; clamp at 0, a substep can overshoot
    dec eax
    jnz steploop

    mulss inv, xmm3                             ; vanilla leaves d0 * inv in inv
    subss xmm3, xmm4
    movss dist, xmm3

    movdqu xmm3, [rsp]
    movdqu xmm4, [rsp+10h]

restore:
    mov rax, [rsp+20h]
    add rsp, 28h
ENDM

CameraFollowUpEyeDetour PROC
    EASE_STEPS xmm0, xmm1

    movss xmm2, dword ptr [rdi+1E4h]
    comiss xmm2, xmm8                           ; the jbe after the return reads these flags

    jmp qword ptr [g_CameraFollowUpEye_ReturnAddr]

CameraFollowUpEyeDetour ENDP


CameraFollowUpLookAtDetour PROC
    EASE_STEPS xmm0, xmm6

    movss xmm1, dword ptr [rdi+1E8h]
    comiss xmm1, xmm8

    jmp qword ptr [g_CameraFollowUpLookAt_ReturnAddr]

CameraFollowUpLookAtDetour ENDP

END
