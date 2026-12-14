.DATA
EXTERN g_ActorHitOverlay_ReturnAddrs:QWORD
EXTERN g_ActorHitOverlay_Call:QWORD

.CODE
HitOverlayDetour MACRO name, index
name PROC
    call qword ptr [g_ActorHitOverlay_Call]
    jmp qword ptr [g_ActorHitOverlay_ReturnAddrs + index * 8]
name ENDP
ENDM

HitOverlayDetour ActorHitResetOverlayDetour, 0
HitOverlayDetour ActorHitFadeOverlayDetour, 1
HitOverlayDetour ActorHitSetOverlayDetour, 2
HitOverlayDetour ActorHitFlashOverlayDetour, 3
END
