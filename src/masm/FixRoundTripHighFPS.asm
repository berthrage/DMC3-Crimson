INCLUDE CommonMacros.inc

.DATA
EXTERN g_FixRoundTripHitDelay_ReturnAddr1:QWORD
EXTERN g_FixRoundTripHitDelay_ReturnAddr2:QWORD
EXTERN g_FixRoundTripVertical_ReturnAddr1:QWORD
EXTERN g_FixRoundTripVertical_ReturnAddr2:QWORD

one REAL4 1.0
heightStep REAL4 2.5

.CODE
; From RoundTripUpdate_sub_1401D85D0:
; dmc3.exe+1D8692 - 89 87 14 0E 00 00 - mov [rdi+00000E14],eax { hit delay reload }
; Reload = floor(D) + 1 + overshoot, which is D at 60fps so vanilla is unchanged.
FixRoundTripHitDelayDetour1 PROC

    movd xmm1, eax
    cvttss2si eax, xmm1
    cvtsi2ss xmm1, eax
    addss xmm1, dword ptr [one]
    addss xmm1, xmm0
    movss dword ptr [rdi+0E14h], xmm1
    jmp qword ptr [g_FixRoundTripHitDelay_ReturnAddr1]

FixRoundTripHitDelayDetour1 ENDP

; From RoundTripRetuningUpdate_sub_1401D9100:
; dmc3.exe+1D92BC - 89 87 14 0E 00 00 - mov [rdi+00000E14],eax { hit delay reload }
FixRoundTripHitDelayDetour2 PROC

    movd xmm0, eax
    cvttss2si eax, xmm0
    cvtsi2ss xmm0, eax
    addss xmm0, dword ptr [one]
    addss xmm0, xmm1
    movss dword ptr [rdi+0E14h], xmm0
    jmp qword ptr [g_FixRoundTripHitDelay_ReturnAddr2]

FixRoundTripHitDelayDetour2 ENDP

; From RoundTripUpdate_sub_1401D85D0:
; dmc3.exe+1D87C4 - F3 0F 5C 05 D0 15 2F 00 - subss xmm0,[dmc3.exe+4C9D9C] { (2.50) height chase step }
FixRoundTripVerticalDetour1 PROC

    movss xmm1, dword ptr [rdi+14h]
    mulss xmm1, dword ptr [heightStep]
    subss xmm0, xmm1
    jmp qword ptr [g_FixRoundTripVertical_ReturnAddr1]

FixRoundTripVerticalDetour1 ENDP

; dmc3.exe+1D87CE - F3 0F 58 05 C6 15 2F 00 - addss xmm0,[dmc3.exe+4C9D9C] { (2.50) }
FixRoundTripVerticalDetour2 PROC

    movss xmm1, dword ptr [rdi+14h]
    mulss xmm1, dword ptr [heightStep]
    addss xmm0, xmm1
    jmp qword ptr [g_FixRoundTripVertical_ReturnAddr2]

FixRoundTripVerticalDetour2 ENDP
END
