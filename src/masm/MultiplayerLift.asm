INCLUDE CommonMacros.inc

.DATA
extern g_MultiplayerLift_SelectPlayer:QWORD
extern g_MultiplayerLiftFirst_ReturnAddr:QWORD
extern g_MultiplayerLiftFirst_NullAddr:QWORD
extern g_MultiplayerLiftSecond_ReturnAddr:QWORD
extern g_MultiplayerLiftSecond_NullAddr:QWORD

.CODE
MultiplayerLiftFirstDetour PROC
    pushfq
    lea rsp, [rsp-8]
    PushAllXmm
    PushAllRegs
    sub rsp, 20h
    mov rdx, [rax+18h]
    mov rcx, rdi
    call qword ptr [g_MultiplayerLift_SelectPlayer]
    mov [rsp+88h], rax
    add rsp, 20h
    PopAllRegs
    PopAllXmm
    lea rsp, [rsp+8]
    popfq
    test rcx, rcx
    jz FirstNull
    jmp qword ptr [g_MultiplayerLiftFirst_ReturnAddr]
FirstNull:
    jmp qword ptr [g_MultiplayerLiftFirst_NullAddr]
MultiplayerLiftFirstDetour ENDP

MultiplayerLiftSecondDetour PROC
    pushfq
    lea rsp, [rsp-8]
    PushAllXmm
    PushAllRegs
    sub rsp, 20h
    mov rdx, [rax+18h]
    mov rcx, rdi
    call qword ptr [g_MultiplayerLift_SelectPlayer]
    mov [rsp+88h], rax
    add rsp, 20h
    PopAllRegs
    PopAllXmm
    lea rsp, [rsp+8]
    popfq
    test rcx, rcx
    jz SecondNull
    jmp qword ptr [g_MultiplayerLiftSecond_ReturnAddr]
SecondNull:
    jmp qword ptr [g_MultiplayerLiftSecond_NullAddr]
MultiplayerLiftSecondDetour ENDP

END
