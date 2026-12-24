INCLUDE CommonMacros.inc

.DATA
EXTERN g_ClassicWeaponHudAlphaDelta:WORD
EXTERN g_ClassicWeaponHudAlpha_ReturnAddr:QWORD

.CODE
; From CUIDCockpit02_WeaponSwitchAnim_sub_140280AA0, classic weapon frame alpha (6 bytes):
; dmc3.exe+280C21 - 66 41 83 04 24 F0 - add word ptr [r12],-16
; r12 = frame alpha (0..127). The step is rebuilt every frame so the fade takes the same
; time at any frame rate. SI is dead here, both paths overwrite ESI at +280C2E.
ClassicWeaponHudAlphaDetour PROC

    mov si, word ptr [g_ClassicWeaponHudAlphaDelta]
    add word ptr [r12], si
    jmp qword ptr [g_ClassicWeaponHudAlpha_ReturnAddr]

ClassicWeaponHudAlphaDetour ENDP

END
