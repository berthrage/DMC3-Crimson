.DATA
EXTERN g_AerialTweaksVergilMovesControllerCallback:QWORD
EXTERN g_AerialTweaksRisingSunTravelCallback:QWORD
EXTERN g_AerialTweaksTriggerGravityCallback:QWORD
EXTERN g_AerialTweaksWhirlwindLaunchCallback:QWORD
EXTERN g_AerialTweaksRisingDragonLaunchCallback:QWORD
EXTERN g_AerialTweaksTryTriggerMoveCallback:QWORD
EXTERN g_AerialTweaksAirTrickCallback:QWORD

.CODE
; CPlNewVergilMovesController_sub_140219C50
AerialTweaksVergilMovesControllerStub PROC
    jmp qword ptr [g_AerialTweaksVergilMovesControllerCallback]
AerialTweaksVergilMovesControllerStub ENDP

AerialTweaksRisingSunTravelStub PROC
    mov edx, 3
    mov rcx, rbx
    add rsp, 40h
    pop rbx
    jmp qword ptr [g_AerialTweaksRisingSunTravelCallback]
AerialTweaksRisingSunTravelStub ENDP

; TriggerCPlayerGravity_sub_1401FB300
AerialTweaksTriggerGravityStub PROC
    jmp qword ptr [g_AerialTweaksTriggerGravityCallback]
AerialTweaksTriggerGravityStub ENDP

; ExecuteWhirlwindLaunchMove_sub_1401FFFF0
AerialTweaksWhirlwindLaunchStub PROC
    jmp qword ptr [g_AerialTweaksWhirlwindLaunchCallback]
AerialTweaksWhirlwindLaunchStub ENDP

; ExecuteRisingDragonMove_sub_140202490
AerialTweaksRisingDragonLaunchStub PROC
    jmp qword ptr [g_AerialTweaksRisingDragonLaunchCallback]
AerialTweaksRisingDragonLaunchStub ENDP

; CPlTryTriggerMove_sub_1401E6300
AerialTweaksTryTriggerMoveStub PROC
    jmp qword ptr [g_AerialTweaksTryTriggerMoveCallback]
AerialTweaksTryTriggerMoveStub ENDP

; sub_1401F1EF0
AerialTweaksAirTrickStub PROC
    jmp qword ptr [g_AerialTweaksAirTrickCallback]
AerialTweaksAirTrickStub ENDP

END
