INCLUDE CommonMacros.inc

.DATA
EXTERN g_FixMPXinputVibration_ReturnAddr:QWORD
EXTERN g_FixMPXinputVibration_CallAddr:QWORD
EXTERN g_SubmitNativeVibration:QWORD

.CODE
; dmc3.exe+3121DD - E8 0E A6 01 00 - call XinputSendVibrationSignal_sub_14032C7F0
FixMPXinputVibrationDetour PROC
    PushAllRegs
    sub rsp, 40h
    mov ecx, edx
    mov edx, r8d
    mov r8d, r9d
    mov r9d, dword ptr [rsp + 0E0h] ; original rsp+20h, duration
    mov rax, qword ptr [rsp + 0F8h] ; original rsp+38h, caller return address
    mov qword ptr [rsp + 20h], rax
    mov rax, qword ptr [rsp + 100h] ; original rsp+40h, saved rbx
    mov qword ptr [rsp + 28h], rax
    mov rax, qword ptr [rsp + 110h] ; original rsp+50h, saved rdi
    mov qword ptr [rsp + 30h], rax
    call qword ptr [g_SubmitNativeVibration]
    test al, al
    jnz Consumed
    add rsp, 40h
    PopAllRegs
    call qword ptr [g_FixMPXinputVibration_CallAddr]
    jmp qword ptr [g_FixMPXinputVibration_ReturnAddr]

Consumed:
    add rsp, 40h
    PopAllRegs
    jmp qword ptr [g_FixMPXinputVibration_ReturnAddr]

FixMPXinputVibrationDetour ENDP
END