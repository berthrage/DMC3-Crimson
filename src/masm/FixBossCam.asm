INCLUDE CommonMacros.inc

; Let's use FLD/x87, easier than doing the SSE implementation xD
; --------------------------------------------------------------------------
; POWF_XMM macro:  dst = powf(dst, g_FrameRateTimeMultiplier * g_cameraUpdateSteps)
; Implements via X87:  2^(mult * log2(dst))
; Clobbers xmm0, st(0).  Leaves x87 stack clean.
; Requires rsp scratch space to be pre-allocated (caller's sub rsp, 16).
; --------------------------------------------------------------------------
POWF_XMM MACRO dst
    LOCAL PowCalc, PowZeroZero, PowDone
    ; Zero weight with positive time stays 0, the x87 path would do -inf - -inf and return NaN
    xorps   xmm0, xmm0
    ucomiss dst, xmm0
    jp      PowCalc
    jnz     PowCalc
    ucomiss xmm0, dword ptr [g_FrameRateTimeMultiplier]
    jp      PowCalc
    je      PowZeroZero
    jb      PowDone
PowCalc:
    cvtsi2ss xmm0, dword ptr [g_cameraUpdateSteps]
    mulss   xmm0, dword ptr [g_FrameRateTimeMultiplier]
    cvtss2sd xmm0, xmm0                             ; double: frame rate * views
    cvtss2sd dst, dst                               ; double: value
    movsd   qword ptr [rsp],     dst                ; [rsp]   = value
    movsd   qword ptr [rsp+8],  xmm0               ; [rsp+8] = multiplier

    fld     qword ptr [rsp+8]                       ; st(0) = multiplier
    fld     qword ptr [rsp]                         ; st(0) = value, st(1) = mult
    fyl2x                                            ; st(0) = mult * log2(value)
    fld     st(0)                                    ; st(0)=st(1)= exponent
    frndint                                          ; st(0) = floor(exponent)
    fsub    st(1), st(0)                             ; st(1) = fractional part
    fxch    st(1)                                    ; st(0) = frac, st(1)=int
    f2xm1                                            ; st(0) = 2^frac - 1
    fld1                                             ; st(0) = 1
    faddp   st(1), st(0)                             ; st(0) = 2^frac
    fscale                                           ; st(0) = 2^exponent
    fstp    st(1)                                    ; pop integer part
    fstp    qword ptr [rsp]                          ; [rsp] = result

    movsd   dst, qword ptr [rsp]
    cvtsd2ss dst, dst                               ; dst = powf(value, mult)
    jmp     PowDone
PowZeroZero:
    movss   dst, dword ptr [BossCamPowOne]
PowDone:
ENDM

.DATA
BossCamPowOne dd 1.0f
BossCamBaseFov dd 50.0f
EXTERN g_FrameRateTimeMultiplier:DWORD
EXTERN g_FrameRateTimeMultiplierRounded:DWORD
EXTERN g_cameraUpdateSteps:DWORD
EXTERN g_BossCamFOV_ConstAddr:QWORD
EXTERN g_BossCamFOV_DivisorAddr:QWORD
EXTERN g_ActiveFOVMultSettingAddr:QWORD
EXTERN g_isMPCamActiveAddr:QWORD
EXTERN g_CustomCameraPos_NewPosAddr:QWORD

EXTERN g_FixBossCamLookAt_ReturnAddr:QWORD
EXTERN g_FixBossCamRefocus_ReturnAddr1:QWORD
EXTERN g_VergilBossCamRise_ReturnAddr:QWORD
EXTERN g_VergilBossCamLower_ReturnAddr:QWORD
EXTERN g_BossCamFOVCountdown_ReturnAddr:QWORD
EXTERN g_BossCamFOVRamp_ReturnAddrs:QWORD
EXTERN g_BossCamFOV_ReturnAddr:QWORD
EXTERN g_BossCamCustomPositioning_ReturnAddr:QWORD

BOSS_CAM_LINEAR_STEP MACRO detourName, returnAddr, stepOp, stepDisp
detourName PROC
    lea rsp, [rsp-10h]
    movdqu [rsp], xmm1
    cvtsi2ss xmm1, dword ptr [g_cameraUpdateSteps]
    mulss xmm1, dword ptr [g_FrameRateTimeMultiplier]
    IFNB <stepDisp>
        push rax
        mov rax, qword ptr [returnAddr]
        mulss xmm1, dword ptr [rax+stepDisp]
        pop rax
    ENDIF
    stepOp xmm0, xmm1
    movdqu xmm1, [rsp]
    lea rsp, [rsp+10h]
    jmp qword ptr [returnAddr]
detourName ENDP
ENDM

; Each ramp multiplies the current FOV, so fractional camera ticks need a fractional power.
BOSS_FOV_RAMP MACRO detourName, dst, slot, factorDisp
detourName PROC
    pushfq
    push rax
    sub rsp, 30h
    movdqu [rsp+10h], xmm0
    movdqu [rsp+20h], xmm4
    mov rax, qword ptr [g_BossCamFOVRamp_ReturnAddrs + slot*8]
    movss xmm4, dword ptr [rax+factorDisp]
    POWF_XMM xmm4
    movdqu xmm0, [rsp+10h]
    mulss dst, xmm4
    movdqu xmm4, [rsp+20h]
    add rsp, 30h
    pop rax
    popfq
    jmp qword ptr [g_BossCamFOVRamp_ReturnAddrs + slot*8]
detourName ENDP
ENDM


.CODE
FixBossCamLookAtDetour PROC

OriginalCode:
    mov [rsp+040h], rax

ApplyFPSMultiplier:
    ; Compute:
    ;   xmm2 = powf(xmm2, g_FrameRateTimeMultiplier * g_cameraUpdateSteps)  — X/Z smoothing
    ;   xmm3 = powf(xmm3, g_FrameRateTimeMultiplier * g_cameraUpdateSteps)  — Y   smoothing
    ;
    ; At this point xmm2/xmm3 hold the raw blend weights.
    ; xmm6-xmm10 are dead — the function loads them from parameters
    ; right after the replaced instruction.
    sub rsp, 10h                                 ; scratch space
    POWF_XMM xmm2                                    ; xmm2 = powf(xmm2, mult)
    POWF_XMM xmm3                                    ; xmm3 = powf(xmm3, mult)
    add rsp, 10h

    jmp qword ptr [g_FixBossCamLookAt_ReturnAddr]

FixBossCamLookAtDetour ENDP


.CODE
BOSS_CAM_LINEAR_STEP FixBossCamRefocusDetour1, g_FixBossCamRefocus_ReturnAddr1, subss
BOSS_CAM_LINEAR_STEP BossCamFOVCountdownDetour, g_BossCamFOVCountdown_ReturnAddr, subss
BOSS_CAM_LINEAR_STEP VergilBossCamRiseDetour, g_VergilBossCamRise_ReturnAddr, addss, 471A28h
BOSS_CAM_LINEAR_STEP VergilBossCamLowerDetour, g_VergilBossCamLower_ReturnAddr, subss, 4719CCh

BOSS_FOV_RAMP BossCamFOV60WidenDetour,  xmm0, 0, 473E9Ch
BOSS_FOV_RAMP BossCamFOV60NarrowDetour, xmm1, 1, 473E2Fh
BOSS_FOV_RAMP BossCamFOV70WidenDetour,  xmm0, 2, 47270Eh
BOSS_FOV_RAMP BossCamFOV70NarrowDetour, xmm1, 3, 47273Bh
BOSS_FOV_RAMP BossCamFOV80WidenDetour,  xmm0, 4, 471BBBh
BOSS_FOV_RAMP BossCamFOV80NarrowDetour, xmm1, 5, 471B5Fh


.CODE
BossCamFOVDetour PROC

    push rax
    sub rsp, 20h 
    movdqu [rsp+10h], xmm1

ApplyFOVMultiplierSetting:
    ; xmm0 = fovDeg / divisor. Scale only the 50 deg base so boss ramps (Vergil trick 50->80) stay unscaled:
    ; xmm0 += 50 * (fovMultiplier - 1) / divisor
    mov rax, g_ActiveFOVMultSettingAddr
    movss xmm1, dword ptr [rax]
    subss xmm1, dword ptr [BossCamPowOne]
    mulss xmm1, dword ptr [BossCamBaseFov]
    mov rax, g_BossCamFOV_DivisorAddr
    divss xmm1, dword ptr [rax]
    addss xmm0, xmm1

OriginalCode:
    mov rax, g_BossCamFOV_ConstAddr
    mulss xmm0, dword ptr [rax] ; 6.283185

    movdqu xmm1, [rsp+10h]
    add rsp, 20h
    pop rax

    jmp qword ptr [g_BossCamFOV_ReturnAddr]

BossCamFOVDetour ENDP


.CODE
BossCamCustomPositioningDetour PROC

DetermineIfCustomPosIsUsed:
    push rax
    mov rax, g_isMPCamActiveAddr
    cmp byte ptr [rax], 0
    pop rax
    je OriginalCode
    jmp ModifyPos

OriginalCode:
    movaps [rdi+0190h], xmm0 ; rdi is CCCameraBoss ptr
    jmp qword ptr [g_BossCamCustomPositioning_ReturnAddr]

ModifyPos:
    push rax
    sub rsp, 20h 
    movdqu [rsp+10h], xmm1
    mov rax, g_CustomCameraPos_NewPosAddr       ; load ptr to new custom position (ptr to vec4)
    movaps xmm1, dword ptr [rax]                 
    movaps [rdi+0190h], xmm1                    ; apply the new pos

    movdqu xmm1, [rsp+10h]
    add rsp, 20h
    pop rax

    jmp qword ptr [g_BossCamCustomPositioning_ReturnAddr]

BossCamCustomPositioningDetour ENDP




END

