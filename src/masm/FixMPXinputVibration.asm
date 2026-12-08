INCLUDE CommonMacros.inc

.DATA
EXTERN g_FixMPXinputVibration_ReturnAddr:QWORD
EXTERN g_FixMPXinputVibration_CallAddr:QWORD
EXTERN g_FixMPXinputVibrationCheckCall:QWORD
EXTERN g_skipVibration:BYTE
vibrationDuration dd 0

.CODE
; From PreXinputSendVibrationSignal_sub_140312190:
;    - E8 0E A6 01 00 - call dmc3.XinputSendVibrationSignal_sub_14032C7F0 { duration in rsp+20h }
; rsp+40h at the hook is 312190's arg_0 slot, which holds the caller's spilled rbx. That's the actor on player paths, anything else otherwise.
FixMPXinputVibrationDetour PROC
    PushAllRegs
    mov edx, eax ; duration, loaded at dmc3.exe+3121C6 right before the call
    sub rsp, 20h
    mov rcx, qword ptr [rsp + 0E0h] ; caller's rbx spill

CallVibrationPlayerIndexAssignment:
    call qword ptr [g_FixMPXinputVibrationCheckCall]
    add rsp, 20h
    mov dword ptr [vibrationDuration], eax
    PopAllRegs
    cmp byte ptr [g_skipVibration], 0
    jne SkipVibrationSignal
    mov eax, dword ptr [vibrationDuration]
    mov dword ptr [rsp + 20h], eax

CallSendVibrationSignal:
    call qword ptr [g_FixMPXinputVibration_CallAddr]

SkipVibrationSignal:
    jmp qword ptr [g_FixMPXinputVibration_ReturnAddr]

FixMPXinputVibrationDetour ENDP
END