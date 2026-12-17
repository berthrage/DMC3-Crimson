INCLUDE CommonMacros.inc

.DATA
EXTERN g_ResetAirStingerOnLanding_ReturnAddr:QWORD
EXTERN g_ResetAirStingerOnLanding_Call:QWORD

.CODE
ResetAirStingerOnLandingDetour PROC
    push rcx
    sub rsp, 20h
    call qword ptr [g_ResetAirStingerOnLanding_Call]
    add rsp, 20h
    pop rcx
    push rbx
    sub rsp, 40h
    jmp qword ptr [g_ResetAirStingerOnLanding_ReturnAddr]
ResetAirStingerOnLandingDetour ENDP

END
