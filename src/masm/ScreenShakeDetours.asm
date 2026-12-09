INCLUDE CommonMacros.inc

.DATA
EXTERN g_ScreenShakeDetours_ReturnAddr:QWORD
EXTERN g_ScreenShakeDetoursCheckCall:QWORD   
EXTERN g_ScreenShakeDetours_ScreenShakeCallAddr:QWORD

.CODE
; From ManageWeaponMotionState_sub_1401F01F0:
; dmc3.exe+1F02F1 - E8 7A 56 13 00 - call dmc3.WeaponScreenShake_sub_140325970
ScreenShakeDetoursDetour PROC
; player in rbx
    PushAllRegs
    sub rsp, 20h  ; PushAllRegs is 16 pushes, keep rsp 16-aligned for the call
    mov rcx, rbx
    call qword ptr [g_ScreenShakeDetoursCheckCall]  ; rdx still holds the preset, true skips the original shake
    add rsp, 20h
    cmp al, 1
    jne OriginalCode
    PopAllRegs
    jmp qword ptr [g_ScreenShakeDetours_ReturnAddr]


OriginalCode:
    PopAllRegs
    call qword ptr [g_ScreenShakeDetours_ScreenShakeCallAddr]
    jmp qword ptr [g_ScreenShakeDetours_ReturnAddr]

ScreenShakeDetoursDetour ENDP
END