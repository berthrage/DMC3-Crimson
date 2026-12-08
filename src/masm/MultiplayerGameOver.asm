INCLUDE CommonMacros.inc

.DATA
extern g_MultiplayerGameOverCheck_Call:QWORD
extern g_MultiplayerGameOverCheck_ReturnAddr:QWORD
extern g_MultiplayerGameOverCheck_SkipPauseAddr:QWORD
extern g_MultiplayerGameOverCheck_PauseCheckAddr:QWORD
extern g_MultiplayerPauseCheck_Call:QWORD
extern g_MultiplayerRoomUpdates_Call:QWORD
extern g_MultiplayerRoomUpdates_ReturnAddr:QWORD
extern g_MultiplayerRoomUpdates_SkipAddr:QWORD
gameOverResult db 0
roomUpdatesResult db 0
pauseSkipResult db 0

.CODE
; From GameplayTick_sub_14023D230:
; dmc3.exe+23D3FD - 48 8B 87 B8 2C 00 00 - mov rax,[rdi+2CB8h]
; dmc3.exe+23D404 - 80 78 08 01 - cmp byte ptr [rax+8],1
; dmc3.exe+23D40A - 83 B8 00 3E 00 00 2D - cmp dword ptr [rax+3E00h],2Dh
; dmc3.exe+23D413 - 80 B8 10 3E 00 00 02 - cmp byte ptr [rax+3E10h],2
MultiplayerGameOverCheckDetour PROC
    PushAllRegs
    sub rsp, 20h
    mov rcx, [rdi+2CB8h]
    call qword ptr [g_MultiplayerGameOverCheck_Call]
    add rsp, 20h
    mov byte ptr [gameOverResult], al
    PopAllRegs

    mov rax, [rdi+2CB8h] ; rax is still the actor at dmc3.exe+23D428
    cmp byte ptr [gameOverResult], 0
    je NoGameOver
    jmp qword ptr [g_MultiplayerGameOverCheck_ReturnAddr]

NoGameOver:
    ; dmc3.exe+23D428 - 80 B8 99 3E 00 00 01 - cmp byte ptr [rax+3E99h],1
    ; dmc3.exe+23D42F - 0F 84 C6 00 00 00 - jz dmc3.exe+23D4FB
    ; dmc3.exe+23D435 - 80 79 11 01 - cmp byte ptr [rcx+11h],1
    PushAllRegs
    sub rsp, 20h
    mov rcx, [rdi+2CB8h]
    call qword ptr [g_MultiplayerPauseCheck_Call]
    add rsp, 20h
    mov byte ptr [pauseSkipResult], al
    PopAllRegs

    mov rax, [rdi+2CB8h]
    cmp byte ptr [pauseSkipResult], 0
    jne SkipPause
    jmp qword ptr [g_MultiplayerGameOverCheck_PauseCheckAddr]

SkipPause:
    jmp qword ptr [g_MultiplayerGameOverCheck_SkipPauseAddr]
MultiplayerGameOverCheckDetour ENDP

; dmc3.exe+23D26D - 48 8B 87 B8 2C 00 00 - mov rax,[rdi+2CB8h]
; dmc3.exe+23D274 - 80 B8 99 3E 00 00 01 - cmp byte ptr [rax+3E99h],1
; dmc3.exe+23D27B - 74 25 - jz dmc3.exe+23D2A2
MultiplayerRoomUpdatesDetour PROC
    PushAllRegs
    sub rsp, 20h
    mov rcx, [rdi+2CB8h]
    call qword ptr [g_MultiplayerRoomUpdates_Call]
    add rsp, 20h
    mov byte ptr [roomUpdatesResult], al
    PopAllRegs

    cmp byte ptr [roomUpdatesResult], 0
    jne SkipRoomUpdates
    jmp qword ptr [g_MultiplayerRoomUpdates_ReturnAddr]

SkipRoomUpdates:
    jmp qword ptr [g_MultiplayerRoomUpdates_SkipAddr]
MultiplayerRoomUpdatesDetour ENDP

END
