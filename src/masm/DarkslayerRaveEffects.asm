INCLUDE CommonMacros.inc

.DATA
EXTERN g_DarkslayerRaveEffectsCall:QWORD
EXTERN g_DarkslayerRaveEffects_ReturnAddr:QWORD

.CODE
; dmc3.exe+92CAC - E8 FF AE FF FF - call CEfcPub_Init_sub_14008DBB0
DarkslayerRaveEffectsDetour PROC
    call qword ptr [g_DarkslayerRaveEffectsCall]
    jmp qword ptr [g_DarkslayerRaveEffects_ReturnAddr]
DarkslayerRaveEffectsDetour ENDP

END
