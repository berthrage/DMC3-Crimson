INCLUDE CommonMacros.inc

.DATA
EXTERN g_MouseCameraYaw_Call:QWORD
EXTERN g_MouseCameraYaw_ReturnAddr:QWORD

.CODE
; From UpdateCameraOrbit_sub_140057520, the orbit mode check (7 bytes, replayed at the end):
; dmc3.exe+577FF - 80 BF D8 01 00 00 00 - cmp byte ptr [rdi+1D8],0
; rdi is the CameraData and the original jnz right after this decides the orbit apply block, so the
; cmp has to run again after the callback for its flags.
MouseCameraYawDetour PROC

    PushAllRegs
    mov r12, rsp
    sub rsp, 100h
    and rsp, -16

    movdqu [rsp+20h], xmm0
    movdqu [rsp+30h], xmm1
    movdqu [rsp+40h], xmm2
    movdqu [rsp+50h], xmm3
    movdqu [rsp+60h], xmm4
    movdqu [rsp+70h], xmm5

    mov rcx, rdi
    call qword ptr [g_MouseCameraYaw_Call]

    movdqu xmm0, [rsp+20h]
    movdqu xmm1, [rsp+30h]
    movdqu xmm2, [rsp+40h]
    movdqu xmm3, [rsp+50h]
    movdqu xmm4, [rsp+60h]
    movdqu xmm5, [rsp+70h]

    mov rsp, r12
    PopAllRegs

    cmp byte ptr [rdi+1D8h], 0
    jmp qword ptr [g_MouseCameraYaw_ReturnAddr]

MouseCameraYawDetour ENDP

END