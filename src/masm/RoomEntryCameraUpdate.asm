.DATA
EXTERN g_RoomEntryCameraUpdate_ReturnAddr:QWORD
EXTERN g_RoomEntryCameraUpdate_Call:QWORD

.CODE
RoomEntryCameraUpdateDetour PROC
    mov r8, rdi
    call qword ptr [g_RoomEntryCameraUpdate_Call]
    jmp qword ptr [g_RoomEntryCameraUpdate_ReturnAddr]
RoomEntryCameraUpdateDetour ENDP
END
