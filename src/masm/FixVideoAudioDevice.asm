.DATA
extern g_FixVideoAudioDevice_ReturnAddr:QWORD
extern g_FixVideoAudioDevice_FailAddr:QWORD
extern g_FixVideoAudioDevice_Call:QWORD
extern g_FixVideoAudioDevice_ReinitReturnAddr:QWORD
extern g_FixVideoAudioDevice_DtorReturnAddr:QWORD
extern g_FixVideoAudioDevice_StartReturnAddr:QWORD
extern g_FixVideoAudioDevice_StopCall:QWORD
extern g_FixVideoAudioDevice_StartCall:QWORD

.CODE
FixVideoAudioDeviceDetour PROC
    ; rdi = PCFullMotionVideo, rbx = &video->xaudio2, rbp = 0
    ; Everything volatile is dead after the replaced CreateMasteringVoice call
    push rbp
    mov rbp, rsp
    and rsp, -16
    sub rsp, 20h
    mov rcx, rdi
    call qword ptr [g_FixVideoAudioDevice_Call] ; DMC3VideoAudio::CreateMasteringVoice
    mov rsp, rbp
    pop rbp
    test al, al
    jz NoDevice
    jmp qword ptr [g_FixVideoAudioDevice_ReturnAddr]

NoDevice:
    jmp qword ptr [g_FixVideoAudioDevice_FailAddr] ; nulls video->xaudio2 and returns

FixVideoAudioDeviceDetour ENDP

; dmc3.exe+3C7FA - 48 8B F9 - mov rdi,rcx
; dmc3.exe+3C7FD - 33 ED - xor ebp,ebp
FixVideoAudioDeviceReinitDetour PROC
    ; rcx = PCFullMotionVideo
    push rbp
    mov rbp, rsp
    and rsp, -16
    sub rsp, 20h
    mov rdi, rcx
    mov rcx, rdi
    call qword ptr [g_FixVideoAudioDevice_StopCall] ; DMC3VideoAudio::StopAudioWorker
    mov rcx, rdi
    mov rsp, rbp
    pop rbp
    xor ebp, ebp
    jmp qword ptr [g_FixVideoAudioDevice_ReinitReturnAddr]

FixVideoAudioDeviceReinitDetour ENDP

; dmc3.exe+3AF2E - 48 8B 8F A8 02 00 00 - mov rcx,[rdi+2A8]
FixVideoAudioDeviceDtorDetour PROC
    ; rdi = PCFullMotionVideo
    push rbp
    mov rbp, rsp
    and rsp, -16
    sub rsp, 20h
    mov rcx, rdi
    call qword ptr [g_FixVideoAudioDevice_StopCall] ; DMC3VideoAudio::StopAudioWorker
    mov rsp, rbp
    pop rbp
    mov rcx, qword ptr [rdi+2A8h]
    jmp qword ptr [g_FixVideoAudioDevice_DtorReturnAddr]

FixVideoAudioDeviceDtorDetour ENDP

; dmc3.exe+3C912 - FF 15 98 28 31 00 - call qword ptr [CreateThread]
FixVideoAudioDeviceStartDetour PROC
    ; rdi = PCFullMotionVideo, r8 = LPTHREAD_START_ROUTINE, eax = CreateSourceVoice result
    push rbp
    mov rbp, rsp
    and rsp, -16
    sub rsp, 20h
    mov rcx, rdi
    mov rdx, r8
    mov r8d, eax
    call qword ptr [g_FixVideoAudioDevice_StartCall] ; DMC3VideoAudio::StartAudioWorker
    mov rsp, rbp
    pop rbp
    test al, al
    jz StartFailed
    xor eax, eax
    jmp qword ptr [g_FixVideoAudioDevice_StartReturnAddr]

StartFailed:
    jmp qword ptr [g_FixVideoAudioDevice_FailAddr] ; nulls video->xaudio2 and returns

FixVideoAudioDeviceStartDetour ENDP

END
