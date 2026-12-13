INCLUDE CommonMacros.inc

.DATA
EXTERN g_frameRateMultiplier:DWORD
EXTERN g_cameraUpdateSteps:DWORD

EXTERN g_CameraRecenterStep_ReturnAddr:QWORD

EXTERN g_CameraRecenterYaw_Call:QWORD
EXTERN g_CameraRecenterYaw_ReturnAddr:QWORD

.CODE
; The per-update step of the camera reset swing in UpdateCameraOrbit_sub_140057520.
; dmc3.exe+578F9 - F3 0F 11 87 D4 01 00 00 - movss [rdi+1D4],xmm0
; The swing always takes 6 updates, so the step follows the frame rate and the splitscreen view count.
CameraRecenterStepDetour PROC

    mulss xmm0, dword ptr [g_frameRateMultiplier]
    cvtsi2ss xmm1, dword ptr [g_cameraUpdateSteps]
    mulss xmm0, xmm1

    movss dword ptr [rdi+1D4h], xmm0
    jmp qword ptr [g_CameraRecenterStep_ReturnAddr]

CameraRecenterStepDetour ENDP


; dmc3.exe+577E4 - F3 0F 11 87 DC 01 00 00 - movss [rdi+1DC],xmm0
; xmm0 comes in as the vanilla behind-the-player yaw, the callback can pick a different side to swing to.
CameraRecenterYawDetour PROC

    PushAllRegs
    mov r12, rsp
    sub rsp, 100h
    and rsp, -16

    movdqu [rsp+20h], xmm1
    movdqu [rsp+30h], xmm2
    movdqu [rsp+40h], xmm3
    movdqu [rsp+50h], xmm4
    movdqu [rsp+60h], xmm5

    mov rcx, rdi
    movss xmm1, xmm0
    call qword ptr [g_CameraRecenterYaw_Call]

    movss dword ptr [rdi+1DCh], xmm0

    movdqu xmm1, [rsp+20h]
    movdqu xmm2, [rsp+30h]
    movdqu xmm3, [rsp+40h]
    movdqu xmm4, [rsp+50h]
    movdqu xmm5, [rsp+60h]

    mov rsp, r12
    PopAllRegs

    jmp qword ptr [g_CameraRecenterYaw_ReturnAddr]

CameraRecenterYawDetour ENDP

END
