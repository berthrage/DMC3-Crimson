;SkipCutscenes
INCLUDE CommonMacros.inc
.DATA
extern g_appBaseAddr:QWORD
extern g_SkipCutscenes_Enabled:BYTE
extern g_SkipCutscenes_Active:BYTE
extern g_SkipCutscenesFontRelease_ReturnAddr:QWORD
extern g_SkipCutscenesFontLoad_ReturnAddr:QWORD
extern g_SkipCutscenesPlay_ReturnAddr:QWORD
extern g_SkipCutscenesEnd_ReturnAddr:QWORD

.CODE
SkipCutscenesFontReleaseDetour PROC
    ; Cutscene start, latches the skip for this cutscene
    push rax
    mov al, byte ptr [g_SkipCutscenes_Enabled]
    mov byte ptr [g_SkipCutscenes_Active], al
    test al, al
    jnz AsVergil
    mov rax, qword ptr [g_appBaseAddr]
    cmp byte ptr [rax+0C8F264h], 3
    pop rax
    jmp qword ptr [g_SkipCutscenesFontRelease_ReturnAddr]
AsVergil:
    cmp eax, eax
    pop rax
    jmp qword ptr [g_SkipCutscenesFontRelease_ReturnAddr]
SkipCutscenesFontReleaseDetour ENDP

SkipCutscenesFontLoadDetour PROC
    cmp byte ptr [g_SkipCutscenes_Active], 0
    jne AsVergil
    push rax
    mov rax, qword ptr [g_appBaseAddr]
    cmp byte ptr [rax+0C8F264h], 3
    pop rax
    jmp qword ptr [g_SkipCutscenesFontLoad_ReturnAddr]
AsVergil:
    cmp eax, eax
    jmp qword ptr [g_SkipCutscenesFontLoad_ReturnAddr]
SkipCutscenesFontLoadDetour ENDP

SkipCutscenesPlayDetour PROC
    cmp byte ptr [g_SkipCutscenes_Active], 0
    jne AsVergil
    push rax
    mov rax, qword ptr [g_appBaseAddr]
    cmp byte ptr [rax+0C8F264h], 3
    pop rax
    jmp qword ptr [g_SkipCutscenesPlay_ReturnAddr]
AsVergil:
    cmp eax, eax
    jmp qword ptr [g_SkipCutscenesPlay_ReturnAddr]
SkipCutscenesPlayDetour ENDP

SkipCutscenesEndDetour PROC
    cmp byte ptr [g_SkipCutscenes_Active], 0
    jne AsVergil
    push rax
    mov rax, qword ptr [g_appBaseAddr]
    cmp byte ptr [rax+0C8F264h], 3
    pop rax
    jmp qword ptr [g_SkipCutscenesEnd_ReturnAddr]
AsVergil:
    cmp eax, eax
    jmp qword ptr [g_SkipCutscenesEnd_ReturnAddr]
SkipCutscenesEndDetour ENDP

END
