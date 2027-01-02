/* The order of the functions in the program (the link rule of configure.py), as the Old 3DS's
   code cache likes it. The cache keeps 16 KB, 4 lines of 32 bytes for each of 128 places, and
   the program is 10 MB: functions that run one after the other and fall in the same places push
   each other out, and each line read again costs about 100 cycles.

   A program made this list, not a person: tools/3ds/tests/world/run.sh order. It took what runs
   in 4 steps of every galaxy and of 7 moments of the Star Festival and the Gateway Galaxy, then
   tried swaps for some minutes and kept the ones with fewer lines read again. A function that is
   not here, or no longer exists, only goes where the linker puts it.

   The order is worth something only if each function is at the address written beside it. So
   blocks of 8 KB begin at fixed places, and a function that grows moves only the rest of its
   block. After changes to the code, "order.py check" (same folder as run.sh) says how many are
   out of place, and when it is time to search again.

   The small variables come after the functions, the most used first: a line of the data cache
   brings many of them.

   The start code comes first: a CIA always starts at 0x100000, whatever the entry point says
   (0.25.51 started inside beginDraw and crashed). start_check.ld stops a link that breaks it. */
.text : {
    KEEP(*(.crt0))
    KEEP(*(.init))
    . = ALIGN(256);
    *(.text._ZN2MR26getNextRailPointArg1NoInitEPK9LiveActorPf)  /* 100100 */
    *(.text._ZN2MR13tmpMtxRotXRadEf)  /* 100140 */
    . += 72;
    *(.text._ZN9Sandstorm12exeNonActiveEv)  /* 10020c */
    . += 16;
    *(.text._ZNK10MarioActor10getRealPosEPKcPN9JGeometry5TVec3IfEE)  /* 100290 */
    *(.text._ZN9Sandstorm17calcAndSetBaseMtxEv)  /* 1002f0 */
    . += 88;
    *(.text._ZN15BigBubbleHolder13sortDrawOrderEv)  /* 1003ac */
    *(.text._ZN2MR19getFrameBufferWidthEv)  /* 1004a0 */
    *(.text._ZN12_GLOBAL__N_1L12getHandleMtxEPN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEE.part.0)  /* 1004b8 */
    . += 84;
    *(.text._ZN12_GLOBAL__N_1L19createNativeTextureEPK7ResTIMGPKvm)  /* 1005a8 */
    *(.text._ZN14DemoWipeKeeper6updateEv)  /* 1006d8 */
    . += 8;
    *(.text._ZN12SoundEmitter7controlEv)  /* 100760 */
    . += 136;
    *(.text._fwalk_sglue)  /* 100820 */
    . += 4;
    *(.text._ZN10MarioActor15updateHitSensorEP9HitSensor)  /* 100894 */
    . += 8;
    *(.text._ZN16StarPieceShooter8tryShootEv)  /* 100d20 */
    . += 28;
    *(.text._ZN12_GLOBAL__N_1L22findOceanSphereIndicesEl)  /* 101070 */
    . += 28;
    *(.text._ZN19NameObjListExecutor17entryDrawBuffer2DEv)  /* 101374 */
    . += 24;
    *(.text._ZN12MultiEmitter15stopCalcEmitterEl)  /* 101398 */
    . += 72;
    *(.text._ZN11CollectTico7exeWaitEv)  /* 101460 */
    . += 8;
    *(.text.LightEvent_Signal)  /* 1014d4 */
    . += 24;
    *(.text._ZN8Tamakoro15ringMtxCallBackEPN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEERK19JointControllerInfo)  /* 1015c8 */
    . += 24;
    *(.text._ZNK30FloaterFloatingForceTypeSpring18updateHostVelocityEPN9JGeometry5TVec3IfEE)  /* 101664 */
    . += 12;
    *(.text._ZN11MarioAccess16isOnWaterSurfaceEv)  /* 1016c4 */
    . += 36;
    *(.text._ZN2MR20calcDistanceToPlayerEPK9LiveActor)  /* 101744 */
    . += 28;
    *(.text._ZN20RunawayRabbitCollect7controlEv)  /* 101798 */
    . += 12;
    *(.text._ZNK10WPadButton11testButtonBEv)  /* 1017a8 */
    . += 84;
    *(.text._ZNK16DepthOfFieldArea14getBlurMaxDistEv)  /* 10180c */
    *(.text._ZN9JetTurtle7controlEv)  /* 101814 */
    . += 36;
    *(.text._ZNK16KCollisionServer9getNormalEm)  /* 1018a8 */
    . += 4;
    *(.text._ZNK12NrvCaretaker16CaretakerNrvTalk7executeEP5Spine)  /* 1018c0 */
    . += 48;
    *(.text._ZNK13MarioAnimator8getFrameEv)  /* 101914 */
    . += 256;
    *(.text._ZN10CameraInfo7controlEv)  /* 101a40 */
    *(.text.__wrap__Z11JMAQuatLerpPK10QuaternionS1_fPS_)  /* 101a60 */
    . += 16;
    *(.text.hostDebugMerge)  /* 101aec */
    . += 8;
    *(.text._ZNK16ShadowController16getProjectionPosEPN9JGeometry5TVec3IfEE)  /* 101b04 */
    . += 8;
    *(.text._ZN2MR17getFloorCodeIndexEPK8Triangle)  /* 101b44 */
    . += 4;
    *(.text._ZN17StarPieceDirector31getDeclareRemnantStarPieceCountEPK7NameObj)  /* 101b84 */
    *(.text._ZN8JASTrack16updateTimedParamEv)  /* 101bc8 */
    . += 200;
    *(.text._ZN11MarioRabbit9forceJumpEv)  /* 101cd8 */
    . += 12;
    *(.text._ZN2MR10isExistBtkEPK9LiveActorPKc)  /* 101d08 */
    . += 16;
    *(.text._ZNK16MapPartsFunction7isNerveEPK5Nerve)  /* 101d80 */
    *(.text._ZN2MR19makeMtxTransRotateYEPA4_fffff)  /* 101dac */
    . += 32;
    *(.text._ZNK16OceanSpherePoint10calcHeightEffff)  /* 101e3c */
    . = ALIGN(8192);
    *(.text._ZN2MR17isRailReachedGoalEPK9LiveActor)  /* 102000 */
    *(.text._ZNK10BezierRail10calcPosDirEPN9JGeometry5TVec3IfEES3_f)  /* 102008 */
    *(.text._ZNK15J3DAnmTevRegKey14getTevKonstRegEtP8_GXColor)  /* 102060 */
    . += 16;
    *(.text._ZNK9SnowFloor9drawLayerEl)  /* 10232c */
    . += 4;
    *(.text._ZN2MR16rotateQuatMomentEPN9JGeometry6TQuat4IfEERKNS0_5TVec3IfEE)  /* 1027a8 */
    . += 80;
    *(.text._ZN5Mario10setHeadVecERKN9JGeometry5TVec3IfEE)  /* 1029a4 */
    . += 4;
    *(.text.__wrap__ZN12J3DMtxBuffer21calcWeightEnvelopeMtxEv)  /* 1029cc */
    . += 8;
    *(.text._ZN14J2DGrafContext8setColorEN8JUtility6TColorES1_S1_S1_)  /* 102c00 */
    . += 28;
    *(.text._Z10JPACalcEnvP18JPAEmitterWorkDataP15JPABaseParticle)  /* 102ce0 */
    . += 4;
    *(.text._ZNK4Halo19isDistanceDisappearEv)  /* 102d04 */
    . += 44;
    *(.text._ZNK8WipeRing9isWipeOutEv)  /* 102e34 */
    . += 4;
    *(.text._ZN13SceneFunction27executeCalcViewAndEntryListEv)  /* 102e44 */
    . += 24;
    *(.text._ZNK21DrawBufferShapeDrawer4drawEv.part.0)  /* 102ec0 */
    *(.text._ZN16StarPointerPeekZ16drawSyncCallbackEt)  /* 103048 */
    . += 32;
    *(.text._ZN2MR15getSubPadStickYEl)  /* 103184 */
    . += 16;
    *(.text._ZN19ClippingActorHolder15setTypeToSphereEP9LiveActorfPKN9JGeometry5TVec3IfEE)  /* 1031a8 */
    . += 24;
    *(.text._ZN16DesertMovingLand7exeWaitEv)  /* 1031e8 */
    . += 92;
    *(.text._ZN5Mario16isIgnoreTriangleEPK8Triangle)  /* 1032e0 */
    . += 132;
    *(.text.C3D_FrameEnd)  /* 1033b8 */
    . += 220;
    *(.text._ZN12ModelManager8calcViewEv)  /* 103664 */
    . += 28;
    *(.text._ZN13LightFunction18loadPointLightInfoEPK14PointLightInfo)  /* 10369c */
    . += 12;
    *(.text._ZNK8JMapInfo17findElementBinaryEPKcS1_)  /* 1036ac */
    *(.text._ZN16AudSystemWrapper8movementEv)  /* 1037e0 */
    . += 4;
    *(.text._ZN25AudSystemVolumeController19setSeVolumeSetLevelEl)  /* 1037fc */
    . += 20;
    *(.text._ZN12_GLOBAL__N_1L14classifySphereERK16HostGfxTransformPA5_A4_KfmPS3_PmPfPKh)  /* 103884 */
    . += 20;
    *(.text._ZN2MR23isPlayerBindedBigBubbleEv)  /* 103af4 */
    *(.text._ZN21CamTranslatorParallel8setParamEPK16CameraParamChunk)  /* 103b1c */
    *(.text._ZN11MeterLayout7controlEv)  /* 103b74 */
    . += 72;
    *(.text._ZL11isAnotherOnPK11MarioModulePKc)  /* 103ca0 */
    *(.text._ZNK11MarioModule10calcAngleDERKN9JGeometry5TVec3IfEE)  /* 103ce4 */
    . += 48;
    *(.text._ZN6JAISeq7mixOut_ERK14JASSoundParams16JAISoundActivity)  /* 103dc8 */
    . += 420;
    *(.text._ZNK10MarioActor15getGravityLevelEv)  /* 1040d4 */
    . += 8;
    *(.text._ZN2MR14isWaterPolygonEPK8Triangle)  /* 1040e4 */
    . += 4;
    *(.text._ZN16ProjectionMapSky17calcAndSetBaseMtxEv)  /* 10414c */
    *(.text._dtoa_r)  /* 104180 */
    . += 1896;
    *(.text._ZNK12NrvFlipPanel17FlipPanelNrvFront7executeEP5Spine)  /* 105d08 */
    *(.text._ZNK16DiskTorusGravity20calcOwnGravityVectorEPN9JGeometry5TVec3IfEEPfRKS2_)  /* 105d10 */
    . += 236;
    *(.text._ZN5Gesso11tryDPDSwoonEv)  /* 106030 */
    . += 32;
    *(.text._ZN5Mario12isActiveTaskEMS_FbmE)  /* 1060e4 */
    *(.text._ZN12ModelManager17writeMaterialAnmsEPKb)  /* 106154 */
    . += 224;
    *(.text._ZN18NameObjExecuteInfo36executeRequirementDisconnectMovementEv)  /* 1067e8 */
    *(.text._ZN11CameraCover8movementEv)  /* 1067f8 */
    *(.text._ZN11AnmModelObj7controlEv)  /* 1068a4 */
    *(.text._ZN12EffectKeeper13createEmitterEPKc)  /* 1068a8 */
    . += 16;
    *(.text._ZN21AnimationRandomPlayer7exePlayEv)  /* 1068d8 */
    . += 4;
    *(.text._ZN6Binder4bindERKN9JGeometry5TVec3IfEE)  /* 106960 */
    . += 2868;
    *(.text._Z23rvlNativeLoadPointLightPK14PointLightInfo)  /* 1078d4 */
    . += 48;
    *(.text._ZNK10NrvUFOBase14UFOBaseNrvWait7executeEP5Spine)  /* 107ab0 */
    *(.text._ZN6Rabbit7controlEv)  /* 107aec */
    . += 12;
    *(.text._ZN12_GLOBAL__N_1L15basePlaneTypeXYEPA4_fff)  /* 107b98 */
    *(.text._ZN12EffectKeeper13syncEffectBckEP12MultiEmitter)  /* 107be4 */
    . += 48;
    *(.text._ZN2MR12faceToVectorEPN9JGeometry6TQuat4IfEENS0_5TVec3IfEEf)  /* 107d0c */
    *(.text._ZN16SystemWipeHolder8calcAnimEv)  /* 107de0 */
    . += 72;
    *(.text.checkHeadphones)  /* 107e80 */
    . = ALIGN(8192);
    *(.text._ZNK13CameraManGame18isInterpolationOffEv)  /* 108000 */
    . += 12;
    *(.text._ZN10MarioMeter12setLifeCountEl)  /* 108080 */
    . += 4;
    *(.text._ZN13TurnJointCtrl22updateJointMtxCallBackEPN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEERKNS_4CtrlE)  /* 1080a0 */
    . += 92;
    *(.text._ZNK5Mario23isNotReflectGlassGroundEv)  /* 10852c */
    *(.text._ZN10MarioActor16stopCommonEffectEPKc)  /* 108678 */
    . += 172;
    *(.text._ZN2MR26isConnectToDrawTemporarilyEPK7NameObj)  /* 108790 */
    . += 4;
    *(.text._ZN15J3DMtxCalcNoAnmI27J3DMtxCalcCalcTransformMaya24J3DMtxCalcJ3DSysInitMayaE4initERK3VecRA3_A4_Kf)  /* 1087e0 */
    . += 4;
    *(.text._Z17rvlNativeSnapshotP8J3DModelt)  /* 1087f0 */
    . += 16;
    *(.text._ZN2MR4signEf)  /* 108a2c */
    *(.text._ZN14BenefitItemObj7controlEv)  /* 108a60 */
    . += 148;
    *(.text._ZNK22NrvAstroCountDownPlate26AstroCountDownPlateNrvDead7executeEP5Spine)  /* 108ca0 */
    . += 8;
    *(.text._ZN9BrightSun7controlEv)  /* 108d40 */
    . += 60;
    *(.text._ZN2MR20getStarPieceDirectorEv)  /* 108f08 */
    . += 20;
    *(.text._ZN2MR17isShadowProjectedEPK9LiveActorPKc)  /* 108f30 */
    . += 40;
    *(.text.PSMTXCopy)  /* 108f68 */
    *(.text._ZNK25GameSystemSceneController22getNameObjListExecutorEv)  /* 108f98 */
    *(.text._ZNK25GameSystemSceneController17getSceneObjHolderEv)  /* 108fa4 */
    *(.text._ZN2MR17getSceneObjHolderEv)  /* 108fb0 */
    *(.text._ZN2MR15isActorOnPlayerEPK9LiveActor)  /* 108fc4 */
    *(.text._ZNK8JMapInfo12getValueFastEiiPm)  /* 108fc8 */
    . += 28;
    *(.text._ZNK10MarioActor21getHighPriorityTargetEv.part.0)  /* 109068 */
    . += 40;
    *(.text._ZNK18CameraTargetPlayer16getGravityVectorEv)  /* 109138 */
    . += 4;
    *(.text.vblankThread)  /* 109144 */
    . += 48;
    *(.text._ZNK20GameEventFlagChecker4isOnEPKc)  /* 109200 */
    *(.text._ZNK15JAUStdSoundInfo9getSeInfoE10JAISoundIDP5JAISe)  /* 10926c */
    . += 4;
    *(.text._ZN12_GLOBAL__N_1L7getNextEP7JPANodeI15JPABaseParticleE)  /* 1092ec */
    . += 4;
    *(.text._ZN2MR38hasPowerStarInCurrentStageWithDeclarerEPKcl)  /* 1092f8 */
    . += 8;
    *(.text._ZN2MR8getTakenEPK9LiveActor)  /* 109304 */
    *(.text._ZN2MR9getCamPosEv)  /* 109314 */
    . += 104;
    *(.text._Z20JPACalcClrIdxReverseP18JPAEmitterWorkDataP15JPABaseParticle)  /* 1093e8 */
    . += 68;
    *(.text._ZNK10MarioActor21selectNotHomingSensorEPK9HitSensor)  /* 10947c */
    . += 12;
    *(.text._ZN2MR40tryTalkNearPlayerAtEndAndStartTalkActionEP8NPCActor)  /* 1094cc */
    *(.text._ZNK13JAUSoundTable7getDataE10JAISoundID)  /* 1094e4 */
    . += 80;
    *(.text._ZN2MR12isWipeActiveEv)  /* 1095c0 */
    . += 96;
    *(.text._ZNK21GameEventFlagAccessor13getGalaxyNameEv)  /* 109650 */
    . += 24;
    *(.text._ZNK15NrvAstroDomeSky19AstroDomeSkyNrvHide7executeEP5Spine)  /* 109674 */
    *(.text.__get_handle)  /* 1096cc */
    . += 68;
    *(.text._ZN2MR13isGreaterStepEPK9LiveActorl)  /* 109768 */
    . += 8;
    *(.text._ZN12_GLOBAL__N_1L9hitSphereEPK7KCLFilePK12KC_PrismDataffbRKNS_9DistancesEPfPh)  /* 109798 */
    *(.text._ZN11PlantMember11animControlEP10PlantGroup)  /* 109a48 */
    . += 16;
    *(.text._ZNK11MarioModule9isStickOnEv)  /* 109adc */
    . += 4;
    *(.text._ZN10MarioActor13updateScouterEv)  /* 109b08 */
    . += 24;
    *(.text.rbtree_insert)  /* 109d08 */
    *(.text._ZN2MR28setDefaultViewportAndScissorEv)  /* 109d10 */
    *(.text.hostGfxArenaUse)  /* 109d14 */
    . += 20;
    *(.text._ZN2MR26createAreaPolygonListArrayEP8TrianglemPN9JGeometry5TVec3IfEEm)  /* 109da0 */
    . += 4;
    *(.text._ZNK20ImageEffectStateImpl17StateDepthOfField9getEffectEv)  /* 109de4 */
    . += 48;
    *(.text._ZN18CustomTagProcessor15exePictureGroupEPN4nw4r2ut4RectERK23MessageEditorMessageTagPNS1_12PrintContextIwEE)  /* 109e28 */
    . = ALIGN(8192);
    *(.text._ZN19CamKarikariEffector6updateEP9CameraMan)  /* 10a000 */
    . += 96;
    *(.text.hostGfxArenaIsKept)  /* 10a748 */
    . += 44;
    *(.text._ZN6Butler17messageBranchFuncEm)  /* 10a788 */
    . += 44;
    *(.text._ZNK21KeyCamAnmDataAccessor5get3fEfmm)  /* 10a7f8 */
    . += 20;
    *(.text._ZN12_GLOBAL__N_1L10sendVertexERKN9JGeometry5TVec3IfEES4_S4_ffmff)  /* 10a8d0 */
    . += 100;
    *(.text._ZN15ClipAreaMovable7controlEv)  /* 10a9b4 */
    . += 56;
    *(.text._ZN20ImageEffectStateImpl16StateBloomNormal6updateEv)  /* 10aa24 */
    . += 4;
    *(.text._ZN2MR12isNearPlayerERKN9JGeometry5TVec3IfEEf)  /* 10abec */
    . += 108;
    *(.text._ZN6JPA3DS5flushEv)  /* 10acc8 */
    . += 52;
    *(.text._ZNK4nw4r2ut6detail11ResFontBase9GetAscentEv)  /* 10ad34 */
    . += 12;
    *(.text._ZN8JAISeMgr6newSe_Eim)  /* 10ad4c */
    . += 28;
    *(.text._ZNK13NrvTripodBoss22TripodBossNrvNonActive7executeEP5Spine)  /* 10ade0 */
    *(.text._ZN6TDDraw27drawNativeTexturedTrianglesEPKN9JGeometry5TVec3IfEEPKNS0_5TVec2IfEEPKmPKvttmSC_mthhhmmmm)  /* 10ade4 */
    . += 248;
    *(.text._ZN17AudAnmSoundObject14startAnimSoundERKN9JGeometry5TVec3IfEEfP15JAISoundStarter)  /* 10b348 */
    . += 264;
    *(.text._Z13JPALoadTexAnmP18JPAEmitterWorkDataP15JPABaseParticle)  /* 10b698 */
    . += 40;
    *(.text._ZN2MR17getPlayerFrontVecEPN9JGeometry5TVec3IfEE)  /* 10b71c */
    . += 16;
    *(.text._ZN15FloaterFunction21isExistSpeedUpLandingEPKc)  /* 10b754 */
    . += 92;
    *(.text._ZN14CameraDirector14calcSubjectiveEv)  /* 10b7c0 */
    . += 12;
    *(.text._ZN9UFOKinoko7controlEv)  /* 10bf5c */
    . = ALIGN(8192);
    *(.text._ZNK10MarioActor12drawIndirectEv)  /* 10c000 */
    . += 32;
    *(.text._ZNK16AreaFormCylinder10isInVolumeERKN9JGeometry5TVec3IfEE)  /* 10c0e8 */
    . += 8;
    *(.text._ZN18CubeGravityCreator10getGravityEv)  /* 10c208 */
    . += 4;
    *(.text._ZN7FireBar15updateHitSensorEP9HitSensor)  /* 10c214 */
    . += 24;
    *(.text._ZNK15NrvQuestionCoin12HostTypeWait7executeEP5Spine)  /* 10c420 */
    . += 124;
    *(.text._ZN17AudAnmSoundObject10getSoundIDEPK22JAUSoundAnimationSoundRKN9JGeometry5TVec3IfEEf)  /* 10c4a0 */
    . += 696;
    *(.text._ZN2MR17isNearAngleRadianERKN9JGeometry5TVec3IfEES4_f)  /* 10c900 */
    . += 4;
    *(.text._ZN2MR13tmpMtxRotZRadEf)  /* 10caa4 */
    . += 12;
    *(.text._ZN5Mario13updateOnimasuEv)  /* 10cb34 */
    . += 68;
    *(.text._ZNK25GameSystemSceneController21isExistSceneObjHolderEv)  /* 10d780 */
    *(.text._ZN9WaterInfo5clearEv)  /* 10d79c */
    . += 8;
    *(.text._ZNK7BckCtrl4findEPKc)  /* 10d80c */
    . += 108;
    *(.text._ZN12J3DFrameCtrl6updateEv)  /* 10d930 */
    . += 12;
    *(.text._ZN11CameraTower12calcIdealPosEv)  /* 10dbfc */
    *(.text._ZN11BatteryInfo10exeEnoughtEv)  /* 10de40 */
    . += 80;
    *(.text._ZNK16MapPartsFunction6isStepEl)  /* 10df28 */
    . = ALIGN(8192);
    *(.text.beginDraw)  /* 10e000 */
    *(.text.do_insert)  /* 1105cc */
    *(.text._ZN14JASSoundParams7combineERKS_S1_)  /* 110764 */
    . += 60;
    *(.text._ZN16JAUSoundAnimator20updateSoundLifeTime_Eff)  /* 110800 */
    . += 20;
    *(.text._ZNK17AstroDomeBlueStar12isActiveBindEv)  /* 1109f0 */
    . += 20;
    *(.text._ZN9LiveActor14receiveMessageEmP9HitSensorS1_)  /* 110a94 */
    *(.text.osGetTime)  /* 110bf4 */
    . += 4;
    *(.text._ZN2MR14isValidSwitchAEPK9LiveActor)  /* 110ce4 */
    *(.text._ZNK15JAUStdSoundInfo11getPriorityE10JAISoundID)  /* 110cf4 */
    . += 24;
    *(.text._ZNK19OceanRingPartDrawer11drawDynamicEv)  /* 110d74 */
    . += 40;
    *(.text._ZN19CamTranslatorFollow8setParamEPK16CameraParamChunk)  /* 1115b0 */
    . += 36;
    *(.text._ZN15CamHeliEffector6updateEP9CameraMan)  /* 111604 */
    . += 84;
    *(.text._ZN16KCollisionServer11checkArea3DEP4FxyzS1_PP12KC_PrismDatam)  /* 111b0c */
    . = ALIGN(8192);
    *(.text._ZN8NPCActor7controlEv)  /* 112000 */
    . += 84;
    *(.text._ZNK15CameraTargetMtx11getPositionEv)  /* 112148 */
    . += 4;
    *(.text._ZNK15CameraTargetMtx11getLastMoveEv)  /* 112154 */
    . += 4;
    *(.text._ZN13MarioAnimator6changeEPKc)  /* 112160 */
    . += 16;
    *(.text._ZNK10WPadButton12testTriggerBEv)  /* 112184 */
    . += 16;
    *(.text._ZN3Sky8calcAnimEv)  /* 1121a4 */
    . += 4;
    *(.text.C3D_FrameSplit)  /* 1121e4 */
    . += 8;
    *(.text._ZN5Mario8addTransERKN9JGeometry5TVec3IfEEPKc)  /* 112244 */
    . += 20;
    *(.text._ZN2MR33isStageStateScenarioOpeningCameraEv)  /* 112330 */
    *(.text._ZNK9GameScene27isExecScenarioOpeningCameraEv)  /* 112334 */
    *(.text._ZNK5Mario17isEnableSlopeMoveEv)  /* 112340 */
    *(.text._ZN19J2DOrthoGraphSimpleC2Ev)  /* 1123c4 */
    . += 20;
    *(.text._ZL11pollStreamsPv)  /* 1124a8 */
    . += 36;
    *(.text._ZNK14NrvCoinCounter18CoinCounterNrvHide7executeEP5Spine)  /* 112528 */
    . += 28;
    *(.text._ZNK12AudSoundInfo11isFanfareSeE10JAISoundID)  /* 112570 */
    *(.text._ZN11AudRemixMgr6updateEv)  /* 1125b4 */
    *(.text._ZN8JAISound14calc_JAISound_Ev)  /* 1125bc */
    *(.text._ZNK2MR10FunctorV0MIPK19TrapezeRopeDrawInitMS1_KFvvEEclEv)  /* 112864 */
    . += 64;
    *(.text._ZN2MR11offCalcAnimEP9LiveActor)  /* 1128c4 */
    *(.text._ZN5Mario15resetSleepTimerEv)  /* 1128d0 */
    . += 32;
    *(.text._ZNK11NrvBallRail15BallRailNrvWait7executeEP5Spine)  /* 112924 */
    *(.text._ZN2MR21checkHitSegmentSphereERKN9JGeometry5TVec3IfEES4_S4_fPS2_)  /* 112964 */
    . += 92;
    *(.text._ZN13CameraManGame14applyParameterEv)  /* 112b34 */
    . += 44;
    *(.text._ZN2MR18setBckFrameAndStopEPK9LiveActorf)  /* 112d48 */
    *(.text._ZN8Kabokuri17calcAndSetBaseMtxEv)  /* 112d80 */
    *(.text._ZN4nw4r3lyt7TextBox8DrawSelfERKNS0_8DrawInfoE)  /* 112ddc */
    . += 296;
    *(.text._ZN10MarioActor14calcSpinEffectEv)  /* 113084 */
    . += 76;
    *(.text._ZN13EventFunction19getStageStateKeeperEv)  /* 1131a4 */
    . += 8;
    *(.text._ZNK12NrvAirBubble16AirBubbleNrvMove7executeEP5Spine)  /* 1131c4 */
    *(.text._ZN12_GLOBAL__N_1L13makeFaceStateEPv8_GXColorS1_h)  /* 1131cc */
    *(.text._ZN2MR24turnDirectionAndGravityHEP9LiveActorRKN9JGeometry5TVec3IfEEff)  /* 1132a0 */
    . += 8;
    *(.text._Z18rvlNativeFarPacketP14J3DShapePacketPK14ActorLightInfo)  /* 1134a0 */
    . += 28;
    *(.text._ZNK4Rock13isBreakByWallEv)  /* 113d00 */
    . += 36;
    *(.text._ZN15ScreenPreserver14captureIfAllowEv)  /* 113da0 */
    *(.text.__udivmoddi4)  /* 113dac */
    . += 104;
    *(.text._ZN2MR20getCollisionDirectorEv)  /* 113f44 */
    *(.text._ZN2MR17getSoundCodeIndexERK12JMapInfoIter)  /* 113f58 */
    . = ALIGN(8192);
    *(.text._ZN4nw4r3lyt7Picture8DrawSelfERKNS0_8DrawInfoE)  /* 114000 */
    . += 64;
    *(.text.__wrap__ZN26CollisionCategorizedKeeper16checkStrikePointERKN9JGeometry5TVec3IfEEP7HitInfo)  /* 1140e0 */
    . += 152;
    *(.text._ZNK10MarioActor21getFloorMaterialIndexEm)  /* 11433c */
    . += 16;
    *(.text._ZN14AudSoundObject17modifySe_TakezawaEP14JAISoundHandlell)  /* 114560 */
    *(.text._ZN10XanimeCore29calcScaleBlendMayaNoTransformERKN9JGeometry5TVec3IfEES4_)  /* 115160 */
    . += 120;
    *(.text._Z17rvlIsFarFromAreasPKcRKN9JGeometry5TVec3IfEEf)  /* 115390 */
    *(.text._ZNK13HanachanParts16getCommonGravityEv)  /* 1154c4 */
    . += 100;
    *(.text._ZN11MapObjActor7exeMoveEv)  /* 1155c0 */
    . += 384;
    *(.text._ZNK6Teresa6isShayEv)  /* 1157b4 */
    . += 84;
    *(.text._ZNK19DemoCastGroupHolder13findCastGroupEPKc)  /* 1158ac */
    . += 456;
    *(.text._ZN10MarioActor20updateTransForCameraEv)  /* 115ad4 */
    . += 4;
    *(.text._ZNK20NrvMechanicKoopaMini21HostTypeNrvWalkOnRail7executeEP5Spine)  /* 115c94 */
    . += 112;
    *(.text._ZN2MR21isJudgedToClipFrustumERKN9JGeometry5TVec3IfEEf)  /* 115d0c */
    . += 16;
    *(.text._ZN2MR29isStageStatePowerStarAppearedEv)  /* 115d44 */
    . += 44;
    *(.text._ZN15WaterAreaHolder8movementEv)  /* 115d80 */
    . += 40;
    *(.text._ZN16CamTranslatorFix8setParamEPK16CameraParamChunk)  /* 115e84 */
    . += 56;
    *(.text._ZN2MR33getSceneNameObjMovementControllerEv)  /* 115f40 */
    . += 4;
    *(.text._ZNK8WipeFade8isWipeInEv)  /* 115f58 */
    . += 440;
    *(.text._ZL11buildHalves4TermS_S_S_mbmbP4Half.isra.0)  /* 116134 */
    . = ALIGN(8192);
    *(.text._ZN19SwitchWatcherHolder8movementEv)  /* 118000 */
    . += 4;
    *(.text._ZN13SwitchWatcher11checkSwitchEP19SwitchEventListenermb)  /* 118038 */
    . += 44;
    *(.text._ZN2MR10isTalkNoneEPK15TalkMessageCtrl)  /* 1180ec */
    *(.text._ZN9SignBoard7controlEv)  /* 1180fc */
    *(.text._ZNK16KCollisionServer14getEdgeNormal3EPK12KC_PrismData)  /* 118100 */
    . += 12;
    *(.text._ZNK8ClipArea10getBaseMtxEv)  /* 118124 */
    *(.text._ZN2MR14isCorePadSwingEl)  /* 11812c */
    *(.text._ZNK11CubeGravity17calcCornerGravityERKN9JGeometry5TVec3IfEElPS2_Pf)  /* 118140 */
    . += 64;
    *(.text._ZNK13MarioAnimator21isWalkOrWaitingMotionEv)  /* 118364 */
    . += 4;
    *(.text._ZN12EffectKeeper16deleteEmitterAllEv)  /* 118410 */
    . += 88;
    *(.text._ZN16JAUSoundAnimator17modifySoundParamsEP14JASSoundParamsPK22JAUSoundAnimationSoundf)  /* 118494 */
    . += 144;
    *(.text._ZN17MainLoopFramework11beginRenderEv)  /* 1185c4 */
    . += 116;
    *(.text._ZNK15NrvElectricBall12HostTypeMove7executeEP5Spine)  /* 118784 */
    *(.text._ZN14BeeFlowerHover7controlEv)  /* 118788 */
    . += 48;
    *(.text._ZNK12AudSoundInfo17isLimitNumPlayingE10JAISoundID)  /* 118a20 */
    *(.text._ZN8JASTrack9writePortEmt)  /* 118a78 */
    . += 76;
    *(.text._ZN4Fish11exeApproachEv)  /* 118afc */
    . += 80;
    *(.text._ZN2MR13calcNerveRateEPK9LiveActorl)  /* 118d24 */
    . += 92;
    *(.text._ZN6JPA3DS9takeStatsERmS0_S0_)  /* 118de0 */
    *(.text._ZN13CameraContext19updateProjectionMtxEv)  /* 118e28 */
    . += 84;
    *(.text._ZN4nw4r3lyt12_GLOBAL__N_1L13GetLTTexCoordEPNS_4math4VEC2ERKNS0_4SizeES7_h.isra.0)  /* 118fcc */
    *(.text._ZN6Rabbit10updateJumpEv)  /* 1190b8 */
    . += 96;
    *(.text._ZNK16SystemWipeHolder4drawEv)  /* 119244 */
    *(.text._ZNK8ClipArea4drawEv)  /* 1192bc */
    *(.text._ZN6Teresa12tryHideWaterEv)  /* 11937c */
    . += 36;
    *(.text.GX_ProcessCommandList)  /* 119484 */
    . += 36;
    *(.text._ZNK11BloomEffect20getIntensity2DefaultEv)  /* 119524 */
    . += 8;
    *(.text._ZNK11OceanSphere22getPlanePointLeftLowerEii)  /* 119534 */
    . += 120;
    *(.text._ZN16TamakoroTutorial8exeFirstEv)  /* 119688 */
    *(.text._ZN2MR24executeOnWelcomeAndRetryEv)  /* 1197dc */
    . += 56;
    *(.text._ZL13nearestInPartRK8RailPartRKN9JGeometry5TVec3IfEEPf)  /* 119824 */
    *(.text.drawDirect)  /* 1198a0 */
    . = ALIGN(8192);
    *(.text.__wrap__ZN2MR27disconnectToDrawTemporarilyEP7NameObj)  /* 11a000 */
    . += 16;
    *(.text._ZN16SkeletalFishBaby17calcAndSetBaseMtxEv)  /* 11a070 */
    . += 92;
    *(.text._ZNK2MR10FunctorV0MIPK14SwingRopeGroupMS1_KFvvEEclEv)  /* 11a2f4 */
    *(.text._ZN21ActorPadAndCameraCtrl18updatePadAndCameraEPK25ActorPadAndCameraCtrlInfo)  /* 11a314 */
    . += 80;
    *(.text._ZN12_GLOBAL__N_1L10boxOutsideEPKffPA4_S0_fPKh)  /* 11a420 */
    . += 44;
    *(.text._Z13rvlNativeBendRK7RvlLensR13RvlNativeDrawm)  /* 11a4c0 */
    . += 144;
    *(.text._ZL11isFloorOnlyPK5MarioRKN9JGeometry5TVec3IfEEfS6_f)  /* 11b068 */
    . += 12;
    *(.text._ZN10MarioActor16calcViewAndEntryEv)  /* 11b12c */
    . += 28;
    *(.text._ZN23TripodBossStepStartArea8movementEv)  /* 11b3b8 */
    *(.text._ZN12_GLOBAL__N_1L9newBoundsEbmRPNS_11GroupBoundsE.part.0.constprop.0)  /* 11b3ec */
    . += 80;
    *(.text._ZNK18ElectricRailMoving4drawEv)  /* 11b630 */
    *(.text._ZN10TripodBoss13clippingModelEv)  /* 11b760 */
    . += 100;
    *(.text._ZN5JAISe8prepare_Ev)  /* 11b8a0 */
    . += 8;
    *(.text._ZN2MR18getRailTotalLengthEPK9LiveActor)  /* 11b940 */
    . += 8;
    *(.text._ZN5Syati7exeWaitEv)  /* 11b950 */
    . += 20;
    *(.text._ZN5JAISe19prepare_getSeqData_Ev)  /* 11ba04 */
    . += 44;
    *(.text._ZN2MR13isGreaterStepEPK13NerveExecutorl)  /* 11ba98 */
    . += 4;
    *(.text._ZN9CameraMan8movementEv)  /* 11bac4 */
    *(.text._ZNK14CameraDirector18isSubjectiveCameraEv)  /* 11bb18 */
    . += 160;
    *(.text._ZN12JASTrackPort11writeImportEmt)  /* 11bbc0 */
    . += 8;
    *(.text._ZNK19LiveActorGroupArray9findGroupEPK9LiveActor)  /* 11bbe4 */
    . += 8;
    *(.text._ZNK10NrvSnowMan14SnowManNrvWait7executeEP5Spine)  /* 11bc7c */
    *(.text._ZN13BrightCamInfo5writeEtRKN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEERKNS0_12TProjection3INS0_9TMatrix44INS0_10SMatrix44CIfEEEEEERKNS0_5TVec3IfEESK_)  /* 11bc80 */
    . += 32;
    *(.text._ZN2MR12crossToPolarERKN9JGeometry5TVec3IfEES4_PfS5_S5_)  /* 11bd60 */
    . += 4;
    *(.text._ZN12TalkFunction26getBranchAstroGalaxyResultEt)  /* 11be04 */
    . += 20;
    *(.text._ZN2MR12setBaseTRMtxEP9LiveActorRKN9JGeometry6TQuat4IfEE)  /* 11be68 */
    . = ALIGN(8192);
    *(.text._ZNK28GameDataSomeScenarioAccessor12hasPowerStarEv)  /* 11c000 */
    . += 12;
    *(.text._ZN10MarioActor8control2Ev)  /* 11c024 */
    . += 4;
    *(.text.PSMTXQuat)  /* 11c1e8 */
    . += 20;
    *(.text._ZN26CollisionCategorizedKeeper15checkStrikeLineERKN9JGeometry5TVec3IfEES4_lPK24CollisionPartsFilterBasePK18TriangleFilterBase)  /* 11c2c8 */
    *(.text._ZNK8Triangle9getNormalEi)  /* 11c630 */
    . += 4;
    *(.text._ZN2MR21isStarPointerInScreenEl)  /* 11c644 */
    *(.text._ZN19StarPointerFunction22getStarPointerDirectorEv)  /* 11c668 */
    *(.text._ZNK17WaterCameraFilter4drawEv)  /* 11c680 */
    . += 20;
    *(.text._ZN13SceneFunction19executeMovementListEv)  /* 11c6bc */
    *(.text._ZN14JAUSoundObject7processEv)  /* 11c900 */
    *(.text._ZN15JAISoundHandles6setPosERKN9JGeometry5TVec3IfEE)  /* 11c918 */
    *(.text._ZN2MR17getResourceHolderEPK9LiveActor)  /* 11c970 */
    *(.text._ZN9PowerStar7exeWaitEv)  /* 11c980 */
    . += 16;
    *(.text._ZN2MR26getBindedFixReactionVectorEPK9LiveActor)  /* 11ca00 */
    . += 116;
    *(.text.C3D_StencilOp)  /* 11ca80 */
    . += 36;
    *(.text._ZNK5Mario17getCameraCubeCodeEv)  /* 11cac8 */
    *(.text._ZNK8ResTable10isExistResEPKc)  /* 11cb88 */
    . += 96;
    *(.text._ZN16CameraCharmedFix4calcEv)  /* 11cc3c */
    . += 36;
    *(.text._ZN18CustomTagProcessor7ProcessEtPN4nw4r2ut12PrintContextIwEE)  /* 11cf4c */
    . += 68;
    *(.text.PSMTXTransApply)  /* 11d100 */
    . += 12;
    *(.text._ZN5Mario12checkKeyLockEv)  /* 11d164 */
    . += 12;
    *(.text._ZN2MR18getSensorWithIndexEP9LiveActori)  /* 11d1ec */
    . += 4;
    *(.text._ZNK20NrvFlipPanelObserver24FlipPanelObserverNrvWait7executeEP5Spine)  /* 11d204 */
    . += 84;
    *(.text._ZN5Spine6updateEv)  /* 11d260 */
    *(.text._ZN15HitSensorKeeper6updateEv)  /* 11d304 */
    *(.text._ZN2MR18actorSoundMovementEP9LiveActor)  /* 11d33c */
    *(.text._ZNK10BezierRail24getCurrentCtrlPointIndexEfb)  /* 11d3e0 */
    . += 20;
    *(.text._ZN9WPadStick6updateEv)  /* 11d52c */
    . += 4;
    *(.text._Z17Dsp_Running_Checkv)  /* 11d6e8 */
    *(.text._ZNK12NrvStarPiece19HostTypeNrvRailMove7executeEP5Spine)  /* 11d704 */
    . += 24;
    *(.text.null_write)  /* 11d724 */
    *(.text.VISetBlack)  /* 11d72c */
    . += 28;
    *(.text._ZN12MultiEmitter7setRateEfl)  /* 11d754 */
    . += 4;
    *(.text._ZNK25KameckBeamCollisionFilter14isInvalidPartsEPK14CollisionParts)  /* 11d7d8 */
    . += 40;
    *(.text._ZN16GlaringLightArea8movementEv)  /* 11d860 */
    . += 80;
    *(.text._ZN8Hanachan17moveHeadAlongRailEf)  /* 11d91c */
    *(.text._ZN10XanimeCore21calcScaleBlendSpecialEv)  /* 11dac4 */
    . += 4;
    *(.text._ZN14ActorLightCtrl4copyEPKS_)  /* 11db5c */
    . += 4;
    *(.text._ZN10BallOpener7controlEv)  /* 11dbc0 */
    . += 4;
    *(.text._ZN18SimpleBreakableObj7controlEv)  /* 11dbc8 */
    . += 16;
    *(.text._ZN2MR16getPlayerBaseMtxEv)  /* 11dce0 */
    . += 64;
    *(.text._ZNK20ImageEffectStateImpl9StateNull9getEffectEv)  /* 11dd24 */
    *(.text._Z17modifyDiffFlagBrkPmPK15J3DAnmTevRegKeybPKc)  /* 11dd2c */
    *(.text._ZNK10NrvTrapeze14TrapezeNrvStop7executeEP5Spine)  /* 11ddd8 */
    . += 4;
    *(.text._ZN21SleepControllerHolder8movementEv)  /* 11dde4 */
    . += 12;
    *(.text._ZN2MR28calcNormalizedScreenPositionEPN9JGeometry5TVec3IfEERKS2_)  /* 11de20 */
    . += 132;
    *(.text._ZNK14GameDataHolder18canOnGameEventFlagEPKc)  /* 11df68 */
    . = ALIGN(8192);
    *(.text._ZNK8RailPart9getLengthEffi)  /* 11e000 */
    *(.text._ZN7MemPool13CoalesceRightEP8MemBlock)  /* 11e024 */
    . += 8;
    *(.text.fwrite)  /* 11e0b4 */
    . += 32;
    *(.text._ZN6Kuribo7controlEv)  /* 11e10c */
    *(.text._ZNK15BeamGoRoundBeam4drawEv)  /* 11e21c */
    . += 4;
    *(.text._ZN18CustomTagProcessor8CalcRectEPN4nw4r2ut4RectEtPNS1_12PrintContextIwEE)  /* 11e230 */
    . += 60;
    *(.text.__ieee754_acosf)  /* 11e3e0 */
    . += 28;
    *(.text.hostGfxArenaAlloc)  /* 11e660 */
    *(.text._ZN14LensFlareModel7controlEv)  /* 11e854 */
    . += 12;
    *(.text._ZNK19XanimeResourceTable14getSingleIndexEPKc)  /* 11e86c */
    . += 32;
    *(.text._fflush_r)  /* 11e908 */
    *(.text._ZN15J3DMtxCalcNoAnmI28J3DMtxCalcCalcTransformBasic25J3DMtxCalcJ3DSysInitBasicE4calcEv)  /* 11e9cc */
    . += 128;
    *(.text._ZN10MarioActor18calcAnimInMovementEv)  /* 11ea60 */
    . += 864;
    *(.text._ZN12XanimePlayer20updateBeforeMovementEv)  /* 11f280 */
    *(.text._ZN10MarioActor22updateBeeWingAnimationEv)  /* 11f320 */
    *(.text._ZN2MR21setClippingTypeSphereEP9LiveActorf)  /* 11f530 */
    *(.text._ZN5Mario16checkEnforceMoveEv)  /* 11f560 */
    . += 32;
    *(.text._ZN5Mario13powerAreaMoveEv)  /* 11f5a0 */
    . += 56;
    *(.text._ZNK14NrvRockCreator20RockCreatorNrvActive7executeEP5Spine)  /* 11f6d4 */
    . += 16;
    *(.text._ZN4nw4r3lyt18AnimTransformBasic7AnimateEmPNS0_4PaneE)  /* 11f764 */
    . += 40;
    *(.text._ZN20DynamicJointCtrlNode22updateJointMtxCallBackEPN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEERK19JointControllerInfo)  /* 11f9d0 */
    *(.text._ZN2MR22diffAngleAbsHorizontalERKN9JGeometry5TVec3IfEES4_S4_)  /* 11fae4 */
    . += 84;
    *(.text._ZN16SpinDriverCamera18updateTargetMatrixERKN9JGeometry5TVec3IfEES4_.part.0)  /* 11fb70 */
    *(.text._ZN6Takobo17calcAndSetBaseMtxEv)  /* 11fe4c */
    . += 20;
    *(.text._ZNK12NrvSandstorm21SandstormNrvNonActive7executeEP5Spine)  /* 11fed4 */
    *(.text._ZN15CollisionShadow13setUpdateFlagEv)  /* 11fedc */
    *(.text._ZN13J3DTexMtxInfo12setEffectMtxEPA4_f)  /* 11ff04 */
    . = ALIGN(8192);
    *(.text._ZN2MR8blendMtxEPA4_fS1_fS1_)  /* 120000 */
    *(.text._ZNK10MarioActor20selectWaterInOutRushEPK9HitSensor)  /* 1200a8 */
    . += 12;
    *(.text.__wrap__ZN5Mario14calcFrontFloorEv)  /* 1200c8 */
    . += 60;
    *(.text._ZN5Mario16checkPressDamageEv)  /* 1202c4 */
    . += 460;
    *(.text._ZN24PauseButtonCheckerInGame6updateEv)  /* 120820 */
    . += 212;
    *(.text._ZN10DemoRabbit7controlEv)  /* 120984 */
    . += 120;
    *(.text._ZN11JPAResource9calcFieldEP18JPAEmitterWorkDataP15JPABaseParticle)  /* 120a70 */
    . += 108;
    *(.text._ZN9RailRider10syncPosDirEv)  /* 120b28 */
    *(.text._ZNK16DrawBufferHolder7drawXluEl)  /* 120c64 */
    . += 40;
    *(.text._ZNK21LavaHomeSeesawRotator25isGoingToReachTargetAngleEv.part.0)  /* 120ca8 */
    *(.text._ZN21JointControlDelegatorI16SkeletalFishBabyE25calcJointMatrixAfterChildEPN9JGeometry10TPosition3INS2_9TMatrix34INS2_10SMatrix34CIfEEEEEERK19JointControllerInfo)  /* 120ecc */
    . += 52;
    *(.text._ZN11JPAFieldAir7prepareEP18JPAEmitterWorkDataP13JPAFieldBlock)  /* 120f60 */
    . += 48;
    *(.text._ZNK12LayoutHolder20isAnimationHashEqualEmm)  /* 121028 */
    . += 8;
    *(.text._ZNK33NrvFloaterFloatingForceTypeNormal21HostTypeMoveOffPlayer7executeEP5Spine)  /* 121058 */
    *(.text._ZN9StarPiece7exeFallEv)  /* 121060 */
    . += 56;
    *(.text.PSMTXScale)  /* 121440 */
    *(.text.PSMTXConcat)  /* 121478 */
    *(.text._ZN19ImageEffectDirector20setBloomNormalParamsEP15ImageEffectArea)  /* 121560 */
    . += 44;
    *(.text._ZN12_GLOBAL__N_1L8fitImageEPmRmS1_S1_S1_m.constprop.0)  /* 121600 */
    . += 132;
    *(.text._Z19JPADrawRotDirectionP18JPAEmitterWorkDataP15JPABaseParticle)  /* 12193c */
    . += 4;
    *(.text._ZN19StageSwitchFunction23offSwitchBySwitchIdInfoERK12SwitchIdInfo)  /* 121b20 */
    *(.text._ZNK21CaptureScreenDirector10getResTIMGEv)  /* 121be8 */
    *(.text._ZN6JPA3DS10loadPosMtxEPA4_Kf)  /* 121bf4 */
    . += 36;
    *(.text._ZN19NameObjListExecutor7drawXluEi)  /* 121c24 */
    *(.text._ZN16GlobalGravityObj8movementEv)  /* 121c2c */
    *(.text._Z19rvlNativeFarPrepareP8J3DModel)  /* 121c30 */
    . += 8;
    *(.text._ZN24TalkSupportPlayerWatcher6updateEv)  /* 121de8 */
    *(.text._ZN20GalaxyCometScheduler6updateEv)  /* 121e34 */
    . += 128;
    *(.text._ZN7Birikyu15tryStopPointingEv)  /* 121f14 */
    . = ALIGN(8192);
    *(.text._ZN15CameraLocalUtil6setPosEP9CameraManRKN9JGeometry5TVec3IfEE)  /* 122000 */
    . += 8;
    *(.text._ZNK14NrvValveSwitch18ValveSwitchNrvWait7executeEP5Spine)  /* 122028 */
    . += 48;
    *(.text._ZN9LiveActor8movementEv)  /* 122060 */
    . += 108;
    *(.text._ZN12J3DFrameCtrl9checkPassEf)  /* 1221ec */
    . += 28;
    *(.text._ZNK11MarioModule13getGravityVecEv)  /* 122514 */
    *(.text._ZN2MR22isPlayerElementModeBeeEv)  /* 122520 */
    *(.text._ZNK5Mario10isDamagingEv)  /* 122540 */
    . += 4;
    *(.text._ZN9StarPiece11exeRailMoveEv)  /* 1225f4 */
    . += 64;
    *(.text._ZN17MainLoopFramework8clearEfbE8_GXColor)  /* 122724 */
    *(.text.__wrap__ZN14LayoutCoreUtil17setTextBoxMessageEPN4nw4r3lyt7TextBoxEPKw)  /* 122734 */
    . += 12;
    *(.text._ZN21JointControlDelegatorI11BegomanBabyE25calcJointMatrixAfterChildEPN9JGeometry10TPosition3INS2_9TMatrix34INS2_10SMatrix34CIfEEEEEERK19JointControllerInfo)  /* 122768 */
    . += 28;
    *(.text._ZN2MR26getNextRailPointArg0NoInitEPK9LiveActorPf)  /* 1227e4 */
    . += 16;
    *(.text._ZN14AudSoundObject9writePortEP14JAISoundHandlemt)  /* 122834 */
    . += 68;
    *(.text._ZN15AudRhythmHolder8movementEv)  /* 122900 */
    . += 256;
    *(.text._ZN2MR27convertScreenPosToLayoutPosEPN9JGeometry5TVec2IfEERKS2_)  /* 122a20 */
    *(.text._ZN2MR17isNearAngleDegreeERKN9JGeometry5TVec3IfEES4_f)  /* 122ab0 */
    . += 68;
    *(.text._ZNK25GameDataTemporaryInGalaxy15getStarPieceNumEv)  /* 122b04 */
    . += 4;
    *(.text._ZN10CameraInfo7tryShowEv)  /* 122b24 */
    . += 64;
    *(.text._ZN6JPA3DS6vertexEfffff)  /* 122c20 */
    . += 92;
    *(.text._ZN15CameraLocalUtil6getPosEPK6Camera)  /* 1233c4 */
    *(.text._ZN2MR19getCameraInvViewMtxEv)  /* 1233d0 */
    . += 4;
    *(.text._ZN19GameSystemObjHolder19drawBeforeEndRenderEv)  /* 123404 */
    . += 8;
    *(.text._read_r)  /* 12341c */
    . += 20;
    *(.text._ZN18SimpleClipPartsObj7controlEv)  /* 1234c4 */
    *(.text._ZNK21KeyCamAnmDataAccessor7getFovyEf)  /* 123504 */
    . += 20;
    *(.text._ZN14JPABaseEmitter4initEP17JPAEmitterManagerP11JPAResource)  /* 123550 */
    *(.text._ZN9EyeBeamer7controlEv)  /* 123788 */
    *(.text._ZN4nw4r3lyt8Material14GetTevStageAryEv)  /* 1237c4 */
    . += 44;
    *(.text._ZN11ModelHolder9updateMtxEPA4_f)  /* 12386c */
    . += 184;
    *(.text._ZN6Binder21moveAlongHittedPlanesEPN9JGeometry5TVec3IfEES3_S3_RKS2_S5_P7HitInfomPb)  /* 12396c */
    *(.text._ZN2MR20isSensorPlayerOrRideEPK9HitSensor)  /* 123a90 */
    . = ALIGN(8192);
    *(.text._ZN16ShadowController15updateDirectionEv.part.0)  /* 124000 */
    . += 12;
    *(.text._ZN5Mario13beeMarioOnAirEv)  /* 12410c */
    *(.text._ZN12ElectricBall7controlEv)  /* 124a18 */
    . += 24;
    *(.text._ZNK20PlanetGravityManager22calcTotalGravityVectorEPN9JGeometry5TVec3IfEEP11GravityInfoRKS2_mm)  /* 124c80 */
    *(.text._ZNK22NrvAnimScaleController26AnimScaleControllerNrvStop7executeEP5Spine)  /* 124e7c */
    . += 4;
    *(.text._Z7loadPrjPK18JPAEmitterWorkDataPA4_Kf)  /* 124e84 */
    *(.text._ZN10MarioActor23calcViewWallShadowModelEv)  /* 124ea8 */
    . += 572;
    *(.text._ZN12_GLOBAL__N_1L9encodeFogERK10J3DFogInfoR12HostGfxState)  /* 1254f4 */
    . += 12;
    *(.text._ZN18DinoPackunEggShell7controlEv)  /* 125764 */
    . += 24;
    *(.text._ZN26GameEventFlagTableInstance8findFlagEPKc)  /* 12578c */
    . += 28;
    *(.text._ZN13MarioAnimator14addRumblePowerEfm)  /* 12583c */
    . += 44;
    *(.text._ZN17StarPointerLayout7controlEv)  /* 125880 */
    . += 48;
    *(.text._ZN2MR22hideModelAndOnCalcAnimEP9LiveActor)  /* 125c44 */
    . += 4;
    *(.text._ZNK20ShadowControllerList13getControllerEm)  /* 125cd8 */
    *(.text._ZN2MR22getPlayerMovementTimerEv)  /* 125ce4 */
    *(.text._ZN2MR19getZonePlacementMtxEl)  /* 125cf8 */
    . += 40;
    *(.text._ZN10MarioActor16decideShadowModeEv)  /* 125d44 */
    . = ALIGN(8192);
    *(.text._ZN10MarioActor17calcAndSetBaseMtxEv.part.0)  /* 126000 */
    . += 2344;
    *(.text._ZN17GameEventFlagIter6goNextEv)  /* 127b68 */
    . += 8;
    *(.text._ZN10MarioMeter19requestPlayerMovingEv)  /* 127b84 */
    . += 4;
    *(.text._ZN17AudAnmSoundObject15updateAnimSoundEfRKN9JGeometry5TVec3IfEEP15JAISoundStarter)  /* 127ba4 */
    . = ALIGN(8192);
    *(.text.__wrap__ZN14JPABaseEmitter14createParticleEv)  /* 128000 */
    . += 32;
    *(.text._ZNK11MarioModule13isSlipPolygonEPK8Triangle)  /* 128390 */
    . += 460;
    *(.text._ZN7UFOBase17calcAndSetBaseMtxEv)  /* 128638 */
    . += 216;
    *(.text._ZN2MR24calcVelocityMoveToTargetEPN9JGeometry5TVec3IfEEPK9LiveActorRKS2_f)  /* 128788 */
    . += 48;
    *(.text._ZNK10MarioActor10isSleepingEv)  /* 128804 */
    *(.text._ZN5Mario20updateBrakeAnimationEv)  /* 128838 */
    . += 20;
    *(.text._ZN4nw4r2ut14TextWriterBaseIwE18CalcStringRectImplEPNS0_4RectEPKwi)  /* 1289f0 */
    *(.text._ZN19CameraHeightArrange12calcWatchPosEP15CameraTargetObj)  /* 128ac0 */
    . += 28;
    *(.text._ZN12AreaFormCube11getBaseSizeEv)  /* 128ba4 */
    *(.text._ZN11MarioAccess17isTeresaDisappearEv)  /* 128bb0 */
    . += 20;
    *(.text._ZNK10MarioActor12getModelDataEv)  /* 128c08 */
    *(.text._ZN13TurnJointCtrl26updateJointMtxCallBackFaceEPN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEERK19JointControllerInfo)  /* 128c20 */
    *(.text._ZN11JPAResource6calc_pEP18JPAEmitterWorkDataP15JPABaseParticle)  /* 128c28 */
    . += 28;
    *(.text._ZN12_GLOBAL__N_1L20drawOceanSphereGlintElPv8_GXColorS1_S1_h)  /* 128c90 */
    . += 68;
    *(.text._ZN2MR19isNoEntryDrawBufferEPK9LiveActor)  /* 128e60 */
    *(.text.C3D_DepthTest)  /* 128e68 */
    . += 24;
    *(.text._ZN2MR24adjustmentRailCoordSpeedEP9LiveActorff)  /* 128eac */
    . += 64;
    *(.text.__ssprint_r)  /* 128f60 */
    *(.text._ZN12CameraFollow8setParamEfffffb)  /* 129004 */
    . += 12;
    *(.text._ZNK10MarioActor10isPunchingEv)  /* 12902c */
    . += 20;
    *(.text._Z18JPACalcTexIdxMergeP18JPAEmitterWorkDataP15JPABaseParticle)  /* 129128 */
    *(.text._ZN7JASCalc8imixcopyEPKsS1_Psm)  /* 129180 */
    . += 120;
    *(.text.hostGfxDrawFilled)  /* 129224 */
    *(.text._ZN9NoteFairy7exeHideEv)  /* 129268 */
    . += 92;
    *(.text._ZN26MessageTagSkipTagProcessor8CalcRectEPN4nw4r2ut4RectEtPNS1_12PrintContextIwEE)  /* 1293b0 */
    . += 4;
    *(.text._ZN21ClippingActorInfoList3addEP17ClippingActorInfo)  /* 1293e0 */
    *(.text._ZN8Kabokuri7controlEv)  /* 1293f8 */
    . += 48;
    *(.text._ZNK14TriggerChecker12getOnTriggerEv)  /* 12948c */
    . += 60;
    *(.text.C3D_TexInitWithParams)  /* 1294dc */
    . += 24;
    *(.text._ZNK9RailRider27getCurrentPointArgS32NoInitEPKcPl)  /* 129784 */
    . += 36;
    *(.text._ZN25AudSystemVolumeController6updateEv)  /* 129824 */
    . += 12;
    *(.text._ZN2MR16isNearPlayerPoseEPK9LiveActorff)  /* 129858 */
    . += 16;
    *(.text._ZNK10BezierRail12normalizePosEfi)  /* 129960 */
    . += 32;
    *(.text._ZN16AudSeStrategyMgr14deleteStrategyEP16JAISoundStrategyI5JAISeE)  /* 129a50 */
    . += 80;
    *(.text._ZN2MR29setClippingRangeIncludeShadowEP9LiveActorPN9JGeometry5TVec3IfEEf)  /* 129ae0 */
    *(.text._ZN5Metbo7controlEv)  /* 129b44 */
    . += 48;
    *(.text.__malloc_update_mallinfo)  /* 129c5c */
    . += 12;
    *(.text._ZN7Rosetta7controlEv)  /* 129cec */
    *(.text._ZN10CameraAnim7loadBinEPh)  /* 129e34 */
    . = ALIGN(8192);
    *(.text._ZNK14PlayTimerScene16isEndGlobalTimerEv)  /* 12a000 */
    . += 100;
    *(.text._ZN5Mario13updateOnWaterEv)  /* 12a0a4 */
    . += 84;
    *(.text._ZN2MR13moveRailRiderEP9LiveActor)  /* 12a250 */
    *(.text._ZNK9RailRider14getNextPointNoEv)  /* 12a258 */
    . += 16;
    *(.text._ZN12TreasureSpot7controlEv)  /* 12a2c4 */
    *(.text._ZN12_GLOBAL__N_1L11decorHiddenEP14J3DShapePacketP8J3DModelP12J3DModelDataRKNS_11NativeModelE)  /* 12a304 */
    . += 164;
    *(.text._ZN12_GLOBAL__N_1L16validNativeImageEmmmmm)  /* 12a58c */
    . += 44;
    *(.text._ZN6TDDraw21drawDirectSimpleModelEP12J3DModelData)  /* 12a654 */
    . += 56;
    *(.text._ZN16DesertMovingLand7controlEv)  /* 12a7e8 */
    . += 44;
    *(.text._Z19rvlNativeMoveFacetsRK7RvlLensR13RvlNativeDraw)  /* 12a8a0 */
    *(.text._ZN18AudRhythmSeqParser14checkNoteOnKeyEmRmS0_RxS0_)  /* 12aed0 */
    . += 2640;
    *(.text._ZN2MR6Effect21createParticleEmitterEP15ParticleEmitterP17JPAEmitterManagerRKN9JGeometry5TVec3IfEEthh)  /* 12b9e8 */
    . += 8;
    *(.text._ZNK14NrvBegomanBaby21HostTypeNrvNoCalcWait7executeEP5Spine)  /* 12ba50 */
    . += 8;
    *(.text._ZN5Metbo10moveOrFallERKN2MR14ActorMoveParamEPKN9JGeometry5TVec3IfEE)  /* 12ba74 */
    *(.text._ZN15CameraTargetMtx8movementEv)  /* 12bb14 */
    . += 68;
    *(.text._ZNK24GameDataAllGalaxyStorage15isExistAccessorEPKci)  /* 12bc48 */
    . += 4;
    *(.text.hostFileSize)  /* 12bce4 */
    *(.text._ZN20MultiEmitterCallBack17setSRTFromHostMtxEP14JPABaseEmitterPA4_fRKNS_7FlagSRTEb)  /* 12bcec */
    . = ALIGN(8192);
    *(.text._ZN20ImageEffectStateImpl16StateBloomNormal20setIntensity2DefaultEv)  /* 12c000 */
    *(.text._ZN12JASSeqParser11parseNoteOnEP8JASTrackh)  /* 12c020 */
    . += 108;
    *(.text._ZN2MR19isPlayerHipDropLandEv)  /* 12c1d8 */
    . += 4;
    *(.text._ZN5Mario19checkKarikariDamageEv)  /* 12c1e0 */
    . += 44;
    *(.text._ZNK11CubeGravity15calcFaceGravityERKN9JGeometry5TVec3IfEElPS2_Pf)  /* 12c370 */
    . += 28;
    *(.text._ZNK9OceanBowl9isInWaterERKN9JGeometry5TVec3IfEE)  /* 12c504 */
    *(.text._ZN12AstroDomeSky17calcAndSetBaseMtxEv)  /* 12c590 */
    . += 16;
    *(.text.C3D_CullFace)  /* 12c644 */
    . += 8;
    *libgcc.a:_aeabi_ldivmod.o(.text)  /* 12c668 */
    *(.text._ZNK10WPadButton12testButtonUpEv)  /* 12c73c */
    . += 52;
    *(.text._ZNK9PauseMenu4drawEv)  /* 12c780 */
    *(.text._ZN2MR20isShadowProjectedAnyEPK9LiveActor)  /* 12c7bc */
    *(.text._ZNK13SingleEmitter7isValidEv)  /* 12c804 */
    . += 20;
    *(.text._ZNK11NrvBasaBasa16BasaBasaNrvChase7executeEP5Spine)  /* 12c834 */
    . += 24;
    *(.text._ZNK9BigBubble6isDrawEv)  /* 12c854 */
    . += 44;
    *(.text._ZNK4nw4r3lyt7TextBox12MakeDrawFlagEv)  /* 12c8c4 */
    *(.text._ZN2MR21resetTextureCacheSizeEv)  /* 12c93c */
    *(.text._ZNK24NrvOceanFloaterLandParts12HostTypeWait7executeEP5Spine)  /* 12c940 */
    *(.text._ZNK19XanimeResourceTable13findResMotionEPKc)  /* 12c944 */
    . += 68;
    *(.text._ZNK20NrvMapPartsRailMover28HostTypeStopAtEndAfterRotate7executeEP5Spine)  /* 12ca04 */
    *(.text._Z19J3DGetTextureMtxOldRK17J3DTextureSRTInfoRK3VecPA4_f)  /* 12ca28 */
    . += 4;
    *(.text._ZN18WaterPlantDrawInit8movementEv)  /* 12cae0 */
    . += 8;
    *(.text.__wrap__ZN17ClippingActorInfo13judgeClippingEv)  /* 12cbe0 */
    . += 12;
    *(.text._ZN2MR6Effect21deleteParticleEmitterEP15ParticleEmitter)  /* 12cc0c */
    . += 12;
    *(.text._ZN16DisplayListMaker18findStillMaterialsEm)  /* 12cc4c */
    *(.text._ZN2MR22isCorePadPointInScreenEl)  /* 12cd60 */
    . += 40;
    *(.text._ZN2MR16clampVecAngleDegEPN9JGeometry5TVec3IfEERKS2_f)  /* 12cd9c */
    . += 44;
    *(.text._ZN26StarPointerOnOffController10updateModeEv.part.0)  /* 12cee8 */
    . += 8;
    *(.text._ZN10MarioActor15updateForCameraEv)  /* 12d028 */
    *(.text._ZNK10MarioActor13isRequestSpinEv)  /* 12d1bc */
    . += 156;
    *(.text._ZN10MarioActor8setBlinkEPKc)  /* 12d2f0 */
    . += 4;
    *(.text._ZN12JASSeqParser7cmdWaitEP8JASTrackPm)  /* 12d370 */
    . += 16;
    *(.text._ZNK21GameEventFlagAccessor9getStarIdEv)  /* 12d3ac */
    . += 20;
    *(.text._ZNK9OceanBowl4drawEv)  /* 12d3cc */
    . += 48;
    *(.text._ZN2MR10blendColorEP8_GXColorRKS0_S3_f)  /* 12d428 */
    . += 100;
    *(.text.PSVECScale)  /* 12d540 */
    *(.text._ZNK18ScenePlayingResult15getStarPieceNumEv)  /* 12d568 */
    *(.text.rvlGXObjectProfileOn)  /* 12d56c */
    . += 8;
    *(.text._ZNK10WPadButton13testTriggerUpEv)  /* 12d5e0 */
    *(.text._ZNK20GameDataPlayerStatus13getPlayerLeftEv)  /* 12d5f0 */
    . += 16;
    *(.text._ZN14AudSoundObject15startLevelSoundEPKc)  /* 12d610 */
    . += 12;
    *(.text._ZN2MR38isGalaxyQuickCometAppearInCurrentStageEv)  /* 12d678 */
    . += 36;
    *(.text._ZN17AudRemixSequencer6updateEv)  /* 12d6a8 */
    *(.text._ZN13CameraManGame4calcEv)  /* 12d710 */
    . += 48;
    *(.text._ZN2MR15getEffectSystemEv)  /* 12d7e0 */
    *(.text._ZN9AudSystem24isRegisteredLimitedSoundE10JAISoundID)  /* 12d7f4 */
    . += 12;
    *(.text._ZNK12_GLOBAL__N_116ScenarioTitleEnd7executeEP5Spine)  /* 12d82c */
    . += 16;
    *(.text._ZNK19NrvGravityLightRoad23GravityLightRoadNrvWait7executeEP5Spine)  /* 12d844 */
    . += 176;
    *(.text._ZNK6Kanina12isStateBlinkEv)  /* 12d920 */
    . += 16;
    *(.text._ZNK19CamTranslatorFollow9getCameraEv)  /* 12da20 */
    *(.text._ZN2MR18setAudioEffectTypeEll)  /* 12da28 */
    . += 40;
    *(.text._ZN9RailRider8setSpeedEf)  /* 12da80 */
    *(.text._ZNK8JMapInfo14searchItemInfoEPKc)  /* 12da88 */
    . += 8;
    *(.text._ZN17GameSceneFunction27isExecScenarioOpeningCameraEv)  /* 12db00 */
    . += 8;
    *(.text._ZN2MR16isEqualStageNameEPKc)  /* 12db20 */
    . += 20;
    *(.text.C3D_UpdateUniforms)  /* 12db50 */
    . += 288;
    *(.text._ZNK11MarioModule14isAnimationRunEPKc)  /* 12dee4 */
    . = ALIGN(8192);
    *(.text._ZNK16KCollisionServer11searchBlockEPlRKmS2_S2_)  /* 12e000 */
    . += 60;
    *(.text._ZNK15MapPartsRotator9isWorkingEv)  /* 12e104 */
    . += 48;
    *(.text._ZN15TrickRabbitSnow17calcAndSetBaseMtxEv)  /* 12e174 */
    . += 4;
    *(.text._ZN19AnimScaleController6updateEv)  /* 12e180 */
    *(.text._ZN9LiveActor12updateBinderEv)  /* 12e184 */
    . += 8;
    *(.text._ZN2MR21setNerveAtAnimStoppedEP11LayoutActorPK5Nervem)  /* 12e268 */
    . += 84;
    *(.text._ZN4Rock19startRollLevelSoundEb)  /* 12e308 */
    . += 24;
    *(.text.__sfvwrite_r)  /* 12e410 */
    . += 320;
    *(.text._ZN2MR33isStarPointer1PInvalid2PValidModeEv)  /* 12e9f4 */
    . += 4;
    *(.text._ZNK5Mario8isRisingEv)  /* 12ea24 */
    . += 284;
    *(.text._ZN2MR17calcGravityOrZeroEP9LiveActor)  /* 12ebc4 */
    *(.text._ZN13CollisionArea8hitCheckERKN9JGeometry5TVec3IfEEfPS2_S5_)  /* 12ebcc */
    . += 116;
    *(.text._ZN13HashSortTable6searchEPKcPm)  /* 12f34c */
    . += 20;
    *(.text._ZNK12CameraFollow15isEnableToResetEv)  /* 12f394 */
    . += 20;
    *(.text._ZNK16AreaObjContainer10getManagerEPKc)  /* 12f3b0 */
    *(.text._ZN4nw4r3lyt4Pane4DrawERKNS0_8DrawInfoE)  /* 12f4a4 */
    . += 28;
    *(.text._ZN2MR36isStarPointerPointing2POnPressButtonEPK9LiveActorPKcbb)  /* 12f540 */
    *(.text._ZN4nw4r3lyt8Material15UnbindAnimationEPNS0_13AnimTransformE)  /* 12f5ec */
    *(.text._Z21rvl3DSLastCaptureDonev)  /* 12f5f4 */
    . += 124;
    *(.text._ZN13SceneFunction24executeDrawAfterIndirectEv)  /* 12f680 */
    *(.text._Z23rvl3DSCaptureJUTTextureP10JUTTexture)  /* 12f770 */
    *(.text._ZN14CameraParallel4calcEv)  /* 12f7a8 */
    *(.text._ZN13MarioAnimator6updateEv)  /* 12f7e0 */
    *(.text._ZN15LayoutGroupCtrl8calcAnimEv)  /* 12ff40 */
    . = ALIGN(8192);
    *(.text._ZNK15NrvShootingStar22HostTypeNrvPreShooting7executeEP5Spine)  /* 130000 */
    *(.text._ZN12_GLOBAL__N_1L6gatherEP16KCollisionServerRK4FxyzffPNS_6AroundE)  /* 130008 */
    . += 644;
    *(.text._ZNK17SyncBckEffectInfo9isBckLoopEPKc)  /* 1309ac */
    . += 32;
    *(.text._ZN10PlantGroup12attackSensorEP9HitSensorS1_)  /* 130a50 */
    *(.text._ZN2MR10getCamXdirEv)  /* 130b60 */
    . += 88;
    *(.text._ZN21MirrorReflectionModel17calcAndSetBaseMtxEv)  /* 130c10 */
    . += 48;
    *(.text._ZN12_GLOBAL__N_1L16findIndirectGridEPK7ResTIMGmPKN9JGeometry5TVec2IfEE)  /* 130cc4 */
    . += 100;
    *(.text._ZN13HipDropSwitch17calcAndSetBaseMtxEv)  /* 131308 */
    . += 92;
    *(.text._ZN2MR20showJointAndChildrenEP8J3DModelPKc)  /* 131388 */
    *(.text._ZNK19ScenarioSelectScene4drawEv)  /* 131400 */
    *(.text._ZN23IronCannonLauncherPoint7exeWaitEv)  /* 131528 */
    . += 8;
    *(.text._ZN15CameraLocalUtil8getUpVecEPK6Camera)  /* 1315a0 */
    . += 4;
    *(.text._ZN2MR13getCameraCubeEv)  /* 1315b0 */
    *(.text._ZN15CameraLocalUtil14getLocalOffsetEPK9CameraMan)  /* 1315b4 */
    *(.text._ZNK8NrvMetbo17MetboNrvNonActive7executeEP5Spine)  /* 1315c0 */
    *(.text._ZNK21GalaxyNamePlateDrawer4drawEv)  /* 1315c8 */
    . += 336;
    *(.text._ZN20DemoExecutorFunction27isRegisteredDemoActionNerveEPK12DemoExecutorPK9LiveActor)  /* 131a78 */
    . += 4;
    *(.text._ZN7Kinopio13faceToDefaultEf)  /* 131a84 */
    . += 36;
    *(.text._ZNK17NrvPunchingKinoko21PunchingKinokoNrvWait7executeEP5Spine)  /* 131be0 */
    *(.text._ZN2MR20isInitializeStateEndEv)  /* 131be8 */
    . += 100;
    *(.text._ZNK28GameDataSomeScenarioAccessor16isAlreadyVisitedEv)  /* 131c64 */
    . += 8;
    *(.text._ZN13SpotMarkLight7controlEv)  /* 131c84 */
    . += 116;
    *(.text._ZN2MR30addVelocityKeepHeightUseShadowEP9LiveActorfffPKc)  /* 131d90 */
    . += 48;
    *(.text._ZNK12NrvLavaSteam16HostTypeSteamEnd7executeEP5Spine)  /* 131e60 */
    . += 28;
    *(.text._ZN6JAISeq15JAISeqMgr_calc_Ev)  /* 131eb0 */
    . = ALIGN(8192);
    *(.text._ZN17JPAEmitterManager18forceDeleteEmitterEP14JPABaseEmitter)  /* 132000 */
    . += 8;
    *(.text._Z12JPALoadExTexP18JPAEmitterWorkData)  /* 132060 */
    *(.text._ZN11MarioModule28cutGravityElementFromJumpVecEb)  /* 132160 */
    . += 36;
    *(.text._ZN10MarioActor16updatePlayerModeEv)  /* 1321d0 */
    . += 8;
    *(.text._ZN2MR17getPlayerTriggerAEv)  /* 132204 */
    . += 4;
    *(.text._ZN13SceneFunction23executeDrawList2DNormalEv)  /* 132220 */
    . += 48;
    *(.text._ZNK11MarioModule12getFloorCodeEv)  /* 1322c8 */
    . += 40;
    *(.text.listAreas)  /* 132304 */
    *(.text._Z18rvlNativeBoxHalvesPKffPh)  /* 132440 */
    . += 20;
    *(.text._ZN20MultiEmitterCallBack18resetFollowCurrentEv)  /* 1324c8 */
    . += 8;
    *(.text._ZNK8Triangle13getBaseInvMtxEv)  /* 1324e0 */
    . += 84;
    *(.text._ZN11SpringValue6updateEv)  /* 132540 */
    *(.text._ZN15JPABaseParticle6calc_cEP18JPAEmitterWorkData)  /* 132570 */
    . += 4;
    *(.text._ZNK4nw4r2ut6detail11ResFontBase17GetGlyphFromIndexEPNS0_5GlyphEt)  /* 1327c0 */
    . += 8;
    *(.text._ZN8JASTrack4initEv)  /* 1328c8 */
    . += 68;
    *(.text._ZN10OnlyCamera12calcSafePoseEP9CameraMan)  /* 132be8 */
    *(.text._ZN2MR18drawInitFor2DModelEv)  /* 133080 */
    . += 24;
    *(.text._Z19JPACalcClrIdxRandomP18JPAEmitterWorkDataP15JPABaseParticle)  /* 133128 */
    . += 4;
    *(.text._ZNK5Mario17checkWallCodeNormEtPN9JGeometry5TVec3IfEEb)  /* 133160 */
    . += 4;
    *(.text._ZN14SubmarineSteam8exeSteamEv)  /* 133270 */
    . += 12;
    *(.text._ZNK28MapPartsRailPointPassChecker8isPassedEv)  /* 1332e4 */
    *(.text._ZN10XanimeCore9setWeightEhf)  /* 133304 */
    . += 4;
    *(.text._ZN2MR10getBckCtrlEPK9LiveActor)  /* 133318 */
    *(.text._ZNK16GalaxySelectInfo4drawEv)  /* 133320 */
    *(.text.efbReadSource)  /* 133350 */
    . += 436;
    *(.text._ZN10WPadHolder12updateInGameEv)  /* 133668 */
    . += 12;
    *(.text._ZN5Unizo15udpateInfluenceEv)  /* 133720 */
    *(.text._ZN2MR36calcNormalizedScreenPositionFromViewEPN9JGeometry5TVec3IfEERKS2_)  /* 133a00 */
    . += 32;
    *(.text._ZN2MR15getStarPieceNumEv)  /* 133b44 */
    . += 4;
    *(.text._ZN9Collision20checkStrikeBallToMapERKN9JGeometry5TVec3IfEEfPK24CollisionPartsFilterBasePK18TriangleFilterBase)  /* 133b74 */
    . += 8;
    *(.text._ZNK16CameraParamChunk14isCollisionOffEv)  /* 133bc0 */
    . += 4;
    *(.text._ZN10OnlyCamera19moveToIdealPositionEPN9JGeometry5TVec3IfEE)  /* 133bd4 */
    . = ALIGN(8192);
    *(.text._ZN21JointControlDelegatorI12PressureBaseE25calcJointMatrixAfterChildEPN9JGeometry10TPosition3INS2_9TMatrix34INS2_10SMatrix34CIfEEEEEERK19JointControllerInfo)  /* 134000 */
    *(.text._ZN19ClippingActorHolder24removeFromClippingTargetEP9LiveActor)  /* 134060 */
    *(.text._ZN19CameraHeightArrange11updateLowerEv)  /* 1340c0 */
    . += 16;
    *(.text._ZN19StarPointerGuidance17request1PGuidanceEPKcb)  /* 134250 */
    . += 52;
    *(.text._ZN12TalkDirector7exeTalkEv)  /* 134320 */
    . += 20;
    *(.text.GX_TextureCopy)  /* 134440 */
    . += 44;
    *(.text._ZNK7Creeper4drawEv)  /* 1344e4 */
    . += 60;
    *(.text._ZN14LavaHomeSeesaw17calcAndSetBaseMtxEv)  /* 1347dc */
    . += 20;
    *(.text._ZN6TDDraw16loadDirectPosMtxEPA4_Kfm)  /* 134914 */
    . += 216;
    *(.text._ZN22CameraViewInterpolator15updateCameraMtxEPA4_fRKN9JGeometry5TVec3IfEEPK15CameraTargetObjf)  /* 134a00 */
    . += 172;
    *(.text._ZN10MarioActor16tryTrampleAttackEP9HitSensor)  /* 134d08 */
    . += 4;
    *(.text._ZN2MR15turnQuatYDirRadEPN9JGeometry6TQuat4IfEERKS2_RKNS0_5TVec3IfEEf)  /* 134de0 */
    *(.text.recordCached)  /* 134e60 */
    . += 20;
    *(.text._ZNK14CameraDirector20isStartAnimCameraEndEv)  /* 134f30 */
    . += 20;
    *(.text._ZN2MR26isAnyAnimOneTimeAndStoppedEPK9LiveActorPKc)  /* 134f8c */
    *(.text._ZNK8Triangle7isValidEv)  /* 134f90 */
    . += 4;
    *(.text._ZN12StringSpider17calcAndSetBaseMtxEv)  /* 134fa4 */
    . += 24;
    *(.text._ZN2MR14offCalcGravityEP9LiveActor)  /* 1351bc */
    . += 24;
    *(.text._ZN12_GLOBAL__N_1L8viewTestERKNS_10PlaneCacheEPA4_KfS5_PA4_Khm)  /* 1351e0 */
    . += 104;
    *(.text._ZN2MR18turnVecToVecRadianEPN9JGeometry5TVec3IfEERKS2_S5_fS5_)  /* 135428 */
    . += 96;
    *(.text._ZN13SceneFunction18executeDrawListOpaEv)  /* 1358c0 */
    . += 16;
    *(.text._ZN14J2DGrafContextC2Effff)  /* 1359a4 */
    . += 4;
    *(.text._ZN19NameObjCategoryList3addEP7NameObji)  /* 135a20 */
    . += 32;
    *(.text._ZNK7AreaObj11isOnSwitchAEv)  /* 135a68 */
    *(.text._ZNK12AreaFormCube12calcWorldMtxEPN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEE)  /* 135a70 */
    *(.text._ZN4Fish17calcAndSetBaseMtxEv)  /* 135ad0 */
    . += 20;
    *(.text._ZN5Mario12checkOnimasuEPK9HitSensor)  /* 135b68 */
    . += 124;
    *(.text._ZN20GalaxyStatusAccessorC2EPK12ScenarioData)  /* 135cc0 */
    *(.text._ZN16CameraFixedThere24copyStatusFromPrevCameraEv)  /* 135cc8 */
    . += 156;
    *(.text._ZN2MR13canOpenGalaxyEPKc)  /* 136014 */
    *(.text._ZNK7AreaObj11isOnSwitchBEv)  /* 136018 */
    . += 12;
    *(.text.__wrap__ZN5Mario14checkHeadPointEv)  /* 13602c */
    *(.text._ZN5Mario9slopeMoveEv)  /* 13618c */
    . += 124;
    *(.text.onVBlank1)  /* 1375c0 */
    *(.text._ZNK10WaterPoint10calcHeightEffffff)  /* 13760c */
    *(.text._ZN4nw4r2ut6detail12LinkListImpl6InsertENS2_8IteratorEPNS0_12LinkListNodeE)  /* 137700 */
    *(.text.hostGfxDirectTotals)  /* 137728 */
    . += 100;
    *(.text._ZN17DummyDisplayModel13makeActorDeadEv)  /* 1377c4 */
    . += 16;
    *(.text._ZN15BckCtrlFunction18reflectBckCtrlDataERK11BckCtrlDataP12XanimePlayer)  /* 137810 */
    . += 136;
    *(.text._ZN10WPadButton6updateEv)  /* 137980 */
    . += 4;
    *(.text._ZN14CollisionParts16checkStrikePointEP7HitInfoRKN9JGeometry5TVec3IfEE)  /* 1379f4 */
    *(.text._ZN2MR21updateModelAnimPlayerEP9LiveActor)  /* 137c40 */
    *(.text._ZN16CameraFixedThere10calcEyeDirEPN9JGeometry5TVec3IfEE)  /* 137c68 */
    . += 8;
    *(.text._ZN16GravityLightRoad15updateHitSensorEP9HitSensor)  /* 137cec */
    . += 8;
    *(.text._ZN19CameraHeightArrange13getGlobalAxisEv)  /* 137d68 */
    . += 52;
    *(.text._ZN9Butterfly7controlEv)  /* 137e30 */
    . += 12;
    *(.text._ZNK14NrvRockCreator22RockCreatorNrvDeactive7executeEP5Spine)  /* 137ec0 */
    *(.text._ZN11JumpGuarder7exeHideEv)  /* 137ec4 */
    . = ALIGN(8192);
    *(.text._ZNK13CameraManGame14isCollisionOffEv)  /* 138000 */
    . += 16;
    *(.text._ZN14AudSoundObject20startLevelSoundParamE10JAISoundIDll)  /* 138084 */
    . += 24;
    *(.text._ZN8J3DModel11calcBumpMtxEv)  /* 138140 */
    . += 8;
    *(.text._Z19JPADrawRotBillboardP18JPAEmitterWorkDataP15JPABaseParticle)  /* 1382a0 */
    . += 116;
    *(.text._ZNK23TriangleFilterDelegatorI10MarioActorE17isInvalidTriangleEPK8Triangle)  /* 138400 */
    *(.text._ZN9J3DTexMtx14calcPostTexMtxEPA4_Kf)  /* 138420 */
    *(.text._ZN7SeaGull13exeHoverFrontEv)  /* 1386d4 */
    . += 40;
    *(.text._ZNK11MarioModule16isStatusActiveIDEm)  /* 1387ec */
    . += 40;
    *(.text._ZNK12_GLOBAL__N_119MogucchiHillNrvMove7executeEP5Spine)  /* 138820 */
    *(.text._ZN15DrawBufferGroup6activeEP9LiveActorl)  /* 138828 */
    . += 8;
    *(.text._ZN8JUTVideo15postRetraceProcEm)  /* 138880 */
    . += 80;
    *(.text._ZNK20PowerStarEventKeeper10findStarIDEPKc)  /* 138914 */
    . += 68;
    *(.text._ZNK16DemoActionKeeper22isRegisteredDemoActionEPK9LiveActorl)  /* 1389fc */
    . += 200;
    *(.text.VIGetDimmingCount)  /* 138b44 */
    *(.text._ZN2MR11getRootPaneEPK11LayoutActor)  /* 138b4c */
    . += 4;
    *(.text._ZN12DemoFunction16findDemoExecutorEPK9LiveActor)  /* 138b64 */
    *(.text._ZN14ActorJointCtrl6updateEv)  /* 138bcc */
    *(.text._ZN12QuestionCoin17calcAndSetBaseMtxEv)  /* 138c44 */
    . += 48;
    *(.text._ZN20MultiEmitterCallBack12setBaseScaleEf)  /* 138e60 */
    . += 4;
    *(.text._ZN14BeeFlowerHover17calcAndSetBaseMtxEv)  /* 138e7c */
    *(.text._ZN2MR27setStarPointerDrawSyncTokenEv)  /* 1390a8 */
    . += 32;
    *(.text._ZN9Collision20checkStrikeLineToMapERKN9JGeometry5TVec3IfEES4_lPK24CollisionPartsFilterBasePK18TriangleFilterBase)  /* 139110 */
    . += 76;
    *(.text._ZNK12_GLOBAL__N_119BatteryInfoNoneHide7executeEP5Spine)  /* 1391a4 */
    *(.text._ZN2MR7getFovyEv)  /* 1391ac */
    . += 4;
    *(.text._ZNK10WPadRumble17getRumbleInstanceEv)  /* 1391e4 */
    . += 4;
    *(.text._Z15JPACalcAlphaAnmP18JPAEmitterWorkDataP15JPABaseParticle)  /* 139204 */
    . += 60;
    *(.text._ZNK17StarPointerLayout4drawEv)  /* 1392e0 */
    . += 24;
    *(.text._ZN13J3DTevBlock1611getTevColorEm)  /* 139370 */
    . += 40;
    *(.text._ZN16JPADynamicsBlock6createEP18JPAEmitterWorkData)  /* 1393a4 */
    *(.text._ZN2MR13makeMtxRotateEPA4_ffff)  /* 139634 */
    . += 32;
    *(.text._ZL11countForAgeRK11JPAResourcel.isra.0)  /* 139690 */
    . += 248;
    *(.text._ZN21JointControlDelegatorI7KoteBugE25calcJointMatrixAfterChildEPN9JGeometry10TPosition3INS2_9TMatrix34INS2_10SMatrix34CIfEEEEEERK19JointControllerInfo)  /* 139820 */
    *(.text._ZN19PlaneGravityCreator10getGravityEv)  /* 139880 */
    *(.text._ZN2MR20moveAndTurnAlongRailEP9LiveActorfffffPb)  /* 139888 */
    . += 16;
    *(.text._ZN2MR16isEqualSubStringEPKcS1_)  /* 139994 */
    . += 16;
    *(.text._ZN14CameraManEvent14cleanChunkFIFOEP16CameraParamChunk)  /* 1399b8 */
    . += 8;
    *(.text._ZN12TalkFunction15startTalkSystemEP15TalkMessageCtrlbbb)  /* 139a60 */
    *(.text._ZN2MR25isPlayerElementModeTeresaEv)  /* 139aa0 */
    *(.text.C3Di_TexEnvBind)  /* 139ac0 */
    *(.text._ZN2MR10strcasecmpEPKcS1_)  /* 139ae4 */
    *(.text._Z22JPASetRMtxSTVecfromMtxPA4_KfPA4_fPN9JGeometry5TVec3IfEES7_)  /* 139ae8 */
    *(.text._ZN14JPABaseEmitter18processTerminationEv)  /* 139c50 */
    . += 24;
    *(.text._ZN10PlayerLeft7controlEv)  /* 139cec */
    *(.text._ZN10CameraInfo7tryHideEv)  /* 139d18 */
    . += 8;
    *(.text._ZNK12NrvGameScene15GameSceneAction7executeEP5Spine)  /* 139e2c */
    . += 52;
    *(.text.gpuStarter)  /* 139e70 */
    . += 104;
    *(.text._ZNK9RailRider12copyPointPosEPN9JGeometry5TVec3IfEEl)  /* 139f44 */
    . = ALIGN(8192);
    *(.text._ZN6Kuribo17calcAndSetBaseMtxEv)  /* 13a000 */
    *(.text._ZN9AirBubble7controlEv)  /* 13a05c */
    *(.text._ZN5Mario11check2DModeEv)  /* 13a060 */
    . += 32;
    *(.text._ZNK4nw4r2ut10CharWriter13GetFontAscentEv)  /* 13a1c4 */
    . += 52;
    *(.text._ZN2MR29calcMovingDirectionAlongRailHEP9LiveActorPN9JGeometry5TVec3IfEERKS4_fPb)  /* 13a224 */
    . += 44;
    *(.text._ZN5Mario22recordRelativePositionEv)  /* 13a26c */
    . += 20;
    *(.text._ZN12DemoFunction24isDemoPartActiveFunctionEPKc)  /* 13ac10 */
    . += 76;
    *(.text._ZN6Binder13findBindedPosEPN9JGeometry5TVec3IfEES3_PbP7HitInfombb)  /* 13acc0 */
    . += 4;
    *(.text._ZN17JPAEmitterManager10calcYBBCamEv)  /* 13ae48 */
    . += 200;
    *(.text.hostGfxHoldKicks)  /* 13afe4 */
    *(.text._ZN5Mario26invalidateRelativePositionEv)  /* 13b000 */
    . += 8;
    *(.text._ZN2MR15isNormalTalkingEv)  /* 13b028 */
    *(.text._ZN2MR10setBtkRateEPK9LiveActorf)  /* 13b050 */
    . += 16;
    *(.text._ZN17PurpleCoinCounter7controlEv)  /* 13b084 */
    . += 88;
    *(.text._ZN18DinoPackunEggShell17calcAndSetBaseMtxEv)  /* 13b0fc */
    . += 20;
    *(.text._ZN11IconAButton4termEv)  /* 13b260 */
    . += 4;
    *(.text._ZL8rotTypeYffRA3_A4_f)  /* 13b2c0 */
    . += 8;
    *(.text._ZN12JASSeqParser12parseNoteOffEP8JASTrackh)  /* 13b308 */
    *(.text._ZNK11NrvMeramera15MerameraNrvWait7executeEP5Spine)  /* 13b35c */
    . += 232;
    *(.text._Z21rvlViewportProjectionPA4_fPA4_Kfffff)  /* 13b44c */
    *(.text._ZNK14NrvScrewSwitch18ScrewSwitchNrvWait7executeEP5Spine)  /* 13b528 */
    . += 28;
    *(.text._ZN2MR16getWallCodeIndexEPK8Triangle)  /* 13b580 */
    . += 4;
    *(.text._ZNK14NWC24Messenger10selectTaskEv)  /* 13b5c0 */
    *(.text._ZN17CameraObjParallel4calcEv)  /* 13b61c */
    . += 84;
    *(.text.C3Di_SetTex)  /* 13b9a0 */
    . += 24;
    *(.text._ZN22CameraViewInterpolator20translateByRepulsionEv)  /* 13bb04 */
    *(.text._Z13JPACalcScaleYP18JPAEmitterWorkDataP15JPABaseParticle)  /* 13bb94 */
    . += 12;
    *(.text._ZN2MR15isSameDirectionERKN9JGeometry5TVec3IfEES4_f)  /* 13bc0c */
    . += 44;
    *(.text._ZN12_GLOBAL__N_1L4quadEPKNS_6VertexE)  /* 13bce0 */
    . += 32;
    *(.text._ZNK22NrvStarPointerGuidance18HostTypeNrvEndWait7executeEP5Spine)  /* 13bec8 */
    *(.text._ZN2MR27convertLayoutPosToScreenPosEPN9JGeometry5TVec2IfEERKS2_)  /* 13becc */
    *(.text._ZN16HomeButtonLayout8movementEv)  /* 13bf60 */
    . = ALIGN(8192);
    *(.text._ZN14CollisionParts6setMtxEv)  /* 13c000 */
    . += 16;
    *(.text._ZN7AudWrap11getStageBgmEv)  /* 13c050 */
    . += 8;
    *(.text._ZNK15CameraTargetMtx11getFrontVecEv)  /* 13c06c */
    . += 16;
    *(.text._ZN10MarioActor25updateControllerSwingLeftEv)  /* 13c084 */
    . += 8;
    *(.text._ZN2MR10getCamZdirEv)  /* 13c180 */
    . += 28;
    *(.text._ZN2MR16getWaterAreaInfoEP9WaterInfoRKN9JGeometry5TVec3IfEES6_b)  /* 13c220 */
    *(.text._ZN2MR15normalizeOrZeroEPN9JGeometry5TVec2IfEE)  /* 13c878 */
    . += 28;
    *(.text._ZNK18PlantStalkDrawInit8initDrawEv)  /* 13c940 */
    *(.text._ZN18JPAFieldConvection7prepareEP18JPAEmitterWorkDataP13JPAFieldBlock)  /* 13c994 */
    *(.text._ZN19CameraHeightArrange14resetParameterEv)  /* 13ca20 */
    *(.text._ZN6TDDraw15setDirectStagesEPK12HostGfxStagemP10JUTTextureS4_S4_)  /* 13cab0 */
    . += 4;
    *(.text._ZN2MR10getCamYdirEv)  /* 13cb48 */
    . += 4;
    *(.text._ZNK25GameSystemSceneController22isSceneInitializeStateE20SceneInitializeState)  /* 13cba4 */
    *(.text._ZN4Tico17calcAndSetBaseMtxEv)  /* 13cbb8 */
    . += 8;
    *(.text._ZN11JPAResource7setPTevEv)  /* 13cbc8 */
    . += 12;
    *(.text._ZN8ChipBase7controlEv)  /* 13ccb4 */
    . += 8;
    *(.text._ZN7NameObj18initAfterPlacementEv)  /* 13cd20 */
    *(.text._ZN9SnowFloor7controlEv)  /* 13cd24 */
    . += 12;
    *(.text._ZN2MR21getNearPolyOnLineSortERKN9JGeometry5TVec3IfEES4_S4_PK9HitSensor)  /* 13d04c */
    . += 124;
    *(.text.__wrap__ZN26CollisionCategorizedKeeper15checkStrikeLineERKN9JGeometry5TVec3IfEES4_lPK24CollisionPartsFilterBasePK18TriangleFilterBase)  /* 13d348 */
    . += 24;
    *(.text._Z17rvlNativeEndFramev)  /* 13d670 */
    . += 60;
    *(.text._ZN16SensorHitChecker8movementEv)  /* 13da94 */
    . = ALIGN(8192);
    *(.text._ZN19WaterPressureBullet7controlEv)  /* 13e000 */
    . += 4;
    *(.text._ZN6JPA3DS13setShapeStateEhhhbhb)  /* 13e0c4 */
    . += 52;
    *(.text._ZN11JPAResource7calcKeyEP18JPAEmitterWorkData)  /* 13e1e0 */
    . += 4;
    *(.text._ZNK10NrvUFOBase14UFOBaseNrvMove7executeEP5Spine)  /* 13e308 */
    *(.text._ZN5Mario13powerRailMoveEv)  /* 13e310 */
    *(.text._ZN2MR14getMarioHolderEv)  /* 13e480 */
    *(.text._ZN2MR15isExistSceneObjEi)  /* 13e494 */
    *(.text.hostDebugCheckStall)  /* 13e4ec */
    . += 4;
    *(.text._ZNK10MarioActor10isKeepJumpEv)  /* 13e588 */
    . += 4;
    *(.text._ZNK2MR10FunctorV0MIPK18PlantStalkDrawInitMS1_KFvvEEclEv)  /* 13e5c0 */
    . += 8;
    *(.text._ZN2MR37calcDistanceToCurrentAndNextRailPointEPK9LiveActorPfS3_)  /* 13e5e8 */
    . += 128;
    *(.text._ZN21GameSceneLayoutHolder12setLifeCountEm)  /* 13e760 */
    *(.text._ZN10MarioActor8movementEv)  /* 13e768 */
    . += 220;
    *(.text._ZN18AudRhythmSeqParser11execNoteOffEP8JASTrackm)  /* 13f630 */
    . += 108;
    *(.text._ZN2MR22isGroundCodeDamageFireEPK8Triangle)  /* 13f76c */
    *(.text._Z18JPAGenTexCrdMtxIdtP18JPAEmitterWorkData)  /* 13f7b4 */
    . += 8;
    *(.text._ZN6JPA3DS11setTevColorE11_GXTevRegID8_GXColor)  /* 13f7c4 */
    . += 32;
    *(.text._ZNK10DrawBuffer7drawXluEv)  /* 13f88c */
    . += 12;
    *(.text._ZN14JPAFieldRandom4calcEP18JPAEmitterWorkDataP13JPAFieldBlockP15JPABaseParticle)  /* 13f908 */
    *(.text._ZN14JASAudioThread11DMACallbackEv)  /* 13fa08 */
    . += 20;
    *(.text._Z22rvl3DSGetNativeTexturePKvttmS0_mthhh)  /* 13fa58 */
    . += 4;
    *(.text._ZNK14CameraManEvent26isCorrectingErpPositionOffEv)  /* 13fe20 */
    . += 80;
    *(.text._ZNK30GameSystemResetAndPowerProcess4drawEv)  /* 13fea0 */
    . = ALIGN(8192);
    *(.text._ZNK13BrightObjBase15getBrightCenterEv)  /* 140000 */
    . += 48;
    *(.text._ZN12ModelManager6updateEv)  /* 140040 */
    *(.text._ZNK12ModelManager17getResourceHolderEv)  /* 1400c8 */
    . += 8;
    *(.text._ZN21JointControlDelegatorI5SyatiE25calcJointMatrixAfterChildEPN9JGeometry10TPosition3INS2_9TMatrix34INS2_10SMatrix34CIfEEEEEERK19JointControllerInfo)  /* 1400e4 */
    *(.text._ZNK20KoopaBattleMapPlanet10getBaseMtxEv)  /* 140144 */
    . += 4;
    *(.text._ZN2MR25requestForceAppearHPMeterEv)  /* 140150 */
    *(.text._ZNK16DepthOfFieldArea14getBlurMinDistEv)  /* 140160 */
    . += 4;
    *(.text._ZN2MR14makeMtxFrontUpEPN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEERKNS0_5TVec3IfEESB_)  /* 14016c */
    . += 28;
    *(.text._ZN20SkeletalFishBossHead8calcAnimEv)  /* 14021c */
    . += 24;
    *(.text._ZN21BlueStarCupsulePlanet15emitNerveEffectEv)  /* 140284 */
    *(.text._Z14rvl3DSEndFramev)  /* 140380 */
    *(.text.hostPerfDetail)  /* 1410b4 */
    . += 4;
    *(.text._ZN8J3DModel8viewCalcEv)  /* 1410e8 */
    . += 40;
    *(.text._ZN5Gesso7exeWaitEv)  /* 1412a8 */
    *(.text.C3Di_FrameBufBind)  /* 141410 */
    . += 952;
    *(.text._ZN2MR23getMapPartsArgMoveSpeedEPfPK9LiveActor)  /* 141934 */
    . += 8;
    *(.text._ZNK18CameraTargetPlayer11getLastMoveEv)  /* 14194c */
    *(.text._ZNK15OceanRingDrawer4drawEv)  /* 141980 */
    . += 8;
    *(.text._ZN9HitSensor10invalidateEv)  /* 1419c0 */
    *(.text._ZN4nw4r3lyt6Window11AnimateSelfEm)  /* 141a24 */
    . += 36;
    *(.text.osGetTimeRef)  /* 141aa8 */
    . += 8;
    *(.text._ZN5Mario21updateMorphResetTimerEv)  /* 141b04 */
    . += 40;
    *(.text._ZN10TripodBoss7controlEv)  /* 141b5c */
    . += 44;
    *(.text._ZN12CameraShaker9setOffsetEv)  /* 141c4c */
    . += 104;
    *(.text._ZN22CameraViewInterpolator10calcBinderEPN9JGeometry5TVec3IfEERKS2_S5_)  /* 141d50 */
    . = ALIGN(8192);
    *(.text.__wrap__ZN2MR36executeRequirementDisconnectMovementEv)  /* 142000 */
    . += 12;
    *(.text._Z24rvlNativeSubdivideSubmitRK13RvlNativeDrawPK12HostGfxStateRK16HostGfxTransformm)  /* 142050 */
    . = ALIGN(8192);
    *(.text._ZN5Mario13fixWallingDirEb)  /* 144000 */
    *(.text._ZN10KuriboMini9exeWanderEv)  /* 144160 */
    . += 60;
    *(.text._ZN18GroupSwitchWatcher7controlEv)  /* 144200 */
    . += 28;
    *(.text._ZN12_GLOBAL__N_1L10fillValuesEP11J3DMaterialRNS_9MatValuesE)  /* 144320 */
    . += 20;
    *(.text.PSVECCrossProduct)  /* 144500 */
    *(.text._ZN2MR15rotateMtxMomentEPN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEERKNS0_5TVec3IfEE)  /* 144540 */
    . += 8;
    *(.text._ZNK10MarioActor9isJumpingEv)  /* 144554 */
    . += 236;
    *(.text._ZN12XanimePlayer20changeTrackAnimationEhPKc)  /* 144724 */
    . += 40;
    *(.text._ZN2MR28requestCalcActorShadowAppearEP9LiveActor)  /* 144780 */
    *(.text._ZNK9GameScene20isExecStageClearDemoEv)  /* 1447e0 */
    *(.text._ZN14CameraDirector19checkStartConditionEv)  /* 144810 */
    . += 48;
    *(.text.PSMTXIdentity)  /* 1448c4 */
    *(.text._ZN4nw4r3lyt6Layout12CalculateMtxERKNS0_8DrawInfoE)  /* 144900 */
    . += 4;
    *(.text._Z17J3DCalcYBBoardMtxPA4_f)  /* 14491c */
    . += 4;
    *(.text._ZN14CollisionParts11resetAllMtxERKN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEE)  /* 1449d8 */
    . += 16;
    *(.text._ZN13AnmPlayerBase4stopEv)  /* 144ac0 */
    *(.text.rvlPollInterrupts)  /* 144b08 */
    . += 4;
    *(.text._ZN12TalkDirector7requestEP15TalkMessageCtrlb.part.0)  /* 144b24 */
    . += 12;
    *(.text._ZNK28NrvKoopaBattleMapDamagePlate32KoopaBattleMapDamagePlateNrvWait7executeEP5Spine)  /* 144e68 */
    *(.text.__srefill_r)  /* 144e6c */
    . += 52;
    *(.text._ZN11BegomanBase17calcAndSetBaseMtxEv)  /* 145048 */
    . += 12;
    *(.text._ZN2MR23getFirstPolyOnLineToMapEPN9JGeometry5TVec3IfEEP8TriangleRKS2_S7_PK24CollisionPartsFilterBasePK18TriangleFilterBase)  /* 1450cc */
    *(.text._ZN11ActorShadow19getShadowControllerEPK9LiveActorm)  /* 1450f8 */
    . += 16;
    *(.text._ZN4nw4r3lyt6Window9DrawFrameERKNS_4math4VEC2ERKNS1_5FrameERKNS0_15WindowFrameSizeEh)  /* 145110 */
    . += 96;
    *(.text._ZNK26NrvMapPartsRailGuideDrawer15HostTypeDrawAll7executeEP5Spine)  /* 145380 */
    *(.text._ZN20ImageEffectStateImpl17StateDepthOfField14setBlurMaxDistEl)  /* 145384 */
    . += 32;
    *(.text._ZN9Collision33checkStrikeBallToMapWithThicknessERKN9JGeometry5TVec3IfEEffPK24CollisionPartsFilterBasePK18TriangleFilterBase)  /* 1453c0 */
    *(.text._ZNK16KCollisionServer14getEdgeNormal2EPK12KC_PrismData)  /* 145408 */
    *(.text._ZN8J3DModel19prepareShapePacketsEv)  /* 145420 */
    *(.text.C3D_SetScissor)  /* 145480 */
    . += 204;
    *(.text.findPackSlot)  /* 145598 */
    . += 32;
    *(.text._ZNK15StageSwitchCtrl11isOnSwitchBEv)  /* 1456a8 */
    . += 4;
    *(.text._ZN19StageSwitchFunction24isOnSwitchBySwitchIdInfoERK12SwitchIdInfo)  /* 1456b4 */
    . += 48;
    *(.text._ZN16JAISeCategoryMgr16JAISeMgr_mixOut_ERK18JAISoundParamsMove16JAISoundActivity)  /* 1457ac */
    . += 184;
    *(.text._ZN12MultiEmitter17setGlobalRotationERKN9JGeometry5TVec3IsEEl)  /* 145968 */
    . += 12;
    *(.text._ZNK8Triangle14getPrevBaseMtxEv)  /* 145a14 */
    . += 16;
    *(.text._ZN12ClipAreaDrop7exeWaitEv)  /* 145a30 */
    . += 20;
    *(.text.__wrap__ZN16WPadAcceleration6updateEv)  /* 145ac0 */
    . += 92;
    *(.text._ZNK18ElectricRailMoving12isValidCoordEf)  /* 145bf0 */
    . += 4;
    *(.text._ZNK20SyncBckEffectChecker8isDeleteEPK17SyncBckEffectInfo)  /* 145c68 */
    . += 8;
    *(.text._ZNK15JAUStdSoundInfo12getAudibleSwE10JAISoundID)  /* 145d58 */
    . += 32;
    *(.text._ZNK18CameraTargetPlayer16isFooFighterModeEv)  /* 145de8 */
    *(.text._ZNK10WPadButton14testButtonPlusEv)  /* 145dec */
    . += 40;
    *(.text._ZN19ClippingGroupHolder8movementEv)  /* 145e24 */
    . += 12;
    *(.text._ZN6JASDsp11releaseHaltEm)  /* 145ea0 */
    *(.text.DSPCheckMailToDSP)  /* 145ea4 */
    *(.text.DCInvalidateRange)  /* 145eac */
    *(.text.DCStoreRange)  /* 145eb0 */
    . += 4;
    *(.text._ZN9JASDriver15DSPSyncCallbackEv)  /* 145eb8 */
    *(.text._ZN5JAISeC2EP8JAISeMgrP19JAISoundStrategyMgrIS_Em)  /* 145ec4 */
    . += 232;
    *(.text.__wrap__ZN5Mario13createAtFieldEbf)  /* 146048 */
    . += 448;
    *(.text._ZN2MR15getPlayerStickYEv)  /* 1463d4 */
    . += 4;
    *(.text._ZN2MR30isPowerStarGreenInCurrentStageEl)  /* 146404 */
    *(.text.gxCmdQueueStop)  /* 146424 */
    . += 4;
    *(.text._ZN15TalkMessageCtrl12isNearPlayerEPKS_)  /* 14648c */
    *(.text._ZNK22NrvAnimStampController14HostNrvAnimEnd7executeEP5Spine)  /* 146528 */
    . += 4;
    *(.text._ZN12_GLOBAL__N_1L11applyValuesERKNS_9MatValuesE)  /* 146530 */
    . += 16;
    *(.text._ZNK7CocoNut17isValidReceiveMsgEPK9HitSensor)  /* 146de0 */
    . += 28;
    *(.text._ZN9HitSensor8validateEv)  /* 146e70 */
    . += 28;
    *(.text._ZNK17NWC24MessengerSub9SendState4drawEv)  /* 146ec4 */
    *(.text._ZNK16MapPartsFunction7getStepEv)  /* 146f30 */
    . += 4;
    *(.text._ZNK14AreaFormSphere7calcPosEPN9JGeometry5TVec3IfEE)  /* 146f40 */
    . += 32;
    *(.text._ZN5Mario14fixWallingDistEv.part.0)  /* 147000 */
    . += 24;
    *(.text.C3Di_SplitFrame)  /* 1473c0 */
    . += 716;
    *(.text.hostGfxIndexAllocTransient)  /* 14776c */
    . += 52;
    *(.text._ZN13MarioAnimator13changeDefaultEPKc)  /* 1478b8 */
    *(.text._ZNK24PauseButtonCheckerInGame20isPermitToMinusPauseEv)  /* 1478f0 */
    . += 8;
    *(.text._ZN9J3DModelX11setDrawViewEm)  /* 147924 */
    *(.text._ZN2MR20getLightAmbientColorEPK9LiveActor)  /* 147948 */
    . += 20;
    *(.text._ZN2MR25getPlayerGroundingPolygonEv)  /* 147970 */
    . += 36;
    *(.text._ZN17WalkerStateWander7exeWalkEv)  /* 14799c */
    *(.text.__wrap__ZNK10BezierRail22getNearestRailPosCoordERKN9JGeometry5TVec3IfEE)  /* 147ab8 */
    . += 16;
    *(.text._ZNK21KeyCamAnmDataAccessor11getWatchPosEPN9JGeometry5TVec3IfEEf)  /* 147c8c */
    . = ALIGN(8192);
    *(.text.nw4cTick)  /* 148000 */
    *(.text._ZN14SwingRopePoint8restrictERKN9JGeometry5TVec3IfEEfPS3_)  /* 14a530 */
    . += 52;
    *(.text._ZN8Kabokuri7exeWalkEv)  /* 14a6cc */
    . += 44;
    *(.text._ZNK12NrvNoteFairy16NoteFairyNrvHide7executeEP5Spine)  /* 14a798 */
    . += 40;
    *(.text._ZN2MR15setBinderRadiusEP9LiveActorf)  /* 14a7c8 */
    *(.text._ZNK15TalkMessageInfo13isBalloonSignEv)  /* 14a7d4 */
    . += 32;
    *(.text._ZNK20SyncBckEffectChecker8isCreateEPK17SyncBckEffectInfob)  /* 14a808 */
    *(.text.__wrap__ZN26CollisionCategorizedKeeper16removeFromGlobalEP14CollisionParts)  /* 14a8e0 */
    *(.text._ZN9LiveActor8setNerveEPK5Nerve)  /* 14a8f8 */
    . += 40;
    *(.text._ZN21JointControlDelegatorI12PressureBaseE15calcJointMatrixEPN9JGeometry10TPosition3INS2_9TMatrix34INS2_10SMatrix34CIfEEEEEERK19JointControllerInfo)  /* 14a928 */
    *(.text._ZN11MarioModule13stopAnimationEPKcm)  /* 14a988 */
    . += 36;
    *(.text._ZN2MR13copyPaneTransEPN9JGeometry5TVec2IfEEPK11LayoutActorPKc)  /* 14aa20 */
    *(.text._ZN2MR11addVelocityEP9LiveActorRKN9JGeometry5TVec3IfEE)  /* 14aa80 */
    . += 52;
    *(.text._ZL10knowsFloorPK5MarioRKN9JGeometry5TVec3IfEEf)  /* 14aae8 */
    *(.text._ZN2MR16getRailPointPos0ERK12JMapInfoIterPN9JGeometry5TVec3IfEE)  /* 14ac04 */
    . += 4;
    *(.text._ZN16StarPieceShooter7controlEv)  /* 14ad84 */
    . += 44;
    *(.text._ZNK11SpaceCocoon4drawEv)  /* 14ae60 */
    . += 108;
    *(.text._Z20JPARegistPrmAlphaEnvP18JPAEmitterWorkDataP15JPABaseParticle)  /* 14b070 */
    . += 8;
    *(.text._ZN7TakoHei17calcAndSetBaseMtxEv)  /* 14b164 */
    *(.text._ZNK22NrvFirePressureRadiate27FirePressureRadiateNrvRelax7executeEP5Spine)  /* 14b1c0 */
    . += 4;
    *(.text._ZN2MR11addTransMtxEPA4_fRKN9JGeometry5TVec3IfEE)  /* 14b1cc */
    *(.text._ZN10MarioActor7exeWaitEv)  /* 14b200 */
    . += 88;
    *(.text._ZN2MR25getAppearPowerStarObjNameEl)  /* 14b2a4 */
    . += 32;
    *(.text._Z18JPAGenTexCrdMtxAnmP18JPAEmitterWorkData)  /* 14b2ec */
    . += 12;
    *(.text._ZN15ParticleEmitter10invalidateEv)  /* 14b300 */
    . += 24;
    *(.text._ZNK13NrvBallOpener17BallOpenerNrvWait7executeEP5Spine)  /* 14b324 */
    . += 16;
    *(.text._ZN2MR14isLightGravityERK11GravityInfo)  /* 14b380 */
    . += 8;
    *(.text.DSPAssertInt)  /* 14b3a0 */
    *(.text._ZN19NameObjListExecutor15executeCalcAnimEi)  /* 14b3a4 */
    *(.text.OSRestoreInterrupts)  /* 14b3ac */
    *(.text._Z20rvlInterruptsEnabledv)  /* 14b3fc */
    *(.text._ZN9FlipPanel17calcAndSetBaseMtxEv)  /* 14b510 */
    . += 4;
    *(.text._ZNK10MarioActor13selectPushOffEPK9HitSensor)  /* 14b54c */
    . += 104;
    *(.text._ZN21CaptureScreenDirector14captureIfAllowEPKc)  /* 14b5c8 */
    . += 132;
    *(.text._ZN2MR27isStarPointerPointing1Por2PEPK9LiveActorPKcbb)  /* 14b768 */
    . += 12;
    *(.text._ZNK18NrvMapPartsRotator12HostTypeWait7executeEP5Spine)  /* 14b884 */
    *(.text.BufInfo_Add)  /* 14b888 */
    *(.text.__getreent)  /* 14b908 */
    . += 80;
    *(.text._ZNK18DrawBufferExecuter7drawXluEv)  /* 14b984 */
    . += 4;
    *(.text.C3D_TexDelete)  /* 14b9c4 */
    *(.text._ZNK7NrvPole11PoleNrvFree7executeEP5Spine)  /* 14ba38 */
    . += 40;
    *(.text._ZN19StarPointerDirector21setGameSceneCameraMtxEv)  /* 14ba84 */
    *(.text._ZNK9HitSensor6isTypeEm)  /* 14bb4c */
    *(.text.onVBlank0)  /* 14bb60 */
    . += 24;
    *(.text._ZNK5Mario9isWallingEv)  /* 14bbc4 */
    . += 4;
    *(.text._ZNK14GameDataHolder36isOnGalaxyScenarioFlagAlreadyVisitedEPKcl)  /* 14bbe0 */
    *(.text._ZNK8JMapInfo11findElementIlEE12JMapInfoIterPKcT_i)  /* 14bc2c */
    . += 268;
    *(.text._ZN9Sandstorm7controlEv)  /* 14bdc8 */
    . += 52;
    *(.text.hostGfxLinearFree)  /* 14bea4 */
    *(.text._ZN26CollisionCategorizedKeeper26isSphereOverlappingWithBoxERKN9JGeometry5TVec3IfEES4_S4_f)  /* 14bea8 */
    . += 32;
    *(.text._ZN4nw4r3lyt4Pane13BindAnimationEPNS0_13AnimTransformEb)  /* 14bf60 */
    . = ALIGN(8192);
    *(.text._ZNK20NrvMapPartsRailMover30HostTypeStopAtPointAfterRotate7executeEP5Spine)  /* 14c000 */
    *(.text._ZN10MarioActor18updateRotationInfoEv)  /* 14c008 */
    *(.text._ZN15CollisionShadow17drawAndCaptureTexEP9J3DModelXRKN9JGeometry5TVec3IfEE)  /* 14c478 */
    *(.text._ZN9OceanRing12updatePointsEv)  /* 14c968 */
    . += 72;
    *(.text._Z26rvl3DSDrawGalaxyMapCapturev)  /* 14cc50 */
    . += 40;
    *(.text._ZNK11NrvJumpHole15JumpHoleNrvWait7executeEP5Spine)  /* 14cd5c */
    . += 292;
    *(.text._ZN2MR30convertPaneLocalPosToScreenPosEPN9JGeometry5TVec2IfEEPKN4nw4r3lyt4PaneERKS2_)  /* 14cec0 */
    *(.text._ZN2MR22testCorePadTriggerHomeEl)  /* 14cf10 */
    . += 4;
    *(.text._ZN6Petari8calcAnimEv)  /* 14cf28 */
    *(.text._ZN4nw4r2ut14TextWriterBaseIwE5PrintEPKwi)  /* 14cfa0 */
    . += 4;
    *(.text._ZNK22NrvScenarioSelectScene30ScenarioSelectSceneNrvDeactive7executeEP5Spine)  /* 14d000 */
    . += 4;
    *(.text._ZN2MR28disconnectToSceneTemporarilyEP7NameObj)  /* 14d040 */
    . += 16;
    *(.text._ZN13MarioAnimator13entryCallbackEPKc)  /* 14d0c4 */
    . += 28;
    *(.text._ZN12CreeperPoint10updateFreeEv)  /* 14d16c */
    *(.text._ZN19FirePressureRadiate15calcJointCannonEPN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEERK19JointControllerInfo)  /* 14d258 */
    . += 84;
    *(.text._ZNK15NrvShootingStar19HostTypeNrvShooting7executeEP5Spine)  /* 14d488 */
    . += 20;
    *(.text._ZNK11NrvTicoRail15TicoRailNrvTalk7executeEP5Spine)  /* 14d4a4 */
    . += 20;
    *(.text._ZN7TakoHei12exeNonActiveEv)  /* 14d4c0 */
    . += 24;
    *(.text._ZNK8WipeRing8isWipeInEv)  /* 14d5a0 */
    . += 8;
    *(.text._ZN15StageSwitchCtrl9onSwitchAEv)  /* 14d5b4 */
    . += 36;
    *(.text._ZNK11OceanSphere9isInWaterERKN9JGeometry5TVec3IfEE)  /* 14d5e0 */
    *(.text._ZN7SnowMan7controlEv)  /* 14d624 */
    . += 16;
    *(.text._ZN21DrawBufferShapeDrawer14resetLightSortEPK14ActorLightCtrl)  /* 14d6a8 */
    *(.text._mallinfo_r)  /* 14d71c */
    . += 96;
    *(.text._ZN9GameScene6updateEv)  /* 14d7c8 */
    . += 32;
    *(.text._ZN2MR12isSensorRideEPK9HitSensor)  /* 14d848 */
    *(.text._ZN13LensFlareGlow11controlAnimEv)  /* 14d860 */
    . += 28;
    *(.text._ZN2MR7getPaneEPK11LayoutActorPKc)  /* 14d8e4 */
    . += 8;
    *(.text._ZN14SwingRopePoint9updatePosEf)  /* 14d930 */
    . += 72;
    *(.text._ZN2MR23requestBlueStarGuidanceEv)  /* 14d9c4 */
    . += 28;
    *(.text._ZN2MR9hideJointEP8J3DJoint)  /* 14da30 */
    . += 172;
    *(.text._ZN7HitInfoC2Ev)  /* 14db08 */
    . += 64;
    *(.text._ZN2MR8turnQuatEPN9JGeometry6TQuat4IfEERKS2_RKNS0_5TVec3IfEES9_f)  /* 14dbe0 */
    . += 1148;
    *(.text._Z26rvl3DSGetNativeTIMGTexturePK7ResTIMG)  /* 14e324 */
    . += 120;
    *(.text._ZN12DemoFunction10isDemoCastEPK12DemoExecutorPK9LiveActor)  /* 14eab4 */
    *(.text._ZN2MR14getBckFrameMaxEPK9LiveActorPKc)  /* 14eab8 */
    . += 12;
    *(.text._ZNK8NrvFluff24FluffNrvFreeWaitOnGround7executeEP5Spine)  /* 14eaec */
    . += 4;
    *(.text._ZN11MarioModule11addVelocityERKN9JGeometry5TVec3IfEEf)  /* 14eb44 */
    . += 8;
    *(.text._ZNK9GameScene6draw2DEv)  /* 14eb88 */
    . += 4;
    *(.text._ZN12JASSeqParser12parseCommandEP8JASTrackht)  /* 14ec10 */
    . += 28;
    *(.text._ZN13TurnJointCtrl11setStarePosERKN9JGeometry5TVec3IfEE)  /* 14edc0 */
    . += 8;
    *(.text._ZN23HomeButtonStateNotifier6updateEb)  /* 14ee80 */
    *(.text._ZN9AudSystem25isAlreadyPlayingSoundNearE10JAISoundIDPKN9JGeometry5TVec3IfEEf)  /* 14eeec */
    . += 20;
    *(.text._ZN20LavaProminenceTriple17calcAndSetBaseMtxEv)  /* 14efe0 */
    . += 28;
    *(.text._ZN15LayoutAnmPlayer12reflectFrameEv)  /* 14f120 */
    *(.text._ZN4nw4r3lyt4Pane15SetColorElementEmh)  /* 14f134 */
    . += 8;
    *(.text._ZNK16ClipAreaShapeBox8isInAreaERKN9JGeometry5TVec3IfEE)  /* 14f168 */
    . += 28;
    *(.text._ZNK10MarioActor16isRequestHipDropEv)  /* 14f264 */
    *(.text.hostDebugJ3dSkip)  /* 14f2a0 */
    *(.text._ZN13BrightObjBase9setResultERKNS_8CheckArgE)  /* 14f2b0 */
    *(.text._Z20JPACalcClrIdxReverseP18JPAEmitterWorkData)  /* 14f370 */
    . += 32;
    *(.text._ZN15BeamGoRoundBeam15updateHitSensorEP9HitSensor)  /* 14f3d4 */
    . += 24;
    *(.text._ZN10SpinDriver7controlEv)  /* 14f464 */
    . += 172;
    *(.text._ZN20MultiEmitterCallBack8setColorEP14JPABaseEmitter)  /* 14f5e0 */
    . += 32;
    *(.text._ZNK13CameraManGame15isEnableToResetEv)  /* 14f6e4 */
    . += 8;
    *(.text.C3D_FixedAttribGetWritePtr)  /* 14f71c */
    . += 24;
    *(.text._ZNK15NrvStringSpider15HostTypeNrvWait7executeEP5Spine)  /* 14f784 */
    *(.text._ZN2MR18isRegisteredEffectEPK9LiveActorPKc)  /* 14f78c */
    *(.text._ZN16ShadowController15getShadowDrawerEv)  /* 14f7a8 */
    . += 4;
    *(.text._ZN2MR16isOnSwitchAppearEPK9LiveActor)  /* 14f7b4 */
    *(.text._ZN2MR21getPlayerShadowRotateEv)  /* 14f7bc */
    . += 20;
    *(.text._ZN2MR15clearHitSensorsEP9LiveActor)  /* 14f7e4 */
    . += 8;
    *(.text._ZN21ActorPadAndCameraCtrl6updateEv)  /* 14f7fc */
    . += 8;
    *(.text._ZN2MR32reboundVelocityFromEachCollisionEP9LiveActorffff)  /* 14f900 */
    . += 4;
    *(.text._ZN22CameraParamChunkHolder8getChunkERK18CameraParamChunkID)  /* 14faa4 */
    . += 16;
    *(.text._ZN22CameraViewInterpolator14checkNearlyEndEPA4_f)  /* 14facc */
    . = ALIGN(8192);
    *(.text._ZN2MR8isBindedEPK9LiveActor)  /* 150000 */
    *(.text._ZN5Mario8procJumpEb)  /* 15004c */
    . += 24;
    *(.text._ZN17MainLoopFramework8endFrameEv)  /* 150e60 */
    . += 12;
    *(.text._ZN2MR21isPlacementLocalStageEv)  /* 150eac */
    *(.text._ZN2MR15startLevelSoundEPK9LiveActorPKclll)  /* 150ec8 */
    . += 88;
    *(.text._ZN15ClipFieldSwitch7controlEv)  /* 150ff0 */
    . += 44;
    *(.text._ZN2MR16isGlobalTimerEndEv)  /* 1510c4 */
    *(.text._ZN5Mario15updateFloorCodeEv)  /* 1510dc */
    *(.text._Z19rvlTevCompileCachedRK10RvlTevDescR13RvlTevProgramPKv)  /* 1511e0 */
    . += 160;
    *(.text._ZN2MR6setNanERN9JGeometry5TVec3IfEE)  /* 151368 */
    . += 4;
    *(.text._ZN10JAIAudibleD2Ev)  /* 151380 */
    *(.text._ZNK22GameSystemErrorWatcher9isWarningEv)  /* 151384 */
    *(.text._ZN17GroupCheckManager7isExistEPK7NameObjl)  /* 1513a0 */
    . += 40;
    *(.text._ZNK21BlueStarCupsulePlanet11isPointableEv)  /* 1513e0 */
    . += 28;
    *(.text._ZN11MarioAccess14getPlayerActorEv)  /* 1514e0 */
    *(.text._ZNK11MarioHolder13getMarioActorEv)  /* 1514f0 */
    . += 12;
    *(.text._ZNK12CameraFollow13isWallForwardEv)  /* 151504 */
    . += 448;
    *(.text._ZN2MR18isDemoPartLastStepEPKc)  /* 151798 */
    . += 16;
    *(.text._ZNK8ResTable12findFileInfoEPKc)  /* 1517e4 */
    . += 4;
    *(.text._ZN2MR13isGreaterStepEPK11LayoutActorl)  /* 151844 */
    *(.text._ZN2MR11isFirstStepEPK11LayoutActor)  /* 15186c */
    *(.text._ZN11MapObjActor17calcAndSetBaseMtxEv)  /* 151880 */
    . = ALIGN(8192);
    *(.text._ZN5Mario29updateAndClearStrideParameterEv)  /* 152000 */
    . += 20;
    *(.text._ZN2MR17testSubPadButtonCEl)  /* 15212c */
    . += 4;
    *(.text._ZNK10MarioActor16drawReflectModelEv.part.0)  /* 152144 */
    . = ALIGN(8192);
    *(.text.C3D_CalcColorBufSize)  /* 154000 */
    *(.text.hostDebugFrameDrawn)  /* 15401c */
    . += 24;
    *(.text._ZNK10MarioActor20selectJumpRushSensorEPKc)  /* 1540e4 */
    . += 12;
    *(.text._ZN5Mario25checkSpecialWaitAnimationEv)  /* 154120 */
    *(.text._ZN13TurnJointCtrl19setCallBackFunctionEv)  /* 15417c */
    . += 8;
    *(.text._ZN12DemoFunction19isPauseTimeKeepDemoEPKc)  /* 154218 */
    *(.text._ZN12JASSeqReader4initEv)  /* 154240 */
    *(.text._Z14callDirectDrawv)  /* 154260 */
    . += 112;
    *(.text._ZNK21NrvSimpleBreakableObj12HostTypeWait7executeEP5Spine)  /* 154320 */
    *(.text.hostGfxCopyToTexture)  /* 154324 */
    . += 4;
    *(.text._ZNK12AreaFormCube12calcWorldPosEPN9JGeometry5TVec3IfEE)  /* 154340 */
    . += 96;
    *(.text.SCGetAspectRatio)  /* 154440 */
    *(.text._ZNK13NerveExecutor7isNerveEPK5Nerve)  /* 154448 */
    . += 8;
    *(.text._ZN19ScenarioSelectScene8calcAnimEv)  /* 15447c */
    *(.text._ZN11MapObjActor10endClippedEv)  /* 1544f0 */
    . += 16;
    *(.text._ZN20LavaProminenceTriple7controlEv)  /* 154520 */
    . += 8;
    *(.text._ZN21LavaHomeSeesawRotator14updateVelocityEv)  /* 154650 */
    *(.text.hostGfxArenaAllocKept)  /* 1547b8 */
    . += 40;
    *(.text._ZNK14GameDataHolder12hasPowerStarEPKcl)  /* 154c64 */
    . += 8;
    *(.text.__utf8_mbtowc)  /* 154c98 */
    . += 436;
    *(.text._ZN10MarioActor13isUnderTargetEP9HitSensor)  /* 15518c */
    . += 48;
    *(.text._ZN18CameraTargetHolder3setEP15CameraTargetObj)  /* 15526c */
    *(.text._ZN13GameDataConst16isPowerStarGreenEPKcl)  /* 155274 */
    . += 20;
    *(.text._ZN2MR19onCalcShadowOneTimeEP9LiveActorPKc)  /* 155294 */
    *(.text._ZN6TDDraw18resetViewMtxDirectEv)  /* 1552dc */
    . += 184;
    *(.text._ZNK11DiskGravity20calcOwnGravityVectorEPN9JGeometry5TVec3IfEEPfRKS2_)  /* 1553ac */
    . += 168;
    *(.text._ZNK8ClipArea8isInAreaERKN9JGeometry5TVec3IfEEf)  /* 155648 */
    . += 8;
    *(.text._Z14JPAVolumePointP18JPAEmitterWorkData)  /* 155664 */
    . += 4;
    *(.text._ZN19FollowCollisionArea8hitCheckERKN9JGeometry5TVec3IfEEfPS2_S5_)  /* 155724 */
    *(.text._ZNK15StarPointerBlur4drawEv)  /* 155dac */
    *(.text._ZN2MR15calcFloatOffsetEPK8NPCActorff)  /* 155dc8 */
    . = ALIGN(8192);
    *(.text._ZN17JASGenericMemPool5allocEm)  /* 156000 */
    . += 68;
    *(.text._ZN14TalkStateShort4talkEPK15TalkMessageCtrl)  /* 156084 */
    . += 8;
    *(.text._ZNK21NrvTrickRabbitFreeRun26TrickRabbitSnowNrvWaitSnow7executeEP5Spine)  /* 156094 */
    *(.text._ZNK10MarioActor15isRequestJump2PEv)  /* 1560e0 */
    . += 4;
    *(.text._ZN2MR25moveTransToCurrentRailPosEP9LiveActor)  /* 156160 */
    . += 40;
    *(.text._ZN5Mario9checkStepEv)  /* 1561a8 */
    . += 12;
    *(.text._ZNK14BezierRailPart15getNearestParamERKN9JGeometry5TVec3IfEEf)  /* 1565a4 */
    . += 16;
    *(.text._ZN14NWC24Messenger8calcAnimEv)  /* 1566a4 */
    *(.text._ZNK12_GLOBAL__N_125StopSceneStateControlNone7executeEP5Spine)  /* 1566ac */
    *(.text._ZN14SpkSpeakerCtrl9frameworkEv)  /* 1566b0 */
    . += 12;
    *(.text._ZNK7BckCtrl16changeBckSettingEPKcP12XanimePlayer)  /* 15676c */
    . += 20;
    *(.text._ZN16DisplayListMaker13offCurFlagBtpEPK10J3DAnmBase)  /* 1567fc */
    . += 8;
    *(.text._ZN13MarioAnimator7setHandEv)  /* 156814 */
    . += 68;
    *(.text._ZN10DrawBuffer14resetLightSortEPK14ActorLightCtrl)  /* 1568f4 */
    . += 28;
    *(.text._ZN18ElectricRailMoving4moveEv)  /* 156960 */
    . += 16;
    *(.text._Z15JPAVolumeCircleP18JPAEmitterWorkData)  /* 156ae8 */
    *(.text._ZN18ElectricRailHolder8calcAnimEv)  /* 156c64 */
    . += 104;
    *(.text._ZN12_GLOBAL__N_1L9findModelEPK12J3DModelData)  /* 156d08 */
    *(.text._ZN8JASTrack4muteEb)  /* 156e80 */
    . += 296;
    *(.text._ZN12_GLOBAL__N_1L17setupClipAreaDrawEv)  /* 156fcc */
    . += 28;
    *(.text._ZN12WPadFunction13getWPadRumbleEl)  /* 156ffc */
    . += 8;
    *(.text._ZN9HitSensor18invalidateBySystemEv)  /* 157014 */
    *(.text._ZNK18AudRhythmSeqParser16getModifiedTempoEv)  /* 157078 */
    . += 4;
    *(.text._ZN11MarioModule15changeAnimationEPKcm)  /* 1570a4 */
    *(.text._ZN2MR16validateClippingEP9LiveActor)  /* 1570f8 */
    *(.text._ZN5Mario19createCorrectionMtxEPA4_fPN9JGeometry5TVec3IfEE)  /* 157128 */
    . += 176;
    *(.text._ZN13MessageSystem22getLayoutMessageDirectEP15TalkMessageInfoPKc)  /* 157450 */
    . += 20;
    *(.text._ZN12TalkFunction13endTalkSystemEP15TalkMessageCtrl)  /* 1574c0 */
    . += 4;
    *(.text._ZN15MapObjActorUtil15isRotatorMovingEPK11MapObjActor)  /* 1574e4 */
    *(.text._ZN2MR15isValidMovementEPK9LiveActor)  /* 1574f4 */
    . += 28;
    *(.text._ZN9ItemBlock7controlEv)  /* 157528 */
    *(.text._ZN12CameraFollow22checkShiftStateToRoundERKN9JGeometry5TVec3IfEES4_)  /* 1575a8 */
    *(.text._ZN7WoodBox16calcViewAndEntryEv)  /* 15774c */
    . += 4;
    *(.text._ZN21StarPointerController21storePastPointingDataEv)  /* 157780 */
    . += 24;
    *(.text._ZN10PartsModel8calcAnimEv)  /* 157824 */
    *(.text._ZN2MR23isStarPointerPointing1PEPK9LiveActorPKcbb)  /* 157880 */
    . += 708;
    *(.text._ZNK16ShadowController11isProjectedEv)  /* 157bec */
    *(.text._ZN11SpaceCocoon8calcAnimEv)  /* 157bfc */
    *(.text._ZN12TalkFunction11isShortTalkEPK15TalkMessageCtrl)  /* 157c44 */
    . += 12;
    *(.text.C3D_ImmSendAttrib)  /* 157c5c */
    . += 24;
    *(.text._ZN8JASTrack7noteOffEmt)  /* 157d1c */
    . += 8;
    *(.text._ZN2MR19isNearPlayerAnyTimeEPK9LiveActorf)  /* 157dbc */
    . += 100;
    *(.text._ZN17NWC24MessengerSub9SendState8calcAnimEv)  /* 157e84 */
    . = ALIGN(8192);
    *(.text._ZN12_GLOBAL__N_1L26getFirstPolyOnLineCategoryEPN9JGeometry5TVec3IfEEP8TriangleRKS2_S7_PK18TriangleFilterBasePK24CollisionPartsFilterBasel)  /* 158000 */
    *(.text._ZN19PointGravityCreator10getGravityEv)  /* 1581d4 */
    . += 32;
    *(.text._ZN10RumbleData10getPatternEPKc)  /* 1581fc */
    . += 4;
    *(.text._ZN10MarioActor12tryStartRushEb.part.0)  /* 158248 */
    *(.text._ZN13OceanRingPipe8movementEv)  /* 15845c */
    . += 68;
    *(.text._ZNK26WalkerStateBindStarPointer17tryStartPointBindEv)  /* 158500 */
    *(.text._ZNK8NrvUnizo12UnizoNrvWait7executeEP5Spine)  /* 158518 */
    *(.text._ZN2MR23setPaneAnimFrameAndStopEP11LayoutActorPKcfm)  /* 158520 */
    . += 8;
    *(.text._ZNK8RailPart14getTotalLengthEv)  /* 158568 */
    . += 40;
    *(.text._ZN14JPABaseEmitter17deleteAllParticleEv)  /* 1585a8 */
    . += 16;
    *(.text._ZN6Kameck7controlEv)  /* 1586d0 */
    *libctru.a:linear.o(.text._ZL21addrMapNodeDestructorP11rbtree_node)  /* 158738 */
    . += 20;
    *(.text.hostGfxArenaBytes)  /* 158750 */
    . += 36;
    *(.text._ZN12_GLOBAL__N_1L8listNearEP26CollisionCategorizedKeeperRKN9JGeometry5TVec3IfEEPNS_9NearPartsE)  /* 1587a8 */
    . += 4;
    *(.text._ZN4nw4r2ut14TextWriterBaseIwE9PrintImplEPKwi)  /* 1588e8 */
    *(.text._ZN13TurnJointCtrl6updateEv)  /* 158e70 */
    *(.text._ZN14AudSoundObject20startLevelSoundParamEPKcll)  /* 158e78 */
    . += 48;
    *(.text._ZN19NameObjListExecutor9addToDrawEP7NameObji)  /* 158eec */
    *(.text._ZN12_GLOBAL__N_1L11decodeImageEPKhmmmS1_mPmm)  /* 158ef4 */
    *(.text._ZN9LiveActor17makeActorAppearedEv)  /* 159e54 */
    . += 844;
    *(.text._ZN5Mario24moveRelativePositionWallEv)  /* 15a240 */
    . += 144;
    *(.text._ZNK14FurDrawManager4drawEv)  /* 15a48c */
    . += 28;
    *(.text._ZNK9NrvTeresa13TeresaNrvWalk7executeEP5Spine)  /* 15a5e8 */
    . += 20;
    *(.text._ZN9JumpStand7controlEv)  /* 15a604 */
    . += 104;
    *(.text._ZN18TreasureBoxCracked12attackSensorEP9HitSensorS1_)  /* 15a6ac */
    . += 148;
    *(.text._ZN12DemoExecutor8movementEv)  /* 15a838 */
    *(.text._ZN14LavaProminence7exeSignEv)  /* 15a8ec */
    . = ALIGN(8192);
    *(.text.streamThread)  /* 15c000 */
    . += 728;
    *(.text._ZN20ImageEffectLocalUtil11blurTextureEP10JUTTexturellmff)  /* 15ceb0 */
    . += 64;
    *(.text._ZN15TalkStateNormal4testEv)  /* 15d0c4 */
    *(.text.__wrap__ZN5Mario14checkStartSwimEv)  /* 15d100 */
    . += 88;
    *(.text._ZNK16WPadReadDataInfo13getKPadStatusEm)  /* 15d440 */
    . += 4;
    *(.text._ZN20SyncBckEffectChecker12updateBeforeEv)  /* 15d460 */
    *(.text._ZN2MR22isBckOneTimeAndStoppedEPK9LiveActor)  /* 15d4d4 */
    *(.text._ZN20SyncBckEffectChecker11updateAfterEv)  /* 15d4dc */
    *(.text._ZN2MR27blendQuatFromGroundAndFrontEPN9JGeometry6TQuat4IfEEPK9LiveActorRKNS0_5TVec3IfEEff)  /* 15d500 */
    *(.text._ZN10MarioActor24checkAndTryTrampleAttackEP9HitSensorfb)  /* 15d5a0 */
    . += 28;
    *(.text._ZN14AudSoundObject15modifySe_GoharaEP14JAISoundHandlell)  /* 15d768 */
    . += 20;
    *(.text._ZN23SkeletalFishRailControl6updateEv)  /* 15d90c */
    . += 4;
    *(.text._ZN26StarPointerTransformHolder8movementEv)  /* 15dae0 */
    . += 64;
    *(.text.memcmp)  /* 15dbe4 */
    . += 12;
    *(.text._ZN20J3DModelXVisibleDrawD2Ev)  /* 15dc80 */
    . += 8;
    *(.text._ZN10KuriboMini10tryDeadMapEv)  /* 15dca0 */
    . += 8;
    *(.text._ZN10CameraInfo8movementEv)  /* 15dd20 */
    . += 4;
    *(.text._ZNK11BloomEffect20getIntensity1DefaultEv)  /* 15dd34 */
    . += 4;
    *(.text._ZN2MR6acosExEf)  /* 15dd40 */
    . += 32;
    *(.text._ZN14MsgSharedGroup8movementEv)  /* 15dea4 */
    *(.text._ZNK15StageDataHolder23getCurrentStartCameraIdEv)  /* 15df08 */
    . = ALIGN(8192);
    *(.text._ZN10MarioActor23calcViewSilhouetteModelEv)  /* 15e000 */
    . += 60;
    *(.text._ZN11MarioModule14isAnimationRunEPKcm)  /* 15e200 */
    . += 24;
    *(.text._ZN5Mario14checkStartSwimEv)  /* 15e260 */
    . += 84;
    *(.text._ZN19AstroMapObjFunction22trySetAndShowNamePlateEP15GalaxyNamePlatePK8JMapInfoRKN9JGeometry5TVec3IfEEPKclb)  /* 15e448 */
    . += 248;
    *(.text._ZN21StarPointerController21storeDataFromCallbackEPKfS1_)  /* 15e7c0 */
    . += 224;
    *(.text._ZNK4WPad10getBatteryEv)  /* 15e988 */
    *(.text._ZN22AudBgmVolumeController7volDownEb)  /* 15e990 */
    . += 56;
    *(.text._ZN15TalkMessageCtrl16updateBalloonPosEv)  /* 15ea40 */
    . = ALIGN(8192);
    *(.text._ZN15CameraLocalUtil11setWatchPosEP6CameraRKN9JGeometry5TVec3IfEE)  /* 160000 */
    . += 20;
    *(.text._ZN13KoopaFunction24getKoopaViewSwitchKeeperEP5Koopa)  /* 160034 */
    *(.text._ZN2MR15isPlayerOnPressEv)  /* 160040 */
    . += 8;
    *(.text._ZNK10MarioActor12getJointCtrlEPKc)  /* 16004c */
    . += 44;
    *(.text._ZN5Mario14createAngleMtxEPA4_fb)  /* 1600a4 */
    . = ALIGN(8192);
    *(.text._ZN18NameObjExecuteInfo32executeRequirementDisconnectDrawEv)  /* 162000 */
    . += 16;
    *(.text._ZNK18CameraTargetPlayer17getCubeCameraAreaEv)  /* 162020 */
    *(.text._ZN13CameraManGame8setChunkERK18CameraParamChunkID)  /* 162028 */
    . += 132;
    *(.text._ZNK20ImageEffectStateImpl16StateBloomNormal9getEffectEv)  /* 16216c */
    . += 36;
    *(.text._ZNK10MarioActor12selectActionEPKc)  /* 1621a4 */
    . += 4;
    *(.text.__wrap__ZN5Mario22recordRelativePositionEv)  /* 1621b4 */
    *(.text._ZN17KoopaSequencerVs313exeWaitPlayerEv)  /* 1621e8 */
    *(.text._ZN10XanimeCore6setBckEmP15J3DAnmTransform)  /* 162344 */
    . += 92;
    *(.text._ZNK11MarioModule11isStickFullEv)  /* 1623dc */
    . += 28;
    *(.text._ZN12MultiEmitter17setGlobalPrmColorEhhhl)  /* 162420 */
    . += 96;
    *(.text._ZN18GameEventFlagTable8findFlagEPKc)  /* 162544 */
    . += 44;
    *(.text._ZNK8RailPart7calcPosEPN9JGeometry5TVec3IfEEf)  /* 162584 */
    *(.text._ZN2MR15updateLightCtrlEP9LiveActor)  /* 1625a8 */
    *(.text.__wrap__ZN12EffectKeeper6updateEv)  /* 1625b4 */
    . += 4;
    *(.text._ZN15ImageEffectBase8calcAnimEv)  /* 162a80 */
    . += 120;
    *(.text._ZN2MR12setBaseTRMtxEP9LiveActorPA4_f)  /* 162b84 */
    *(.text._ZN14CollisionParts6setMtxERKN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEE)  /* 162ba0 */
    *(.text._ZN17LensFlareDirector14checkBrightObjEb.part.0)  /* 162be0 */
    *(.text._ZNK9OceanRing8getPointEii)  /* 162cf0 */
    . += 36;
    *(.text._ZN2MR9loadLightEl)  /* 162d28 */
    . += 28;
    *(.text._ZNK12_GLOBAL__N_127GameScenePauseControlNormal7executeEP5Spine)  /* 162de4 */
    . += 16;
    *(.text._ZN4nw4r3lyt8Material14SetupNativeTevEbh)  /* 162e38 */
    . = ALIGN(8192);
    *(.text._ZN20ImageEffectStateImpl17StateDepthOfField12setIntensityEf)  /* 164000 */
    . += 4;
    *(.text._ZN2MR21testCorePadButtonPlusEl)  /* 16402c */
    *(.text._ZN12MultiEmitter31playCalcAndDeleteForeverEmitterEv)  /* 164040 */
    . += 36;
    *(.text._ZN15CameraLocalUtil21tryCameraResetTriggerEv)  /* 164088 */
    . += 52;
    *(.text.PSMTXRotAxisRad)  /* 164100 */
    . += 4;
    *(.text._ZNK5Mario20isNoWalkFallOnDossunEv)  /* 1641fc */
    *(.text._ZN23ActorStateBaseInterface6updateEv)  /* 1642a0 */
    . += 4;
    *(.text._Z14rvlAIInterruptv)  /* 164300 */
    . += 48;
    *(.text.pthread_mutex_lock)  /* 164404 */
    . += 28;
    *(.text._ZNK9OceanRing14calcWaveHeightERKN9JGeometry5TVec3IfEEfPS2_)  /* 164480 */
    . += 60;
    *(.text._Z22rvlNativeMaterialStateP11J3DMaterialP14J3DShapePacketR12HostGfxStatePA3_A4_fRm)  /* 164804 */
    . += 80;
    *(.text._ZNK8WipeFade7isCloseEv)  /* 164a34 */
    . += 4;
    *(.text._ZN2MR5isNanERKN9JGeometry5TVec3IfEE)  /* 164a60 */
    . += 40;
    *(.text._ZN9StarPiece12isOnRailMoveEv)  /* 164ad0 */
    *(.text._ZN2MR11isSensorNpcEPK9HitSensor)  /* 164b00 */
    *(.text._ZN2MR9isInDeathERKN9JGeometry5TVec3IfEE)  /* 164b14 */
    . += 32;
    *(.text._ZNK12ModelManager12isBckStoppedEv)  /* 164b44 */
    . += 44;
    *(.text._ZN16OceanSpherePoint9updatePosEfff)  /* 164b8c */
    . += 12;
    *(.text._ZN2MR26hasPowerStarInCurrentStageEl)  /* 164c0c */
    . += 84;
    *(.text._ZNK20NrvStarPointerLayout26HostTypeNrvHideImmediately7executeEP5Spine)  /* 164c88 */
    . += 4;
    *(.text.strncmp)  /* 164c94 */
    . += 88;
    *(.text._ZN14LavaProminence7exeWaitEv)  /* 164dc4 */
    . += 12;
    *(.text._ZN20GameSequenceProgress9exeNormalEv)  /* 164e80 */
    . += 20;
    *(.text._ZNK13CameraContext9getAspectEv)  /* 164f24 */
    . += 24;
    *(.text._ZN19FirePressureRadiate15updateHitSensorEP9HitSensor)  /* 164f88 */
    *(.text.hostGfxRunNativeJob)  /* 165020 */
    . += 24;
    *(.text._ZN15CameraShakeTask5startEmm)  /* 1650a8 */
    . += 16;
    *(.text._ZN2MR15startMoveActionEP8NPCActor.part.0)  /* 1650e0 */
    *(.text._ZN2MR14calcAnimDirectEP9LiveActor)  /* 165144 */
    . += 20;
    *(.text._ZNK14NrvJumpGuarder18JumpGuarderNrvHide7executeEP5Spine)  /* 165194 */
    . += 4;
    *(.text._ZN13BreakableCage7exeWaitEv)  /* 1651a0 */
    *(.text.__syscall_lock_acquire_recursive)  /* 165240 */
    *libgcc.a:_aeabi_uldivmod.o(.text)  /* 165244 */
    . += 36;
    *(.text._ZN11MarioAccess12isOffControlEv)  /* 1652a4 */
    *(.text._ZN5Mario21checkEnforceMoveInnerEv)  /* 1652b8 */
    . += 48;
    *(.text._ZNK15StageDataHolder25findPlacedStageDataHolderERK12JMapInfoIter)  /* 165524 */
    *(.text._ZN11MarioModule9playSoundEPKcl)  /* 1655b4 */
    . += 12;
    *(.text._ZN2MR19isPlayerSwingActionEv)  /* 1655cc */
    . += 12;
    *libgcc.a:_arm_addsubsf3.o(.text)  /* 1655dc */
    . += 92;
    *(.text._ZN2MR11StageEffect15rumblePadMovingEP9LiveActorPKc)  /* 165888 */
    *(.text._ZN5Mario13checkWallPushEv)  /* 165914 */
    *(.text._ZN2MR28reboundVelocityFromCollisionEP9LiveActorfff.part.0)  /* 165b08 */
    . += 88;
    *(.text._ZN12ModelManager15isPoseUnchangedEv)  /* 165c80 */
    *(.text._ZN27J3DMtxCalcCalcTransformMaya13calcTransformERK16J3DTransformInfo)  /* 165da8 */
    *(.text._ZNK12EffectSystem18forceDeleteEmitterEP15ParticleEmitter)  /* 165f20 */
    . = ALIGN(8192);
    *(.text._ZN14JUTDirectPrint17changeFrameBufferEPvtt)  /* 166000 */
    . += 8;
    *(.text._ZNK16CamTranslatorFix9getCameraEv)  /* 166038 */
    *(.text._ZN5Mario17setFrontVecKeepUpERKN9JGeometry5TVec3IfEE)  /* 166040 */
    . += 44;
    *(.text._ZN14CollisionParts19calcCollidePositionEPN9JGeometry5TVec3IfEERK12KC_PrismDatah)  /* 1661e4 */
    . += 104;
    *(.text._ZN5JAISe24JAISeCategoryMgr_mixOut_EbRK14JASSoundParams16JAISoundActivity)  /* 166580 */
    . += 44;
    *(.text._ZN8JASTrackC2Ev)  /* 1667a4 */
    *(.text._ZN11MarioAccess10stopFpViewEv)  /* 166840 */
    *(.text._ZN14CameraDirector9setTargetEP15CameraTargetObj)  /* 16688c */
    . += 12;
    *(.text._ZN12MultiEmitter10setHostSRTEPKN9JGeometry5TVec3IfEES4_S4_)  /* 1668a0 */
    *(.text._ZN13SceneFunction19executeCalcAnimListEv)  /* 1668a8 */
    . += 20;
    *(.text._ZNK16FallOutFieldDraw4drawEv)  /* 166940 */
    . += 16;
    *(.text._ZN2MR24isMoviePlayingOnSequenceEv)  /* 166d24 */
    *(.text._ZN2MR14isHiddenLayoutEPK11LayoutActor)  /* 166d98 */
    . += 8;
    *(.text._ZN17MechanicKoopaMini7exeWaitEv)  /* 166da8 */
    . += 484;
    *(.text._ZN5Mario21fixFrontVecFromUpSideEv)  /* 167048 */
    *(.text._ZN5Mario10doCubeWarpEv)  /* 1670e4 */
    *(.text._ZN2MR20showJointAndChildrenEP8J3DJoint)  /* 167280 */
    *(.text._ZN6TDDraw23setDirectPixelWriteMaskEh)  /* 167730 */
    . += 44;
    *(.text._ZN2MR10startSoundEPK9LiveActor10JAISoundIDll)  /* 167770 */
    . += 16;
    *(.text._ZN20ImageEffectStateImpl16StateBloomSimple16setMaskFilterAllEv)  /* 167824 */
    . += 36;
    *(.text._ZN7TakoHei7controlEv)  /* 167864 */
    *(.text._Z18JPAGenTexCrdMtxPrjP18JPAEmitterWorkData)  /* 1678ac */
    *(.text._ZN2MR16calcRailPointPosEPN9JGeometry5TVec3IfEEPK9LiveActori)  /* 1678b4 */
    . += 68;
    *(.text._ZN10MarioActor10updateHandEv)  /* 167908 */
    . += 372;
    *(.text._ZNK9GameScene4drawEv)  /* 167c44 */
    . += 52;
    *(.text._ZN2MR15getMirrorCameraEv)  /* 167cec */
    . += 8;
    *(.text._ZNK17NrvStarPieceGroup15HostTypeNrvFlow7executeEP5Spine)  /* 167d08 */
    . += 4;
    *(.text.__wrap_snprintf)  /* 167d14 */
    . += 80;
    *(.text.osConvertVirtToPhys)  /* 167d90 */
    *(.text._ZN4nw4r3lyt12_GLOBAL__N_1L20GetHermiteCurveValueEfPKNS0_3res10HermiteKeyEm.part.0)  /* 167e04 */
    . = ALIGN(8192);
    *(.text._ZNK17NrvSubmarineSteam13HostTypeSteam7executeEP5Spine)  /* 168000 */
    *(.text._ZN5Mario11checkGroundEv)  /* 168008 */
    . += 384;
    *(.text._ZN22CameraViewInterpolator17reduceOscillationEv)  /* 169b08 */
    . = ALIGN(8192);
    *(.text._ZN15CameraLocalUtil8setUpVecEP6CameraRKN9JGeometry5TVec3IfEE)  /* 16a000 */
    *(.text._ZNK10NrvCreeper14CreeperNrvFree7executeEP5Spine)  /* 16a020 */
    *(.text._ZNK10MarioActor17drawIndirectModelEv)  /* 16a024 */
    . += 44;
    *(.text._ZN15CameraLocalUtil13getWatchUpVecEPK6Camera)  /* 16a204 */
    *(.text._ZN2MR18isOffPlayerControlEv)  /* 16a20c */
    . += 4;
    *(.text._ZN15CameraLocalUtil11getWatchPosEPK6Camera)  /* 16a214 */
    . += 36;
    *(.text._ZN19ReplaceTagProcessor7ReplaceEPwPKw)  /* 16a244 */
    *(.text._lseek_r)  /* 16a370 */
    . += 52;
    *(.text._ZNK11OceanSphere4drawEv)  /* 16a438 */
    *(.text._ZN7SnowMan17calcAndSetBaseMtxEv)  /* 16a6e4 */
    . += 4;
    *(.text._ZN9CameraMan8activateEP14CameraDirector)  /* 16a740 */
    . += 56;
    *(.text._ZN8JMapInfoC2Ev)  /* 16a79c */
    *(.text._ZN16MultiEventCamera18changeTargetPlayerEv)  /* 16a7b4 */
    . += 16;
    *(.text._ZN11MarioModule10playEffectEPKc)  /* 16a7fc */
    *(.text._ZN2MR17isPlayerInAreaObjEPKc)  /* 16a804 */
    . += 12;
    *(.text._ZN14SwingRopePoint8addAccelERKN9JGeometry5TVec3IfEE)  /* 16a82c */
    . += 4;
    *(.text._ZN32GameSystemStationedArchiveLoader6updateEv)  /* 16a864 */
    *(.text._ZN13FaceJointCtrl19setCallBackFunctionEv)  /* 16a868 */
    *(.text._ZN19ScenarioSelectScene6updateEv)  /* 16a878 */
    . += 24;
    *(.text._ZNK20PowerStarEventKeeper9isSuccessEPKcl)  /* 16a928 */
    *(.text._ZN26CollisionCategorizedKeeper26createAreaPolygonListArrayEP8TrianglemPN9JGeometry5TVec3IfEEm)  /* 16a998 */
    . += 48;
    *(.text.OSEnableScheduler)  /* 16abc0 */
    *(.text._ZN11J3DMaterial4diffEm)  /* 16abe8 */
    . += 20;
    *(.text._ZNK12J3DModelData15syncJ3DSysFlagsEv)  /* 16ac00 */
    . += 52;
    *(.text._ZN9CameraMan10deactivateEP14CameraDirector)  /* 16ac58 */
    *(.text._ZN2MR18getFloorCodeStringEPK8Triangle)  /* 16ac7c */
    . += 4;
    *(.text._ZN17WaterAreaFunction14tryInOceanAreaERKN9JGeometry5TVec3IfEEP9WaterInfo)  /* 16aca4 */
    . += 80;
    *(.text._ZN15MorphItemObjNeo17calcAndSetBaseMtxEv)  /* 16ae14 */
    . += 312;
    *(.text._ZN5Mario17tryForcePowerJumpERKN9JGeometry5TVec3IfEEb)  /* 16b28c */
    . += 32;
    *(.text._ZNK5Mario18getTargetWalkSpeedEv)  /* 16b368 */
    . += 32;
    *(.text.recordArena)  /* 16b480 */
    *(.text._ZN21GameSceneLayoutHolder8movementEv)  /* 16b7d4 */
    . += 12;
    *(.text._ZN14CubeCameraArea8movementEv)  /* 16b810 */
    . += 4;
    *(.text.__wrap__ZN13TurnJointCtrl19setCallBackFunctionEv)  /* 16b884 */
    *(.text._ZN4Pole8calcAnimEv)  /* 16b8d0 */
    *(.text._ZN15AudRhythmHolder18copyInfoFromParserEv)  /* 16b8e0 */
    *(.text._ZNK10MarioActor15checkButtonTypeEtb)  /* 16bce8 */
    . += 16;
    *(.text._ZN12_GLOBAL__N_1L13groupMatricesEP14J3DShapePacketRKNS_8N3DGroupEPA3_A4_f)  /* 16bdec */
    . += 4;
    *(.text._ZNK19NrvDesertMovingLand15HostTypeWaitTop7executeEP5Spine)  /* 16bf34 */
    . = ALIGN(8192);
    *(.text._ZN5Mario14callExtraTasksEm)  /* 16c000 */
    . += 48;
    *(.text._ZN2MR12setBaseScaleEP9LiveActorRKN9JGeometry5TVec3IfEE)  /* 16c100 */
    *(.text._ZN12_GLOBAL__N_1L14drawLineDirectERKN9JGeometry5TVec3IfEES4_mf)  /* 16c134 */
    . += 116;
    *(.text._ZNK7Trapeze4drawEv)  /* 16c37c */
    *(.text._ZN9AudSystem20updateHomeButtonMenuEv)  /* 16c5c8 */
    . += 88;
    *(.text._ZN14JASAudioThread11DSPCallbackEPv)  /* 16c6e8 */
    . += 24;
    *(.text._ZN10KameckBeam8calcAnimEv)  /* 16c75c */
    *(.text._ZNK12NrvEyeBeamer16EyeBeamerNrvWait7executeEP5Spine)  /* 16c778 */
    . += 44;
    *(.text._ZNK4WPad23getEnableAccelPastCountEm)  /* 16c7a8 */
    . += 44;
    *(.text._ZN2MR17isPlayerGCapturedEv)  /* 16c7e8 */
    . += 8;
    *(.text._ZNK15NrvPenguinCoach19PenguinCoachNrvWait7executeEP5Spine)  /* 16c828 */
    *(.text._ZN21MirrorReflectionModel8movementEv)  /* 16c858 */
    . += 8;
    *(.text._ZN9J3DModelX6drawInEP11J3DMaterialbPA4_fP8J3DModel)  /* 16c900 */
    . += 116;
    *(.text._ZN23SkeletalFishRailControl6getMtxEPN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEEf)  /* 16d320 */
    . += 48;
    *(.text._ZNK16KCollisionServer13getAttributesEm)  /* 16d520 */
    . += 64;
    *(.text._ZN9Butterfly12attackSensorEP9HitSensorS1_)  /* 16d580 */
    . += 8;
    *(.text._ZL14drawFlagSharedRK4Flag)  /* 16d5d4 */
    . += 28;
    *(.text._ZN2MR17getWallCodeStringEPK8Triangle)  /* 16db54 */
    . += 16;
    *(.text._ZN13LensFlareRing11controlAnimEv)  /* 16db88 */
    . += 8;
    *(.text._ZN2MR22calcPlayerFaceStarePosEPN9JGeometry5TVec3IfEEPA4_fS5_)  /* 16dc44 */
    *(.text._ZNK18NrvSimpleEffectObj12HostTypeWait7executeEP5Spine)  /* 16dcac */
    *(.text._ZN2MR11isOnSwitchAEPK9LiveActor)  /* 16dcb0 */
    . += 40;
    *(.text._ZN8JASTrack5pauseEb)  /* 16dce0 */
    . += 36;
    *(.text._ZN22CameraViewInterpolator15updateCalcStateEPK15CameraTargetObj)  /* 16dd54 */
    . = ALIGN(8192);
    *(.text._ZN8AudMeMgr6updateEv)  /* 16e000 */
    *(.text._ZN2MR9onSwitchBEP9LiveActor)  /* 16e020 */
    *(.text._ZN12TalkNodeCtrl17resetTempFlowNodeEv)  /* 16e028 */
    *(.text.hostInterruptTakeIdleTicks)  /* 16e040 */
    . += 156;
    *(.text._ZN4nw4r2ut14TextWriterBaseIwE16CalcLineRectImplEPNS0_4RectEPPKwi)  /* 16e100 */
    . += 12;
    *(.text.fabsf)  /* 16e588 */
    . += 84;
    *(.text._ZN17AstroDomeBlueStar7exeWaitEv)  /* 16e5ec */
    . += 24;
    *build/3ds/obj/src/Game/Camera/CameraContext.o(.text._ZN9JGeometry9TMatrix34INS_10SMatrix34CIfEEE6invertERKS3_.isra.0)  /* 16e7a0 */
    . += 56;
    *(.text._ZN12_GLOBAL__N_1L9submitFarERKNS_11NativeModelERK12HostGfxStateRA3_A4_KfPK14ActorLightInfo)  /* 16e924 */
    . += 108;
    *(.text._ZN2MR12isDemoActiveEPKc)  /* 16ea2c */
    . += 8;
    *(.text.C3D_StencilTest)  /* 16ea80 */
    *(.text._ZNK2MR10FunctorV0MIPK20ParticleDrawExecutorMS1_KFvvEEclEv)  /* 16eac0 */
    . += 52;
    *(.text.hostLogFlush)  /* 16eb14 */
    . += 16;
    *(.text._ZN28BaseMatrixFollowTargetHolder8movementEv)  /* 16ebc0 */
    . += 32;
    *(.text._ZN29PlaneInCylinderGravityCreator10getGravityEv)  /* 16ec70 */
    . += 12;
    *(.text._ZNK21CamTranslatorParallel9getCameraEv)  /* 16ec84 */
    *(.text._ZN8GCapture10tryCaptureEv)  /* 16ec8c */
    *(.text._ZNK12TalkNodeCtrl20getCurrentNodeBranchEv)  /* 16ed80 */
    . += 4;
    *(.text._ZNK8RailPart8getParamEf)  /* 16eda0 */
    *(.text._ZNK11LayoutActor12getNerveStepEv)  /* 16edc0 */
    *(.text._ZN2MR16isEqualSceneNameEPKc)  /* 16edcc */
    . += 4;
    *(.text._ZN6BigFan7exeWaitEv)  /* 16ede8 */
    . += 56;
    *(.text._ZN7WarpPod7controlEv)  /* 16ee8c */
    . += 164;
    *(.text._ZN17ClippingActorInfo15setTypeToSphereEfPKN9JGeometry5TVec3IfEE)  /* 16f024 */
    . += 4;
    *(.text._ZN10MarioActor13addRushSensorEP9HitSensorb)  /* 16f040 */
    . += 32;
    *(.text._ZN13CollisionCode11getWallCodeERK12JMapInfoIter)  /* 16f0b4 */
    *(.text._ZN2MR20calcPositionUpOffsetEPN9JGeometry5TVec3IfEEPK9LiveActorf)  /* 16f0c4 */
    . += 40;
    *(.text._Z13DsyncFrame2chmmm)  /* 16f148 */
    . += 64;
    *(.text._ZN12PhantomTorch7exeWaitEv)  /* 16f1e0 */
    . += 16;
    *(.text._ZN2MR16isThroughPolygonEPK8Triangle)  /* 16f23c */
    . += 12;
    *(.text._ZN12DemoFunction27isRegisteredDemoActionNerveEPK9LiveActor)  /* 16f2c0 */
    . += 4;
    *(.text._ZN12_GLOBAL__N_1L13drawFrameRectEffffmPvPKf.constprop.0)  /* 16f2e4 */
    . += 40;
    *(.text._ZN7UFOBase7exeMoveEv)  /* 16f488 */
    . += 8;
    *(.text._ZN9SnowFloor14calcLocalPointERKN9JGeometry5TVec3IfEEPS2_)  /* 16f504 */
    . += 28;
    *(.text._ZNK4nw4r2ut14TextWriterBaseIwE14CalcStringRectEPNS0_4RectEPKwi)  /* 16f624 */
    *(.text._ZNK17ClipAreaDropLaser4drawEv)  /* 16f66c */
    . += 132;
    *(.text._ZN2MR17tryTalkNearPlayerEP15TalkMessageCtrl)  /* 16f7a8 */
    . += 64;
    *(.text._ZN2MR18rotateQuatRollBallEPN9JGeometry6TQuat4IfEERKNS0_5TVec3IfEES7_f)  /* 16f820 */
    . += 24;
    *(.text._ZN16SkeletalFishBaby9calcJointEPN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEERK19JointControllerInfo)  /* 16f944 */
    *(.text._ZNK15HitSensorKeeper9getSensorEPKc)  /* 16f988 */
    . += 20;
    *(.text._ZNK10MarioActor15drawSpinInhibitEv)  /* 16fa2c */
    . += 8;
    *(.text._ZN12XanimePlayer15changeAnimationEPK15XanimeGroupInfo)  /* 16fa38 */
    *(.text._ZN16GameDataFunction18canOnGameEventFlagEPKc)  /* 16fb6c */
    . += 68;
    *(.text._ZNK21ClippingActorInfoList8isInListEPK9LiveActor)  /* 16fbe8 */
    . += 68;
    *(.text._ZN7Creeper7controlEv)  /* 16fc74 */
    . += 36;
    *(.text._ZNK15NrvPressureBase19PressureBaseNrvWait7executeEP5Spine)  /* 16fd8c */
    . += 12;
    *(.text._ZN13SysInfoWindow8calcAnimEv)  /* 16fda0 */
    . += 16;
    *(.text._ZN8TicoRail7exeTalkEv)  /* 16fdf0 */
    *(.text._ZN19CameraHeightArrange21updateHeightAndOffsetEv)  /* 16fea4 */
    . = ALIGN(8192);
    *(.text._ZN2MR18calcScreenPositionEPN9JGeometry5TVec2IfEERKNS0_5TVec3IfEE)  /* 170000 */
    . += 52;
    *(.text._ZN4nw4r2ut14TextWriterBaseIwEC2Ev)  /* 1700b0 */
    . += 52;
    *(.text.gxCmdQueueInterrupt)  /* 17012c */
    *(.text.hostAudioSlotFree)  /* 170210 */
    . += 532;
    *(.text._ZN12ElectricBall4Ball14updatePositionERKN9JGeometry10TPosition3INS1_9TMatrix34INS1_10SMatrix34CIfEEEEEE)  /* 170470 */
    . += 52;
    *(.text._ZNK10NrvPenguin14PenguinNrvWait7executeEP5Spine)  /* 170524 */
    *(.text._ZN6TDDraw16setDirectViewMtxEPA4_f)  /* 17052c */
    *(.text._ZN12_GLOBAL__N_1L7placeOfEPKv)  /* 170538 */
    . += 52;
    *(.text.hostGfxArenaEpoch)  /* 170614 */
    . += 36;
    *(.text._ZN5Mario16forceStopTornadoEv)  /* 170670 */
    . += 64;
    *(.text.__libc_cond_broadcast)  /* 17074c */
    *(.text._ZNK18CameraTargetHolder8isMovingEv)  /* 170770 */
    . += 40;
    *(.text._ZNK14NrvPlantMember15HostTypeNrvHint7executeEP5Spine)  /* 1707cc */
    . += 76;
    *(.text._ZN13LensFlareLine11controlAnimEv)  /* 170820 */
    . += 28;
    *(.text.__wrap__ZNK11MarioModule14isInputDisableEv)  /* 1708a4 */
    . += 16;
    *(.text._ZN12_GLOBAL__N_1L10dirTypeVelEPK18JPAEmitterWorkDataPK15JPABaseParticlePN9JGeometry5TVec3IfEE)  /* 1709c8 */
    . += 52;
    *(.text._ZN2MR12setRailCoordEP9LiveActorf)  /* 170a18 */
    *(.text._Z24rvl3DSMapJUTTextureCoordPK10JUTTextureffRfS2_)  /* 170a20 */
    . += 28;
    *(.text._ZNK14CameraDirector15isEnableToResetEv)  /* 170b08 */
    *(.text._ZN2MR25getCorePadEnablePastCountEl)  /* 170b40 */
    . += 12;
    *(.text._ZN4nw4r3lyt6detail21IsModulateVertexColorEPNS_2ut5ColorEh)  /* 170b60 */
    *(.text._ZN4nw4r3lyt6detail8DrawQuadERKNS_4math4VEC2ERKNS0_4SizeEhPA4_S4_PKNS_2ut5ColorE)  /* 170bac */
    *(.text._ZN12MultiEmitter20stopEmitterOnClippedEv)  /* 170e10 */
    . += 16;
    *(.text.OSLockMutex)  /* 170ef4 */
    *(.text.__libc_lock_acquire_recursive)  /* 170fa0 */
    *(.text._ZN16JASRegisterParam4initEv)  /* 170fbc */
    *(.text._ZN9J3DTexMtx4calcEPA4_Kf)  /* 170fe0 */
    *(.text._ZN8J3DModel12calcMaterialEv)  /* 170fe4 */
    . += 32;
    *(.text._ZNK10WPadButton12testTriggerAEv)  /* 171140 */
    *(.text._ZNK10WPadButton12testTriggerZEv)  /* 171150 */
    *(.text._ZN2MR19isBindedGroundWaterEPK9LiveActor)  /* 171160 */
    *(.text._ZN4nw4r2ut16TagProcessorBaseIwE7ProcessEtPNS0_12PrintContextIwEE)  /* 1711c0 */
    . += 4;
    *(.text._ZN2MR14tryStartActionEPK9LiveActorPKc)  /* 171240 */
    . += 40;
    *(.text._ZN2MR10isOnPlayerEPK9HitSensor)  /* 1712d8 */
    . += 8;
    *(.text._ZN12_GLOBAL__N_1L15keepOwnerColorsEPK8J3DModeltRKNS_9MatValuesE)  /* 171308 */
    . += 116;
    *(.text._ZNK13LightDirector15loadLightPlayerEv)  /* 1714e0 */
    . += 8;
    *(.text._ZN10JSUPtrList6removeEP10JSUPtrLink)  /* 171504 */
    *(.text._ZN12JKRSolidHeap7do_freeEPv)  /* 17159c */
    *(.text._ZNK17JUTConsoleManager4drawEv)  /* 1715a0 */
    . += 76;
    *(.text._ZNK10WPadButton15testButtonRightEv)  /* 171670 */
    *(.text._ZNK10JUTNameTab8getIndexEPKc)  /* 171680 */
    . += 84;
    *(.text._ZN11BegomanBase22checkTouchElectricRailEb)  /* 171774 */
    . += 152;
    *(.text._ZN14CollisionParts14projectToPlaneEPN9JGeometry5TVec3IfEERKS2_S5_S5_)  /* 171964 */
    . += 32;
    *(.text._ZNK7LodCtrl14isShowLowModelEv)  /* 1719e0 */
    *(.text._ZNK15J3DAnmTevRegKey14getTevColorRegEtP11_GXColorS10)  /* 171a00 */
    . += 56;
    *(.text._ZN15SuperSpinDriver7exeWaitEv)  /* 171c98 */
    . += 52;
    *(.text._ZNK11LayoutActor16getLayoutManagerEv)  /* 171e20 */
    *(.text._ZN2MR15isStopAnimFrameEPK11LayoutActor)  /* 171e28 */
    *(.text._ZN4nw4r3lyt4Pane14FindPaneByNameEPKcb)  /* 171e30 */
    . += 76;
    *(.text._ZN30FloaterFloatingForceTypeSpring5tryOnEv)  /* 171f10 */
    . = ALIGN(8192);
    *(.text._ZN5Mario14calcFrontFloorEv)  /* 172000 */
    . += 948;
    *(.text._ZN13CameraManGame12setCubeChunkEN14CubeCameraArea9ECategoryE)  /* 172a88 */
    . += 72;
    *(.text._ZN2MR29getShadowNearProjectionLengthEPK9LiveActor)  /* 172b60 */
    . += 16;
    *(.text._ZN9HitSensor14receiveMessageEmPS_)  /* 172c00 */
    . += 4;
    *(.text._ZN2MR12isBckStoppedEPK9LiveActor)  /* 172c24 */
    *(.text._ZNK15NrvElectricBall12HostTypeWait7executeEP5Spine)  /* 172c2c */
    *(.text._ZN8NPCActor13turnToDefaultEf)  /* 172c30 */
    *(.text._ZN13CollapsePlane7controlEv)  /* 172e9c */
    . += 4;
    *(.text.memchr)  /* 172ebc */
    . += 32;
    *(.text._ZNK18DrawBufferExecuter7drawOpaEv)  /* 172fc4 */
    . += 772;
    *(.text._ZN2MR17normalizeAngleAbsEf)  /* 173304 */
    . += 4;
    *(.text._ZN14LayoutPaneCtrl8calcAnimEv)  /* 173340 */
    . += 16;
    *(.text._ZN2MR29getCurrentRailPointArg1NoInitEPK9LiveActorPl)  /* 173390 */
    . += 16;
    *(.text._ZN6TDDraw10setViewMtxEPA4_f)  /* 1733b4 */
    . += 4;
    *(.text._ZN12PenguinCoach17calcAndSetBaseMtxEv)  /* 1733c4 */
    . += 12;
    *(.text._ZNK14NrvRunawayTico20RunawayTicoNrvGuide07executeEP5Spine)  /* 1733ec */
    *(.text._ZNK13NrvPalmIsland18PalmIslandNrvFloat7executeEP5Spine)  /* 1733f4 */
    . += 8;
    *(.text._ZN12_GLOBAL__N_1L13createTextureEmmmmm)  /* 173404 */
    . += 4;
    *(.text._ZN13BrightObjBase23checkVisibilityOfSphereEtRK13BrightCamInfo)  /* 1734a0 */
    . += 788;
    *(.text._ZNK12CameraFollow25getMagnitudeOfMovingRoundEv)  /* 173ab8 */
    . += 48;
    *(.text._ZNK11WireGravity20calcOwnGravityVectorEPN9JGeometry5TVec3IfEEPfRKS2_)  /* 173bec */
    . += 384;
    *(.text._ZN20CoconutTreeLeafGroup7controlEv)  /* 173ec4 */
    . = ALIGN(8192);
    *(.text._ZNK9JGeometry10TRotation3INS_9TMatrix34INS_10SMatrix34CIfEEEEE7getQuatERNS_6TQuat4IfEE)  /* 174000 */
    *(.text._ZNK11CubeGravity15calcEdgeGravityERKN9JGeometry5TVec3IfEElPS2_Pf.part.0)  /* 1741f8 */
    . += 136;
    *(.text._Z22rvlNativeCrystalCoversPA4_KfRK3Vecf)  /* 174564 */
    . += 24;
    *(.text._ZN2MR13isTalkTalkingEPK15TalkMessageCtrl)  /* 1746a8 */
    . += 136;
    *(.text._ZN12ClipAreaDrop7controlEv)  /* 174744 */
    *(.text._ZNK9NrvRabbit13RabbitNrvTalk7executeEP5Spine)  /* 1747cc */
    . += 4;
    *(.text._ZN2MR40isOnGameEventFlagTamakoroTutorialAtFirstEv)  /* 1747d8 */
    *(.text._ZNK8Kabokuri17isEnablePointBindEv)  /* 1747e4 */
    *(.text._ZN23CamTranslatorFixedThere8setParamEPK16CameraParamChunk)  /* 174844 */
    *(.text._ZN15MorphItemObjNeo7controlEv)  /* 17486c */
    . += 236;
    *(.text._ZNK20GameEventFlagStorage4isOnEPK13GameEventFlag)  /* 174b00 */
    *(.text._ZN2MR16isActiveClipAreaEv)  /* 174b20 */
    . += 16;
    *(.text._ZN2MR30getLensFlareDrawSyncTokenIndexEv)  /* 174b48 */
    . += 8;
    *(.text._ZN13SysInfoWindow8movementEv)  /* 174b68 */
    *(.text.C3D_FogGasMode)  /* 174ba8 */
    *(.text.C3D_FogLutBind)  /* 174bf4 */
    . += 28;
    *(.text._ZNK11MarioModule9checkLvlAEv)  /* 174c40 */
    . += 16;
    *(.text._ZNK9WaterInfo9isInWaterEv)  /* 174c60 */
    . += 4;
    *(.text._ZN9NoteGroup8movementEv)  /* 174ca0 */
    . += 28;
    *(.text._ZNK14WipeHolderBase8isWipeInEv)  /* 174d04 */
    . += 4;
    *(.text._ZNK10NrvWoodBox14WoodBoxNrvWait7executeEP5Spine)  /* 174d18 */
    . += 8;
    *(.text._ZN17DummyDisplayModel7controlEv)  /* 174d24 */
    . += 12;
    *(.text._ZN14CameraDirector15controlCameraSEEv.part.0)  /* 174d60 */
    . += 236;
    *(.text._ZNK10MarioActor15drawSearchLightEv)  /* 17516c */
    *(.text._ZNK19NrvTalkBalloonShort23TalkBalloonShortNrvTalk7executeEP5Spine)  /* 17537c */
    *(.text.C3D_DrawElements)  /* 175384 */
    . += 44;
    *(.text.vprintf)  /* 1755cc */
    . += 20;
    *(.text._ZN18JPAFieldConvection4calcEP18JPAEmitterWorkDataP13JPAFieldBlockP15JPABaseParticle)  /* 17560c */
    . += 4;
    *(.text._ZNK16DemoActionKeeper27isRegisteredDemoActionNerveEPK9LiveActor)  /* 1757a0 */
    . += 24;
    *(.text.memcpy)  /* 1757c0 */
    . += 16;
    *(.text._ZN8Meramera7exeWaitEv)  /* 175884 */
    *(.text._ZNK17JAUSoundAnimation18getStartSoundIndexEf)  /* 175a10 */
    . += 44;
    *(.text._ZN10MarioActor10playEffectEPKc)  /* 175ad4 */
    . += 36;
    *(.text._ZN13RotateMoveObj7exeMoveEv)  /* 175b60 */
    . += 12;
    *(.text._ZNK11MarioModule10getCamDirZEv)  /* 175c4c */
    . += 240;
    *(.text._ZN11FireBarBall7controlEv)  /* 175d4c */
    . += 36;
    *(.text._ZN19StarPointerDirector6updateEv)  /* 175da8 */
    . += 72;
    *(.text._ZNK14NrvCrystalCage18CrystalCageNrvWait7executeEP5Spine)  /* 175f24 */
    . = ALIGN(8192);
    *(.text._ZN28J3DMtxCalcCalcTransformBasic13calcTransformERK16J3DTransformInfo)  /* 176000 */
    . += 12;
    *(.text._ZN20ImageEffectStateImpl16StateBloomNormal12setThresholdEh)  /* 176104 */
    *(.text._ZN11J3DMaterial14calcCurrentMtxEv)  /* 17610c */
    . += 8;
    *(.text._ZN12MultiEmitter13createEmitterEv)  /* 176524 */
    . += 8;
    *(.text._ZN15RandomEffectObj7controlEv)  /* 176548 */
    . += 80;
    *(.text._ZN2MR37executeRequirementDisconnectDrawDelayEv)  /* 176680 */
    . += 12;
    *(.text._ZN10WPadRumble24vibratePatternIfNotExistEPKvPKc)  /* 17670c */
    . += 24;
    *(.text._ZN7Penguin7exeDiveEv)  /* 176758 */
    *(.text._ZN17AudAnmSoundObject10playsSoundEPK22JAUSoundAnimationSoundRKN9JGeometry5TVec3IfEEf)  /* 1767c0 */
    . += 20;
    *(.text._ZN6TDDraw19setDirectBlendStateEhhh)  /* 176860 */
    . += 60;
    *(.text._ZN2MR8vecBlendERKN9JGeometry5TVec3IfEES4_PS2_f)  /* 1768c8 */
    *(.text.__wrap__ZNK19XanimeResourceTable13findResMotionEPKc)  /* 176914 */
    *(.text._ZN2MR22getCollisionSensorTypeEPK14CollisionParts)  /* 176a94 */
    . += 136;
    *(.text.__fpclassifyf)  /* 176b28 */
    . += 352;
    *(.text.effectiveStage)  /* 176ce4 */
    . += 300;
    *(.text.frameCallback)  /* 176f40 */
    . += 80;
    *(.text._ZNK4nw4r2ut10CharWriter13GetFontHeightEv)  /* 176fd4 */
    . += 4;
    *(.text._ZN2MR23changeEventCameraTargetEPK15ActorCameraInfoPKcRK15CameraTargetArg)  /* 177004 */
    . += 4;
    *(.text._ZN2MR11tmpMtxScaleEfff)  /* 177010 */
    *(.text._Z23JPALoadCalcTexCrdMtxAnmP18JPAEmitterWorkDataP15JPABaseParticle)  /* 177028 */
    *(.text._ZN15HitSensorKeeper10invalidateEv)  /* 177164 */
    *(.text._ZN13LightFunction21tryFindNewAreaLightIDERKN9JGeometry5TVec3IfEEP11ZoneLightID)  /* 1771a0 */
    . += 20;
    *(.text._ZN6Butler7controlEv)  /* 1771e8 */
    . += 8;
    *(.text._ZN2MR15getJ3DModelDataEPK9LiveActor)  /* 177320 */
    *(.text._ZN13MarioAnimator16switchMirrorModeEv)  /* 177330 */
    . += 36;
    *(.text._Z26rvl3DSInvalidateJUTTexturePK10JUTTexture)  /* 177458 */
    . += 52;
    *(.text._ZN13CollapsePlane17calcAndSetBaseMtxEv)  /* 177560 */
    . += 4;
    *(.text._ZNK4WPad19getValidStatusCountEv)  /* 1775e4 */
    *(.text._ZN13AudRhythmWrap10rhythmProcEv)  /* 1775ec */
    . += 12;
    *(.text._ZN11JAUSoundMgr6mixOutEv)  /* 177608 */
    . += 4;
    *(.text._Z22rvlNativeClipTakeStatsRmS_S_S_S_Ry)  /* 177638 */
    *(.text._Z19rvlNativeClipNeededRK13RvlNativeDrawRK16HostGfxTransform)  /* 177944 */
    . += 8;
    *(.text._ZN12AudAudience_ILi4E17AudDopplerAudibleILi4EE23AudDopplerAudienceState31AudAudience_withSetting_dopplerE12calcPriorityEP10JAIAudible)  /* 177b6c */
    . = ALIGN(8192);
    *(.text._ZN10MarioActor17calcViewMainModelEv)  /* 178000 */
    . += 44;
    *(.text._ZN2MR23executeTextBoxRecursiveEP11LayoutActorPKcRK25TextBoxRecursiveOperation)  /* 1780a4 */
    . += 20;
    *(.text._Z17JPARegistAlphaEnvP18JPAEmitterWorkDataP15JPABaseParticle)  /* 178228 */
    . += 12;
    *(.text._ZNK15ParallelGravity20calcOwnGravityVectorEPN9JGeometry5TVec3IfEEPfRKS2_)  /* 178320 */
    *(.text._ZN9ItemBlock8calcAnimEv)  /* 178408 */
    . += 20;
    *(.text._ZN19NameObjListExecutor12removeToDrawEP7NameObji)  /* 178458 */
    *(.text.linearAlloc)  /* 178460 */
    *(.text._ZNK13JAUSoundTable9getTypeIDE10JAISoundID)  /* 178468 */
    . += 16;
    *(.text._ZN12_GLOBAL__N_1L11drawPolygonERKN9JGeometry5TVec3IfEES4_S4_S4_ffffmmff.constprop.0)  /* 1784f8 */
    . += 16;
    *(.text._ZN2MR13setMtxAxisXYZEPA4_fRKN9JGeometry5TVec3IfEES6_S6_)  /* 1785f4 */
    *(.text._ZN4nw4r3lyt6detail17SetNativeMaterialEPKNS1_18NativeQuadMaterialE)  /* 178640 */
    *(.text._ZN14CameraDirector23removeEndEventAtLandingElPKc)  /* 178650 */
    . += 8;
    *(.text._ZN2MR15rotateVecDegreeEPN9JGeometry5TVec3IfEERKS2_f)  /* 178760 */
    . += 20;
    *(.text._ZNK12JPABaseShape5setGXEP18JPAEmitterWorkData)  /* 178780 */
    . += 44;
    *(.text._ZNK14ActorLightCtrl9loadLightEv)  /* 1788e0 */
    . += 4;
    *(.text._ZN4Mogu7controlEv)  /* 178948 */
    . += 8;
    *(.text._ZN9Collision16getStrikeInfoMapEm)  /* 178958 */
    *(.text._ZN16HomeButtonLayout11exeDeactiveEv)  /* 178980 */
    . += 44;
    *(.text._ZN15CameraLocalUtil9getTargetEPK6Camera)  /* 178a20 */
    *(.text._ZN14CameraDirector9getTargetEv)  /* 178a2c */
    *(.text._ZN18CameraTargetHolder3getEv)  /* 178a34 */
    . += 8;
    *(.text._ZN9AudSystem15getPlayCountMinE10JAISoundID)  /* 178a44 */
    . += 4;
    *(.text._ZNK20ImageEffectStateImpl16StateBloomSimple9getEffectEv)  /* 178aa4 */
    . += 8;
    *(.text._ZN6JPA3DS5beginE12_GXPrimitive)  /* 178ac0 */
    . += 60;
    *(.text._ZN11ActorShadow24getShadowControllerCountEPK9LiveActor)  /* 178b28 */
    *(.text._ZN11EarthenPipe7controlEv)  /* 178b30 */
    . += 48;
    *(.text._ZNK12XanimePlayer11isTerminateEv)  /* 178ba8 */
    . += 8;
    *(.text._ZNK15StageDataHolder21getCurrentStartZoneIdEv)  /* 178bc8 */
    . += 24;
    *(.text._ZN12MogucchiHill7exeMoveEv)  /* 178c10 */
    *(.text._ZN22CameraViewInterpolator16setInterpolationEm)  /* 178d68 */
    . += 80;
    *(.text._ZN4nw4r3lyt6detail14GetTextureSizeEPNS0_8MaterialEh)  /* 178de8 */
    . += 12;
    *(.text._ZN14CameraDirector15updateCameraManEv)  /* 178e44 */
    . += 60;
    *(.text._ZNK15ScreenPreserver4drawEv)  /* 178f04 */
    . += 16;
    *(.text.hostNw4cInit)  /* 178f24 */
    . += 20;
    *(.text._ZN12_GLOBAL__N_1L15calcVecToPlayerEPN9JGeometry5TVec3IfEEPK9LiveActor)  /* 1791c0 */
    . += 288;
    *(.text.gxCmdQueueDoCommands.part.0)  /* 179340 */
    . += 28;
    *(.text._ZN5Mario13initJumpParamEv)  /* 1793c0 */
    *(.text.__wrap__ZNK20PlanetGravityManager22calcTotalGravityVectorEPN9JGeometry5TVec3IfEEP11GravityInfoRKS2_mm)  /* 179554 */
    . += 8;
    *(.text._ZNK10MarioActor13drawModelBlurEv.part.0)  /* 179cb8 */
    . = ALIGN(8192);
    *(.text._ZNK10WPadButton16isChangeAnyStateEv)  /* 17a000 */
    *(.text._ZN22AudBgmVolumeController6updateEv)  /* 17a018 */
    . += 100;
    *(.text._ZN2MR15isOperatingWPadEl)  /* 17a0e0 */
    . += 176;
    *(.text._ZNK20NrvKoopaSequencerVs330KoopaSequencerVs3NrvWaitPlayer7executeEP5Spine)  /* 17a1d0 */
    *(.text._Z8rvlTouchRK12TriangleNearRKN9JGeometry5TVec3IfEEf)  /* 17a1d8 */
    . += 136;
    *(.text._ZN12_GLOBAL__N_1L14rememberCachedERKNS_10CacheEntryE)  /* 17a4a4 */
    . += 444;
    *(.text._ZN2MR13scaleMtxToDirEPN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEERKNS0_5TVec3IfEESB_)  /* 17a770 */
    . += 76;
    *(.text._ZN10MarioActor14sendBodyAttackEP9HitSensor)  /* 17a8cc */
    . += 4;
    *(.text.__wrap__ZN13MarioAnimator4calcEv)  /* 17aac0 */
    . += 20;
    *(.text._ZNK6Kuribo17isEnablePointBindEv)  /* 17ad50 */
    . += 20;
    *(.text._ZN12_GLOBAL__N_1L13loadConstantsERKNS_9MatValuesEPKhR12HostGfxState)  /* 17adc4 */
    *(.text.__wrap__ZNK10DrawBuffer7drawOpaEv)  /* 17aeb4 */
    . += 20;
    *(.text._ZN2MR22setupDrawForNW4RLayoutEfb)  /* 17afc4 */
    . += 4;
    *(.text._ZN10MarioActor19updateActionTriggerEv)  /* 17b060 */
    . += 4;
    *(.text._ZN5Mario12checkTornadoEv)  /* 17b0e4 */
    . += 12;
    *(.text._ZN5Mario20moveRelativePositionEm)  /* 17b108 */
    . += 32;
    *(.text._ZN2MR22isPressedRoofAndGroundEPK9LiveActor)  /* 17b3e0 */
    . += 20;
    *(.text._ZNK12CameraHolder10getIndexOfEPKc)  /* 17b4dc */
    . += 28;
    *(.text._ZN21JointControlDelegatorI14PunchingKinokoE15calcJointMatrixEPN9JGeometry10TPosition3INS2_9TMatrix34INS2_10SMatrix34CIfEEEEEERK19JointControllerInfo)  /* 17b544 */
    *(.text._ZN14LayoutCoreUtil17setTextBoxMessageEPN4nw4r3lyt7TextBoxEPKw)  /* 17b5a4 */
    . += 8;
    *(.text._ZN6Takobo7controlEv)  /* 17b5f4 */
    . += 36;
    *(.text._ZN12XanimePlayer8clearAnmEt)  /* 17b7c0 */
    . += 44;
    *(.text._ZN10KameckBeam8exeShootEv)  /* 17b80c */
    . += 28;
    *(.text._ZNK4nw4r2ut14TextWriterBaseIwE15CalcStringWidthEPKwi)  /* 17b928 */
    . += 12;
    *(.text._ZN9LiveActor8calcAnimEv)  /* 17b9a0 */
    . += 64;
    *libgcc.a:_divsi3.o(.text)  /* 17ba40 */
    . += 96;
    *(.text._ZN15ScenarioStarter12turnBindHeadERKN9JGeometry5TVec3IfEEf)  /* 17bce0 */
    . = ALIGN(8192);
    *(.text._ZN2MR10offSwitchAEP9LiveActor)  /* 17c000 */
    *(.text._ZN19FirePressureRadiate17calcAndSetBaseMtxEv)  /* 17c008 */
    *(.text._ZN9AudBgmMgr12volDownLevelEb)  /* 17c02c */
    *(.text._ZNK16HomeButtonLayout8isActiveEv)  /* 17c060 */
    *(.text._ZN2MR22isBindedGroundAreaMoveEPK9LiveActor)  /* 17c0a8 */
    . += 24;
    *(.text._ZL17JPAVolumeCylinderP18JPAEmitterWorkData)  /* 17c130 */
    . += 8;
    *(.text._ZNK13MarioAnimator21isDefaultAnimationRunEPKc)  /* 17c274 */
    *(.text._ZN7KoteBug17calcAndSetBaseMtxEv)  /* 17c2a0 */
    . += 60;
    *(.text.C3D_SetViewport)  /* 17c454 */
    . += 56;
    *(.text._ZNK15DrawBufferGroup7drawXluEv)  /* 17c524 */
    . += 4;
    *(.text.hostGfxDraw)  /* 17c588 */
    . += 60;
    *(.text._ZN9LiveActor10endClippedEv)  /* 17c6a8 */
    . += 28;
    *(.text._ZN8HoneyBee7controlEv)  /* 17c720 */
    . += 40;
    *(.text._ZN2MR25isPlayerElementModeHopperEv)  /* 17c8e0 */
    . += 4;
    *(.text._ZN15AudioEffectArea8movementEv)  /* 17c904 */
    . += 16;
    *(.text._ZN2MR13getLinerValueEffff)  /* 17c9b0 */
    . += 36;
    *(.text._ZN9JAISeqMgr6mixOutEv)  /* 17c9e8 */
    . += 4;
    *(.text._ZN20RunawayRabbitCollect7exeWaitEv)  /* 17ca20 */
    *(.text._ZN5Mario15calcTornadoTiltEv)  /* 17caac */
    . += 76;
    *(.text._ZN2MR9normalizeERKN9JGeometry5TVec3IfEEPS2_)  /* 17cd7c */
    . += 4;
    *(.text._ZN2MR16diffAngleAbsFastERKN9JGeometry5TVec3IfEES4_)  /* 17cda4 */
    . += 108;
    *(.text._ZN9NoteFairy7controlEv)  /* 17cedc */
    . += 12;
    *(.text._ZN12JUTAssertion20flushMessage_dbPrintEv)  /* 17cf48 */
    . += 32;
    *(.text._ZN8BasaBasa17calcAndSetBaseMtxEv)  /* 17d0f8 */
    . += 20;
    *(.text._ZN18SoundEmitterSphere8movementEv)  /* 17d24c */
    *(.text._ZN9AstroDome7controlEv)  /* 17d378 */
    . += 12;
    *(.text._ZN7Kinopio17calcAndSetBaseMtxEv)  /* 17d3cc */
    . += 148;
    *(.text._ZNK5Mario16getGroundPolygonEv)  /* 17d760 */
    *(.text._ZN10DemoRabbit18updateStopVelocityEv)  /* 17d768 */
    . += 72;
    *(.text.acosf)  /* 17d894 */
    *(.text._ZN6TDDraw16setDirectStencilEbhhhhhhh)  /* 17d900 */
    . += 296;
    *(.text._ZN2MR19getKarikariClingNumEv)  /* 17daac */
    . += 112;
    *(.text._ZNK12NrvBlackHole16BlackHoleNrvWait7executeEP5Spine)  /* 17db44 */
    *(.text._ZN20ScenarioDataFunction21getScenarioDataParserEv)  /* 17db4c */
    . += 52;
    *(.text._ZN21ClippingActorInfoList6removeEP9LiveActor)  /* 17db98 */
    . += 60;
    *(.text._ZN9JASDriver14finishDSPFrameEv)  /* 17dc48 */
    *(.text._ZN4Fish7controlEv)  /* 17dd1c */
    *(.text._ZN12AudAudience_ILi4E17AudDopplerAudibleILi4EE23AudDopplerAudienceState31AudAudience_withSetting_dopplerE13deleteAudibleEP10JAIAudible)  /* 17df40 */
    . += 220;
    *(.text._ZNK10BezierRail21calcRailCtrlPointIterEP12JMapInfoIteri)  /* 17e030 */
    . += 36;
    *(.text._ZNK16HomeButtonLayout4drawEv)  /* 17e064 */
    *(.text._ZN14J2DGrafContext7setPortEv)  /* 17e068 */
    . += 16;
    *(.text._ZNK20NrvSideSpikeMoveStep24SideSpikeMoveStepNrvWait7executeEP5Spine)  /* 17e098 */
    *(.text._ZNK12_GLOBAL__N_132SaveDataBannerCreatorNoOperation7executeEP5Spine)  /* 17e0a0 */
    *(.text._ZN21StopSceneDelayRequest8movementEv)  /* 17e0a4 */
    . += 28;
    *(.text._ZN5Mario16checkWallJumpHitEv)  /* 17e0e0 */
    . += 40;
    *(.text._ZL6mixJobRK6MixJob)  /* 17e408 */
    . += 80;
    *(.text._ZNK9FootPrint4drawEv)  /* 17e8c8 */
    *(.text._ZN15TalkMessageCtrl9startTalkEv)  /* 17ea4c */
    . += 68;
    *(.text._ZN5JAISe8getTrackEv)  /* 17eaa0 */
    . += 12;
    *(.text._ZN14AudSoundObject27modifyLimitedSound_KawamuraE10JAISoundID)  /* 17eab4 */
    *(.text._ZN12J3DFrameCtrl4initEs)  /* 17ece8 */
    . += 12;
    *(.text._ZN2MR29getCurrentRailPointArg0NoInitEPK9LiveActorPl)  /* 17ed20 */
    . += 52;
    *(.text._ZN2MR21isValidCollisionPartsEP9LiveActor)  /* 17ed68 */
    *(.text._ZNK14NrvCandlestand16HostTypeWaitFire7executeEP5Spine)  /* 17ed74 */
    . += 8;
    *(.text._ZN12TalkDirector8movementEv)  /* 17ed80 */
    . += 28;
    *(.text.__sflush_r)  /* 17edbc */
    . += 44;
    *(.text._ZN3Air5exeInEv)  /* 17f014 */
    *(.text._ZN5Mario15cancelSquatModeEv)  /* 17f0e8 */
    *(.text._ZNK11MarioModule9marioAcosEf)  /* 17f0f8 */
    *(.text._ZN11SensorGroup6removeEP9HitSensor)  /* 17f0fc */
    . += 12;
    *(.text.strcasecmp)  /* 17f160 */
    . += 4;
    *(.text._ZNK15SimpleEffectObj11isStateMoveEv)  /* 17f1cc */
    *(.text._ZN6Kanina7controlEv)  /* 17f1d8 */
    *(.text._Z25rvlNativeCountEarlyCulledm)  /* 17f268 */
    . += 36;
    *(.text._ZN5Mario17checkSidePressPreEv.part.0)  /* 17f2d0 */
    . += 8;
    *(.text._ZN2MR20makeQuatRotateDegreeEPN9JGeometry6TQuat4IfEERKNS0_5TVec3IfEE)  /* 17f5a8 */
    *(.text._ZNK16CameraParamChunk9getZoneIDEv)  /* 17f684 */
    *(.text._ZNK16CameraParamChunk11isOnUseFovyEv)  /* 17f690 */
    . += 4;
    *(.text.C_MTXLightOrtho)  /* 17f6a4 */
    . += 80;
    *(.text._ZN3rvl12formatStringIwEEjPT_jPKS1_St9__va_list)  /* 17f76c */
    . = ALIGN(8192);
    *(.text._Z20JPACalcAlphaFlickAnmP18JPAEmitterWorkDataP15JPABaseParticle)  /* 180000 */
    . += 4;
    *(.text._ZNK9StrayTico9isRescuedEv)  /* 1800f8 */
    . += 88;
    *(.text._ZN16StarPieceCounter7exeHideEv)  /* 180180 */
    . += 64;
    *(.text._Z15rvl3DSIsEfbCopyPK10JUTTexture)  /* 180250 */
    . += 64;
    *(.text._ZN16ShadowController22onCalcCollisionOneTimeEv)  /* 1802ec */
    *(.text._ZN2MR9sortSmallElPfPl)  /* 180300 */
    . += 40;
    *(.text._ZN8Kabokuri22addVelocityToRailPointEf)  /* 1803d0 */
    . += 16;
    *(.text._ZN2MR14offDiffFlagBtpEPmPK16J3DAnmTexPatternPKc)  /* 180518 */
    . += 36;
    *(.text._ZN13J3DTevBlock168setTexNoEmt)  /* 180590 */
    . += 4;
    *(.text._ZN13SceneFunction27movementStopSceneControllerEv)  /* 1805a0 */
    . += 52;
    *(.text._ZNK14NrvAnmModelObj12HostTypeWait7executeEP5Spine)  /* 1805f4 */
    . += 28;
    *(.text.C3Di_UpdateContext)  /* 1806b4 */
    . += 8;
    *(.text._ZN11MeterLayout7exeWaitEv)  /* 180ba4 */
    . += 112;
    *(.text._ZNK13NrvSpinDriver17SpinDriverNrvWait7executeEP5Spine)  /* 180c88 */
    . += 148;
    *(.text._ZN11WPadHVSwing17updateCentrifugalEv)  /* 180d24 */
    . += 4;
    *(.text._ZN2MR15getWPadMaxCountEv)  /* 180e78 */
    *(.text._ZN12_GLOBAL__N_1L10findCachedEPKvS1_S1_mmm)  /* 180e80 */
    . += 180;
    *(.text._ZN21JointControlDelegatorI11BegomanBaseE15calcJointMatrixEPN9JGeometry10TPosition3INS2_9TMatrix34INS2_10SMatrix34CIfEEEEEERK19JointControllerInfo)  /* 18100c */
    . += 88;
    *(.text._ZN10MarioActor11tryJumpRushEv)  /* 1810c4 */
    . += 28;
    *(.text._ZNK10MarioActor14drawSilhouetteEv)  /* 1812ec */
    . += 912;
    *(.text._ZN13J2DOrthoGraphC2Effffff)  /* 181a20 */
    . += 4;
    *(.text._ZN11MarioAccess9isOnActorEPK9LiveActor)  /* 181aa4 */
    . += 32;
    *(.text._ZNK10NrvBirikyu12HostTypeMove7executeEP5Spine)  /* 181ba8 */
    *(.text._ZNK12ModelManager17getPlayingBckNameEv)  /* 181bb0 */
    . += 16;
    *(.text._ZNK11MarioModule11getAnimatorEv)  /* 181bd0 */
    *(.text._ZNK14NrvRaceManager18RaceManagerNrvWait7executeEP5Spine)  /* 181bdc */
    . += 32;
    *(.text._ZN12ShootingStar7controlEv)  /* 181c00 */
    . += 40;
    *(.text._ZN24CamTranslatorObjParallel8setParamEPK16CameraParamChunk)  /* 181c70 */
    *(.text._ZNK11SpaceCocoon17isKinopioAttachedEv)  /* 181c94 */
    . += 64;
    *(.text._ZN8Tamakoro15updateRingUpVecEv)  /* 181d4c */
    . += 16;
    *(.text._ZN10KameckBeam11tryShootEndEv)  /* 181e58 */
    . += 4;
    *(.text._ZN14StarPieceGroup7controlEv)  /* 181f2c */
    . = ALIGN(8192);
    *(.text.hostGfxArenaHolds)  /* 182000 */
    . += 4;
    *(.text._ZN2MR23getFirstPolyOnLineBFastERKN9JGeometry5TVec3IfEES4_PS2_P8Triangle)  /* 182060 */
    *(.text.hostDebugShotDue)  /* 1823c0 */
    . += 32;
    *(.text.f32tof24)  /* 182444 */
    . += 40;
    *(.text._ZNK11MarioModule15isPlayerModeFooEv)  /* 1824a0 */
    . += 8;
    *(.text._ZN18ShadowVolumeSphere9setRadiusEf)  /* 1824c4 */
    . += 24;
    *(.text._ZN11WPadHVSwing11updateSwingEv)  /* 1824e4 */
    . += 4;
    *(.text._ZNK7HitInfo17isCollisionAtEdgeEv)  /* 1825c4 */
    . += 20;
    *(.text._ZN2MR24endBindAndSpinDriverJumpEP9LiveActorRKN9JGeometry5TVec3IfEE)  /* 1825f0 */
    . += 4;
    *(.text._ZN14CameraManEvent3endElPKcl)  /* 182638 */
    . += 28;
    *(.text._ZN18CameraTargetHolder8movementEv)  /* 182710 */
    *(.text._ZN8Kabokuri15addVelocityBaseEv)  /* 182720 */
    . += 12;
    *(.text._ZNK9RailRider14calcPosAtCoordEPN9JGeometry5TVec3IfEEf)  /* 182780 */
    . += 4;
    *(.text._ZN2MR18isGreaterEqualStepEPK9LiveActorl)  /* 18278c */
    . += 32;
    *(.text._ZN2MR22isMessageEditorNextTagEPKw)  /* 1827d4 */
    . += 48;
    *(.text._ZN2MR30calcRailPosAndDirectionAtCoordEPN9JGeometry5TVec3IfEES3_PK9LiveActorf)  /* 182820 */
    . += 16;
    *(.text._Z23rvlTevDefaultSwapTablesR10RvlTevDesc)  /* 18286c */
    . += 4;
    *(.text._ZN14JAUSoundObject15startLevelSoundE10JAISoundID)  /* 1828a0 */
    . += 8;
    *(.text._ZN21JointControlDelegatorI5SyatiE15calcJointMatrixEPN9JGeometry10TPosition3INS2_9TMatrix34INS2_10SMatrix34CIfEEEEEERK19JointControllerInfo)  /* 1829bc */
    . += 8;
    *(.text._ZN13RunawayRabbit7controlEv)  /* 182a24 */
    . += 12;
    *(.text._ZNK24CameraShakePatternSingly9getOffsetEPN9JGeometry5TVec2IfEE)  /* 182ab0 */
    *(.text._ZN5Mario13slopeTiltHeadEPN9JGeometry5TVec3IfEE)  /* 182ac4 */
    . += 96;
    *(.text._ZNK11MarioModule20isAnimationTerminateEPKc)  /* 182bc4 */
    . += 96;
    *(.text._ZN2MR33executeRequirementConnectMovementEv)  /* 182c40 */
    . += 20;
    *(.text._ZN2MR15startBckIfExistEPK9LiveActorPKc)  /* 182cd4 */
    *(.text._ZN11RailMoveObj7exeWaitEv)  /* 182d80 */
    . += 28;
    *(.text._ZN12MaterialCtrl6updateEv)  /* 182e90 */
    . += 80;
    *(.text._ZN4nw4r3lyt6Layout4DrawERKNS0_8DrawInfoE)  /* 183124 */
    . += 4;
    *(.text._ZN4nw4r2ut14TextWriterBaseIwE12AdjustCursorEPfS3_PKwi)  /* 183170 */
    *(.text._ZN5Mario17setFrontVecKeepUpERKN9JGeometry5TVec3IfEEf)  /* 18339c */
    . += 20;
    *(.text.RecursiveLock_Unlock)  /* 1834a0 */
    . += 48;
    *(.text._ZNK11EarthenPipe10getBaseMtxEv)  /* 183524 */
    *(.text._ZN21J3DTexGenBlockPatched4calcEPA4_Kf)  /* 18352c */
    . += 128;
    *(.text._ZNK16MapPartsFunction11isFirstStepEv)  /* 18378c */
    *(.text.hostGfxNextFrameDrawn)  /* 1837a0 */
    *(.text._ZNK17MaterialAnmBuffer11getDiffFlagEl)  /* 1837b0 */
    . += 4;
    *(.text._ZN8BallRail7controlEv)  /* 1837c0 */
    . += 28;
    *(.text._ZN12ValueControl6updateEv)  /* 1837e0 */
    . += 48;
    *(.text._ZN12_GLOBAL__N_1L8valuesOfERKNS_11ValueSourceE.part.0)  /* 183844 */
    . += 20;
    *(.text._ZN6Teresa7tryShayEv)  /* 1839f0 */
    . += 32;
    *(.text._ZNK25NrvBegomanAttackPermitter15HostTypeNrvWait7executeEP5Spine)  /* 183a88 */
    . += 8;
    *(.text._ZN13MarioAnimator4calcEv)  /* 183ac0 */
    . += 32;
    *(.text._ZN2MR9getRandomEll)  /* 183ce0 */
    . += 20;
    *(.text._ZN11BegomanBaby13calcHeadJointEPN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEERK19JointControllerInfo)  /* 183d5c */
    . += 4;
    *(.text.C3Di_AttrInfoBind)  /* 183de4 */
    . += 72;
    *(.text._ZN20DemoExecutorFunction20isRegisteredDemoCastEPK12DemoExecutorPK9LiveActor)  /* 183eac */
    *(.text._ZN16SpinDriverCamera6updateERKN9JGeometry5TVec3IfEES4_)  /* 183f00 */
    . += 364;
    *(.text._ZN5Mario9checkHangEv)  /* 1840cc */
    . = ALIGN(8192);
    *(.text._ZN13FixedPosition4calcEv)  /* 186000 */
    . += 124;
    *(.text._ZNK15CollisionShadow4drawEv)  /* 1862e8 */
    *(.text._ZN2MR11loadViewMtxEv)  /* 186340 */
    . += 32;
    *(.text._ZN6TDDraw17setModelMtxDirectEPA4_f)  /* 1863a8 */
    *(.text._ZNK14CameraManEvent15isAnimCameraEndElPKc)  /* 1863d0 */
    . += 608;
    *(.text._ZN12CameraFollow16reflectRotOffsetEv)  /* 1866c8 */
    *(.text._ZNK10MarioActor11getLastMoveEv)  /* 186758 */
    *(.text._ZN6JAISeq17JAISeqMgr_mixOut_ERK14JASSoundParams16JAISoundActivity)  /* 186760 */
    *(.text._ZL12leaveInOrderR7LeavingM20NameObjExecuteHolderbM18NameObjExecuteInfoFvvEPFvvE.constprop.0)  /* 186820 */
    *(.text._ZN2MR15drawSimpleModelEP12J3DModelData)  /* 1868e8 */
    *(.text._ZN16AudSystemWrapper12updateRhythmEv)  /* 1868ec */
    . += 8;
    *(.text._ZN13CameraManGame19startStartPosCameraEb)  /* 186904 */
    *(.text._ZN2MR30isFaceToTargetHorizontalDegreeEPK9LiveActorRKN9JGeometry5TVec3IfEES7_f)  /* 186920 */
    . += 20;
    *(.text._ZN11PackunPetit7controlEv)  /* 186a04 */
    . += 20;
    *(.text._ZN8BasaBasa11tryComeHomeEv)  /* 186a34 */
    . += 4;
    *(.text._Z29rvl3DSCaptureJUTTextureRegionP10JUTTextureffff)  /* 186ac0 */
    . += 4;
    *(.text._ZN17FlipPanelObserver7exeWaitEv)  /* 186ae0 */
    . += 4;
    *(.text._ZN11AudEffector9setCutoffEl)  /* 186b88 */
    *(.text._ZN17WaterAreaFunction28isCameraInWaterForCameraUtilEv)  /* 186b98 */
    . += 16;
    *(.text._ZN23MessageEditorMessageTagC2EPKN4nw4r2ut12PrintContextIwEE)  /* 186bd0 */
    . += 20;
    *(.text._ZN2MR16getPaneAnimFrameEPK11LayoutActorPKcm)  /* 186bf0 */
    *(.text._ZN13TurnJointCtrl27updateJointMtxCallBackWaistEPN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEERK19JointControllerInfo)  /* 186c20 */
    *(.text._ZN10XanimeCore11updateFrameEv)  /* 186c28 */
    . += 976;
    *(.text._ZN19FirePressureRadiate7controlEv)  /* 18708c */
    . += 104;
    *(.text._ZNK5Mario32isCurrentShadowFloorDangerActionEv)  /* 18716c */
    . += 152;
    *(.text._ZNK7Trapeze8drawRopeERKN9JGeometry5TVec3IfEES4_S4_S4_ff)  /* 18728c */
    . += 12;
    *(.text._ZN12EffectKeeper18forceDeleteEmitterEPKc)  /* 18774c */
    . += 8;
    *(.text._ZN15OceanRingDrawer6updateEv)  /* 187764 */
    . += 40;
    *(.text._ZN9Butterfly7exeWaitEv)  /* 187870 */
    *(.text._ZN14CameraDirector16setInterpolationEm)  /* 187a94 */
    . += 92;
    *(.text._Z19JPACalcTexIdxRandomP18JPAEmitterWorkDataP15JPABaseParticle)  /* 187b48 */
    . += 4;
    *(.text._Z16rvl3DSGlyphBatchb)  /* 187b84 */
    . += 8;
    *(.text._ZN13LightDirector8movementEv)  /* 187c88 */
    *(.text._ZN17StarPieceDirector8movementEv)  /* 187c90 */
    . += 20;
    *(.text._ZN15TalkMessageCtrl11rootNodePreEb)  /* 187d10 */
    . += 8;
    *(.text._ZN2MR14vecKillElementERKN9JGeometry5TVec3IfEES4_PS2_)  /* 187e84 */
    . = ALIGN(8192);
    *(.text._ZN15CameraLocalUtil14setLocalOffsetEP9CameraManRKN9JGeometry5TVec3IfEE)  /* 188000 */
    *(.text._ZNK17MapPartsRailMover12isReachedEndEv)  /* 188020 */
    *(.text._ZNK5Mario15isSkatableFloorEv)  /* 188060 */
    . += 200;
    *(.text._ZN10WPadRumble26setRumblePatternIfNotExistEPKvRK13RumblePatternb)  /* 188144 */
    *(.text._ZNK5Mario16getAirGravityVecEv)  /* 1882c4 */
    *(.text._ZNK17GameEventFlagIter7getFlagEv)  /* 1882e4 */
    . += 20;
    *(.text._ZNK19XanimeResourceTable12getGroupInfoEPKc)  /* 188318 */
    . += 36;
    *(.text._ZN2MR15deleteEffectAllEP9LiveActor)  /* 18841c */
    *(.text._ZNK14NrvCinemaFrame27CinemaFrameNrvFrameToScreen7executeEP5Spine)  /* 188424 */
    . += 28;
    *(.text.shaderProgramConfigure)  /* 188480 */
    *(.text._ZN20ImageEffectStateImpl17StateDepthOfField14setBlurMinDistEl)  /* 188d50 */
    . += 88;
    *(.text._ZN10MarioActor17getGlobalJointMtxEPKc)  /* 188dc4 */
    . += 4;
    *(.text._ZN12_GLOBAL__N_1L11valueSourceEPK8J3DModel)  /* 188e40 */
    . += 68;
    *(.text._ZNK4nw4r2ut6detail11ResFontBase8GetGlyphEPNS0_5GlyphEt)  /* 189020 */
    . += 32;
    *(.text._ZN10MarioActor13updateTornadoEv)  /* 1890c0 */
    . += 36;
    *(.text._ZNK10MarioActor8getUpVecEPN9JGeometry5TVec3IfEE)  /* 1891c0 */
    . += 4;
    *(.text.hostDebugTrace)  /* 1891e0 */
    . += 64;
    *(.text.hostClipOutcode)  /* 189270 */
    . += 60;
    *(.text._ZN5Mario16damageFloorCheckEv)  /* 189384 */
    . += 72;
    *(.text._ZNK11LayoutActor8setNerveEPK5Nerve)  /* 189518 */
    . += 176;
    *(.text._ZNK20ParticleDrawExecutor18drawForBloomEffectEv)  /* 1895d0 */
    . += 88;
    *(.text._ZN12XanimePlayer19setDefaultAnimationEPKc)  /* 189678 */
    . += 260;
    *(.text._ZN11CoinCounter13updateCounterEv)  /* 1897cc */
    . += 64;
    *(.text._ZN6Teresa15setTransparencyEf)  /* 18993c */
    . += 8;
    *(.text._ZN19StarPointerGuidance7controlEv)  /* 1899c0 */
    . += 4;
    *(.text._ZN11MarioAccess13isHipDropLandEv)  /* 189a04 */
    *(.text._ZN19WalkerStateFunction19calcPassiveMovementEP9LiveActorPK16WalkerStateParam)  /* 189a24 */
    . += 64;
    *(.text._ZN2MR7getFarZEv)  /* 189ac8 */
    . += 4;
    *(.text._ZNK10MarioActor16getGravityVectorEv)  /* 189b00 */
    *(.text._ZN2MR13tmpMtxRotYRadEf)  /* 189b08 */
    . += 20;
    *(.text._ZNK10NrvKoteBug21HostTypeNrvNoCalcWait7executeEP5Spine)  /* 189ba0 */
    *(.text._ZN8ModelObj17calcAndSetBaseMtxEv)  /* 189ba8 */
    . += 8;
    *(.text._ZN14CameraManEvent12setVPanParamEv)  /* 189be4 */
    . += 16;
    *(.text._ZN16StarPieceShooter12attackSensorEP9HitSensorS1_)  /* 189cc4 */
    *(.text._ZN2MR12calcFrontVecEPN9JGeometry5TVec3IfEEPK9LiveActor)  /* 189d6c */
    . += 16;
    *(.text._ZN9FlipPanel16checkPlayerOnTopEv)  /* 189db0 */
    . += 560;
    *(.text._ZNK4WPad19getPastAccelerationEPN9JGeometry5TVec3IfEElm)  /* 18a0e8 */
    *(.text.__wrap__ZN4WPad6updateEv)  /* 18a0f8 */
    . += 72;
    *(.text._ZN20SyncBckEffectChecker5resetEv)  /* 18a1a8 */
    . += 36;
    *(.text._ZN11LayoutActor8calcAnimEv)  /* 18a1e0 */
    *(.text._ZNK15ScenarioStarter14trySkipTriggerEv)  /* 18a200 */
    . += 180;
    *(.text._ZN11OceanSphere12updatePointsEv)  /* 18a300 */
    . += 24;
    *(.text._ZN14CameraManEvent16notifyDeactivateEv)  /* 18a754 */
    . += 16;
    *(.text._ZN9CameraMan8releasedEP14CameraDirector)  /* 18a770 */
    . += 40;
    *(.text._ZN2MR10isBpkExistEPK9LiveActorPKc)  /* 18a7a4 */
    . += 32;
    *(.text._ZL17getAnotherGravityPK5Mario)  /* 18a804 */
    *(.text._ZN5Mario4pushERKN9JGeometry5TVec3IfEE)  /* 18a834 */
    . += 16;
    *(.text._ZL12SelectThreadi.part.0.isra.0)  /* 18a884 */
    . += 168;
    *(.text._ZNK19DemoCastGroupHolder12getCastGroupEi)  /* 18abb4 */
    *(.text._ZN21TimeAttackEventKeeper19startEventIfExecuteEv)  /* 18abc0 */
    *(.text._ZN2MR14isBindedGroundEPK9LiveActor)  /* 18abd8 */
    . += 56;
    *(.text._ZN9BlackHole7exeWaitEv)  /* 18ac34 */
    *(.text._ZN2MR21isStarPointerPointingEPK9LiveActorlbPKc)  /* 18acfc */
    . += 4;
    *(.text.setVec)  /* 18ad20 */
    . += 52;
    *(.text._ZN20ImageEffectStateImpl16StateBloomNormal20setIntensity1DefaultEv)  /* 18ae20 */
    . += 164;
    *(.text.__cxa_guard_acquire)  /* 18aee4 */
    . += 8;
    *(.text._ZN2MR12isInClipAreaERKN9JGeometry5TVec3IfEEf)  /* 18b010 */
    . += 8;
    *(.text._ZNK9OceanRing14calcNearestPosERKN9JGeometry5TVec3IfEEPS2_S5_S5_)  /* 18b060 */
    . += 160;
    *(.text._ZN10JASSeqCtrl12timerProcessEv)  /* 18b388 */
    *(.text._ZNK14SwingRopeGroup8initDrawEv)  /* 18b3e0 */
    . += 12;
    *(.text.fseek)  /* 18b440 */
    . += 20;
    *(.text._ZN11JPAResource7setCTevEP18JPAEmitterWorkData)  /* 18b488 */
    . += 8;
    *(.text._ZN8Hanachan7controlEv)  /* 18b560 */
    . += 4;
    *(.text._ZN12JUTAssertion12flushMessageEv)  /* 18b6c0 */
    . += 52;
    *(.text._ZNK14PunchingKinoko19isEnableEnemyAttackEv)  /* 18b7a0 */
    *(.text._ZN26CollisionCategorizedKeeper11addToGlobalEP14CollisionParts)  /* 18b800 */
    . += 8;
    *(.text._ZN8Meramera12tryPointBindEv)  /* 18b868 */
    . += 4;
    *(.text._ZN15ClipAreaMovable20movementMoveFunctionEv)  /* 18b9f0 */
    . += 4;
    *(.text.finitef)  /* 18ba60 */
    . += 64;
    *(.text._ZNK23TriangleFilterDelegatorI5MarioE17isInvalidTriangleEPK8Triangle)  /* 18bac0 */
    . += 4;
    *(.text._ZN12_GLOBAL__N_1L11countLightsEmPK19RvlNativePointLight)  /* 18bae4 */
    . += 4;
    *(.text._ZNK18BaseMatrixFollower20getFollowTargetActorEv)  /* 18bb24 */
    *(.text._ZN10MarioActor13getStickValueEPfS0_)  /* 18bb30 */
    . += 16;
    *(.text._ZN2MR19isFirstPersonCameraEv)  /* 18bb90 */
    . += 8;
    *(.text._ZN10MarioActor12attackSensorEP9HitSensorS1_)  /* 18bba8 */
    . += 52;
    *(.text._ZNK20GameEventFlagChecker5canOnEPKc)  /* 18bd78 */
    . = ALIGN(8192);
    *(.text._ZN11PlantMember7tryPushERKN9JGeometry5TVec3IfEEfl)  /* 18c000 */
    *(.text._ZN18StringSpiderString17calcAndSetBaseMtxEv)  /* 18c18c */
    *(.text._ZN9AudSystem9getMicPosEl)  /* 18c448 */
    . += 96;
    *(.text._ZN8NPCActor14updateReactionEv)  /* 18c4c0 */
    . += 104;
    *(.text._ZN19FirePressureRadiate8exeRelaxEv)  /* 18c5e8 */
    . += 4;
    *(.text._ZN11MarioAccess9isOnPressEv)  /* 18c640 */
    . += 4;
    *(.text._ZNK10MarioActor19isFixJumpRushSensorEPK9HitSensor)  /* 18c660 */
    . += 44;
    *(.text._ZN12_GLOBAL__N_1L12decodeVertexERKNS_8N3DShapeEPKhmR18HostGfxModelVertex)  /* 18c6c4 */
    *(.text._ZN2MR21setMapSondCodeGravityEPK9LiveActorl)  /* 18d004 */
    *(.text._ZNK10MarioActor22selectWaterInOutEffectEPKc)  /* 18d014 */
    . += 4;
    *(.text._ZN19CameraHeightArrange8calcPoseEv)  /* 18d024 */
    . += 116;
    *(.text._ZN12_GLOBAL__N_1L14channelControlEPKh)  /* 18d200 */
    . += 60;
    *(.text.appendLineLocked)  /* 18d2b8 */
    . += 132;
    *(.text._ZN12_GLOBAL__N_1L18calcScreenPositionEPN9JGeometry5TVec2IfEERKNS0_5TVec3IfEERKNS0_10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEERKNS0_12TProjection3INS0_9TMatrix44INS0_10SMatrix44CIfEEEEEE)  /* 18d3e8 */
    . += 40;
    *(.text._Z20JPARegistChildPrmEnvP18JPAEmitterWorkData)  /* 18d590 */
    . += 64;
    *(.text._ZN26THPSimplePlayerStaticAudio13audioCallbackEl)  /* 18d6b4 */
    . += 28;
    *libg.a:libc_a-strcmp.o(.text)  /* 18d7a0 */
    . += 32;
    *(.text._ZN5Syati7controlEv)  /* 18db50 */
    . += 8;
    *(.text._ZN13CollisionCode12getFloorCodeERK12JMapInfoIter)  /* 18db80 */
    *(.text._ZN9FloorCode7getCodeEPK8Triangle)  /* 18db90 */
    . += 16;
    *(.text._ZN8HoneyBee17calcAndSetBaseMtxEv)  /* 18dbd0 */
    . += 28;
    *(.text._ZN5Mario18fixPositionInTowerEv)  /* 18dbf4 */
    . += 8;
    *(.text._ZNK13MatrixControl7isExistEPKc)  /* 18dd04 */
    *(.text._ZN6JASDsp15invalChannelAllEv)  /* 18dd20 */
    . += 12;
    *(.text._ZN10PartsModel8movementEv)  /* 18dd40 */
    . += 16;
    *(.text._ZNK8WipeFade9isWipeOutEv)  /* 18de20 */
    . += 8;
    *(.text._ZN22GameSystemErrorWatcher21updateWiiRemoteStatusEv.part.0)  /* 18de50 */
    . = ALIGN(8192);
    *(.text._ZN10MarioActor14updateThrowingEv)  /* 18e000 */
    . += 44;
    *(.text._ZN12_GLOBAL__N_1L12drawBatchForEm.part.0)  /* 18e240 */
    . += 1508;
    *(.text._ZN15JPABaseParticle6init_cEP18JPAEmitterWorkDataPS_)  /* 1901f4 */
    . += 72;
    *(.text._ZN15FloaterFunction19isExistImpactOnRideEPKc)  /* 190750 */
    . += 28;
    *(.text._ZN5Mario20fixFrontVecByGravityEv)  /* 190800 */
    *(.text._ZN11FireBarBall10endClippedEv)  /* 190a08 */
    *(.text._ZN2MR21getCurrentStartZoneIdEv)  /* 190a0c */
    . += 4;
    *(.text._ZN5Syati17calcAndSetBaseMtxEv)  /* 190a20 */
    *(.text._ZNK10NrvTakoHei19TakoHeiNrvNonActive7executeEP5Spine)  /* 190a48 */
    *(.text._ZN7WarpPod12attackSensorEP9HitSensorS1_)  /* 190a50 */
    . += 44;
    *(.text._ZN9GameScene8calcAnimEv)  /* 190b04 */
    . += 32;
    *(.text._ZNK13ClippingJudge21isJudgedToClipFrustumERKN9JGeometry5TVec3IfEEfl)  /* 190c2c */
    . += 32;
    *(.text._ZN2MR14isSensorPlayerEPK9HitSensor)  /* 190d10 */
    *(.text._ZNK12NrvSpaceMine12HostTypeWait7executeEP5Spine)  /* 190d18 */
    . += 32;
    *(.text._ZN9StarPiece11tryGotJudgeEv)  /* 190d40 */
    *(.text._ZNK18AnmModelSwitchMove19isOnStartAnmTriggerEv)  /* 190e5c */
    . = ALIGN(8192);
    *(.text._ZN16WPadAcceleration16updateAccAverageEv)  /* 192000 */
    . += 24;
    *(.text._ZN2MR17getPlayerTriggerBEv)  /* 192104 */
    *(.text._ZN10MarioActor21updateControllerSwingEv)  /* 19211c */
    . += 32;
    *(.text._ZN4nw4r3lyt12_GLOBAL__N_1L13GetRTTexCoordEPNS_4math4VEC2ERKNS0_4SizeES7_h.isra.0)  /* 19224c */
    . += 32;
    *(.text._ZN6JASLfo10incCounterEf)  /* 192360 */
    . += 576;
    *(.text.hostGfxTextureDestroy)  /* 1925ec */
    . += 68;
    *(.text._ZN18CustomTagAlphaCtrl6updateEv)  /* 1926e4 */
    *(.text._ZNK10MarioActor17selectRebindTimerEPK9HitSensor)  /* 192734 */
    . += 32;
    *(.text._ZN5Mario23forceSetHeadVecKeepSideERKN9JGeometry5TVec3IfEE)  /* 192768 */
    . += 4;
    *(.text._ZN12EffectKeeper5clearEv)  /* 192804 */
    *(.text._ZN11ActorShadow19getShadowControllerEPK9LiveActorPKc)  /* 192830 */
    . += 16;
    *(.text._ZN14AudSoundObject10startSoundE10JAISoundID)  /* 192848 */
    . += 76;
    *(.text._ZN2MR19isExistPriorDrawAirEv)  /* 1929a0 */
    . += 72;
    *(.text._ZN15ScenarioStarter11exeRailMoveEv)  /* 192a74 */
    *(.text._ZN2MR16calcCubeWorldBoxEPN9JGeometry8TDirBox3IfEEPK7AreaObj)  /* 192f28 */
    . += 8;
    *(.text._ZN2MR10isNearZeroERKN9JGeometry5TVec3IfEEf)  /* 192f40 */
    *(.text._ZN12CategoryList7executeEN2MR12CalcAnimTypeE)  /* 192fac */
    . += 2404;
    *(.text._ZN11BegomanBase17calcJointLocator1EPN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEERK19JointControllerInfo)  /* 193968 */
    . += 28;
    *(.text._ZN2MR17getEaseInOutValueEffff)  /* 193b20 */
    . += 52;
    *(.text._ZN8JAISeMgr10startSoundE10JAISoundIDP14JAISoundHandlePKN9JGeometry5TVec3IfEE)  /* 193bc4 */
    . += 20;
    *(.text._ZN11CoinRotater8movementEv)  /* 193d20 */
    . += 4;
    *(.text._ZN14AudSoundObject27modifyLimitedSound_TakezawaE10JAISoundID)  /* 193dd8 */
    . += 16;
    *(.text._ZN9StarPiece16calcDistToCameraEv)  /* 193e8c */
    *(.text._ZN15CameraLocalUtil6getPosEPK9CameraMan)  /* 193f04 */
    . = ALIGN(8192);
    *(.text.hostAudioQueue)  /* 194000 */
    . += 52;
    *(.text._ZNK10PlantStalk10drawGrowUpEv)  /* 1945e8 */
    . += 296;
    *(.text._ZNK14SegmentGravity20calcOwnGravityVectorEPN9JGeometry5TVec3IfEEPfRKS2_)  /* 194a60 */
    . += 32;
    *(.text._ZNK15NrvSoundEmitter24SoundEmitterNrvPlaySound7executeEP5Spine)  /* 194c80 */
    *(.text._ZNK7AreaObj14isValidSwitchAEv)  /* 194c88 */
    *(.text._ZNK15StageSwitchCtrl14isValidSwitchAEv)  /* 194c90 */
    *(.text._ZNK12TalkNodeCtrl19getCurrentNodeEventEv)  /* 194ca0 */
    . += 12;
    *(.text._ZNK11MessageData10getMessageEP15TalkMessageInfott)  /* 194cc8 */
    . += 100;
    *(.text._ZN15SimpleEffectObj7exeMoveEv)  /* 194dd4 */
    . += 48;
    *(.text.__wrap__ZN5Mario12checkAllWallERKN9JGeometry5TVec3IfEEf)  /* 195010 */
    . += 16;
    *(.text._ZN10GameSystem4drawEv)  /* 1954d0 */
    *(.text._ZN12TornadoMario7controlEv)  /* 195544 */
    . += 16;
    *(.text._Z16rvlHasKeptStripsPKv)  /* 1955e0 */
    *(.text._ZNK11MarioModule18isPlayerModeTeresaEv)  /* 195620 */
    *(.text._ZN2MR18calcMomentRollBallEPN9JGeometry5TVec3IfEERKS2_S5_f)  /* 19563c */
    *(.text.hostGfxVideoFree)  /* 195734 */
    . += 56;
    *(.text._ZN22SaveDataHandleSequence6updateEv)  /* 1957a0 */
    . += 4;
    *(.text._ZN10CameraAnim8setParamEPhf)  /* 19584c */
    . += 60;
    *(.text._ZN2MR22moveAndTurnToDirectionEP9LiveActorPN9JGeometry5TVec3IfEERKS4_ffff)  /* 1958b8 */
    . += 72;
    *(.text.PSMTXRotTrig)  /* 195a64 */
    . += 56;
    *(.text._ZN2MR10isOnPlayerEPK9LiveActor)  /* 195b78 */
    *(.text._ZN9LotusLeaf17convergeToInitPosEv)  /* 195b7c */
    . += 16;
    *(.text._ZNK5Mario13getGravityVecEv.part.0)  /* 195c20 */
    . += 8;
    *(.text._ZNK15StageSwitchCtrl22isOnAnyOneSwitchAfterBEi)  /* 195e6c */
    . = ALIGN(8192);
    *(.text._ZN2MR14vecBlendSphereERKN9JGeometry5TVec3IfEES4_PS2_f)  /* 196000 */
    . += 44;
    *(.text._ZN5Mario13fixWallingTopEv)  /* 1962d4 */
    . += 12;
    *(.text._ZN11BegomanBaby17calcAndSetBaseMtxEv)  /* 1963ac */
    *(.text._ZNK8Triangle13getFaceNormalEv)  /* 1963d0 */
    *(.text.__wrap__ZNK16KCollisionServer10checkArrowERKN9JGeometry5TVec3IfEES4_PfPhPmPP12KC_PrismDatam)  /* 1963d8 */
    . += 12;
    *(.text._ZN18CameraWonderPlanet4calcEv)  /* 196c74 */
    . += 168;
    *(.text.waitForGpu.part.0)  /* 197328 */
    . += 12;
    *(.text._ZN12_GLOBAL__N_1L16applyDeltaStagesERK10RvlGXDeltaR12HostGfxStateR13RvlNativeDrawPh.constprop.0)  /* 197480 */
    . += 20;
    *(.text._ZN8JUTVideo14preRetraceProcEm)  /* 197884 */
    . += 8;
    *(.text._ZNK7NrvCoin10CoinNrvFix7executeEP5Spine)  /* 197a28 */
    . += 16;
    *(.text._ZN21BlueStarCupsulePlanet7controlEv)  /* 197a74 */
    . += 16;
    *(.text._ZNK13MarioAnimator21isLandingAnimationRunEv)  /* 197ac0 */
    . += 1092;
    *(.text._ZN5Mario24writeBackPhyisicalVectorEv)  /* 19802c */
    . += 104;
    *(.text._ZN14CameraManEvent11setSafePoseEv)  /* 198b48 */
    *(.text._ZN13MarioSideStep6updateEv)  /* 19907c */
    . = ALIGN(8192);
    *(.text._vfprintf_r)  /* 19a000 */
    *(.text._ZN5Mario19decideWalkAnimationEv)  /* 19d554 */
    . = ALIGN(8192);
    *(.text._svfprintf_r)  /* 19e000 */
    . += 4;
    *(.text._ZN6TDDraw24setDirectStagesFromStateERK12HostGfxState)  /* 1a1460 */
    . += 8;
    *(.text._ZN8HoneyBee14exeDropLectureEv)  /* 1a1500 */
    . += 24;
    *(.text.C3Di_EffectBind)  /* 1a15cc */
    . += 8;
    *(.text.__wrap__ZN2MR11StageEffect20tryStageEffectMovingEP9LiveActorPKc)  /* 1a1780 */
    . += 12;
    *(.text._ZN17MechanicKoopaMini15updateHitSensorEP9HitSensor)  /* 1a17e8 */
    . += 12;
    *(.text._ZN2MR18isUseTexMtxProjMapEP11J3DMaterial)  /* 1a1920 */
    . += 4;
    *(.text._ZNK16ShadowController19getProjectionLengthEv)  /* 1a19c0 */
    . += 284;
    *(.text._ZN2MR14makeAxisUpSideEPN9JGeometry5TVec3IfEES3_RKS2_S5_)  /* 1a1be4 */
    . += 8;
    *(.text._ZNK14GameDataHolder12hasGrandStarEi)  /* 1a1c2c */
    . += 16;
    *(.text._ZL15isConstantTrackRK18J3DAnmKeyTableBasePKs.isra.0)  /* 1a1c74 */
    . += 16;
    *(.text._ZNK9RailRider13isReachedGoalEv)  /* 1a1d00 */
    . += 4;
    *(.text._ZN7LodCtrl15showMiddleModelEv)  /* 1a1d9c */
    *(.text._ZN21StarPointerController8movementEPKfS1_)  /* 1a1e40 */
    . += 68;
    *(.text._ZN12_GLOBAL__N_1L12unitMatricesERKNS_9MatValuesE)  /* 1a1ea4 */
    . = ALIGN(8192);
    *(.text._ZNK12TalkDirector15isSystemTalkingEv)  /* 1a2000 */
    . += 20;
    *(.text._ZN13CameraManGame17tryStartPosCameraEv.part.0)  /* 1a207c */
    *(.text._ZN14J3DPEBlockFull6getFogEv)  /* 1a2120 */
    . += 4;
    *(.text._ZN12_GLOBAL__N_1L12findSnapshotEPK8J3DModelt)  /* 1a212c */
    . += 24;
    *(.text._ZNK15NrvTreasureSpot19TreasureSpotNrvWait7executeEP5Spine)  /* 1a21e8 */
    . += 52;
    *(.text._ZN21JointControlDelegatorI13TurnJointCtrlE25calcJointMatrixAfterChildEPN9JGeometry10TPosition3INS2_9TMatrix34INS2_10SMatrix34CIfEEEEEERK19JointControllerInfo)  /* 1a2220 */
    . += 8;
    *(.text._ZN13FaceJointCtrl6updateEv)  /* 1a2288 */
    . += 100;
    *(.text._ZN2MR17setMarioShadowVecERKN9JGeometry5TVec3IfEE)  /* 1a2300 */
    . += 4;
    *(.text._ZN2MR14fillScreenAreaERKN9JGeometry5TVec2IsEES4_)  /* 1a2328 */
    . += 8;
    *(.text._ZNK15StageDataHolder21makeMarioJMapInfoIterERK10JMapIdInfo)  /* 1a2554 */
    . += 76;
    *(.text._ZN10MarioActor8tryThrowEv)  /* 1a26a0 */
    *(.text._ZN2MR10getBckRateEPK9LiveActor)  /* 1a27cc */
    . += 24;
    *(.text.__wrap__ZNK21AudSoundNameConverter10getSoundIDEPKc)  /* 1a27f8 */
    . += 8;
    *(.text._ZNK12NrvSwingRope16SwingRopeNrvStop7executeEP5Spine)  /* 1a283c */
    . += 12;
    *(.text._ZN13MarioAnimator7setTiltEv)  /* 1a28ac */
    . += 12;
    *(.text._ZNK11CubeGravity15calcGravityAreaERKN9JGeometry5TVec3IfEE)  /* 1a2b40 */
    . += 16;
    *(.text._ZN10AudMicWrap9getMicPosEv)  /* 1a2cac */
    *(.text._ZN15JAISoundHandles16getHandleSoundIDE10JAISoundID)  /* 1a2cc0 */
    . += 12;
    *(.text._ZNK25GameSystemSceneController20getCurrentScenarioNoEv)  /* 1a2d20 */
    *(.text._ZNK18ScenarioDataParser12makeAccessorEPKc)  /* 1a2d28 */
    . += 8;
    *(.text._ZN8JASTrack15assignExtBufferEmP14JASSoundParams)  /* 1a2da0 */
    *(.text.hostGfxFrameId)  /* 1a2db0 */
    . += 92;
    *(.text._ZNK9FootPrint7isValidEm)  /* 1a2e40 */
    *(.text._ZN9J3DModelX9viewCalc3EmPA4_f)  /* 1a2e6c */
    . += 20;
    *(.text._ZNK13LightCylinder4drawEv)  /* 1a2f50 */
    . += 4;
    *(.text._ZN24CameraShakePatternSingly6updateEv)  /* 1a2f64 */
    . += 4;
    *(.text._Z17JPARegistPrmAlphaP18JPAEmitterWorkDataP15JPABaseParticle)  /* 1a3014 */
    *(.text._ZN21JointControlDelegatorI19FirePressureRadiateE25calcJointMatrixAfterChildEPN9JGeometry10TPosition3INS2_9TMatrix34INS2_10SMatrix34CIfEEEEEERK19JointControllerInfo)  /* 1a30a0 */
    *(.text._ZNK20ParticleDrawExecutor20drawAfterImageEffectEv)  /* 1a3100 */
    . += 40;
    *(.text.__d2b)  /* 1a3178 */
    . += 20;
    *(.text._ZNK6Binder8getPlaneEi)  /* 1a32ac */
    . += 32;
    *(.text._ZN8NPCActor14calcJointScaleEPN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEERK19JointControllerInfo)  /* 1a32e0 */
    . += 4;
    *(.text._ZN11MarioModule13stopAnimationEPKcS1_)  /* 1a3300 */
    *(.text._ZNK12AreaFormCube15calcWorldRotateEPN9JGeometry5TVec3IfEE)  /* 1a3364 */
    *(.text._ZNK19MapPartsRailRotator9isWorkingEv)  /* 1a358c */
    . += 40;
    *(.text._ZN5Mario17procRocketBoosterEv)  /* 1a35e4 */
    . += 28;
    *(.text.drawElements)  /* 1a3670 */
    . += 64;
    *(.text._ZN2MR16blendQuatUpFrontEPN9JGeometry6TQuat4IfEERKS2_RKNS0_5TVec3IfEES9_ff)  /* 1a3744 */
    . += 76;
    *(.text._ZN2MR11sendMsgPushEP9HitSensorS1_)  /* 1a3bd4 */
    *(.text._ZN4Flag8movementEv)  /* 1a3be0 */
    . += 20;
    *(.text._ZN9PowerStar7controlEv)  /* 1a3ca0 */
    . += 20;
    *(.text._ZNK16CameraParamChunk12isLOfsErpOffEv)  /* 1a3d80 */
    *(.text._ZNK18CameraParamChunkIDeqERKS_)  /* 1a3d90 */
    *(.text._ZN2MR19getCurrentStageNameEv)  /* 1a3de8 */
    *(.text._ZN2MR13onDiffFlagBtpEPmPK16J3DAnmTexPatternPKc)  /* 1a3e00 */
    . += 12;
    *(.text._ZN2MR6Effect10isEffect2DEPK12MultiEmitter)  /* 1a3e60 */
    *(.text._ZNK18NrvMapPartsRotator17HostTypeStopAtEnd7executeEP5Spine)  /* 1a3e84 */
    . += 4;
    *(.text._ZN2MR18calcPlayerJointMtxEPN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEEPKc)  /* 1a3eb0 */
    . = ALIGN(8192);
    *(.text._ZNK17DemoSubPartKeeper16isDemoPartActiveEPKc)  /* 1a4000 */
    *(.text._ZN17StarPointerLayout10rotateTestEv)  /* 1a4060 */
    . += 8;
    *(.text._ZN2MR23endEventCameraAtLandingEPK15ActorCameraInfoPKcl)  /* 1a4160 */
    . += 4;
    *(.text._ZNK9RailRider24getNextPointArgS32NoInitEPKcPl)  /* 1a4194 */
    . += 76;
    *(.text._Z8__cntlzwm)  /* 1a4264 */
    *(.text._ZNK11NrvKarikari21HostTypeNrvNoCalcWait7executeEP5Spine)  /* 1a426c */
    *(.text._ZN9J3DTexMtx10calcTexMtxEPA4_Kf)  /* 1a4274 */
    . += 80;
    *(.text._ZN16OceanWaveFloater17calcAndSetBaseMtxEv)  /* 1a456c */
    . += 92;
    *(.text._ZN2MR21getMaxAbsElementIndexERKN9JGeometry5TVec3IfEE)  /* 1a4700 */
    . += 32;
    *(.text._ZN6TDDraw22setDirectStageConstantEmm)  /* 1a4780 */
    . += 8;
    *(.text._ZN25MirrorReflectionMtxSetter6updateEv)  /* 1a47a4 */
    *(.text._ZN8Meramera10updatePoseEv)  /* 1a47e8 */
    . += 84;
    *(.text._ZNK20ShadowControllerList18getControllerCountEv)  /* 1a4944 */
    . += 4;
    *(.text._ZNK14GameDataHolder23calcCurrentPowerStarNumEv)  /* 1a4950 */
    *(.text._ZNK11RunawayTico14isStartRunawayEv)  /* 1a4958 */
    . += 8;
    *(.text._ZNK9TalkState13isLostMessageEPK15TalkMessageCtrl)  /* 1a4968 */
    *(.text._ZN19AudLimitedSoundInfo6updateEv)  /* 1a49b0 */
    . += 4;
    *(.text._ZN2MR23calcPerpendicFootToLineEPN9JGeometry5TVec3IfEERKS2_S5_S5_)  /* 1a49e0 */
    . += 124;
    *(.text._ZN5Mario11setFrontVecERKN9JGeometry5TVec3IfEE)  /* 1a4ae8 */
    . += 108;
    *(.text._ZNK14CameraManEvent18isZeroFrameMoveOffEv)  /* 1a4cac */
    . += 148;
    *(.text._ZN9SwingRope15updateHitSensorEP9HitSensor)  /* 1a4d88 */
    . += 12;
    *(.text._ZNK13CameraManGame18isZeroFrameMoveOffEv)  /* 1a4e64 */
    . += 76;
    *(.text._ZNK20AstroChangeStageCube10isInVolumeERKN9JGeometry5TVec3IfEE)  /* 1a4ee0 */
    . += 24;
    *(.text._ZN13ScenarioTitle3endEv)  /* 1a4fb4 */
    *(.text._ZN2MR9normalizeEPN9JGeometry5TVec3IfEE)  /* 1a4fc0 */
    *(.text._ZNK14SceneObjHolder6getObjEi)  /* 1a4fc8 */
    *(.text._Z7__fabsff)  /* 1a4fd0 */
    *(.text._ZN2MR13isHiddenModelEPK9LiveActor)  /* 1a4fd8 */
    *(.text._ZNK12ModelManager10getBckCtrlEv)  /* 1a4fe0 */
    *(.text._ZN17AudAnmSoundObject6updateEf)  /* 1a4fec */
    *(.text._ZN2MR17getPlayerTriggerZEv)  /* 1a5000 */
    . += 32;
    *(.text._ZN4Mogu11exeHideWaitEv)  /* 1a5038 */
    . += 4;
    *(.text._ZN15CameraLocalUtil21setUpVecAndWatchUpVecEP6CameraRKN9JGeometry5TVec3IfEE)  /* 1a5128 */
    . += 132;
    *(.text._ZNK12NrvSignBoard16SignBoardNrvWait7executeEP5Spine)  /* 1a51e4 */
    . += 4;
    *(.text._ZN25GameDataTemporaryInGalaxy22setPlayerRestartIdInfoERK10JMapIdInfo)  /* 1a51f4 */
    *(.text._ZN8Tamakoro21startRotateLevelSoundEv)  /* 1a520c */
    . += 108;
    *(.text._ZN5Mario14isActiveTaskIDEm)  /* 1a5304 */
    *(.text._ZN14AudSoundObject13limitVoiceOneE10JAISoundID)  /* 1a5368 */
    *(.text._ZNK13BrightObjBase9getCenterEv)  /* 1a5530 */
    . += 72;
    *(.text._ZN9JASDriver17updateDacCallbackEv)  /* 1a5588 */
    *(.text.LightEvent_Wait)  /* 1a5594 */
    . += 28;
    *(.text.pthread_mutex_unlock)  /* 1a565c */
    . += 48;
    *(.text._ZN14CameraDirector17endEventAtLandingElPKcl)  /* 1a56ec */
    . += 24;
    *(.text.__libc_lock_acquire)  /* 1a5784 */
    . += 100;
    *(.text._ZNK14NrvPackunPetit23PackunPetitNrvNonActive7executeEP5Spine)  /* 1a5804 */
    *(.text._ZN15MorphItemObjNeo7exeWaitEv)  /* 1a580c */
    *(.text._ZN2MR12getLightCtrlEPK9LiveActor)  /* 1a5ad8 */
    *(.text.pthread_cond_broadcast)  /* 1a5ae0 */
    . += 8;
    *(.text._ZN20ParticleCalcExecutor19movementCheckUpdateEv)  /* 1a5b00 */
    *(.text._ZN2MR17getPlayerVelocityEv)  /* 1a5b0c */
    *(.text._ZN11MarioAccess11getVelocityEv)  /* 1a5b10 */
    . += 12;
    *(.text.hostGfxTakeGpuWait)  /* 1a5b60 */
    . += 8;
    *(.text._ZN15CameraLocalUtil11slerpCameraEPN9JGeometry6TQuat4IfEERKS2_S5_fb)  /* 1a5b8c */
    . = ALIGN(8192);
    *(.text._ZN12PressureBase7controlEv)  /* 1a6000 */
    . += 8;
    *(.text._ZNK11MarioModule9checkTrgAEv)  /* 1a6048 */
    . += 4;
    *(.text._ZN5Mario13retainMoveDirEffPN9JGeometry5TVec3IfEE)  /* 1a605c */
    . += 8;
    *(.text._ZN17LensFlareDirector16setDrawSyncTokenEv)  /* 1a6380 */
    . += 76;
    *(.text._ZN12JASSeqParser9cmdParamEEP8JASTrackPm)  /* 1a64d8 */
    . += 4;
    *(.text._ZN9AirBubble7exeMoveEv)  /* 1a652c */
    . += 116;
    *(.text.__wrap__ZNK10AreaObjMgr7find_inERKN9JGeometry5TVec3IfEE)  /* 1a6740 */
    . += 12;
    *(.text._ZN2MR6isNearEPK9LiveActorRKN9JGeometry5TVec3IfEEf)  /* 1a6c74 */
    . += 16;
    *(.text._ZNK20NrvMapPartsRailMover12HostTypeMove7executeEP5Spine)  /* 1a6ccc */
    *(.text._ZN2MR10getRailPosEPK9LiveActor)  /* 1a6cd4 */
    *(.text.C3D_TexBind)  /* 1a6ce0 */
    . += 4;
    *(.text._ZN7LodCtrl12showLowModelEv)  /* 1a6d28 */
    . += 52;
    *(.text._ZN2MR3modEff)  /* 1a6e00 */
    *(.text._ZNK8RailPart12calcVelocityEPN9JGeometry5TVec3IfEEf)  /* 1a6e04 */
    . += 8;
    *(.text._ZN2MR22followRailPoseOnGroundEP8NPCActorPK9LiveActorf)  /* 1a6e3c */
    . += 24;
    *(.text._ZN12_GLOBAL__N_1L12refComponentElh)  /* 1a6f84 */
    . += 8;
    *(.text._ZN10MarioMeter25requestForceAppearHPMeterEv)  /* 1a6ff8 */
    . += 56;
    *(.text._ZN16StarPointerPeekZ16setDrawSyncTokenEv)  /* 1a704c */
    . += 20;
    *(.text._ZN21JointControlDelegatorI16SkeletalFishBabyE15calcJointMatrixEPN9JGeometry10TPosition3INS2_9TMatrix34INS2_10SMatrix34CIfEEEEEERK19JointControllerInfo)  /* 1a7118 */
    . += 12;
    *(.text._ZNK20GalaxyStatusAccessor25getAppearPowerStarObjNameEl)  /* 1a7184 */
    *(.text._ZN22ShadowControllerHolder8movementEv)  /* 1a71e8 */
    . += 52;
    *(.text._ZN27MarioShadowProjmapMtxSetter6updateEv)  /* 1a7254 */
    . += 8;
    *(.text.OSUnlockMutex)  /* 1a7444 */
    . += 32;
    *(.text._ZN15SuperSpinDriver7controlEv)  /* 1a750c */
    *(.text._ZN15MapObjActorUtil14isBreakStoppedEPK11MapObjActor)  /* 1a75a8 */
    *(.text._ZN7Kinopio8exeMountEv)  /* 1a75e4 */
    . += 20;
    *(.text._ZN14AudSoundObject15setCutoffToPortEP14JAISoundHandle10JAISoundID)  /* 1a7700 */
    . += 20;
    *(.text._ZNK14PlayTimerScene4drawEv)  /* 1a772c */
    *(.text._ZN2MR20startAnimAtFirstStepEP11LayoutActorPKcm)  /* 1a7818 */
    . += 8;
    *(.text._ZN14PunchingKinoko14receiveMsgPushEP9HitSensorS1_)  /* 1a7880 */
    . += 8;
    *(.text._ZN18AudRhythmSeqParser11passCommandEP8JASTrackht)  /* 1a7968 */
    . += 68;
    *(.text._ZN2MR10isBtpExistEPK9LiveActorPKc)  /* 1a7c00 */
    *(.text._ZN13ClippingJudge8movementEv)  /* 1a7c40 */
    . += 4;
    *(.text._Z16JPACalcColorCopyP18JPAEmitterWorkDataP15JPABaseParticle)  /* 1a7d80 */
    . += 16;
    *(.text._ZN19NameObjListExecutor7drawOpaEi)  /* 1a7da8 */
    *(.text._ZNK12NrvStarPiece19HostTypeNrvFloating7executeEP5Spine)  /* 1a7db0 */
    *(.text._ZNK7Rosetta17canUpdateStarePosEv)  /* 1a7db8 */
    . += 12;
    *(.text._ZNK5Mario12isRunningBasEPKc)  /* 1a7e90 */
    *(.text.hostGpuDrawElements)  /* 1a7eb0 */
    . = ALIGN(8192);
    *(.text.__wrap__ZN5Mario16checkPressDamageEv)  /* 1a8000 */
    . += 68;
    *(.text._ZN5Mario8setTransERKN9JGeometry5TVec3IfEEPKc)  /* 1a824c */
    *(.text._ZNK7NrvTico11TicoNrvWait7executeEP5Spine)  /* 1a8320 */
    . += 28;
    *(.text._ZNK9RailRider17getNextPointCoordEv)  /* 1a83b4 */
    . += 4;
    *(.text._ZN15CollisionShadow8calcViewEP9J3DModelXmS1_)  /* 1a8420 */
    . += 4;
    *(.text._ZNK8ResTable10getResNameEPKv)  /* 1a8560 */
    . += 28;
    *(.text._ZN14SpkSpeakerCtrl16reconnectProcessEl)  /* 1a85c0 */
    . += 4;
    *(.text._ZN5Mario8startBasEPKcbff)  /* 1a86a4 */
    . += 12;
    *(.text._ZN2MR28addVelocityToGravityOrGroundEP9LiveActorf)  /* 1a8764 */
    *(.text._ZN13EventFunction15startCometEventEv)  /* 1a87d8 */
    . += 4;
    *(.text._ZNK13PlanetGravity15isInRangeSquareEf)  /* 1a880c */
    . += 44;
    *(.text._ZN15StageSwitchCtrl10offSwitchAEv)  /* 1a8870 */
    . += 8;
    *(.text._ZN12_GLOBAL__N_1L18blendActorLightPosERK9LightInfoS2_PS0_f)  /* 1a8880 */
    . += 56;
    *(.text._ZN15ScenarioStarter15receiveOtherMsgEmP9HitSensorS1_)  /* 1a8a84 */
    . += 32;
    *(.text._ZNK10MarioActor17isEnableMoveMarioEv)  /* 1a8ba0 */
    . += 28;
    *(.text._ZNK16KCollisionServer8outCheckEPKN9JGeometry5TVec3IfEES4_PNS_3V3uES6_)  /* 1a8c04 */
    . += 4;
    *(.text._ZNK13ClippingJudge19isJudgedToClipActorERKN9JGeometry5TVec3IfEEflPh)  /* 1a8d44 */
    . += 92;
    *(.text._ZN14CameraDirector8endEventElPKcbl)  /* 1a8e78 */
    . += 24;
    *(.text._ZN2MR16getClippingJudgeEv)  /* 1a9040 */
    *(.text._ZNK5Nerve12executeOnEndEP5Spine)  /* 1a9050 */
    *(.text._ZN2MR9getAspectEv)  /* 1a9054 */
    . += 32;
    *(.text._ZN5Mario16updateGroundInfoEv)  /* 1a90a4 */
    . += 24;
    *(.text._ZN16JAUSoundAnimator10playsSoundEPK22JAUSoundAnimationSoundRKN9JGeometry5TVec3IfEEf)  /* 1a93cc */
    . += 12;
    *(.text._ZNK25CamTranslatorWonderPlanet9getCameraEv)  /* 1a9460 */
    *(.text._ZN14PunchingKinoko7exeWaitEv)  /* 1a9468 */
    . += 48;
    *(.text._ZN4nw4r3lyt4Pane12CalculateMtxERKNS0_8DrawInfoE)  /* 1a9660 */
    *(.text._ZN2MR17createBoundingBoxEPKN9JGeometry5TVec3IfEEmPS2_S5_)  /* 1a98b0 */
    . += 16;
    *(.text._ZN2MR10isBvaExistEPK9LiveActorPKc)  /* 1a998c */
    *(.text._ZN12TalkDirector4testEP15TalkMessageCtrlbb)  /* 1a99cc */
    . += 20;
    *(.text._ZN10WPadHolder6updateEv)  /* 1a9b04 */
    . += 4;
    *(.text._ZN8JASProbe5startElPKc)  /* 1a9b64 */
    . += 12;
    *(.text._ZN23SkeletalFishRailControl6getPosEPN9JGeometry5TVec3IfEEf)  /* 1a9bcc */
    *(.text._ZN2MR19getClippingDirectorEv)  /* 1a9c8c */
    *(.text._ZN12_GLOBAL__N_1L11findIndexedEPKvS1_S1_mmm)  /* 1a9ca0 */
    . += 248;
    *(.text._ZN15AreaObjFollower6updateEv)  /* 1a9e88 */
    . += 80;
    *(.text._ZN18BigBubbleGenerator7controlEv)  /* 1a9f2c */
    . = ALIGN(8192);
    *(.text._ZN12CameraFollow4calcEv)  /* 1aa000 */
    *(.text._ZN10MarioActor15tryStandardRushEv)  /* 1aa080 */
    . += 16;
    *(.text._ZN10MarioActor11tryCoinPullEv)  /* 1aa1e0 */
    *(.text._ZNK12EffectSystem24forceDeleteSingleEmitterEP13SingleEmitter)  /* 1aa26c */
    . += 48;
    *(.text._ZN5Mario14checkHeadPointEv)  /* 1aa2d8 */
    *(.text._ZN15CameraLocalUtil30testCameraPadTriggerRoundRightEv)  /* 1aaac0 */
    *(.text._ZN15CameraLocalUtil14setUpperOffsetEP6Cameraf)  /* 1aaaec */
    *(.text._ZNK15CameraTargetMtx8getUpVecEv)  /* 1aaaf8 */
    . += 40;
    *(.text._ZN6JPA3DS15callDisplayListEPKh)  /* 1aab28 */
    . += 560;
    *(.text._ZN4Rock17calcAndSetBaseMtxEv)  /* 1ab0a4 */
    . += 4;
    *(.text._ZN6Kuribo12exeNonActiveEv)  /* 1ab284 */
    . += 12;
    *(.text._ZN2MR15getPlayerStickXEv)  /* 1ab304 */
    *(.text._ZN5Mario11calcMoveDirEffPN9JGeometry5TVec3IfEEb)  /* 1ab330 */
    . += 20;
    *(.text._ZN9AudSystem10startSoundE10JAISoundIDP14JAISoundHandlePKN9JGeometry5TVec3IfEE)  /* 1ab72c */
    . += 24;
    *(.text._ZN10MarioActor16cylinderHitCheckEPK9HitSensorPN9JGeometry5TVec3IfEE)  /* 1ab868 */
    *(.text._ZN11MapObjActor7controlEv)  /* 1abc20 */
    . += 132;
    *(.text._ZNK14BezierRailPart8getParamEf)  /* 1abe60 */
    . += 208;
    *(.text._ZNK5Mario15checkSliderModeEv)  /* 1ac010 */
    . += 20;
    *(.text._ZN12_GLOBAL__N_1L11uploadGroupERNS_11NativeModelEmmRPNS_6UploadEm)  /* 1ac04c */
    . = ALIGN(8192);
    *(.text._Z18JPACalcClrIdxMergeP18JPAEmitterWorkDataP15JPABaseParticle)  /* 1ae000 */
    *(.text._ZN15CameraLocalUtil7setFovyEP6Cameraf)  /* 1ae050 */
    *(.text._ZN11GravityInfo4initEv)  /* 1ae05c */
    . += 72;
    *(.text._ZN12TalkDirector7exePrepEv)  /* 1ae0c8 */
    . += 4;
    *(.text._ZN17AudEffectDirector8movementEv)  /* 1ae140 */
    . += 16;
    *(.text._ZN10KuriboMini17calcAndSetBaseMtxEv)  /* 1ae1c0 */
    . += 32;
    *(.text._ZN8Meramera17calcAndSetBaseMtxEv)  /* 1ae23c */
    . += 16;
    *(.text._ZN2MR13getJointIndexEPK9LiveActorPKc)  /* 1ae2a8 */
    . += 20;
    *(.text._ZN2MR12isSensorRushEPK9HitSensor)  /* 1ae2e4 */
    . += 308;
    *(.text._ZN13SceneFunction18executeDrawListXluEv)  /* 1ae430 */
    *(.text._ZN2MR20getEventCameraFramesEPK15ActorCameraInfoPKc)  /* 1ae480 */
    *(.text._ZN10JSUPtrList7prependEP10JSUPtrLink)  /* 1ae4b0 */
    *(.text._ZN4nw4r2ut14TextWriterBaseIwED2Ev)  /* 1ae588 */
    . += 12;
    *(.text._ZN6TDDraw8fix2DposEPN9JGeometry5TVec3IfEE)  /* 1ae5a8 */
    . += 36;
    *(.text._ZNK10MarioActor12drawDarkMaskEv)  /* 1ae624 */
    . += 4;
    *(.text._ZN10MarioActor18trySetLockOnTargetEP9HitSensor)  /* 1ae960 */
    . += 4;
    *(.text._ZN8JASTrack12setTempoRateEf)  /* 1aeaa0 */
    . += 8;
    *(.text._ZN2MR21isGreenEventPowerStarEPKcl)  /* 1aeb44 */
    . += 8;
    *(.text.__wrap__ZN2MR11StageEffect11getMovingSeEPKc)  /* 1aeb80 */
    . += 368;
    *(.text._ZN4nw4r2ut10CharWriter17UpdateVertexColorEv)  /* 1aed10 */
    . += 304;
    *(.text.hostFileStats)  /* 1aeef8 */
    . += 64;
    *(.text._ZNK12GravityLight10getBaseMtxEv)  /* 1aef98 */
    . += 4;
    *(.text._ZN16OceanWaveFloater13controlEffectEv)  /* 1aefa4 */
    . += 252;
    *(.text._ZN10JASSeqCtrlC2Ev)  /* 1af1e0 */
    . += 68;
    *(.text._ZN12CameraFollow13arrangeHeightEv)  /* 1af268 */
    . += 20;
    *(.text._ZN2MR42isPowerStarGreenInCurrentStageWithDeclarerEPKcl)  /* 1af37c */
    . += 8;
    *(.text._ZNK15CollisionShadow5draw3Ev)  /* 1af388 */
    . += 8;
    *(.text._ZN12MultiEmitter16stopDrawParticleEl)  /* 1af474 */
    . += 12;
    *(.text._ZN16DrawBufferHolder6activeEP9LiveActorll)  /* 1af500 */
    *(.text._ZN2MR33moveCoordAndTransToNearestRailPosEP9LiveActorRKN9JGeometry5TVec3IfEE)  /* 1af554 */
    *(.text._ZN4Fish19tryEscapeFromPlayerEv)  /* 1af584 */
    . += 872;
    *(.text._ZN12XanimePlayer18changeAnimationBckEPKc)  /* 1af980 */
    . += 16;
    *(.text._ZN22SphereSelectorFunction14isMsgSelectEndEm)  /* 1af9cc */
    . += 4;
    *(.text._ZNK10WPadButton14testButtonLeftEv)  /* 1af9e0 */
    . += 8;
    *(.text._ZN2MR19moveAndTurnToTargetEP9LiveActorPN9JGeometry5TVec3IfEERKS4_ffff)  /* 1af9f4 */
    *(.text._ZN2MR18setEffectBaseScaleEP9LiveActorPKcf)  /* 1afa40 */
    *(.text._ZN12MultiEmitter13deleteEmitterEv)  /* 1afa64 */
    . += 52;
    *(.text._ZN2MR9isInWaterERKN9JGeometry5TVec3IfEE)  /* 1afaec */
    *(.text._ZN2MR15getWaterAreaObjEP9WaterInfoRKN9JGeometry5TVec3IfEE)  /* 1afb14 */
    . += 24;
    *(.text._ZNK18BaseMatrixFollower7isValidEv)  /* 1afb74 */
    . += 488;
    *(.text._ZN16TamakoroTutorial15updateHitSensorEP9HitSensor)  /* 1afd88 */
    . += 8;
    *(.text._ZN2MR9normalizeEPN9JGeometry5TVec2IfEE)  /* 1afe20 */
    . += 28;
    *(.text.__wrap_GPUCMD_Add)  /* 1afe84 */
    . = ALIGN(8192);
    *(.text._ZN15CameraLocalUtil14setLocalOffsetEP6CameraRKN9JGeometry5TVec3IfEE)  /* 1b0000 */
    . += 20;
    *(.text._ZN15CameraShakeTask13updatePatternEv)  /* 1b0034 */
    . += 60;
    *(.text._ZN20MultiEmitterCallBack10setHostSRTEPKN9JGeometry5TVec3IfEES4_S4_)  /* 1b00c8 */
    . += 8;
    *(.text._ZN5Mario15updateWalkSpeedEv)  /* 1b00e4 */
    . += 720;
    *(.text._ZN15LayoutAnmPlayer5startEPKc)  /* 1b0958 */
    *(.text._ZN2MR21getStarPointerViewMtxEv)  /* 1b09b0 */
    *(.text._ZN2MR23isStageDisablePauseMenuEv)  /* 1b09c0 */
    . += 12;
    *(.text.asinf)  /* 1b0a14 */
    . += 4;
    *(.text._ZN13MarioAnimator17isMirrorAnimationEv.part.0)  /* 1b0a84 */
    . += 28;
    *(.text._ZN17MapPartsRailMover11updateAccelEv)  /* 1b0c70 */
    *(.text._ZNK16NrvPenguinSkater20PenguinSkaterNrvWait7executeEP5Spine)  /* 1b0cf8 */
    *build/3ds/obj/src/Game/Camera/CameraFollow.o(.text._ZN9JGeometry9TMatrix34INS_10SMatrix34CIfEEE6invertERKS3_.isra.0)  /* 1b0d00 */
    . += 212;
    *(.text._ZN25GameSystemSceneController26checkRequestAndChangeSceneEv)  /* 1b0f20 */
    *(.text._ZN8JUtility6TColoraSERKS0_)  /* 1b0f68 */
    . += 4;
    *(.text._ZN14LayoutPaneCtrl5startEPKcm)  /* 1b0f80 */
    . += 8;
    *(.text._ZN5Mario18checkGroundOnSlopeEv)  /* 1b1044 */
    . += 92;
    *(.text._ZN6JPA3DS8setModesEmm)  /* 1b1770 */
    . += 12;
    *(.text._ZN5Unizo7exeWaitEv)  /* 1b180c */
    . += 36;
    *(.text._ZN10RvlGXDelta11setMatColorEmhhhh)  /* 1b1904 */
    . += 12;
    *(.text._ZN21JointControlDelegatorI20DynamicJointCtrlNodeE15calcJointMatrixEPN9JGeometry10TPosition3INS2_9TMatrix34INS2_10SMatrix34CIfEEEEEERK19JointControllerInfo)  /* 1b19a8 */
    . += 24;
    *(.text._ZN2MR9makeMtxTREPA4_fffffff)  /* 1b1a20 */
    *(.text._ZNK8Triangle10getBaseMtxEv)  /* 1b1c28 */
    . += 8;
    *(.text._ZN6Kuribo7tryDeadEv)  /* 1b1c3c */
    . += 24;
    *(.text._ZN2MR15startLevelSoundEPK9LiveActor10JAISoundIDlll)  /* 1b1d18 */
    *(.text._ZNK12TalkNodeCtrl11getNextNodeEv)  /* 1b1e00 */
    . += 32;
    *(.text._ZNK17JAUSoundAnimation16getEndSoundIndexEf)  /* 1b1ec4 */
    . = ALIGN(8192);
    *(.text._ZNK5Mario18isCurrentFloorSinkEv)  /* 1b2000 */
    . += 32;
    *(.text._ZN4nw4r3lyt6Window12GetFrameSizeEhPKNS1_5FrameE)  /* 1b20f0 */
    . += 36;
    *(.text._ZNK11NrvPunchBox15PunchBoxNrvWait7executeEP5Spine)  /* 1b21d0 */
    . += 20;
    *(.text._ZN10MarioActor17updateSwingActionEv)  /* 1b2254 */
    . += 88;
    *(.text._ZN13MarioAnimator17updateJointRumbleEv)  /* 1b2864 */
    . += 336;
    *(.text._ZN21BlueStarCupsulePlanet7exeWaitEv)  /* 1b2ca0 */
    *(.text._ZN7Kinopio7exeJumpEv)  /* 1b2d00 */
    . += 220;
    *(.text._Z24rvlNativeSubdivideNeededRK16HostGfxTransform)  /* 1b2f64 */
    . += 56;
    *(.text.hostGfxKeepDepthForReads)  /* 1b2ff8 */
    . += 16;
    *(.text._ZN25CamTranslatorWonderPlanet8setParamEPK16CameraParamChunk)  /* 1b30a4 */
    . += 8;
    *(.text._ZN6TDDraw10invProjectEPN9JGeometry5TVec3IfEERKS2_PA4_fPKfS9_b)  /* 1b30d0 */
    . += 72;
    *(.text._ZN2MR16turnQuatYDirRateEPN9JGeometry6TQuat4IfEERKS2_RKNS0_5TVec3IfEEf)  /* 1b32a4 */
    . += 660;
    *(.text._ZN15LayoutGroupCtrl8movementEv)  /* 1b36a0 */
    . += 104;
    *(.text._ZN12_GLOBAL__N_1L11waitForTickEmt)  /* 1b3748 */
    . += 36;
    *(.text._ZN16TalkBalloonShort7exeTalkEv)  /* 1b38d0 */
    . += 56;
    *(.text._ZNK19XanimeResourceTable16findStringMotionEPKc)  /* 1b39e4 */
    . += 52;
    *(.text._ZN9Butterfly10tryRunAwayEv)  /* 1b3a30 */
    . += 32;
    *(.text._ZN13BrightObjBase7endReadEv)  /* 1b3b80 */
    . += 4;
    *(.text._ZN5Unizo13isBreakGroundEv)  /* 1b3ba4 */
    . += 24;
    *(.text.C3D_AlphaTest)  /* 1b3c20 */
    . += 36;
    *(.text._ZN25GameSystemSceneController9drawSceneEv)  /* 1b3c70 */
    . += 12;
    *(.text.DSPReadMailFromDSP)  /* 1b3ce8 */
    *(.text._ZN9ChipGroup8movementEv)  /* 1b3d08 */
    . += 24;
    *(.text._ZN4Rock4moveEf)  /* 1b3de4 */
    . = ALIGN(8192);
    *(.text._ZN5Mario16recordLastGroundEv)  /* 1b4000 */
    . += 4;
    *(.text._ZN5Mario12sendStateMsgEm)  /* 1b40b0 */
    . += 196;
    *(.text._ZNK20GalaxyStatusAccessor14isValidCoin100El)  /* 1b4238 */
    . += 48;
    *(.text._ZNK12NrvStarPiece15HostTypeNrvFall7executeEP5Spine)  /* 1b42d8 */
    *(.text._ZN8JAISoundC2Ev)  /* 1b42e0 */
    *(.text._ZN2MR21getCurrentRailPointNoEPK9LiveActor)  /* 1b4310 */
    . += 4;
    *(.text._ZN2MR15getSphereRadiusEPK7AreaObj)  /* 1b4320 */
    *(.text._ZNK7NrvMogu19HostTypeNrvHideWait7executeEP5Spine)  /* 1b432c */
    . += 8;
    *(.text._ZN12_GLOBAL__N_1L8oddFrameIsEEffPK18J3DAnmKeyTableBasePKT_.isra.0)  /* 1b433c */
    *(.text._ZNK10MarioActor8drawHandEv)  /* 1b4480 */
    . += 84;
    *(.text._ZN13CameraContext7setFovyEf)  /* 1b45a0 */
    . += 4;
    *(.text.tanf)  /* 1b45ac */
    *(.text._ZNK8JMapInfo12getValueFastEiiPPKc)  /* 1b461c */
    *(.text._ZNK16NrvRunawayRabbit24RunawayRabbitNrvNoActive7executeEP5Spine)  /* 1b466c */
    . += 16;
    *(.text.DSPCheckMailFromDSP)  /* 1b4680 */
    . += 8;
    *(.text._ZN4nw4r3lyt4Pane7LoadMtxERKNS0_8DrawInfoE)  /* 1b46c4 */
    . += 24;
    *(.text._ZNK15BigBubbleDrawer9setUpDrawEv)  /* 1b47d0 */
    *(.text._ZN2MR14isFallNextMoveEPK9LiveActorfffPK18TriangleFilterBase)  /* 1b496c */
    . += 8;
    *(.text._ZN2MR9moveCoordEP9LiveActorf)  /* 1b4988 */
    . += 68;
    *(.text._ZN5Mario17setNotSafetyTimerEv)  /* 1b49fc */
    . += 72;
    *(.text._ZN2MR10isBrkExistEPK9LiveActorPKc)  /* 1b4a68 */
    *(.text._ZN2MR42turnDirectionToTargetUseGroundNormalDegreeEPK9LiveActorPN9JGeometry5TVec3IfEERKS5_f)  /* 1b4aa8 */
    . += 4;
    *(.text._ZN6JPA3DS9setArraysEPKhS1_m)  /* 1b4b6c */
    . += 16;
    *(.text._ZN2MR10isDemoCastEPK9LiveActorPKc)  /* 1b4bec */
    . += 36;
    *(.text._ZN11BegomanBase17exeNoCalcWaitCoreEfPK5Nerve)  /* 1b4c60 */
    *(.text._ZN8NPCActor15updateScaleCtrlEv)  /* 1b4d64 */
    . += 24;
    *(.text._Z21JPACalcScaleAnmNormalP18JPAEmitterWorkDataP15JPABaseParticle)  /* 1b4eac */
    . += 8;
    *(.text._ZN11MarioAccess10getBaseMtxEv)  /* 1b4ec0 */
    *(.text.keepStateCommands)  /* 1b4f04 */
    . += 20;
    *(.text._ZNK28NrvTrickRabbitFreeRunCollect29TrickRabbitSnowCollectNrvWait7executeEP5Spine)  /* 1b4fc8 */
    . += 68;
    *(.text._ZN2MR23getFirstPolyOnLineToMapEPN9JGeometry5TVec3IfEEP8TriangleRKS2_S7_)  /* 1b5050 */
    *(.text._ZN2MR18polarToCrossDegreeERKN9JGeometry5TVec3IfEEPS2_fff)  /* 1b5074 */
    . += 8;
    *(.text._ZN2MR16getScreenResTIMGEv)  /* 1b51cc */
    . += 4;
    *(.text._ZN2MR16isSensorAutoRushEPK9HitSensor)  /* 1b51e8 */
    . += 44;
    *(.text._ZN17AstroDomeBlueStar7controlEv)  /* 1b522c */
    . += 28;
    *(.text._ZN5Mario12updateTimersEv)  /* 1b5368 */
    . += 128;
    *(.text._ZN4nw4r2ut10CharWriter7SetupGXEv)  /* 1b5440 */
    *(.text._ZN2MR18calcNearestRailPosEPN9JGeometry5TVec3IfEEPK9LiveActorRKS2_)  /* 1b5464 */
    . += 36;
    *(.text._ZN2MR38isStarPointerPointing2POnTriggerButtonEPK9LiveActorPKcbb)  /* 1b54c0 */
    . += 32;
    *(.text._ZNK16OceanWaveFloater19getCurrentSinkDepthEv)  /* 1b5570 */
    *(.text._ZN6TDDraw18setDirectAlphaTestEhh)  /* 1b562c */
    . += 176;
    *(.text.smgMain)  /* 1b56f8 */
    . += 60;
    *(.text._ZNK18ElectricRailMoving12calcPointPosEPN9JGeometry5TVec3IfEEf)  /* 1b5808 */
    . += 4;
    *(.text._ZN13ChangeBgmCube8movementEv)  /* 1b58a4 */
    *(.text._ZNK14J3DAnmColorKey8getColorEtP8_GXColor)  /* 1b5bd4 */
    . += 48;
    *(.text._ZN16DemoActionKeeper6updateEv)  /* 1b5ec0 */
    . = ALIGN(8192);
    *(.text._ZN2MR22setShadowDropDirectionEP9LiveActorPKcRKN9JGeometry5TVec3IfEE)  /* 1b6000 */
    . += 4;
    *(.text._ZN2MR18getStageDataHolderEv)  /* 1b6024 */
    *(.text._ZN2MR21isExistClipAreaHolderEv)  /* 1b6038 */
    . += 4;
    *(.text._ZN18AirBubbleGenerator7controlEv)  /* 1b6044 */
    *(.text._Z14JPARegistAlphaP18JPAEmitterWorkDataP15JPABaseParticle)  /* 1b6048 */
    . += 392;
    *(.text._ZN18GameEventFlagTable8getIndexEPK13GameEventFlag)  /* 1b625c */
    *(.text._ZN9SnowFloor12attackSensorEP9HitSensorS1_)  /* 1b6284 */
    . += 12;
    *(.text.__wrap__ZNK16AreaObjContainer10getAreaObjEPKcRKN9JGeometry5TVec3IfEE)  /* 1b6420 */
    *(.text._ZN15SimpleEffectObj10endClippedEv)  /* 1b65d0 */
    *(.text._ZN2MR17turnMtxToYDirRateEPN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEERKNS0_5TVec3IfEEf)  /* 1b662c */
    . += 40;
    *(.text._ZNK10MarioActor20getNearestRushTargetEb.part.0)  /* 1b6728 */
    . += 64;
    *(.text._ZNK21KeyCamAnmDataAccessor6getPosEPN9JGeometry5TVec3IfEEf)  /* 1b6a70 */
    . += 40;
    *(.text._ZN13J3DTevBlock1612getTevKColorEm)  /* 1b6ba4 */
    *(.text._ZN2MR19isExistMirrorCameraEv)  /* 1b6bb0 */
    *(.text._ZN20ImageEffectLocalUtil7captureEP10JUTTexturell9_GXTexFmtbh)  /* 1b6bb8 */
    . += 196;
    *(.text._ZN12TalkDirector13updateMessageEv)  /* 1b6de8 */
    . += 112;
    *(.text._ZN21SegmentGravityCreator10getGravityEv)  /* 1b6f50 */
    . += 24;
    *(.text._ZN9SnowFloor7doEraseERKN9JGeometry5TVec3IfEEff)  /* 1b6f70 */
    . += 192;
    *(.text._ZN2MR19makeMtxWithoutScaleEPN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEERKS6_)  /* 1b7104 */
    *(.text._ZN2MR24removeFromClippingTargetEP9LiveActor)  /* 1b71d8 */
    . += 276;
    *(.text._ZNK15NrvTalkDirector19TalkDirectorNrvPrep7executeEP5Spine)  /* 1b7310 */
    . += 12;
    *(.text._ZN14JPABaseEmitter14createParticleEv)  /* 1b7324 */
    . += 68;
    *(.text._ZNK16CometEventKeeper12isStartEventEPKc)  /* 1b7444 */
    . += 4;
    *(.text._ZNK12NrvPowerStar16PowerStarNrvWait7executeEP5Spine)  /* 1b7458 */
    . += 564;
    *(.text._ZNK8NrvMetbo12MetboNrvWait7executeEP5Spine)  /* 1b7694 */
    *(.text.__wrap__ZN16KCollisionServer11checkSphereEP4FxyzffmPP12KC_PrismDataPfPh)  /* 1b769c */
    . += 12;
    *(.text._ZNK11SpaceCocoon9drawPlaneEffff6Color8S0_ff)  /* 1b76ec */
    . += 8;
    *(.text._ZN16StarPieceCounter7controlEv)  /* 1b7840 */
    . += 24;
    *(.text._ZNK7NrvFish13FishNrvWander7executeEP5Spine)  /* 1b7878 */
    . += 32;
    *(.text._ZN15SimpleEffectObj12startClippedEv)  /* 1b78a0 */
    . += 104;
    *(.text._ZN2MR22isPlayerOnWaterSurfaceEv)  /* 1b7960 */
    . += 28;
    *(.text._ZN15CameraLocalUtil14setFrontOffsetEP6Cameraf)  /* 1b7980 */
    *(.text._ZN15CameraLocalUtil7setRollEP6Cameraf)  /* 1b798c */
    . += 40;
    *(.text._ZN7SurfRay13exeWaitPlayerEv)  /* 1b79c0 */
    . += 72;
    *(.text._ZN15TalkStateHolder6updateEv)  /* 1b7a70 */
    . += 4;
    *(.text._ZNK15NrvTalkDirector19TalkDirectorNrvWait7executeEP5Spine)  /* 1b7a7c */
    . += 40;
    *(.text._ZN16SoundEmitterCube8movementEv)  /* 1b7aa8 */
    *(.text._ZN4nw4r3lyt6detail8DrawQuadERKNS_4math4VEC2ERKNS0_4SizeEhPA4_S4_PKNS_2ut5ColorEh)  /* 1b7e90 */
    *(.text._ZN2MR23getMapPartsArgAccelTimeEPlPK9LiveActor)  /* 1b7f44 */
    . = ALIGN(8192);
    *(.text._ZN17AudEffectDirector13setEffectTypeEll)  /* 1b8000 */
    . += 40;
    *(.text._ZN5Mario14updateOnPoisonEv)  /* 1b8040 */
    . += 132;
    *(.text._ZNK20SyncBckEffectChecker9checkPassEf)  /* 1b81c4 */
    *(.text._fwrite_r)  /* 1b8294 */
    . += 28;
    *(.text._ZN14CameraDirector17getEventParameterElPKc)  /* 1b83b4 */
    *(.text._ZNK20ShadowControllerList13getControllerEPKc)  /* 1b8400 */
    . += 740;
    *(.text._ZNK11MarioModule10getCamDirYEv)  /* 1b8760 */
    *(.text._ZN10MarioActor8calcAnimEv)  /* 1b876c */
    *(.text._ZNK14AreaFormSphere10isInVolumeERKN9JGeometry5TVec3IfEE)  /* 1b90e0 */
    *(.text._ZN10MarioActor18attackOrPushSensorEP9HitSensorf)  /* 1b91ac */
    . += 28;
    *(.text._ZNK9SnowFloor4drawEv)  /* 1b99c8 */
    . += 4;
    *(.text._ZN19ImageEffectDirector25updatePlayerSyncIntensityEP15ImageEffectAreaP16ImageEffectState)  /* 1b9a10 */
    . += 44;
    *(.text._ZN2MR10isPadSwingEl)  /* 1b9b60 */
    . += 28;
    *(.text.AIInitDMA)  /* 1b9bac */
    *(.text._ZN6Teresa20updateNormalVelocityEv)  /* 1b9bc8 */
    . += 56;
    *(.text._ZN11MirrorActor8movementEv)  /* 1b9c7c */
    . += 56;
    *(.text._ZN8JASTrack6noteOnEmmm)  /* 1b9d70 */
    *(.text._ZN5Syati19updateNumRingPassedEv)  /* 1b9e00 */
    . = ALIGN(8192);
    *(.text._ZN20MultiEmitterCallBack9followSRTEP14JPABaseEmitterb)  /* 1ba000 */
    . += 24;
    *(.text._ZN10MarioActor11controlMainEv)  /* 1ba0a0 */
    *(.text._ZN22DynamicJointCtrlKeeper19setCallBackFunctionEv)  /* 1ba22c */
    . += 48;
    *(.text._ZN2MR17makeMtxFrontUpPosEPN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEERKNS0_5TVec3IfEESB_SB_)  /* 1ba2c4 */
    . += 32;
    *(.text._ZN12ModelManager8startBrkEPKc)  /* 1ba320 */
    . += 12;
    *(.text._ZNK12EffectKeeper21isTypeAttributeEffectEPKc)  /* 1ba388 */
    . += 12;
    *(.text._ZN12_GLOBAL__N_1L9uploadFarERNS_11NativeModelE)  /* 1ba420 */
    . += 8;
    *(.text._ZNK17MoviePlayerSimple13isMovieActiveEv)  /* 1ba8a4 */
    . += 24;
    *(.text._ZN6Binder23obtainMomentFixReactionEP7HitInfomPN9JGeometry5TVec3IfEEm)  /* 1ba934 */
    . += 744;
    *(.text._ZNK12_GLOBAL__N_119SaveDataHandlerWait7executeEP5Spine)  /* 1badc0 */
    *(.text._ZN9SpkSystem9frameworkEv)  /* 1badc4 */
    . += 12;
    *(.text._ZN13CameraManGame17selectCameraChunkEv)  /* 1badf4 */
    *(.text._ZN15FluffWindEffect11exeBrowWindEv)  /* 1baf30 */
    . += 88;
    *(.text._ZN9StarPiece17calcAndSetBaseMtxEv)  /* 1bb00c */
    . += 36;
    *(.text._ZN12CategoryList7executeEN2MR12MovementTypeE)  /* 1bb3c0 */
    *(.text._ZN19NameObjListExecutor15executeMovementEi)  /* 1bb418 */
    . += 68;
    *(.text._ZN30FloaterFloatingForceTypeNormal14updateVelocityEb)  /* 1bb464 */
    *(.text._ZN11SensorGroup3addEP9HitSensor)  /* 1bb6c4 */
    . += 96;
    *(.text._ZN6Kanina14updateMovementEv)  /* 1bb740 */
    . += 100;
    *(.text._ZN10RvlGXDelta5clearEv)  /* 1bb8b0 */
    . += 12;
    *(.text._ZN2MR13resetPositionEP9LiveActor)  /* 1bb8c8 */
    . += 60;
    *(.text._ZN2MR22turnVecToVecCosOnPlaneEPN9JGeometry5TVec3IfEERKS2_S5_S5_f)  /* 1bb964 */
    . += 20;
    *(.text._ZN12CameraFollow15constrainAngleYEPfRKN9JGeometry5TVec3IfEEf)  /* 1bbaa4 */
    . += 16;
    *(.text._ZN11BegomanBase7controlEv)  /* 1bbbb0 */
    *(.text._ZN16MultiEventCamera6updateEv)  /* 1bbd20 */
    . += 64;
    *(.text._ZN15CameraShakeTask8movementEv)  /* 1bbdd4 */
    . += 16;
    *(.text._ZN2MR7setFovyEf)  /* 1bbe40 */
    *(.text.ceilf)  /* 1bbe80 */
    *(.text._ZN13LightFunction16getAreaLightInfoERK11ZoneLightID)  /* 1bbf40 */
    . = ALIGN(8192);
    *(.text._ZN5Mario6updateEv)  /* 1bc000 */
    *(.text._ZN2MR24calcRailDirectionAtCoordEPN9JGeometry5TVec3IfEEPK9LiveActorf)  /* 1bc850 */
    *(.text._ZNK17MapPartsRailMover9isWorkingEv)  /* 1bc860 */
    . += 16;
    *(.text.__ssputs_r)  /* 1bc8a0 */
    . += 84;
    *(.text._localeconv_r)  /* 1bca20 */
    *(.text._ZN11TimerSwitch7controlEv)  /* 1bca44 */
    . += 68;
    *(.text._ZN7LodCtrl11isChosen3DSEv)  /* 1bcb04 */
    *(.text._ZN2MR17updateModelDiffDLEP9LiveActor)  /* 1bcb80 */
    *(.text._ZN12ModelManager8updateDLEb)  /* 1bcb8c */
    . += 8;
    *(.text._Z23J3DGetTextureMtxMayaOldRK17J3DTextureSRTInfoPA4_f)  /* 1bcbac */
    . += 40;
    *(.text._ZN2MR23setCameraTargetToPlayerEP15CameraTargetArg)  /* 1bcc90 */
    . += 8;
    *(.text._ZN2MR19emitEffectWithScaleEP9LiveActorPKcfl)  /* 1bccbc */
    . += 12;
    *(.text._ZNK21NrvLavaJamboSunPlanet12HostTypeWait7executeEP5Spine)  /* 1bcd0c */
    *(.text._ZN13J2DOrthoGraph7setPortEv)  /* 1bcd14 */
    *(.text._ZN14CameraParallel13calcIdealPoseEv)  /* 1bcd58 */
    . += 68;
    *(.text._ZN11LavaFloater8exeFloatEv)  /* 1bcf88 */
    . += 52;
    *(.text._ZN5Mario13setGravityVecERKN9JGeometry5TVec3IfEE)  /* 1bd020 */
    . += 24;
    *(.text._ZN11RailMoveObj15receiveOtherMsgEmP9HitSensorS1_)  /* 1bd1b8 */
    . += 12;
    *(.text.PSVECNormalize)  /* 1bd220 */
    *(.text._ZNK13CameraContext10getViewMtxEv)  /* 1bd26c */
    *(.text._ZN2MR15normalizeOrZeroEPN9JGeometry5TVec3IfEE)  /* 1bd274 */
    *(.text._ZN6TDDraw21drawParticleTrianglesEP13HostGfxVertexPKN9JGeometry5TVec2IfEES6_mPKtmP10JUTTextureSA_mPK12HostGfxStagemh)  /* 1bd308 */
    . += 64;
    *(.text._ZN21BlueStarCupsulePlanet17calcAndSetBaseMtxEv)  /* 1bd440 */
    . += 52;
    *(.text._ZN2MR27getCoinInWaterRotateYMatrixEv)  /* 1bd584 */
    *(.text._ZN2MR10onCalcAnimEP9LiveActor)  /* 1bd59c */
    *(.text.VISetNextFrameBuffer)  /* 1bd5a8 */
    . += 8;
    *(.text._ZNK8NrvSyati16SyatiHideOnShore7executeEP5Spine)  /* 1bd5c0 */
    . += 48;
    *(.text._ZNK21NrvTreasureBoxCracked25TreasureBoxCrackedNrvWait7executeEP5Spine)  /* 1bd5f8 */
    . += 4;
    *(.text._ZN2MR13isEffectValidEPK9LiveActorPKc)  /* 1bd604 */
    *(.text._ZNK7HitInfo19isCollisionAtCornerEv)  /* 1bd620 */
    . += 8;
    *(.text._ZNK14BezierRailPart12calcVelocityEPN9JGeometry5TVec3IfEEf)  /* 1bd640 */
    *(.text._ZNK10BezierRail18getIncludedSectionEPPK8RailPartPffi)  /* 1bd6b8 */
    *(.text._ZNK10NrvSeaGull20SeaGullNrvHoverFront7executeEP5Spine)  /* 1bd818 */
    *(.text._ZN4nw4r2ut10CharWriterC2Ev)  /* 1bd820 */
    . += 44;
    *(.text._ZNK12XanimePlayer20isAnimationRunSimpleEv)  /* 1bd8d4 */
    *(.text._ZN2MR10showScreenEP11LayoutActor)  /* 1bd908 */
    . += 36;
    *(.text._ZNK11LavaFloater19getCurrentSinkDepthEv)  /* 1bd940 */
    . += 36;
    *(.text.__wrap_fmodf)  /* 1bda20 */
    *(.text._ZN2MR28reboundVelocityFromCollisionEP9LiveActorfff)  /* 1bda6c */
    . += 16;
    *(.text._ZN14MarioMessenger8movementEv)  /* 1bdac4 */
    *(.text._ZNK15NrvTalkDirector19TalkDirectorNrvTalk7executeEP5Spine)  /* 1bdb10 */
    . += 24;
    *(.text._ZN11BegomanBase24tryAndSetStarPointerBindEPK5Nerve)  /* 1bdb30 */
    . += 4;
    *(.text._ZN8JASTrack5TList9cbSeqMainEPv)  /* 1bdb80 */
    . += 4;
    *(.text.OSGetTick)  /* 1bdb94 */
    *(.text.__locale_mb_cur_max)  /* 1bdba0 */
    . += 12;
    *(.text._ZN6JPA3DS9beginDrawEv)  /* 1bdbd0 */
    . += 128;
    *(.text._ZNK14NrvCinemaFrame19CinemaFrameNrvFrame7executeEP5Spine)  /* 1bdccc */
    *(.text._ZNK8JMapInfo12getValueFastEiiPl)  /* 1bdce4 */
    . += 24;
    *(.text._ZN2MR6Effect20setLinkSingleEmitterEP15ParticleEmitterP13SingleEmitter)  /* 1bddac */
    . += 8;
    *(.text._ZN21JointControlDelegatorI7KinopioE25calcJointMatrixAfterChildEPN9JGeometry10TPosition3INS2_9TMatrix34INS2_10SMatrix34CIfEEEEEERK19JointControllerInfo)  /* 1bddc0 */
    . += 64;
    *(.text._ZN15StageDataHolder28getStageDataHolderFromZoneIdEi)  /* 1bde60 */
    *(.text._ZN11AstroMapObj7controlEv)  /* 1bdea4 */
    . = ALIGN(8192);
    *(.text._ZNK14CubeCameraArea10isInVolumeERKN9JGeometry5TVec3IfEE)  /* 1be000 */
    . += 8;
    *(.text._ZN2MR23calcNerveEaseInOutValueEPK9LiveActorllff)  /* 1be02c */
    . += 64;
    *(.text.cosf)  /* 1be0e0 */
    . += 364;
    *(.text._ZNK18NrvSuperSpinDriver27SuperSpinDriverNrvNonActive7executeEP5Spine)  /* 1be4a8 */
    . += 8;
    *(.text._ZN8JumpHole7controlEv)  /* 1be4b8 */
    . += 40;
    *(.text._ZNK19TrapezeRopeDrawInit8initDrawEv)  /* 1be4e4 */
    . += 36;
    *(.text._ZNK13LayoutManager16getAnimTransformEPKc)  /* 1be55c */
    *(.text._ZNK17NrvHipDropMoveObj12HostTypeWait7executeEP5Spine)  /* 1be5e8 */
    *(.text._ZN6Dossun11exeOnGroundEv)  /* 1be5ec */
    . += 20;
    *(.text._ZN10MarioActor20attackOrPushPolygonsEv)  /* 1be6b4 */
    *(.text.C3D_TexEnvBufUpdate)  /* 1be8c0 */
    . += 40;
    *(.text._ZN14JAUSoundObject10startSoundE10JAISoundID)  /* 1be92c */
    . += 16;
    *(.text._ZNK16DrawBufferHolder7drawOpaEl)  /* 1bea20 */
    *(.text._ZNK11NrvHoneyBee22HoneyBeeNrvDropLecture7executeEP5Spine)  /* 1bea3c */
    *(.text._ZN19CameraHeightArrange11updateUpperEv)  /* 1bea44 */
    . += 4;
    *(.text._ZN10KuriboMini7controlEv)  /* 1bec60 */
    . += 8;
    *(.text._ZNK14NrvRailMoveObj12HostTypeWait7executeEP5Spine)  /* 1beca8 */
    *(.text._ZN9DeathArea8movementEv)  /* 1becb0 */
    *(.text._ZN2MR19calcCameraDistanceZERKN9JGeometry5TVec3IfEE)  /* 1bed40 */
    . += 56;
    *(.text._ZNK11NrvHanachan23HanachanNrvHanachanWalk7executeEP5Spine)  /* 1beddc */
    *(.text._ZN18LavaJamboSunPlanet7exeWaitEv)  /* 1bede4 */
    *(.text.__malloc_lock)  /* 1bee4c */
    . += 64;
    *(.text._ZN12_GLOBAL__N_1L15buildMaskStagesEP12HostGfxStagebm)  /* 1bee98 */
    *(.text._ZN2MR16isRailGoingToEndEPK9LiveActor)  /* 1bef54 */
    . += 192;
    *(.text._ZN9JGeometry9TMatrix34INS_10SMatrix34CIfEEE6concatERKS2_S5_)  /* 1bf020 */
    . += 24;
    *(.text._ZNK13LayoutManager4drawEv)  /* 1bf170 */
    *(.text._ZN4nw4r3lyt6detail15SetVertexFormatEbh)  /* 1bf1b8 */
    *(.text._ZN18SwitchSynchronizer8movementEv)  /* 1bf1bc */
    . += 56;
    *(.text.OSReceiveMessage)  /* 1bf2a0 */
    . += 280;
    *(.text._ZN2MR17getCameraDirectorEv)  /* 1bf468 */
    . += 48;
    *(.text._ZN2MR13getAreaObjArgEPK7AreaObjl)  /* 1bf4ac */
    *(.text._ZNK11NrvHanachan20HanachanPartsNrvWalk7executeEP5Spine)  /* 1bf510 */
    . += 36;
    *(.text.snprintf)  /* 1bf53c */
    . += 4;
    *(.text._ZN14SpkSoundHolder13freeDeadSoundEl)  /* 1bf5e0 */
    . += 32;
    *(.text._ZN19StarPointerFunction19getNextPastPointNumEl)  /* 1bf684 */
    . += 4;
    *(.text._ZN15StarPointerBlur8movementEv)  /* 1bf6b4 */
    . += 20;
    *(.text._ZN17StarPointerLayout16updateDecorationEv)  /* 1bfa00 */
    . += 8;
    *(.text._ZN4Rock7controlEv)  /* 1bfa48 */
    . = ALIGN(8192);
    *(.text._ZN9AudSystem9setMicMtxEPA4_fl)  /* 1c0000 */
    . += 8;
    *(.text._ZN6TDDraw20flushDirectPrimitiveEv)  /* 1c0100 */
    . += 456;
    *(.text._ZN17MainLoopFramework9endRenderEv)  /* 1c02e0 */
    . += 4;
    *(.text._Z19rvlNativeDrawSubmitRK13RvlNativeDraw)  /* 1c0340 */
    . += 16;
    *(.text._ZN16CameraFixedThere15makeAxisAndRollEv)  /* 1c0d58 */
    . += 348;
    *(.text.rbtree_remove)  /* 1c0fa4 */
    . += 16;
    *(.text._ZN12_GLOBAL__N_1L19drawPrimitiveDirectEPKN9JGeometry5TVec3IfEEPKmmi.part.0)  /* 1c12c4 */
    *(.text._ZNK4Flag4drawEv)  /* 1c14a4 */
    . += 80;
    *(.text._ZN10JASChannel21receiveBankDisposeMsgEv)  /* 1c1530 */
    . += 56;
    *(.text._ZN19GalaxyMapController8calcAnimEv)  /* 1c15c0 */
    *(.text._ZN5Fluff12attackSensorEP9HitSensorS1_)  /* 1c1630 */
    *(.text._ZN14CameraDirector19startStartPosCameraEb)  /* 1c1648 */
    . += 36;
    *(.text._ZN2MR34isSubjectiveCameraOnForObjClippingEv)  /* 1c1680 */
    . += 40;
    *(.text._ZN18CameraTargetHolder3setEPK10MarioActor)  /* 1c16c4 */
    . += 12;
    *(.text._ZN16JAISeCategoryMgr15sortByPriority_Ev)  /* 1c16e4 */
    . += 44;
    *(.text._ZN14SubMeterLayout7controlEv)  /* 1c17a8 */
    . += 84;
    *(.text._ZN7CocoNut12attackSensorEP9HitSensorS1_)  /* 1c1a1c */
    . += 16;
    *(.text._ZNK12TalkNodeCtrl21getCurrentNodeMessageEv)  /* 1c1b34 */
    *(.text._ZN12XanimePlayer21changeAnimationSimpleEP15J3DAnmTransform)  /* 1c1b50 */
    *(.text._ZN12_GLOBAL__N_1L12prepareBatchEmm)  /* 1c1c70 */
    *(.text._ZNK11MarioModule9getStickPEv)  /* 1c1d4c */
    . = ALIGN(8192);
    *(.text._ZN15CameraLocalUtil13getWatchUpVecEPK9CameraMan)  /* 1c2000 */
    *(.text._ZN15CameraLocalUtil15getGlobalOffsetEPK9CameraMan)  /* 1c2008 */
    *(.text._ZNK13CameraManGame26isCorrectingErpPositionOffEv)  /* 1c2014 */
    . += 36;
    *(.text._ZN10MarioActor17calcViewFootPrintEv)  /* 1c2068 */
    . += 128;
    *(.text._ZN2MR19isExecuteDrawLayoutEPK11LayoutActor)  /* 1c220c */
    . += 60;
    *(.text._ZN8Karikari13exeNoCalcWaitEv)  /* 1c2270 */
    . += 76;
    *(.text._ZNK5Mario18checkWallFloorCodeEt)  /* 1c2338 */
    . += 92;
    *(.text._ZN13NerveExecutor11updateNerveEv)  /* 1c2400 */
    *(.text._ZNK11LayoutActor7isNerveEPK5Nerve)  /* 1c2410 */
    . += 16;
    *(.text._ZN9J3DModelX9viewCalc2Ev)  /* 1c244c */
    . += 52;
    *(.text._ZN15DrawSyncManager14pushBreakPointEv)  /* 1c2528 */
    . += 44;
    *(.text._ZNK21LavaHomeSeesawRotator16calcRotatedAngleEPfRKN9JGeometry10TPosition3INS1_9TMatrix34INS1_10SMatrix34CIfEEEEEE)  /* 1c2558 */
    . += 64;
    *(.text._ZN12StringSpider11calcPostureEfb)  /* 1c2780 */
    . += 20;
    *(.text._ZNK14LiveActorGroup8getActorEi)  /* 1c2950 */
    *(.text._ZN5Mario10playSoundJEPKcl)  /* 1c295c */
    . += 8;
    *(.text._ZN2MR13isWallPolygonERKN9JGeometry5TVec3IfEES4_)  /* 1c2ac8 */
    *(.text._ZN10LavaGeyser13exeWaitSwitchEv)  /* 1c2b3c */
    . += 8;
    *(.text._ZNK12_GLOBAL__N_131PlayerActionGuidanceWaitFocusIn7executeEP5Spine)  /* 1c2b90 */
    . += 8;
    *(.text._ZN12XanimePlayer11changeSpeedEf)  /* 1c2bf4 */
    . += 64;
    *(.text._ZNK14LayoutPaneCtrl13isAnimStoppedEm)  /* 1c2c40 */
    . += 20;
    *(.text._ZN12_GLOBAL__N_1L14basePlaneTypeXEPA4_fff)  /* 1c2c94 */
    *(.text._ZN15CameraLocalUtil18makeWatchOffsetImmEPN9JGeometry5TVec3IfEEP6CameraP15CameraTargetObj)  /* 1c2d04 */
    . += 44;
    *(.text._ZN9FootPrint8movementEv)  /* 1c2e44 */
    . += 28;
    *(.text._ZNK9OceanRing13calcStreamVecERKN9JGeometry5TVec3IfEEfPS2_)  /* 1c2f40 */
    *(.text._ZN11MirrorActor8calcAnimEv)  /* 1c301c */
    *(.text._ZN15CameraLocalUtil14makeWatchPointEPN9JGeometry5TVec3IfEEP6CameraP15CameraTargetObjf)  /* 1c3040 */
    . += 4;
    *(.text._ZN15SuperSpinDriver12exeNonActiveEv)  /* 1c30a4 */
    . += 36;
    *(.text._ZN15TrickRabbitSnow7controlEv)  /* 1c3154 */
    . += 32;
    *(.text._ZNK14NrvCollectTico18CollectTicoNrvWait7executeEP5Spine)  /* 1c31d8 */
    *(.text._ZN12MultiEmitter18forceDeleteEmitterEv)  /* 1c31e0 */
    . += 36;
    *(.text._ZNK11NrvTamakoro26TamakoroNrvStandByTutorial7executeEP5Spine)  /* 1c3268 */
    . += 8;
    *(.text._ZNK11MarioModule9checkLvlZEv)  /* 1c32d0 */
    *(.text._ZN2MR27turnDirectionToTargetDegreeEPK9LiveActorPN9JGeometry5TVec3IfEERKS5_f)  /* 1c32e0 */
    *(.text._ZL8mayTouchRK12TriangleNearRKN9JGeometry5TVec3IfEEfPf)  /* 1c3368 */
    . += 44;
    *(.text._ZN2MR14makeMtxUpFrontEPN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEERKNS0_5TVec3IfEESB_)  /* 1c3460 */
    . += 144;
    *(.text._ZN2MR16setCameraViewMtxERKN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEEbbRKNS0_5TVec3IfEE)  /* 1c3584 */
    . += 164;
    *(.text._ZN13JAISoundChild4calcEv)  /* 1c3684 */
    . += 68;
    *(.text._ZN6TDDraw15tileConversion8EPhmm)  /* 1c37d4 */
    . += 36;
    *(.text._ZN4nw4r3lyt12_GLOBAL__N_1L13GetRBTexCoordEPNS_4math4VEC2ERKNS0_4SizeES7_h.isra.0)  /* 1c3884 */
    . += 20;
    *(.text.runCached)  /* 1c3984 */
    . += 8;
    *(.text._ZN7FogCtrl6updateEv)  /* 1c3ae4 */
    . += 52;
    *(.text._ZN13GameDataConst18isPowerStarSpecialEPKclS1_)  /* 1c3bbc */
    *(.text._ZNK15NrvPhantomTorch12HostTypeWait7executeEP5Spine)  /* 1c3c7c */
    *(.text._ZNK9NrvKanina12HostTypeWalk7executeEP5Spine)  /* 1c3c84 */
    *(.text._ZN11MeterLayout19requestPlayerMovingEv)  /* 1c3c8c */
    . += 32;
    *(.text._ZN2MR16isSensorPressObjEPK9HitSensor)  /* 1c3d0c */
    *(.text._ZN10SmallStone7controlEv)  /* 1c3d20 */
    . += 36;
    *(.text.PSMTXRotRad)  /* 1c3d80 */
    . += 48;
    *(.text._ZN11JumpEmitter17updateEventCameraEv)  /* 1c3e34 */
    . += 44;
    *(.text.__lo0bits)  /* 1c3e70 */
    . = ALIGN(8192);
    *(.text._ZN7SurfRay17calcAndSetBaseMtxEv)  /* 1c4000 */
    . += 28;
    *(.text._Z16J3DGetTextureMtxRK17J3DTextureSRTInfoRK3VecPA4_f)  /* 1c4134 */
    . += 232;
    *(.text._ZN9PowerStar17requestPointLightEPK9LiveActorPK7NameObjl)  /* 1c42d0 */
    *(.text._ZN11DiskGravity9updateMtxERKN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEE)  /* 1c4388 */
    . += 64;
    *(.text._ZNK16NrvRotateMoveObj12HostTypeStop7executeEP5Spine)  /* 1c4540 */
    *(.text._ZN7FireBar14fixFireBarBallEv)  /* 1c4548 */
    . += 68;
    *(.text._ZN16DisplayListMaker4diffEv)  /* 1c46e4 */
    . += 108;
    *(.text._ZNK18NrvScenarioStarter32ScenarioStarterShowWelcomeLayout7executeEP5Spine)  /* 1c4850 */
    *(.text._ZN11TalkBalloon13updateBalloonEv.part.0)  /* 1c4858 */
    . += 108;
    *(.text._ZN14CameraManEvent12changeCameraEv)  /* 1c4b00 */
    . += 20;
    *(.text._ZN9WaterInfoC2Ev)  /* 1c4b78 */
    *(.text._ZN16JAUSoundAnimator14startAnimationEPK17JAUSoundAnimationbff)  /* 1c4be0 */
    . += 212;
    *(.text._ZN8JASTrackD2Ev)  /* 1c4d84 */
    . += 84;
    *(.text._ZN19CameraHeightArrange10checkStateEv)  /* 1c4e28 */
    *(.text._ZN11JPAFieldAir4calcEP18JPAEmitterWorkDataP13JPAFieldBlockP15JPABaseParticle)  /* 1c5010 */
    *(.text._ZNK5Mario13checkWallCodeEPKcb)  /* 1c5080 */
    . += 12;
    *(.text._ZN2MR15setCollisionMtxEP9LiveActorP14CollisionParts.part.0)  /* 1c514c */
    *(.text._ZN14ActorJointCtrl19setCallBackFunctionEv)  /* 1c5220 */
    . += 72;
    *(.text._ZN12XanimePlayer15changeAnimationEPKc)  /* 1c52d0 */
    *(.text._ZN12StringSpider7controlEv)  /* 1c532c */
    *(.text._ZN10GameSystem9frameLoopEv)  /* 1c54c8 */
    . += 28;
    *(.text._ZNK12ElectricRail11calcGravityEPN9JGeometry5TVec3IfEERKS2_)  /* 1c55d8 */
    . += 88;
    *(.text._ZNK15StageDataHolder28makeCurrentMarioJMapInfoIterEv)  /* 1c56ac */
    . += 8;
    *(.text._ZNK4nw4r3lyt4Pane9GetVtxPosEv)  /* 1c5744 */
    . += 92;
    *(.text._ZN12_GLOBAL__N_1L13deltaRegisterERK10RvlGXDeltamPs)  /* 1c5848 */
    . += 128;
    *(.text.OSDisableScheduler)  /* 1c5940 */
    *(.text._ZN8J3DModel10calcAnmMtxEv)  /* 1c5968 */
    . += 32;
    *(.text._ZNK15JAUStdSoundInfo12getSoundTypeE10JAISoundID)  /* 1c59e8 */
    *(.text._ZN11AstroMapObj15receiveOtherMsgEmP9HitSensorS1_)  /* 1c59f8 */
    *(.text._ZN11MarioAccess11getLastMoveEv)  /* 1c5a00 */
    . += 12;
    *(.text._ZN7SeaGull12exeHoverLeftEv)  /* 1c5a28 */
    . += 8;
    *(.text._ZN19NameObjListExecutor13addToMovementEP7NameObji)  /* 1c5a98 */
    . += 4;
    *(.text._ZN19NameObjListExecutor16removeToMovementEP7NameObji)  /* 1c5aa4 */
    . += 84;
    *(.text._ZNK19StopSceneController14isSceneStoppedEv)  /* 1c5b00 */
    . += 12;
    *(.text.rvlGXDebugSetFramePhase)  /* 1c5b20 */
    *(.text._ZN12MultiEmitter6createEP12EffectSystem)  /* 1c5b44 */
    . += 68;
    *(.text._ZNK11CameraCover4drawEv)  /* 1c5c08 */
    . += 4;
    *(.text._ZN19GameSystemObjHolder15drawStarPointerEv)  /* 1c5c10 */
    *(.text._ZNK24TalkSupportPlayerWatcher29isEnableTalkPlayerStateNormalEv)  /* 1c5c18 */
    . += 40;
    *(.text._ZN8Karikari7controlEv)  /* 1c5cb4 */
    . += 16;
    *(.text._ZN16SmallStoneMember11animControlEv)  /* 1c5d64 */
    . += 32;
    *(.text._ZN19CameraHeightArrange7arrangeEv)  /* 1c5e64 */
    . = ALIGN(8192);
    *(.text._ZN2MR29getStringLengthWithMessageTagEPKw)  /* 1c6000 */
    . += 56;
    *(.text._ZN4Flag10updateFlagEv)  /* 1c60a0 */
    . += 112;
    *(.text._ZNK18CameraTargetHolder10isOnGroundEv)  /* 1c6948 */
    . += 60;
    *(.text._ZNK15CameraTargetArg9setTargetEv)  /* 1c6a38 */
    . += 92;
    *(.text._ZN11MarioAccess13isInWaterModeEv)  /* 1c6b40 */
    *(.text._ZN11CameraTower4calcEv)  /* 1c6b78 */
    *(.text._ZN9PowerStar11processWaitEf)  /* 1c6f84 */
    . += 164;
    *(.text._ZNK13MatrixControl6getBitEPKch)  /* 1c7158 */
    . += 32;
    *(.text._ZN10MarioActor26changeSpecialModeAnimationEPKc)  /* 1c71c0 */
    . += 40;
    *(.text._ZN12_GLOBAL__N_1L18drawShadowPolygonsERK15CollisionShadowbb)  /* 1c7284 */
    . += 16;
    *(.text._ZNK9BlackHole11isInCubeBoxERKN9JGeometry5TVec3IfEE)  /* 1c74c0 */
    . += 36;
    *(.text._ZN10MarioActor17cylinderPushCheckERKN9JGeometry5TVec3IfEEfff)  /* 1c75c4 */
    *(.text._ZN2MR18calcScreenPositionEPN9JGeometry5TVec3IfEERKS2_)  /* 1c7764 */
    . += 104;
    *(.text._ZNK9OceanRing9isInWaterERKN9JGeometry5TVec3IfEE)  /* 1c7850 */
    . += 92;
    *(.text._ZN19WaterPressureBullet17calcAndSetBaseMtxEv)  /* 1c7a04 */
    . += 12;
    *(.text._ZN5Metbo7exeWaitEv)  /* 1c7a44 */
    . += 76;
    *(.text._ZN7SeaGull17calcAndSetBaseMtxEv)  /* 1c7b64 */
    . += 48;
    *(.text._ZN12XanimePlayer17changeTrackWeightEmf)  /* 1c7c0c */
    . += 76;
    *(.text._ZN15CameraLocalUtil15getGlobalOffsetEPK6Camera)  /* 1c7c88 */
    *(.text._ZN15CameraLocalUtil7setFovyEP9CameraManf)  /* 1c7c94 */
    *(.text.LightEvent_WaitTimeout)  /* 1c7ca0 */
    . += 136;
    *(.text._ZN2MR12polarToCrossERKN9JGeometry5TVec3IfEEPS2_fff)  /* 1c7e00 */
    . = ALIGN(8192);
    *(.text._ZN6JPA3DS15setAlphaCompareE10_GXCompareh10_GXAlphaOpS0_h)  /* 1c8000 */
    . = ALIGN(8192);
    *(.text._ZN22ProjmapEffectMtxSetter6updateEv)  /* 1ca000 */
    . += 12;
    *(.text._ZNK5Mario22isUseFooSpecialGravityERKN9JGeometry5TVec3IfEEPS2_)  /* 1ca06c */
    *(.text._ZN6JPA3DS3endEv)  /* 1ca10c */
    . += 8;
    *(.text._ZN13ScenarioTitle6exeEndEv)  /* 1ca134 */
    *(.text._ZNK5Mario15isForceStopRushEv)  /* 1ca188 */
    . += 44;
    *(.text._ZN2MR17showModelIfHiddenEP9LiveActor)  /* 1ca20c */
    . += 40;
    *(.text._ZN14GCaptureTarget7controlEv)  /* 1ca2a8 */
    . += 120;
    *(.text.nw4cHostLock)  /* 1ca370 */
    . += 20;
    *(.text._ZNK15CameraShakeTask9getOffsetEPN9JGeometry5TVec2IfEE)  /* 1ca390 */
    *(.text._ZN4nw4r3lyt6Window8DrawSelfERKNS0_8DrawInfoE)  /* 1ca40c */
    . += 16;
    *(.text._ZN4nw4r3lyt6detail13EqualsResNameEPKcS3_)  /* 1ca584 */
    . += 8;
    *(.text.__libc_lock_release)  /* 1ca5a4 */
    . += 8;
    *(.text._ZNK22NrvMapPartsRailRotator12HostTypeWait7executeEP5Spine)  /* 1ca5c8 */
    . += 4;
    *(.text._ZNK10WPadButton11testButtonZEv)  /* 1ca5d0 */
    *(.text._Z21rvlVIRetraceInterruptv)  /* 1ca5e0 */
    . += 12;
    *(.text._ZNK22NrvFirePressureRadiate29FirePressureRadiateNrvRadiate7executeEP5Spine)  /* 1ca660 */
    *(.text._ZNK28NrvSubmarineVolcanoBigColumn32SubmarineVolcanoBigColumnNrvWait7executeEP5Spine)  /* 1ca668 */
    . += 20;
    *(.text._ZN2MR24isBindedGroundDamageFireEPK9LiveActor)  /* 1ca690 */
    *(.text._ZL13isOnFirstTimePK11MarioModulePKc.isra.0)  /* 1ca700 */
    . += 100;
    *(.text._ZN2MR22isBindedGroundRailMoveEPK9LiveActor)  /* 1ca804 */
    . += 24;
    *(.text._ZN14DemoTimeKeeper6updateEv)  /* 1ca88c */
    . += 20;
    *(.text._ZN16KarikariDirector8movementEv)  /* 1ca924 */
    . += 84;
    *(.text._ZNK6NrvAir10HostTypeIn7executeEP5Spine)  /* 1cab4c */
    *(.text._ZN5Koopa7controlEv)  /* 1cab54 */
    . += 40;
    *(.text._ZN7Penguin12attackSensorEP9HitSensorS1_)  /* 1caba0 */
    . += 4;
    *(.text._ZNK11MarioModule15isSlipFloorCodeEl)  /* 1cac00 */
    . += 16;
    *(.text._ZN26CollisionCategorizedKeeper8movementEv)  /* 1cac30 */
    . += 4;
    *(.text._ZN17MapPartsRailMover15tryRestartAtEndEv)  /* 1cad00 */
    . += 4;
    *(.text._ZN2MR25setTextBoxFormatRecursiveEP11LayoutActorPKcPKwz)  /* 1cada4 */
    . += 16;
    *(.text._ZN14LightPointCtrl6updateEv)  /* 1cae14 */
    . += 4;
    *(.text._ZN19StarPointerGuidance14checkRequest2PEv)  /* 1cae80 */
    . += 168;
    *(.text._ZN8Karikari17calcAndSetBaseMtxEv)  /* 1cb02c */
    . += 96;
    *(.text._ZN2MR34isPlayerPointedBy2POnTriggerButtonEv)  /* 1cb0ec */
    . += 16;
    *(.text._ZNK14NrvOceanSphere18OceanSphereNrvWait7executeEP5Spine)  /* 1cb11c */
    . += 32;
    *(.text._ZNK20NrvSnowCapsulePlanet29SnowCapsulePlanetNrvCloseWait7executeEP5Spine)  /* 1cb140 */
    *(.text._ZNK10MarioActor19isRequestSpinJump2PEv)  /* 1cb144 */
    . += 136;
    *(.text._ZN9J3DModelX11viewCalcRefEmP8J3DModel)  /* 1cb2c4 */
    . += 24;
    *(.text._ZN2MR19isExistMapCollisionERKN9JGeometry5TVec3IfEES4_)  /* 1cb358 */
    . += 8;
    *(.text._ZN10JUTTexture7captureEii9_GXTexFmtbh)  /* 1cb3a8 */
    *(.text._ZL13captureRegionP10JUTTextureffffb.part.0)  /* 1cb3ac */
    . += 416;
    *(.text.strstr)  /* 1cb7a0 */
    . += 48;
    *(.text._ZN10PlantGroup14emitHintEffectEv)  /* 1cb844 */
    . += 128;
    *(.text._ZNK8NrvKaron18HostTypeNrvFixWait7executeEP5Spine)  /* 1cb9cc */
    *(.text._ZN2MR22getRailPointArg0NoInitEPK9LiveActorlPf)  /* 1cb9d4 */
    . += 40;
    *(.text._ZN2MR29getFirstPolyNormalOnLineToMapEPN9JGeometry5TVec3IfEERKS2_S5_S3_PK9HitSensor)  /* 1cba40 */
    . += 4;
    *(.text.atan2f)  /* 1cbadc */
    *(.text.hostLog)  /* 1cbae0 */
    . += 4;
    *(.text._ZN7WarpPod8movementEv)  /* 1cbb10 */
    . += 104;
    *(.text._ZN6TDDraw22drawTextureTapsAtDepthERKN9JGeometry5TVec2IfEEP10JUTTextureS4_PA2_Kfmhf)  /* 1cbd0c */
    . = ALIGN(8192);
    *(.text._ZN19CameraHeightArrange13arrangeHeightEv)  /* 1cc000 */
    . += 20;
    *(.text._ZN2MR21checkStrikePointToMapERKN9JGeometry5TVec3IfEEP7HitInfo)  /* 1cc148 */
    *(.text._ZNK5Mario22isUseSimpleGroundCheckEv)  /* 1cc180 */
    . += 8;
    *(.text._ZN2MR11isNormalizeERKN9JGeometry5TVec3IfEEf)  /* 1cc32c */
    . += 20;
    *(.text._ZNK21NrvDinoPackunEggshell25DinoPackunEggShellNrvWait7executeEP5Spine)  /* 1cc378 */
    . += 16;
    *(.text.gxCmdQueueClear)  /* 1cc38c */
    *(.text._ZN12_GLOBAL__N_1L15decodeToScratchEPKhRmS2_mS1_mm)  /* 1cc3f4 */
    . += 28;
    *(.text._ZN22SphereSelectorFunction16isMsgSelectStartEm)  /* 1cc690 */
    . += 4;
    *(.text.hostFileOpen)  /* 1cc6a4 */
    . += 8;
    *(.text._ZN13MarioAnimator17stopWaitAnimationEv)  /* 1cc864 */
    *(.text._ZN8J3DModel13calcBBoardMtxEv)  /* 1cc8e4 */
    . += 68;
    *(.text._ZN5JAISe22JAISeCategoryMgr_calc_Ev)  /* 1cc940 */
    *(.text._ZN22CameraViewInterpolator26interpolateCameraSwitchingEPA4_fRKN9JGeometry5TVec3IfEEf)  /* 1cca10 */
    . += 40;
    *(.text.takeNativeBudget)  /* 1ccf8c */
    *(.text._ZN2MR14isAngleBetweenEfff)  /* 1cd094 */
    *(.text._ZN5Metbo17calcAndSetBaseMtxEv)  /* 1cd190 */
    *(.text._ZN2MR11isExistRailEPK9LiveActor)  /* 1cd228 */
    *(.text._ZN2MR18getNextRailPointNoEPK9LiveActor)  /* 1cd238 */
    *(.text._ZN7CocoNut7exeWaitEv)  /* 1cd240 */
    . += 184;
    *(.text._ZNK10MarioActor14drawSpinEffectEv)  /* 1cd368 */
    . += 352;
    *(.text.floorf)  /* 1cd820 */
    . += 24;
    *(.text._ZN12ModelManager8startBtpEPKc)  /* 1cd8f8 */
    . += 8;
    *(.text._ZN10JASSeqCtrl8tickProcEP8JASTrack)  /* 1cd95c */
    . += 100;
    *(.text._ZN11CameraTower21arrangeHorizontalPoseEv)  /* 1cdaa0 */
    *(.text.__wrap__ZNK15ActorAnimKeeper9isPlayingEPKc)  /* 1cddac */
    . = ALIGN(8192);
    *(.text._ZN2MR24getGameSceneLayoutHolderEv)  /* 1ce000 */
    *(.text._ZN12MultiEmitter20deleteForeverEmitterEv)  /* 1ce014 */
    . += 232;
    *(.text._ZN7Trapeze15updateHitSensorEP9HitSensor)  /* 1ce184 */
    *(.text._Z18rvlNativeLoadLightPK14ActorLightInfo)  /* 1ce2ac */
    . += 20;
    *(.text._ZN18AudRhythmSeqParser5parseEP8JASTrack)  /* 1ce2d0 */
    . += 480;
    *(.text._ZN2MR11setMtxTransEPA4_ffff)  /* 1ce5a4 */
    . += 8;
    *(.text._ZN12ModelManager15calcAnimSkippedEv)  /* 1ce5bc */
    . += 56;
    *(.text.__syscall_lock_release)  /* 1ce618 */
    *(.text.hostDebugPressedKeys)  /* 1ce61c */
    . += 64;
    *(.text._ZN11JPAResource4calcEP18JPAEmitterWorkDataP14JPABaseEmitter)  /* 1ce6c0 */
    *(.text._ZN14JPAFieldVortex4calcEP18JPAEmitterWorkDataP13JPAFieldBlockP15JPABaseParticle)  /* 1cead0 */
    *(.text._ZNK4nw4r3lyt7TextBox15GetTextDrawRectEPNS_2ut14TextWriterBaseIwEE)  /* 1cebc0 */
    . += 12;
    *(.text.__ieee754_sqrtf)  /* 1ced38 */
    *(.text._ZN13NerveExecutor8setNerveEPK5Nerve)  /* 1ced40 */
    . += 4;
    *(.text._ZN12CameraShaker8movementEv)  /* 1ced4c */
    . += 32;
    *(.text.newOp)  /* 1cedc0 */
    . += 40;
    *(.text._ZNK11MessageData13getBranchNodeEm)  /* 1ceee0 */
    . += 4;
    *(.text._ZNK2MR10FunctorV0MIP20ParticleCalcExecutorMS1_FvvEEclEv)  /* 1cef00 */
    *(.text._ZN10MarioActor19calcViewSearchLightEv)  /* 1cef20 */
    . += 96;
    *(.text._ZN12MultiEmitter20setGlobalTranslationERKN9JGeometry5TVec3IfEEl)  /* 1cf078 */
    *(.text._ZN13GameDataConst14isPowerStarRedEPKcl)  /* 1cf120 */
    *(.text._ZN2MR25diffAngleSignedHorizontalERKN9JGeometry5TVec3IfEES4_S4_)  /* 1cf12c */
    . += 16;
    *(.text._ZN5Gesso17calcAndSetBaseMtxEv)  /* 1cf200 */
    . += 12;
    *(.text.C3Di_BufInfoBind)  /* 1cf280 */
    . += 8;
    *(.text._ZN9EyeBeamer8calcAnimEv)  /* 1cf2d0 */
    . += 20;
    *(.text._ZN21LavaHomeSeesawRotator18updateRestoreForceEv)  /* 1cf374 */
    . += 8;
    *(.text._ZN9EyeBeamer21updateWaterSurfaceMtxEv)  /* 1cf460 */
    . += 188;
    *(.text._ZNK20NrvClipAreaDropLaser24ClipAreaDropLaserNrvMove7executeEP5Spine)  /* 1cf7a0 */
    . += 4;
    *(.text._ZNK14WipeHolderBase9isWipeOutEv)  /* 1cf7ac */
    . += 40;
    *(.text._ZN2MR30isStarPointerModeBlueStarReadyEv)  /* 1cf7e4 */
    . += 12;
    *(.text._ZN16MapPartsFunction8movementEv)  /* 1cf81c */
    . += 2736;
    *(.text._ZN10MarioActor18calcScreenBoxRangeEv)  /* 1d0324 */
    . += 204;
    *(.text._calloc_r)  /* 1d07e4 */
    . += 24;
    *(.text.__cxa_guard_release)  /* 1d08d4 */
    . += 768;
    *(.text._ZN10GameSystem6updateEv)  /* 1d0c60 */
    . += 24;
    *(.text._ZN15ScenarioStarter18updateBindPositionEv)  /* 1d0d98 */
    *(.text._ZN12_GLOBAL__N_1L15basePlaneTypeXZEPA4_fff)  /* 1d0e48 */
    . += 28;
    *(.text._ZN16WPadAcceleration14updateIsStableEv)  /* 1d0eb0 */
    . += 96;
    *(.text._ZN2MR10isNearZeroEff)  /* 1d0fc0 */
    . += 108;
    *(.text._ZN6TDDraw15drawTextureTapsERKN9JGeometry5TVec2IfEEP10JUTTextureS4_PA2_Kfmh)  /* 1d104c */
    . += 112;
    *(.text._ZNK21GameEventFlagAccessor17isTypeSpecialStarEv)  /* 1d1310 */
    . += 120;
    *(.text._ZN6TDDraw18endDirectPrimitiveEv)  /* 1d13a0 */
    *(.text._ZN12_GLOBAL__N_1L15billboardMatrixEP14J3DShapePacketmtPA4_f.isra.0)  /* 1d1984 */
    . += 112;
    *(.text._ZN10XanimeCore16calcBlendSpecialEv)  /* 1d1a7c */
    *(.text._ZN11CrystalCage7exeWaitEv)  /* 1d1e18 */
    *(.text._Z16JMAMTXApplyScalePA4_KfPA4_ffff)  /* 1d1f50 */
    . = ALIGN(8192);
    *(.text._ZN9MarioWait10checkStartEv.part.0)  /* 1d2000 */
    . += 160;
    *(.text._ZNK17NWC24MessengerSub12_GLOBAL__N_116SendStateNrvWait7executeEP5Spine)  /* 1d23c4 */
    *(.text._ZNK12_GLOBAL__N_126GameSequenceProgressNormal7executeEP5Spine)  /* 1d23cc */
    *(.text._ZN9AudBgmMgr32volDownStageBgmWhenSubBgmPlayingEv)  /* 1d23d4 */
    . += 20;
    *(.text._ZN14AudSoundObject16setMapCodeToPortEP14JAISoundHandle10JAISoundID)  /* 1d24a0 */
    . += 160;
    *(.text._ZN13MarioAnimator14initWalkWeightEv)  /* 1d2650 */
    . += 8;
    *(.text._ZN5Mario8stopWalkEv)  /* 1d2674 */
    . += 16;
    *(.text._ZN12ShootingStar14exePreShootingEv)  /* 1d2750 */
    *(.text._ZNK5Mario9isCeilingEv)  /* 1d2848 */
    . += 8;
    *(.text._ZN14TerritoryMover15isReachedTargetEPK9LiveActorf)  /* 1d2884 */
    *(.text._ZN12_GLOBAL__N_1L11useBentMeshER13RvlNativeDraw)  /* 1d2918 */
    . += 64;
    *(.text._ZN14CollisionParts19checkStrikeBallCoreEP7HitInfomRKN9JGeometry5TVec3IfEES6_fffPP12KC_PrismDataPfPhPK18TriangleFilterBasePS5_)  /* 1d2a04 */
    . += 16;
    *(.text._ZN14CameraManEvent4calcEv)  /* 1d2c88 */
    . += 8;
    *(.text._ZN14NameObjAdaptor8movementEv)  /* 1d2dcc */
    . += 8;
    *(.text._ZNK19InvisiblePolygonObj10getBaseMtxEv)  /* 1d2e04 */
    . += 4;
    *(.text._ZN16ShadowController16updateProjectionEv.part.0)  /* 1d2e10 */
    . += 40;
    *(.text._ZN22BegomanAttackPermitter7controlEv)  /* 1d3034 */
    *(.text._ZN2MR22testCorePadButtonMinusEl)  /* 1d3040 */
    *(.text._ZNK10MarioActor12getShadowPosEv)  /* 1d3054 */
    . += 20;
    *(.text._ZN15SuperSpinDriver17calcAndSetBaseMtxEv)  /* 1d3074 */
    . += 28;
    *(.text._ZNK12ScenarioData11getValueU32EPKclPm)  /* 1d31f0 */
    . += 72;
    *(.text._ZN9PowerStar17calcAndSetBaseMtxEv)  /* 1d32a8 */
    . += 32;
    *(.text._ZNK13PlanetGravity27calcGravityFromMassPositionEPN9JGeometry5TVec3IfEEPfRKS2_S6_)  /* 1d3480 */
    . += 384;
    *(.text._ZNK16KCollisionServer26isInsideMinMaxInLocalSpaceERKNS_3V3uE)  /* 1d36c0 */
    . += 112;
    *(.text._ZN17WaveFloatingForce6updateEv)  /* 1d3774 */
    . += 68;
    *(.text._ZNK8Triangle11isHostMovedEv)  /* 1d3820 */
    *(.text._ZNK13ClipAreaShape15drawVolumeShapeERKN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEERKNS0_5TVec3IfEE)  /* 1d3834 */
    . += 56;
    *(.text._ZN12XanimePlayer19runDefaultAnimationEv)  /* 1d3a60 */
    . += 44;
    *(.text._ZNK4nw4r2ut6detail11ResFontBase12GetCharWidthEt)  /* 1d3b00 */
    . += 72;
    *(.text._ZNK15TalkMessageInfo10isNullTalkEv)  /* 1d3c20 */
    *(.text._ZNK11WPadPointer13getHorizonVecEPN9JGeometry5TVec2IfEE)  /* 1d3c34 */
    . += 4;
    *(.text.OSGetResetButtonState)  /* 1d3c78 */
    . += 12;
    *(.text._ZN2MR18isActionContinuousEPK9LiveActor)  /* 1d3c8c */
    . += 12;
    *(.text._ZN2MR26calcMtxFromGravityAndZAxisEPN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEEPK9LiveActorRKNS0_5TVec3IfEESE_)  /* 1d3ccc */
    . += 100;
    *(.text._ZNK13PlanetGravity11calcGravityEPN9JGeometry5TVec3IfEERKS2_)  /* 1d3e70 */
    . = ALIGN(8192);
    *(.text._ZN13LayoutManager8movementEv)  /* 1d4000 */
    . += 20;
    *(.text.fflush)  /* 1d4094 */
    . += 8;
    *(.text._ZN2MR14convergeRadianEfff)  /* 1d40e0 */
    . += 4;
    *(.text._ZNK11MarioModule14getWorldPadDirEv)  /* 1d416c */
    . += 4;
    *(.text.VIFlush)  /* 1d4180 */
    *(.text._ZN15CameraLocalUtil17makeWatchPointImmEPN9JGeometry5TVec3IfEEP6CameraP15CameraTargetObj)  /* 1d419c */
    . += 4;
    *(.text._ZN18CustomTagProcessor14exeSystemGroupEPN4nw4r2ut4RectERK23MessageEditorMessageTagPNS1_12PrintContextIwEE)  /* 1d4200 */
    . += 172;
    *(.text._ZN2MR15loadLightPlayerEv)  /* 1d4344 */
    . += 12;
    *(.text._ZN5Mario10clearSlopeEv)  /* 1d4368 */
    . += 4;
    *(.text._ZN12StringSpider16reactStringForceEv)  /* 1d43e0 */
    . += 32;
    *(.text._ZN2MR14isPlayerFlyingEv)  /* 1d4540 */
    *(.text._ZNK15WPadInfoChecker10getBatteryEv)  /* 1d4544 */
    *(.text._ZN2MR16stopPlayerFpViewEv)  /* 1d454c */
    *(.text._ZN11BatteryInfo11exeNoneHideEv)  /* 1d4550 */
    . += 12;
    *(.text._ZN8JASTrack9updateSeqEbf)  /* 1d45a4 */
    . += 4;
    *(.text._ZN21JointControlDelegatorI11BegomanBabyE15calcJointMatrixEPN9JGeometry10TPosition3INS2_9TMatrix34INS2_10SMatrix34CIfEEEEEERK19JointControllerInfo)  /* 1d465c */
    . += 4;
    *(.text._ZN15CameraLocalUtil9getTargetEPK9CameraMan)  /* 1d46c0 */
    *(.text.__wrap__Z25J3DPSCalcInverseTransposePA4_fPA3_f)  /* 1d46c8 */
    *(.text._ZNK12_GLOBAL__N_113PetariNrvLurk7executeEP5Spine)  /* 1d47b4 */
    . += 60;
    *(.text._ZN5Mario15decideWalkSpeedEv)  /* 1d4868 */
    . += 24;
    *(.text._ZN2MR12zeroVelocityEP9LiveActor)  /* 1d4a64 */
    . += 8;
    *(.text._ZN16CameraFixedPoint8setParamERKN9JGeometry5TVec3IfEEm)  /* 1d4a80 */
    *(.text._ZN9StarPiece7controlEv)  /* 1d4aa0 */
    . += 12;
    *(.text.LightLock_TryLock)  /* 1d4c44 */
    . += 32;
    *(.text._ZNK14NrvRailMoveObj12HostTypeDone7executeEP5Spine)  /* 1d4ca8 */
    . += 16;
    *(.text._ZN8Tamakoro12updateMomentEv)  /* 1d4cc0 */
    *(.text._ZN19CameraHeightArrange10updateJumpEv)  /* 1d4d90 */
    *(.text._ZNK9OceanRing13calcWaterInfoERKN9JGeometry5TVec3IfEES4_P9WaterInfo)  /* 1d4e6c */
    . += 60;
    *(.text._ZN19LavaHomeVolcanoFlow7exeWaitEv)  /* 1d517c */
    *(.text._ZN14GCaptureTarget10endClippedEv)  /* 1d5208 */
    . += 280;
    *(.text._ZN2MR19isOppositeDirectionERKN9JGeometry5TVec3IfEES4_f)  /* 1d5340 */
    . += 4;
    *(.text._ZN12XanimePlayer16runNextAnimationEv.part.0)  /* 1d5380 */
    *(.text._ZNK14NrvEarthenPipe18EarthenPipeNrvWait7executeEP5Spine)  /* 1d54c0 */
    . += 68;
    *(.text.hostVoiceSubframe)  /* 1d550c */
    . += 4;
    *(.text._ZN2MR20diffRadianAroundAxisEPfRKN9JGeometry5TVec3IfEES5_S5_)  /* 1d5528 */
    *(.text._ZN12EffectSystem19createSingleEmitterEP13SingleEmitterP24MultiEmitterCallBackBaseP28MultiEmitterParticleCallBack)  /* 1d5720 */
    . += 44;
    *(.text._ZN2MR17forceDeleteEffectEP9LiveActorPKc)  /* 1d57e0 */
    *(.text._sbrk_r)  /* 1d57e8 */
    *(.text._ZNK9WPadStick9isChangedEv)  /* 1d5860 */
    . += 44;
    *(.text._ZN19StarPointerGuidance14checkRequest1PEv)  /* 1d58ac */
    . += 132;
    *(.text._ZNK11MarioModule12checkPreLvlZEv)  /* 1d5ba4 */
    *(.text._ZN5Mario14checkWallStickEv)  /* 1d5bb4 */
    . += 8;
    *(.text._ZN15MapPartsRotator14updateVelocityEv)  /* 1d5d14 */
    . += 164;
    *(.text._ZN12_GLOBAL__N_1L10loadStagesEPKhR12HostGfxState)  /* 1d5ec0 */
    . = ALIGN(8192);
    *(.text.__wrap__ZN5Mario19checkBaseTransPointEv)  /* 1d6000 */
    . += 40;
    *(.text._ZN2MR6isNameEPK7NameObjPKc)  /* 1d61a0 */
    . += 40;
    *(.text._ZN6Binder5clearEv)  /* 1d61e0 */
    *(.text._ZN2MR15isConnectedWPadEl)  /* 1d6210 */
    . += 20;
    *(.text._ZN2MR15getRandomVectorEPN9JGeometry5TVec3IfEEf)  /* 1d6234 */
    *(.text._ZNK10MarioActor10drawShadowEv)  /* 1d62e4 */
    *(.text._ZN2MR28moveCoordAndCheckPassPointNoEP9LiveActorf)  /* 1d6538 */
    *(.text._ZN13AnmPlayerBase5startEPKc)  /* 1d6590 */
    . += 12;
    *(.text._ZNK22SaveDataHandleSequence4drawEv)  /* 1d6620 */
    . += 8;
    *(.text._ZNK17StarPointerLayout14drawDecorationEv)  /* 1d6674 */
    . += 20;
    *(.text.hostLoadingOwnsTop)  /* 1d66f0 */
    . += 16;
    *(.text._ZN4nw4r3lyt7TextBox9SetStringEPKwtt)  /* 1d6710 */
    *(.text.hostGfxJobVertexEpoch)  /* 1d67b0 */
    *(.text._ZN2MR18getPictureFontNW4REv)  /* 1d67c0 */
    . += 8;
    *(.text.__wrap__ZNK18JPAResourceManager11getResourceEt)  /* 1d67e0 */
    *(.text._ZN12ModelManager8startBckEPKcS1_)  /* 1d680c */
    . += 56;
    *(.text.C3D_AlphaBlend)  /* 1d68b0 */
    . += 32;
    *(.text._ZN2MR30ProhibitSchedulerAndInterruptsC2Eb)  /* 1d6920 */
    . += 8;
    *(.text._ZN20MultiEmitterCallBack21setScaleFromHostScaleEP14JPABaseEmitterRKN9JGeometry5TVec3IfEEbb)  /* 1d6944 */
    . += 16;
    *(.text._Z16JPADrawBillboardP18JPAEmitterWorkDataP15JPABaseParticle)  /* 1d69e0 */
    . += 40;
    *(.text._ZN14ActorLightCtrl21resetCurrentLightInfoEv)  /* 1d6ac8 */
    *(.text.beginFrame.part.0)  /* 1d6b48 */
    . += 20;
    *(.text._ZN10MarioActor14updatePunchingEv)  /* 1d7184 */
    . += 12;
    *(.text._ZN5Syati13calcHeadJointEPN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEERK19JointControllerInfo)  /* 1d7320 */
    . += 28;
    *(.text.C3D_GetBufInfo)  /* 1d76a0 */
    *(.text._ZNK13SysInfoWindow4drawEv)  /* 1d76c0 */
    *(.text._ZN2MR10isBtkExistEPK9LiveActorPKc)  /* 1d7700 */
    . += 48;
    *(.text._ZN5Mario17initActiveJumpVecEv)  /* 1d7770 */
    *(.text._ZN20AstroChangeStageCube8movementEv)  /* 1d77e0 */
    . += 32;
    *(.text._ZNK19J3DAnmTextureSRTKey13calcTransformEftP17J3DTextureSRTInfo)  /* 1d79e0 */
    . += 12;
    *(.text.hostGfxSetProfile)  /* 1d7c14 */
    . += 20;
    *(.text._ZN16GameDataFunction36isOnGalaxyScenarioFlagAlreadyVisitedEPKcl)  /* 1d7c40 */
    *(.text._Z17JPASetRMtxfromMtxPA4_KfPA4_f)  /* 1d7c80 */
    *(.text._ZNK17MapPartsRailMover13calcMoveSpeedEPf)  /* 1d7c9c */
    *(.text._ZN15CameraLocalUtil15makeWatchOffsetEPN9JGeometry5TVec3IfEEP6CameraP15CameraTargetObjf)  /* 1d7d44 */
    . += 64;
    *(.text._ZN20DemoExecutorFunction19isPauseTimeKeepDemoEPK12DemoExecutor)  /* 1d7f34 */
    . = ALIGN(8192);
    *(.text._ZNK12AudSoundInfo8isUseLpfE10JAISoundID)  /* 1d8000 */
    *(.text._Z6__fabsd)  /* 1d8048 */
    *(.text._ZN7AudWrap12getSoundInfoEv)  /* 1d8050 */
    . += 8;
    *(.text.LightLock_Unlock)  /* 1d8068 */
    *(.text._ZNK30GameSystemResetAndPowerProcess8isActiveEv)  /* 1d80a8 */
    . += 60;
    *build/3ds/obj/src/Game/Camera/CameraTower.o(.text._ZN9JGeometry9TMatrix34INS_10SMatrix34CIfEEE6invertERKS3_.isra.0)  /* 1d8100 */
    . += 52;
    *(.text._ZNK2MR10FunctorV0MIPK10MarioActorMS1_KFvvEEclEv)  /* 1d8280 */
    . += 4;
    *(.text._ZN6TDDraw11setupDirectEmmh)  /* 1d82a4 */
    *(.text._ZN17WaterCameraFilter7controlEv)  /* 1d8540 */
    . += 36;
    *(.text._ZNK23MessageEditorMessageTag13getSkipLengthEv)  /* 1d8600 */
    . += 36;
    *(.text._ZNK8Triangle18calcForceMovePowerEPN9JGeometry5TVec3IfEERKS2_)  /* 1d8638 */
    . += 8;
    *(.text._ZN15BombHeiLauncher17calcAndSetBaseMtxEv)  /* 1d8648 */
    . += 24;
    *(.text._ZN12DemoFunction23getDemoPartStepFunctionEPKc)  /* 1d8684 */
    . += 4;
    *(.text._ZNK21KeyCamAnmDataAccessor8getTwistEf)  /* 1d86fc */
    . += 4;
    *(.text._ZN2MR12isBtpPlayingEPK9LiveActorPKc)  /* 1d8738 */
    *(.text._ZN2MR26calcDropShadowVectorOrZeroEPK7NameObjRKN9JGeometry5TVec3IfEEPS5_P11GravityInfom)  /* 1d8740 */
    . += 36;
    *(.text._ZN2MR18tryRumblePadMiddleEPKvl)  /* 1d87b4 */
    . += 68;
    *(.text._ZN2MR10startSoundEPK9LiveActorPKcll)  /* 1d8820 */
    . += 32;
    *(.text._ZN6TDDraw14drawKeptStripsEPKv)  /* 1d890c */
    . += 4;
    *(.text._ZN12XanimePlayer20changeTrackAnimationEhm)  /* 1d89e8 */
    *(.text._ZNK17NrvLavaProminence15HostTypeNrvWait7executeEP5Spine)  /* 1d8a48 */
    *(.text._ZN10MarioActor11updateBlinkEv)  /* 1d8a50 */
    . += 44;
    *(.text._ZN12_GLOBAL__N_1L10plainShapeEPK14J3DShapePacketRKNS_8N3DShapeEb.isra.0)  /* 1d8c6c */
    . += 68;
    *(.text._ZN21JointControlDelegatorI11BegomanBaseE25calcJointMatrixAfterChildEPN9JGeometry10TPosition3INS2_9TMatrix34INS2_10SMatrix34CIfEEEEEERK19JointControllerInfo)  /* 1d8d20 */
    *(.text._ZN13CameraManGame11setSafePoseEv)  /* 1d8d80 */
    . += 44;
    *(.text._ZN5Mario12tryForceJumpERKN9JGeometry5TVec3IfEEb)  /* 1d8f04 */
    . += 48;
    *(.text._ZNK11MarioModule15isPlayerModeBeeEv)  /* 1d90a0 */
    . += 8;
    *(.text._ZNK4nw4r2ut6detail11ResFontBase14FindGlyphIndexEPKNS0_11FontCodeMapEt)  /* 1d90c4 */
    . += 24;
    *(.text._ZN26CollisionCategorizedKeeper13getStrikeInfoEm)  /* 1d9180 */
    . += 16;
    *(.text._ZN12MultiEmitter20createForeverEmitterEv)  /* 1d91a4 */
    . += 20;
    *(.text._ZN15MarioFireDamage13decAfterTimerEv)  /* 1d9214 */
    . += 296;
    *(.text._ZN5Unizo17calcAndSetBaseMtxEv)  /* 1d9380 */
    *(.text._ZN2MR6isStepEPK9LiveActorl)  /* 1d9600 */
    *(.text._ZN2MR19makeMtxTransRotateYEPA4_fPK9LiveActor)  /* 1d9628 */
    . += 20;
    *(.text._ZN22DynamicJointCtrlKeeper6updateEv)  /* 1d9650 */
    . += 28;
    *(.text._ZNK17ClippingInfoGroup15isClippedNowAllEv)  /* 1d96a4 */
    *(.text._ZN15DrawBufferGroup8deactiveEP9LiveActorl)  /* 1d9728 */
    . += 76;
    *(.text._ZN2MR10isExistBckEPK9LiveActorPKc)  /* 1d9808 */
    . += 48;
    *(.text._ZNK28NrvGameSystemSceneController31GameSystemSceneControllerNormal7executeEP5Spine)  /* 1d98a0 */
    *(.text._ZN11WPadPointer6updateEv)  /* 1d98a4 */
    *(.text._ZN2MR9isInWaterEPK9LiveActorRKN9JGeometry5TVec3IfEE)  /* 1d9a48 */
    . += 108;
    *(.text._ZN16JAUSoundAnimator15removeAnimationEv)  /* 1d9b00 */
    *(.text._ZN2MR14isValidSwitchBEPK9LiveActor)  /* 1d9b0c */
    . += 4;
    *(.text._Z24J3DGetTranslateRotateMtxRK16J3DTransformInfoPA4_f)  /* 1d9b20 */
    . += 8;
    *(.text._ZNK8WipeFade4drawEv)  /* 1d9be8 */
    . += 16;
    *(.text._ZN2MR14isIntervalStepEPK9LiveActorl)  /* 1d9ca0 */
    *(.text._ZN9RailRider7reverseEv)  /* 1d9cc8 */
    . += 16;
    *(.text._ZN2MR10isNearZeroERKN9JGeometry5TVec2IfEEf)  /* 1d9ce8 */
    . += 52;
    *(.text._ZN2MR20getCurrentScenarioNoEv)  /* 1d9d6c */
    *(.text.hostGfxRetrace)  /* 1d9d80 */
    *(.text._ZN8BasaBasa7controlEv)  /* 1d9e20 */
    . += 4;
    *(.text.VIGetRetraceCount)  /* 1d9e80 */
    . += 8;
    *(.text._ZN19GameSystemObjHolder32captureIfAllowForScreenPreserverEv)  /* 1d9e98 */
    *(.text._Z18JPAGetXYZRotateMtxsssPA4_f)  /* 1d9ea0 */
    . = ALIGN(8192);
    *(.text._ZN11JPAResource5drawPEP18JPAEmitterWorkData)  /* 1da000 */
    . += 264;
    *(.text._ZN2MR11isUseTexMtxEP11J3DMaterialm)  /* 1da408 */
    *(.text._ZN6TDDraw20particleVertexToClipERKN9JGeometry5TVec3IfEER13HostGfxVertexm)  /* 1da564 */
    . += 8;
    *(.text._ZNK5Mario14isStatusActiveEm)  /* 1da688 */
    . += 32;
    *(.text._ZN2MR10fillScreenERK8_GXColor)  /* 1da6e0 */
    *(.text._ZNK7NrvRock13RockNrvAppear7executeEP5Spine)  /* 1da738 */
    *(.text._ZN17AudRhythmMeSystem10rhythmProcEv)  /* 1da740 */
    *(.text._ZN14CollisionParts15checkStrikeLineEP7HitInfomRKN9JGeometry5TVec3IfEES6_PK18TriangleFilterBase)  /* 1da780 */
    . += 4;
    *(.text._ZN12FlashingCtrl8movementEv)  /* 1daa40 */
    . += 8;
    *(.text._ZN2MR6Effect22getEffectAttributeNameEl)  /* 1dab20 */
    *(.text._ZN11CoinCounter7controlEv)  /* 1dab40 */
    . += 108;
    *(.text.rvlDSPWaitMixed)  /* 1dabcc */
    . += 8;
    *(.text._ZN12JASSeqParser5parseEP8JASTrack)  /* 1dac5c */
    . += 12;
    *(.text._ZN16OceanWaveFloater7controlEv)  /* 1dad08 */
    *(.text._ZN2MR13calcSpherePosEPN9JGeometry5TVec3IfEEPK7AreaObj)  /* 1dad84 */
    . += 24;
    *(.text._ZN2MR21moveCoordToNearestPosEP9LiveActorRKN9JGeometry5TVec3IfEE)  /* 1dadac */
    . += 20;
    *(.text._ZN4Rock9exeAppearEv)  /* 1dadc8 */
    . += 108;
    *(.text._ZN12_GLOBAL__N_1L11rippleCellsEPK13HostGfxVertex)  /* 1db108 */
    . += 56;
    *(.text._ZN13MarioAnimator6changeEPKc.part.0)  /* 1db244 */
    *(.text._ZN21JointControlDelegatorI8TamakoroE25calcJointMatrixAfterChildEPN9JGeometry10TPosition3INS2_9TMatrix34INS2_10SMatrix34CIfEEEEEERK19JointControllerInfo)  /* 1db33c */
    . += 12;
    *(.text._ZN13SceneFunction46executeDrawBufferListNormalOpaBeforeSilhouetteEv)  /* 1db3a8 */
    *(.text._ZN13MarioAnimator11setWalkModeEv)  /* 1db3c0 */
    . += 68;
    *(.text._ZNK7NrvFish15FishNrvApproach7executeEP5Spine)  /* 1db540 */
    *(.text._ZN16SkeletalFishBaby7controlEv)  /* 1db548 */
    . += 12;
    *(.text._Z26rvlNativeSetTexMtxOverridePA4_Kf)  /* 1db5d4 */
    *(.text._ZN12_GLOBAL__N_1L11channelWordEbmmmmm)  /* 1db5e4 */
    . += 20;
    *(.text._ZN17MapPartsRailMover12restartAtEndEv)  /* 1db670 */
    . += 4;
    *(.text._ZN16DynamicJointCtrl6updateEv)  /* 1db74c */
    . += 12;
    *(.text._ZN9AudSystem13switchToLuigiE10JAISoundIDP14JAISoundHandle)  /* 1db7e0 */
    . += 32;
    *(.text._ZN13MarioAnimator9setHomingEv)  /* 1db884 */
    . += 96;
    *(.text._ZN12EffectKeeper21playEmitterOffClippedEv)  /* 1dbcec */
    . += 28;
    *(.text._ZN2MR18isStarPointerValidEl)  /* 1dbd34 */
    *(.text._ZN2MR10isCodeSandEPK8Triangle)  /* 1dbd60 */
    . += 16;
    *(.text.rvlInterruptLevel)  /* 1dbe50 */
    *(.text.OSSendMessage)  /* 1dbe60 */
    *(.text.hostInterruptRaise)  /* 1dbf08 */
    . = ALIGN(8192);
    *(.text._ZNK4nw4r2ut6detail11ResFontBase9GetHeightEv)  /* 1dc000 */
    . += 8;
    *(.text._ZNK4nw4r2ut6detail11ResFontBase8GetWidthEv)  /* 1dc014 */
    . += 12;
    *(.text._ZN16GameDataFunction17isOnGameEventFlagEPKc)  /* 1dc02c */
    *(.text._ZN13LightFunction18loadActorLightInfoEPK14ActorLightInfo)  /* 1dc064 */
    . += 4;
    *(.text._Z20rvlNativeBatchPacketP14J3DShapePacketPK14ActorLightInfob)  /* 1dc06c */
    . += 4;
    *(.text._ZNK23CamTranslatorFixedPoint9getCameraEv)  /* 1dcabc */
    . += 12;
    *(.text._ZN12_GLOBAL__N_1L14getTextBoxPaneEP11LayoutActorPKc)  /* 1dcad0 */
    . += 28;
    *(.text._ZN2MR19setAnimFrameAndStopEP11LayoutActorfm)  /* 1dcb84 */
    . += 72;
    *(.text._ZN2MR17isBindedWallOfMapEPK9LiveActor)  /* 1dcc08 */
    *(.text._ZN16AudSeStrategyMgr11newStrategyE10JAISoundID)  /* 1dcc40 */
    . += 28;
    *(.text._ZNK7WarpPod12drawCylinderEm)  /* 1dcc84 */
    *(.text.LightSemaphore_Release)  /* 1dd440 */
    *(.text.hostGfxFrameDropped)  /* 1dd4a4 */
    . += 32;
    *(.text._ZN17MechanicKoopaMini7controlEv)  /* 1dd4fc */
    . += 8;
    *(.text._ZN12ModelManager15findMovingFlagsEv)  /* 1dd5ec */
    . += 72;
    *(.text._ZN6JPA3DS15logFlushReasonsEv)  /* 1dd738 */
    . += 84;
    *(.text._ZNK14ClipAreaHolder8isInAreaERKN9JGeometry5TVec3IfEEf.part.0)  /* 1dd9e8 */
    *(.text._ZN15ActiveActorList15removeDeadActorEv)  /* 1dda6c */
    . += 8;
    *(.text._ZN2MR12isNoCalcAnimEPK9LiveActor)  /* 1ddae0 */
    *(.text._ZN9LiveActor10calcAnmMtxEv.part.0)  /* 1ddae8 */
    . += 8;
    *(.text._ZNK17GameEventFlagIter5isEndEv)  /* 1ddc30 */
    . += 28;
    *(.text._ZN2MR31getDeclareRemnantStarPieceCountEPK7NameObj)  /* 1ddc60 */
    . += 32;
    *(.text._ZNK15TalkMessageInfo11isEventTalkEv)  /* 1ddca0 */
    *(.text._ZN2MR12isBindedRoofEPK9LiveActor)  /* 1ddcb4 */
    . += 8;
    *(.text._ZN11JPAKeyBlock4calcEf)  /* 1ddce0 */
    *(.text._ZN15ClipAreaMovable12updateMatrixEv)  /* 1ddd64 */
    . = ALIGN(8192);
    *(.text._ZN2MR18validateHitSensorsEP9LiveActor)  /* 1de000 */
    . += 4;
    *(.text._ZNK12XanimePlayer23getDefaultAnimationNameEv)  /* 1de014 */
    *(.text._ZN16ShadowController13setDropDirFixERKN9JGeometry5TVec3IfEE)  /* 1de02c */
    . += 8;
    *(.text._ZN5Mario13decideInertiaEf)  /* 1de05c */
    . += 20;
    *(.text.hostGfxSetStencilAmbient)  /* 1de2c0 */
    . += 40;
    *(.text._ZN6TDDraw20setupDirectImmediateEP10JUTTexturemmmmmmhbmbm)  /* 1de344 */
    . += 80;
    *(.text._ZN16AstroOverlookObj7controlEv)  /* 1de524 */
    . += 24;
    *(.text._ZN11PackunPetit12exeNonActiveEv)  /* 1de588 */
    . += 20;
    *(.text.C3D_GetTexEnv)  /* 1de600 */
    *(.text._ZN18ElectricRailMoving22updatePointPosAndModelEv)  /* 1de634 */
    . += 56;
    *(.text._ZN21LavaHomeSeesawRotator7tryStayEv)  /* 1de70c */
    . += 96;
    *(.text._ZNK10MarioActor14drawSphereMaskEv)  /* 1de8a0 */
    . += 96;
    *(.text._Z12JPARegistEnvP18JPAEmitterWorkData)  /* 1de9a4 */
    . += 180;
    *(.text._ZN2MR26calcSensorHorizonNormalizeEPN9JGeometry5TVec3IfEERKS2_PK9HitSensorS8_)  /* 1deac4 */
    *(.text._ZN16GameDataFunction12hasPowerStarEPKcl)  /* 1deb40 */
    *(.text._Z14DSP_CreateMap2m)  /* 1deb80 */
    . += 68;
    *(.text._ZN26MessageTagSkipTagProcessor7ProcessEtPN4nw4r2ut12PrintContextIwEE)  /* 1dec08 */
    . += 36;
    *(.text._ZNK19ClipAreaShapeSphere8isInAreaERKN9JGeometry5TVec3IfEE)  /* 1dec58 */
    *(.text._ZN8Meramera7tryWalkEv)  /* 1dec8c */
    . += 64;
    *(.text._ZN11MarioAccess11getJointMtxEPKc)  /* 1dedac */
    . += 4;
    *(.text._ZN10PartsModel17calcAndSetBaseMtxEv)  /* 1dedd4 */
    . += 4;
    *(.text._ZN2MR28isStarPointerModeErrorWindowEv)  /* 1dee20 */
    *(.text._ZNK12NrvButterfly12HostTypeWait7executeEP5Spine)  /* 1dee4c */
    *(.text._ZN14CameraDirector21checkEndOfEventCameraEv)  /* 1dee54 */
    . += 32;
    *(.text._ZN6TDDraw17drawTextureStagesERKN9JGeometry5TVec2IfEEP10JUTTextureS4_PK12HostGfxStagemb)  /* 1deef8 */
    . += 108;
    *(.text._ZNK19StarPointerDirector24getStarPointerControllerEl)  /* 1df0e4 */
    *(.text._ZNK19NrvHomeButtonLayout24HomeButtonLayoutDeactive7executeEP5Spine)  /* 1df0f8 */
    *(.text._ZNK12JPAFieldBase14calcFadeAffectEP13JPAFieldBlockf)  /* 1df100 */
    . += 4;
    *(.text._ZN2MR16clearAlphaBufferEh)  /* 1df1ac */
    *(.text._ZN20GameSequenceFunction19isReadyToStartSceneEv)  /* 1df204 */
    *(.text._ZN2MR23isExecuteCalcAnimLayoutEPK11LayoutActor)  /* 1df218 */
    . += 72;
    *(.text._ZN12JPAFieldSpin7prepareEP18JPAEmitterWorkDataP13JPAFieldBlock)  /* 1df288 */
    . += 68;
    *(.text._ZN8JAISound12attachHandleEP14JAISoundHandle)  /* 1df354 */
    *(.text._ZN11MarioModule10stopEffectEPKc)  /* 1df3a0 */
    *(.text._ZN6TDDraw11closeDirectEv)  /* 1df3a8 */
    . += 120;
    *(.text._ZN2MR29getCurrentRailPointArg1NoInitEPK9LiveActorPf)  /* 1df524 */
    . += 32;
    *(.text._ZN5Mario9checkBumpEv)  /* 1df584 */
    . += 36;
    *(.text._ZN2MR13resetPositionEP9LiveActorRKN9JGeometry5TVec3IfEE)  /* 1df6e0 */
    . += 8;
    *(.text._ZNK10NrvFireBar14FireBarNrvWait7executeEP5Spine)  /* 1df704 */
    . += 4;
    *(.text._ZN11MarioAccess7isSquatEv)  /* 1df75c */
    *(.text._ZN4nw4r3lyt4Pane16AddAnimationLinkEPNS0_13AnimationLinkE)  /* 1df794 */
    . += 56;
    *(.text._ZN21MirrorReflectionModel8calcAnimEv)  /* 1df7e0 */
    *(.text._ZN2MR15setSensorOffsetEP9LiveActorPKcRKN9JGeometry5TVec3IfEE)  /* 1df82c */
    . += 52;
    *(.text._ZN2MR17calcPointRadius2DERKN9JGeometry5TVec3IfEEf)  /* 1df898 */
    *(.text._ZN2MR22getGameSystemObjHolderEv)  /* 1df9a8 */
    . += 68;
    *(.text._ZNK5Mario11getWallNormEv)  /* 1dfa00 */
    . += 4;
    *(.text._ZN2MR29getCurrentRailPointArg5NoInitEPK9LiveActorPl)  /* 1dfa8c */
    *(.text._ZN5Mario12createMtxDirEPA4_fRKN9JGeometry5TVec3IfEES6_S6_)  /* 1dfaa0 */
    . = ALIGN(8192);
    *(.text._ZN2MR25makeAxisAndCosignVecToVecEPN9JGeometry5TVec3IfEEPfRKS2_S6_)  /* 1e0000 */
    . += 104;
    *(.text._ZN2MR9isTalkEndEPK15TalkMessageCtrl)  /* 1e0224 */
    *(.text.__syscall_lock_release_recursive)  /* 1e0228 */
    *(.text._malloc_r)  /* 1e022c */
    . += 104;
    *(.text.sinf)  /* 1e0ac0 */
    . += 148;
    *(.text._ZN21JointControlDelegatorI8NPCActorE25calcJointMatrixAfterChildEPN9JGeometry10TPosition3INS2_9TMatrix34INS2_10SMatrix34CIfEEEEEERK19JointControllerInfo)  /* 1e0db8 */
    . += 56;
    *(.text._ZN12CameraFollow20checkValidityOfRoundERKN9JGeometry5TVec3IfEES4_)  /* 1e0e50 */
    . += 32;
    *(.text.DSPSendMailToDSP)  /* 1e11a4 */
    . += 144;
    *(.text._ZN16MapPartsFunction13sendMsgToHostEm)  /* 1e14e4 */
    . += 4;
    *(.text.nw4cHostUnlock)  /* 1e1540 */
    . += 48;
    *(.text._ZN6TDDraw14directPositionEfff)  /* 1e157c */
    . += 12;
    *(.text._ZNK20ParticleDrawExecutor6draw2DEv)  /* 1e168c */
    . += 208;
    *(.text.hostGfxArenaEpochOf)  /* 1e18c4 */
    . += 8;
    *(.text._ZN17MapPartsRailMover7exeMoveEv)  /* 1e18e8 */
    . += 4;
    *(.text._ZNK5Mario27isVisibleRecoveryWarpBubbleEv)  /* 1e1990 */
    *(.text._ZN16OceanHomeMapCtrl8movementEv)  /* 1e19bc */
    *(.text._ZNK10MarioActor15isCameraStateOnE25SPECIAL_STATUS_FOR_CAMERA)  /* 1e1a90 */
    . += 8;
    *(.text._ZNK15ParallelGravity12isInBoxRangeERKN9JGeometry5TVec3IfEEPf)  /* 1e1ae8 */
    *(.text._ZN2MR18isMsgUpdateBaseMtxEm)  /* 1e1c70 */
    *(.text._ZN2MR17calcGravityOrZeroEP9LiveActorRKN9JGeometry5TVec3IfEE)  /* 1e1c80 */
    . += 20;
    *(.text._ZN5Syati14exeHideOnShoreEv)  /* 1e1d44 */
    . += 8;
    *(.text._ZN21GameEventFlagAccessorC2EPK13GameEventFlag)  /* 1e1e28 */
    . += 4;
    *(.text._ZN9PlanetMap7controlEv)  /* 1e1e34 */
    *(.text._ZN2MR16isValidHitSensorEP9LiveActorPKc)  /* 1e1e3c */
    *(.text._ZNK9RailRider20calcDirectionAtCoordEPN9JGeometry5TVec3IfEEf)  /* 1e1e50 */
    . += 24;
    *(.text.__wrap__ZN12ModelManager8calcAnimEv)  /* 1e1e70 */
    . += 12;
    *(.text._ZNK16NrvHipDropSwitch19HipDropSwitchNrvOff7executeEP5Spine)  /* 1e1ef0 */
    . = ALIGN(8192);
    *(.text._ZN2MR22testFpViewStartTriggerEv)  /* 1e2000 */
    . += 60;
    *(.text._ZN2MR40isPowerStarRedInCurrentStageWithDeclarerEPKcl)  /* 1e2054 */
    *(.text._ZN5Mario13setGroundNormERKN9JGeometry5TVec3IfEE)  /* 1e2058 */
    . += 8;
    *(.text._ZN11ScrewSwitch7controlEv)  /* 1e210c */
    *(.text._ZN11MarioModule11startCamVibEm)  /* 1e2114 */
    *(.text._ZN4nw4r3lyt8Material7SetupGXEbh)  /* 1e2144 */
    . += 36;
    *(.text._ZN2MR25setLensFlareDrawSyncTokenEv)  /* 1e2300 */
    *(.text._ZN13J3DMtxBuffer212calcDrawMtx2EmRK3VecRA3_A4_KfP12J3DMtxBuffer)  /* 1e2328 */
    . += 8;
    *(.text._ZN14CameraDirector3popEv)  /* 1e23f4 */
    . += 16;
    *(.text._ZN9OceanRing8movementEv)  /* 1e2470 */
    *(.text._ZN26ViewProjmapEffectMtxSetter6updateEv)  /* 1e2544 */
    . += 16;
    *(.text._ZN15WPadInfoChecker6updateEv)  /* 1e25f8 */
    . += 32;
    *(.text._ZN4nw4r3lyt4Pane15UnbindAnimationEPNS0_13AnimTransformEb)  /* 1e268c */
    . += 44;
    *(.text._ZNK26CollisionPartsFilterSensor14isInvalidPartsEPK14CollisionParts)  /* 1e2768 */
    . += 8;
    *(.text.PSMTXMultVecArraySR)  /* 1e2788 */
    *(.text._ZN8AudFader6updateEv)  /* 1e280c */
    . += 8;
    *(.text.hostSemaphoreSignal)  /* 1e2868 */
    *(.text.hostDebugTurbo)  /* 1e2870 */
    . += 28;
    *(.text._ZNK10MarioActor14drawMarioModelEv)  /* 1e28c4 */
    . += 36;
    *(.text._ZNK7NrvRock11RockNrvMove7executeEP5Spine)  /* 1e2b54 */
    . += 36;
    *(.text._ZN2MR10makeMtxTRSEPA4_fRKN9JGeometry5TVec3IfEES6_S6_)  /* 1e2b80 */
    *(.text._ZNK6Teresa18canSearchLightDeadEv)  /* 1e2ba8 */
    . += 12;
    *(.text._ZN12CameraFollow15arrangeLookDownEv)  /* 1e2c6c */
    *(.text._ZN2MR18scaleMtxToLocalMtxEPA4_fS1_RKN9JGeometry5TVec3IfEE)  /* 1e2d28 */
    *(.text._Z10JPACalcPrmP18JPAEmitterWorkData)  /* 1e2d38 */
    . += 16;
    *(.text._ZNK14GameDataHolder13getPlayerLeftEv)  /* 1e2d6c */
    . += 20;
    *(.text._ZN15SleepController6updateEv)  /* 1e2d88 */
    . += 28;
    *(.text._ZN20ShadowControllerList11requestCalcEv)  /* 1e2e20 */
    *(.text._ZN15TalkMessageCtrl11requestTalkEv)  /* 1e2e8c */
    *(.text._ZNK12XanimePlayer17getCurrentBckNameEv)  /* 1e2e94 */
    . += 112;
    *(.text._ZN2MR20invalidateHitSensorsEP9LiveActor)  /* 1e2f0c */
    . += 8;
    *(.text._ZN14PunchingKinoko17calcAndSetBaseMtxEv)  /* 1e2f24 */
    *(.text._ZN12TornadoMario8calcAnimEv)  /* 1e2f80 */
    *(.text._ZN11J3DMaterial4calcEPA4_Kf)  /* 1e2f84 */
    *(.text._ZN8NPCActor17calcAndSetBaseMtxEv)  /* 1e2ff0 */
    . += 428;
    *(.text._ZNK15CollisionShadow13drawVolumeBoxERKN9JGeometry5TVec3IfEES4_)  /* 1e3300 */
    . += 20;
    *(.text._ZN2MR24makeGalaxyStatusAccessorEPKc)  /* 1e3540 */
    *(.text._ZN20GameSequenceProgress6updateEv)  /* 1e3560 */
    . += 32;
    *(.text._ZN2MR17getCameraWatchPosEv)  /* 1e360c */
    *(.text._ZNK18NrvSimpleEffectObj12HostTypeMove7executeEP5Spine)  /* 1e3620 */
    *(.text._ZN13AnmPlayerBase6updateEv)  /* 1e3628 */
    . += 8;
    *(.text._ZN2MR20isStartAnimCameraEndEv)  /* 1e3644 */
    *(.text._ZN13HashSortTable6searchEPKcS1_Pm)  /* 1e3654 */
    . += 8;
    *(.text._ZN11JPAResource4drawEP18JPAEmitterWorkDataP14JPABaseEmitter)  /* 1e36c4 */
    . += 120;
    *(.text._ZN12_GLOBAL__N_1L10calcRotateEP9LiveActorRKN9JGeometry5TVec3IfEEf)  /* 1e3800 */
    . += 28;
    *(.text._ZN13CollisionCode17getWallCodeStringERK8Triangle)  /* 1e3ae4 */
    *(.text._ZN9BrightSun15controlSunModelEv)  /* 1e3b68 */
    . += 88;
    *(.text._ZNK14CameraManEvent14isCollisionOffEv)  /* 1e3ee0 */
    . = ALIGN(8192);
    *(.text._ZN15TalkMessageInfoC2Ev)  /* 1e4000 */
    *(.text._ZN5Mario13calcShadowDirERKN9JGeometry5TVec3IfEEPS2_)  /* 1e4020 */
    . += 20;
    *(.text._ZNK16DepthOfFieldBlur4drawEv)  /* 1e417c */
    . += 36;
    *(.text._ZN13CollisionCode7getCodeERK12JMapInfoIterP9CodeTablePKc)  /* 1e43e4 */
    *(.text._ZNK20NrvMapPartsRailMover12HostTypeWait7executeEP5Spine)  /* 1e450c */
    *(.text._ZN30FloaterFloatingForceTypeNormal7exeMoveEv)  /* 1e4510 */
    *(.text._ZN20ParticleCalcExecutor21movementIgnorePause3DEv)  /* 1e4600 */
    . += 44;
    *(.text._ZNK20ParticleDrawExecutor14drawFor2DModelEv)  /* 1e468c */
    . += 40;
    *(.text._ZN4nw4r3lyt6detail19UnbindAnimationLinkEPNS_2ut8LinkListINS0_13AnimationLinkELl0EEEPNS0_13AnimTransformE)  /* 1e4704 */
    *(.text._ZN18AudTamakoroBgmCtrl7controlEfbl)  /* 1e47b0 */
    . += 1664;
    *(.text._ZN16GameDataFunction12hasGrandStarEi)  /* 1e4fc0 */
    . += 16;
    *(.text._ZN8JASTrack11updateTrackEf)  /* 1e5008 */
    . += 24;
    *(.text._ZN20KoopaBattleMapPlanet7controlEv)  /* 1e51f4 */
    . += 4;
    *(.text._ZN16CameraFixedThere5resetEv)  /* 1e523c */
    *(.text._ZN16KCollisionServer3V3u12setUsingCastERKN9JGeometry5TVec3IfEE)  /* 1e5280 */
    . += 4;
    *(.text._ZN12StringSpider7exeWaitEv)  /* 1e52ac */
    . += 48;
    *(.text.C3D_FrameBufTransfer)  /* 1e5388 */
    . += 24;
    *(.text.GPUCMD_Add)  /* 1e53e4 */
    . += 20;
    *(.text._ZN9FishGroup7controlEv)  /* 1e5534 */
    . += 32;
    *(.text._ZN2MR18makeAxisVerticalZXEPN9JGeometry5TVec3IfEERKS2_)  /* 1e5580 */
    . += 36;
    *(.text._ZN33FunctionAsyncExecutorOnMainThread6updateEv)  /* 1e56ac */
    . += 40;
    *(.text._ZN11CubeGravity9updateMtxERKN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEE)  /* 1e5750 */
    *(.text._ZNK14CameraManEvent9findChunkElPKc)  /* 1e58f8 */
    . += 20;
    *(.text._ZN14LightPointCtrl14loadPointLightEv)  /* 1e5958 */
    . += 184;
    *(.text.logFlushThread)  /* 1e5a18 */
    *(.text._ZL9mixWorkerPv)  /* 1e5a5c */
    . += 20;
    *(.text._ZN15CollisionShadow7setModeEm)  /* 1e5b28 */
    . += 56;
    *(.text._ZNK20NrvMapPartsRailMover31HostTypeStopAtPointBeforeRotate7executeEP5Spine)  /* 1e5be8 */
    . += 16;
    *(.text._ZN8NPCActor12turnToPlayerEf)  /* 1e5c00 */
    . += 32;
    *(.text._ZN17SideSpikeMoveStep7exeWaitEv)  /* 1e5d00 */
    *(.text._ZN14EventSequencer8movementEv)  /* 1e5de8 */
    . += 20;
    *(.text._ZNK17NrvLavaProminence15HostTypeNrvSign7executeEP5Spine)  /* 1e5e48 */
    *(.text._ZN9SnowFloor13createTextureEv)  /* 1e5e50 */
    . += 76;
    *(.text.rvlSetInterruptLevel)  /* 1e5f50 */
    . = ALIGN(8192);
    *(.text._ZNK10BezierRail7calcPosEPN9JGeometry5TVec3IfEEf)  /* 1e6000 */
    . += 108;
    *(.text._ZN10OnlyCamera8calcPoseEP9CameraMan)  /* 1e60ac */
    *(.text._ZN15CameraLocalUtil8getUpVecEPK9CameraMan)  /* 1e6110 */
    . += 4;
    *(.text._ZN19NameObjListExecutor17entryDrawBuffer3DEv)  /* 1e6120 */
    . += 8;
    *(.text._ZN5Mario14moveSlopeSlideEv)  /* 1e6134 */
    . += 52;
    *(.text.pthread_once)  /* 1e6494 */
    . += 64;
    *(.text._ZN17CollisionDirector8movementEv)  /* 1e6570 */
    *(.text.runNextOp)  /* 1e65a0 */
    . += 44;
    *(.text._ZN9AudBgmMgr24startNextBgmWhenStoppingEl)  /* 1e7e04 */
    . += 8;
    *(.text._ZN2MR18testSubPadTriggerCEl)  /* 1e7ec4 */
    *(.text._ZNK17CameraTargetActor10getSideVecEv)  /* 1e7ed8 */
    . += 20;
    *(.text._ZN2MR8startBrkEPK9LiveActorPKc)  /* 1e7ef4 */
    *(.text._ZN2MR11setBrkFrameEPK9LiveActorf)  /* 1e7efc */
    . += 8;
    *(.text._ZN11MapObjActor12startClippedEv)  /* 1e7f28 */
    . = ALIGN(8192);
    *(.text.__wrap__ZN5Mario14calcDistToCeilEb)  /* 1e8000 */
    . += 108;
    *(.text._ZNK20NrvStarPointerLayout21HostTypeNrvInvalidate7executeEP5Spine)  /* 1e80d4 */
    . += 4;
    *(.text._ZN2MR15getPlayerLevelZEv)  /* 1e80e0 */
    . += 20;
    *(.text._ZN19NameObjListExecutor16removeToCalcAnimEP7NameObji)  /* 1e810c */
    *(.text._ZNK14NrvRailMoveObj12HostTypeMove7executeEP5Spine)  /* 1e8114 */
    . += 4;
    *(.text._ZNK9LiveActor12getNerveStepEv)  /* 1e8120 */
    *(.text._ZN15ActorAnimKeeper6updateEv)  /* 1e812c */
    *(.text.__wrap__ZN9LiveActor8movementEv)  /* 1e8130 */
    . += 124;
    *(.text._ZN9Sandstorm15updateHitSensorEP9HitSensor)  /* 1e8404 */
    . += 84;
    *(.text.__ieee754_fmodf)  /* 1e84cc */
    *(.text._ZN6JASDsp9syncFrameEmmm)  /* 1e86e0 */
    . += 28;
    *(.text.OSWakeupThread)  /* 1e8700 */
    *(.text._ZN2MR22validateCollisionPartsEP9LiveActor)  /* 1e8808 */
    . += 16;
    *(.text._ZN12_GLOBAL__N_1L9groupViewERKNS_11NativeModelEmmPA3_A4_Kf)  /* 1e88a0 */
    . += 4;
    *(.text._ZN8BasaBasa10tuneHeightEv)  /* 1e8a24 */
    . += 36;
    *(.text._ZNK29EffectObj10x10x10SyncClipping14isSyncClippingEv)  /* 1e8ba4 */
    *(.text._ZN2MR23testCorePadTriggerRightEl)  /* 1e8bac */
    . += 16;
    *(.text.__swrite)  /* 1e8bd0 */
    *(.text._ZN13LayoutManager29calcAnimWithoutLocationAdjustERKN4nw4r3lyt8DrawInfoE)  /* 1e8c38 */
    . += 64;
    *(.text._ZN14CameraManEvent13setExtraParamEv)  /* 1e8de8 */
    . += 304;
    *(.text._ZNK14NrvCandlestand12HostTypeBurn7executeEP5Spine)  /* 1e8fe4 */
    *(.text._ZN15CameraTargetMtx18invalidateLastMoveEv)  /* 1e9014 */
    . += 4;
    *(.text._ZN10MarioActor10stopEffectEPKc)  /* 1e9024 */
    . += 772;
    *(.text._ZN19WaterPressureBullet6exeFlyEv)  /* 1e93b8 */
    *(.text._ZN5Karon17calcAndSetBaseMtxEv)  /* 1e960c */
    . += 36;
    *(.text._ZN2MR17enableGroupAttackEP9LiveActorff)  /* 1e9688 */
    . += 108;
    *(.text._ZN12MirrorCamera8movementEv)  /* 1e97c8 */
    . += 24;
    *(.text.hostDebugShotFrameDue)  /* 1e9810 */
    . += 8;
    *(.text._ZN12_GLOBAL__N_1L25isStarPointerPointingCoreEPNS_21StarPointerTargetInfoEPK9LiveActorlPFbS1_RKN9JGeometry5TVec3IfEERKNS5_5TVec2IfEEffEPFblEbbb.constprop.0)  /* 1e984c */
    . += 28;
    *(.text._ZNK17AstroDomeBlueStar4drawEv)  /* 1e99c4 */
    *(.text._ZN22GameSystemErrorWatcher8movementEv)  /* 1e99d4 */
    . += 32;
    *(.text._ZN2MR20isTimeKeepDemoActiveEv)  /* 1e9a80 */
    . += 16;
    *(.text._ZN2MR20resetAllCollisionMtxEP9LiveActor)  /* 1e9ab8 */
    . += 40;
    *(.text._ZN2MR16isPlayerSleepingEv)  /* 1e9bd0 */
    . += 8;
    *(.text._ZN2MR25calcPlayerFaceStareVectorEPN9JGeometry5TVec3IfEEPA4_fS5_)  /* 1e9be8 */
    . += 16;
    *(.text._ZN12CategoryList7drawOpaEN2MR14DrawBufferTypeE)  /* 1e9d44 */
    . += 20;
    *(.text._ZNK12ScenarioData12getValueBoolEPKclPb)  /* 1e9db0 */
    . += 12;
    *(.text._ZN12JPAFieldBase10calcAffectEP13JPAFieldBlockP15JPABaseParticle)  /* 1e9e50 */
    . = ALIGN(8192);
    *(.text._ZN15CameraLocalUtil29testCameraPadTriggerRoundLeftEv)  /* 1ea000 */
    *(.text._ZNK10WPadButton12testTriggerCEv)  /* 1ea02c */
    . += 4;
    *(.text._ZN2MR28moveTransToOtherActorRailPosEP9LiveActorPKS0_)  /* 1ea040 */
    . += 28;
    *(.text._ZN20ImageEffectStateImpl16StateBloomSimple12setThresholdEh)  /* 1ea07c */
    . += 36;
    *(.text._ZN10MarioActor6doRushEv.part.0)  /* 1ea0bc */
    . += 40;
    *(.text._ZNK9OceanRing20calcCurrentWidthRateEf)  /* 1ea3d4 */
    . += 32;
    *(.text._ZN12_GLOBAL__N_1L8rotTypeYEffRA3_A4_f)  /* 1ea4a0 */
    . += 96;
    *(.text._ZN19NameObjListExecutor11executeDrawEi)  /* 1ea540 */
    *(.text._ZNK11DrawAdaptor4drawEv)  /* 1ea548 */
    . += 20;
    *(.text._ZN2MR19isExistEffectKeeperEPK9LiveActor)  /* 1ea584 */
    *(.text._ZNK12AudSoundInfo19isLimitCountPlayingE10JAISoundID)  /* 1ea594 */
    . += 28;
    *(.text.hostGfxTextureCreateNative)  /* 1ea638 */
    *(.text._ZN11LayoutActor6appearEv)  /* 1ea7fc */
    . += 160;
    *(.text._ZN21FunctionAsyncExecutor6updateEv)  /* 1ea8e0 */
    *(.text._ZNK16WPadAcceleration12isStationaryEv)  /* 1ea8e8 */
    *(.text._ZN10WPadRumble6updateEv)  /* 1ea8f0 */
    . += 20;
    *(.text._ZNK4Rock17isInClippingRangeEv)  /* 1ea940 */
    . += 20;
    *(.text._ZN12PenguinCoach7controlEv)  /* 1ea9c0 */
    . += 8;
    *(.text._ZN13AudSeStrategy3mixEP5JAISeP14JASSoundParams)  /* 1eaa28 */
    *(.text._ZN5Mario13updateLookOfsEv)  /* 1eaa2c */
    . += 40;
    *(.text._ZN2MR9calcUpVecEPN9JGeometry5TVec3IfEEPK9LiveActor)  /* 1eb044 */
    . += 24;
    *(.text._ZNK20ParticleDrawExecutor17drawAfterIndirectEv)  /* 1eb090 */
    *(.text._ZN2MR8startBtpEPK9LiveActorPKc)  /* 1eb0e0 */
    *(.text._ZL15JPAVolumeSphereP18JPAEmitterWorkData)  /* 1eb0e8 */
    . += 60;
    *(.text.C3D_CalcDepthBufSize)  /* 1eb344 */
    *(.text._ZN2MR19makeMtxFrontSidePosEPN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEERKNS0_5TVec3IfEESB_SB_)  /* 1eb360 */
    . += 12;
    *(.text._ZN2MR6isDeadEPK11LayoutActor)  /* 1eb420 */
    *(.text.OSDisableInterrupts)  /* 1eb428 */
    *(.text.hostVoiceFrame)  /* 1eb440 */
    . += 32;
    *(.text._fread_r)  /* 1eba28 */
    . += 68;
    *(.text._ZN14AudSoundObject22convertNameToLevelSEIDEPKc)  /* 1ebda0 */
    . += 24;
    *(.text._ZN2MR20copyTransRotateScaleEPK9LiveActorPS0_)  /* 1ebf20 */
    . = ALIGN(8192);
    *(.text._ZN2MR27disconnectToDrawTemporarilyEP7NameObj)  /* 1ec000 */
    . += 20;
    *(.text._ZN15CameraLocalUtil7getFovyEPK9CameraMan)  /* 1ec088 */
    *(.text._ZN15CameraLocalUtil7getRollEPK6Camera)  /* 1ec094 */
    *(.text._ZNK12_GLOBAL__N_118BatteryInfoEnought7executeEP5Spine)  /* 1ec0a0 */
    *(.text._ZN4nw4r3lyt8Material7AnimateEv)  /* 1ec0a8 */
    *(.text._ZN22ShadowControllerHolder16updateControllerEv)  /* 1ec0f4 */
    . += 544;
    *(.text._ZN9JetTurtle7exeWaitEv)  /* 1ec488 */
    *(.text._ZN16TalkBalloonShort13updateBalloonEv)  /* 1ec764 */
    . += 24;
    *(.text._ZN7CocoNut17calcAndSetBaseMtxEv)  /* 1ec7f4 */
    *(.text._ZNK19NrvStarPieceShooter15HostTypeNrvWait7executeEP5Spine)  /* 1ec948 */
    . += 136;
    *(.text._ZN14CollisionParts26createAreaPolygonListArrayEP8TrianglemPN9JGeometry5TVec3IfEEm)  /* 1ec9f8 */
    . += 4;
    *(.text._ZN2MR18tryStartTalkActionEP8NPCActor)  /* 1ecb64 */
    . += 4;
    *(.text._ZN12TalkNodeCtrl13updateMessageEv)  /* 1ecbfc */
    . += 28;
    *(.text._ZNK15MapPartsRotator8isMovingEv)  /* 1ecd20 */
    . += 56;
    *(.text._ZNK9RailRider14calcNearestPosERKN9JGeometry5TVec3IfEE)  /* 1ecd64 */
    *(.text._ZN12_GLOBAL__N_1L18updateMovingPointsEP18ElectricRailMoving)  /* 1ecd6c */
    . += 308;
    *(.text._ZN2MR23isStarPointerPointing2PEPK9LiveActorPKcbb)  /* 1ed160 */
    *(.text._Z29rvlNativeDrawSimpleModelSlotsP12J3DModelDataPA4_KfPKS3_RK12HostGfxStatem)  /* 1ed20c */
    *(.text._ZN19StageSwitchFunction22onSwitchBySwitchIdInfoERK12SwitchIdInfo)  /* 1ed59c */
    . += 296;
    *(.text._ZN6TDDraw20setDirectVertexColorEm)  /* 1ed78c */
    . += 4;
    *(.text._ZN8JMapInfoD2Ev)  /* 1ed7a0 */
    *(.text._ZN2MR16isAnyAnimStoppedEPK9LiveActorPKc)  /* 1ed7a4 */
    . += 32;
    *(.text._ZN24J3DMtxCalcJ3DSysInitMaya4initERK3VecRA3_A4_Kf)  /* 1ed8a0 */
    . += 104;
    *(.text._ZN7Penguin7exeWaitEv)  /* 1ed95c */
    . += 24;
    *(.text.C3D_GetDrawingTime)  /* 1eda84 */
    . += 4;
    *(.text._Z10JPALoadTexP18JPAEmitterWorkData)  /* 1edaa0 */
    . += 80;
    *(.text._ZNK16DepthOfFieldArea12getIntensityEv)  /* 1edb54 */
    . += 40;
    *(.text._ZN2MR23getLinerValueFromMinMaxEfffff)  /* 1edba4 */
    . += 128;
    *(.text._ZN9BlackHole12attackSensorEP9HitSensorS1_)  /* 1edc60 */
    . += 32;
    *(.text._ZN8JAISeMgr4calcEv)  /* 1edd00 */
    . = ALIGN(8192);
    *(.text._ZN10MarioActor15calcFogLightingEv)  /* 1ee000 */
    . += 52;
    *(.text._ZNK13NrvKameckBeam18KameckBeamNrvShoot7executeEP5Spine)  /* 1ee2a8 */
    *(.text._ZN12_GLOBAL__N_1L19makeMtxRotVecDegreeEPA4_fRKN9JGeometry5TVec3IfEES6_f)  /* 1ee2b0 */
    . += 36;
    *(.text._ZN12_GLOBAL__N_1L16applyDirectStateER12HostGfxState)  /* 1ee3a8 */
    . += 36;
    *(.text.free)  /* 1ee4cc */
    *(.text._ZN4nw4r2ut6detail12LinkListImpl5EraseENS2_8IteratorE)  /* 1ee4ec */
    *(.text._ZN2MR15getEaseOutValueEffff)  /* 1ee524 */
    . += 32;
    *(.text.hostGfxPeekEfb)  /* 1ee5d8 */
    . += 216;
    *(.text._ZN2MR9normalizeEfff)  /* 1ee8a0 */
    . += 44;
    *(.text.runArena)  /* 1ee944 */
    *(.text._ZN2MR22isCubeBgmChangeInvalidEv)  /* 1eea30 */
    *(.text._ZNK11OceanSphere22getPlanePointLeftUpperEii)  /* 1eea40 */
    . += 100;
    *(.text._ZN11MarioAccess10isSwimmingEv)  /* 1eeb80 */
    *(.text._ZNK19NrvStarPieceCounter23StarPieceCounterNrvHide7executeEP5Spine)  /* 1eeb98 */
    . += 20;
    *(.text._ZN17MapPartsRailMover12tryPassPointEv)  /* 1eebb4 */
    . += 208;
    *(.text._ZNK15LightAreaHolder14tryFindLightIDERKN9JGeometry5TVec3IfEEP11ZoneLightID)  /* 1eed08 */
    . += 28;
    *(.text._ZN2MR14setShakeOffsetEff)  /* 1eeda0 */
    . += 36;
    *(.text._ZN11MarioModule11startPadVibEm)  /* 1eee0c */
    . += 8;
    *(.text._ZNK12_GLOBAL__N_129GameSystemErrorWatcherNoError7executeEP5Spine)  /* 1eee64 */
    . += 60;
    *(.text._ZN17NWC24MessengerSub9SendState11updateNerveEv)  /* 1eef40 */
    *(.text._ZN2MR7getWPadEl)  /* 1eef80 */
    . += 64;
    *(.text.rvlPollAudioInterrupts)  /* 1eefe4 */
    . += 60;
    *(.text._ZN14CameraParallel5resetEv)  /* 1ef088 */
    . += 52;
    *(.text._ZN2MR26isRequestedCaptureOdhImageEv)  /* 1ef10c */
    . += 16;
    *(.text._ZN12DemoDirector8movementEv)  /* 1ef144 */
    . += 44;
    *(.text._ZN20ImageEffectStateImpl16StateBloomSimple17setMaskFilterBlueEv)  /* 1ef200 */
    . += 36;
    *(.text._ZN14PunchingKinoko12attackSensorEP9HitSensorS1_)  /* 1ef240 */
    . += 40;
    *(.text._ZN2MR30ProhibitSchedulerAndInterruptsD2Ev)  /* 1ef500 */
    . += 68;
    *(.text._ZNK16JAISeCategoryMgr22JAISeMgr_acceptsNewSe_Em)  /* 1ef564 */
    . += 1344;
    *(.text.__wrap__ZN2MR28disconnectToSceneTemporarilyEP7NameObj)  /* 1efb64 */
    . += 16;
    *(.text._ZN16HeatHazeDirector8movementEv)  /* 1efbd4 */
    . += 36;
    *(.text._ZN2MR10setBckRateEPK9LiveActorf)  /* 1efc90 */
    . += 12;
    *(.text._ZN14NWC24Messenger8movementEv)  /* 1efcc0 */
    *(.text._ZN12JAIStreamMgr6mixOutEv)  /* 1efcc8 */
    . += 16;
    *(.text._ZNK12NrvLotusLeaf12HostTypeWait7executeEP5Spine)  /* 1efd0c */
    . += 44;
    *(.text._ZN2MR10isLoopRailEPK9LiveActor)  /* 1efd40 */
    *(.text._ZN24PlaneInBoxGravityCreator10getGravityEv)  /* 1efd48 */
    *(.text._ZN2MR15rotateVecDegreeEPN9JGeometry5TVec3IfEERKS2_S5_f)  /* 1efd50 */
    . += 44;
    *(.text._ZN13J2DOrthoGraph8setOrthoERKN9JGeometry5TBox2IfEEff)  /* 1efeac */
    . += 140;
    *(.text._ZN2MR13isAnimStoppedEPK11LayoutActorm)  /* 1eff60 */
    . = ALIGN(8192);
    *(.text._ZNK16NrvPenguinMaster20PenguinMasterNrvWait7executeEP5Spine)  /* 1f0000 */
    *(.text._ZN2MR10emitEffectEP9LiveActorPKc)  /* 1f0024 */
    *(.text.__wrap__ZN13SingleEmitter4linkEP15ParticleEmitter)  /* 1f002c */
    . += 8;
    *(.text._ZN11LayoutActor4killEv)  /* 1f004c */
    *(.text._ZN11MeterLayout8setCountEl)  /* 1f008c */
    *(.text._ZNK14DemoTimeKeeper29isExistSuspendFlagCurrentPartEv)  /* 1f00f4 */
    *(.text.__sseek)  /* 1f0100 */
    *(.text._ZN12TalkFunction22onTalkStateEnableStartEP15TalkMessageCtrl)  /* 1f0140 */
    . += 24;
    *(.text._ZNK10WPadButton15testTriggerDownEv)  /* 1f0164 */
    . += 4;
    *(.text._ZN2MR19isPlayerInWaterModeEv)  /* 1f0178 */
    *(.text._ZN16GameDataFunction13getPlayerLeftEv)  /* 1f017c */
    *(.text.__wrap__ZN2MR18calcNearestRailPosEPN9JGeometry5TVec3IfEEPK9LiveActorRKS2_)  /* 1f01a4 */
    . += 52;
    *(.text._ZN13HitSensorInfo8doObjColEv)  /* 1f03c8 */
    *(.text._ZN13SingleEmitter13deleteEmitterEv)  /* 1f0430 */
    *(.text.vramAlloc)  /* 1f044c */
    . += 48;
    *(.text._ZN2MR25tryChangeTalkActionRandomEP8NPCActorPKcS3_S3_)  /* 1f0488 */
    *(.text.C3D_SetFrameBuf)  /* 1f0520 */
    . += 124;
    *(.text._ZN12XanimePlayer20updateInterpoleRatioEv)  /* 1f05e0 */
    *(.text._ZNK4WPad17getRumbleInstanceEv)  /* 1f0660 */
    *(.text._ZN2MR10copyMemoryEPvPKvm)  /* 1f0668 */
    . += 36;
    *(.text._ZN16JAUSoundAnimator13getFreeHandleEPK22JAUSoundAnimationSound)  /* 1f07a8 */
    *(.text._ZN2MR10getCoinNumEv)  /* 1f07e8 */
    *(.text._ZNK16CameraParamChunk11getVPanAxisEPN9JGeometry5TVec3IfEE)  /* 1f0800 */
    *(.text._Bfree)  /* 1f0864 */
    . += 4;
    *(.text._ZN15SuperSpinDriver12exeEmptyWaitEv)  /* 1f0884 */
    . += 32;
    *(.text._ZNK10WarpPodMgr4drawEv)  /* 1f0940 */
    . += 16;
    *(.text._ZNK9RailRider6isLoopEv)  /* 1f09ac */
    . += 12;
    *(.text._ZNK11MarioModule13getPlayerModeEv)  /* 1f09c4 */
    *(.text._ZN2MR10getAreaObjEPKcRKN9JGeometry5TVec3IfEE)  /* 1f09d4 */
    . += 20;
    *(.text._ZN2MR8startBasEPK9LiveActorPKcbff)  /* 1f0a10 */
    *(.text._ZN30FloaterFloatingForceTypeNormal11soundMoveSEEv)  /* 1f0adc */
    *(.text._ZNK11ZoneLightID12isTargetAreaEPK9LightArea)  /* 1f0b70 */
    *(.text._ZN7Kinopio7exeWaitEv)  /* 1f0b98 */
    . += 44;
    *(.text._ZN7Kinopio8movementEv)  /* 1f0c64 */
    . += 4;
    *(.text._ZN3rvl12formatStringIcEEjPT_jPKS1_St9__va_list)  /* 1f0cc4 */
    . += 236;
    *(.text._ZN2MR12normalizeAbsEfff)  /* 1f152c */
    . += 156;
    *(.text._ZNK8Triangle13getAttributesEv)  /* 1f16e0 */
    . += 36;
    *(.text._ZN9AudSystem15updatePauseMenuEv)  /* 1f1744 */
    *(.text._ZN12JPAFieldDrag4calcEP18JPAEmitterWorkDataP13JPAFieldBlockP15JPABaseParticle)  /* 1f1800 */
    *(.text.C3Di_ClearShaderUniforms)  /* 1f18e0 */
    . += 8;
    *(.text._ZN17StarPointerLayout11setPositionEv)  /* 1f190c */
    . += 76;
    *(.text._ZN2MR19moveAndTurnToPlayerEP9LiveActorffff)  /* 1f1998 */
    . += 132;
    *(.text._ZN2MR18tryStartTurnActionEP8NPCActor)  /* 1f1a60 */
    . += 172;
    *(.text._ZNK17WaveFloatingForce15getCurrentValueEv)  /* 1f1bbc */
    . += 32;
    *(.text._ZNK18NrvSuperSpinDriver27SuperSpinDriverNrvEmptyWait7executeEP5Spine)  /* 1f1c58 */
    *(.text._ZNK14LayoutPaneCtrl12getFrameCtrlEm)  /* 1f1c60 */
    *(.text._ZN2MR39isStarPointerPointingPaneForMeterLayoutEPK11LayoutActorPKclbS4_)  /* 1f1c70 */
    . += 48;
    *(.text._ZNK8ResTable6getResEPKc)  /* 1f1e2c */
    . += 40;
    *(.text._ZNK15StageSwitchCtrl14isValidSwitchBEv)  /* 1f1eb0 */
    . += 4;
    *(.text._ZN14SubmarineSteam10endClippedEv)  /* 1f1ec4 */
    . = ALIGN(8192);
    *(.text._ZN10MarioActor16updateGravityVecEbb)  /* 1f2000 */
    . += 116;
    *(.text._ZN12_GLOBAL__N_1L5placeEP14J3DShapePacketRKNS_11NativeModelE)  /* 1f2b20 */
    . += 8;
    *(.text._ZN10KameckBeam19startBeamLevelSoundEv)  /* 1f2c8c */
    . += 20;
    *(.text._ZN13CollisionZone30calcMinMaxAndRadiusIfMoveOuterEP14CollisionParts)  /* 1f2d00 */
    *(.text._ZN19FirePressureRadiate10exeRadiateEv)  /* 1f2da0 */
    *(.text._ZN11JumpGuarder7controlEv)  /* 1f2ec8 */
    . += 28;
    *(.text._ZN2MR14getClingNumMaxEv)  /* 1f314c */
    . += 24;
    *(.text._ZN2MR17calcGravityVectorEPK7NameObjRKN9JGeometry5TVec3IfEEPS5_P11GravityInfom)  /* 1f318c */
    . += 24;
    *(.text._ZN2MR10makeMtxTRSEPA4_ffffffffff)  /* 1f31f4 */
    . += 92;
    *(.text._ZN2MR17attenuateVelocityEP9LiveActorf)  /* 1f3480 */
    *(.text._ZN14CollisionParts15checkStrikeBallEP7HitInfomRKN9JGeometry5TVec3IfEEfbPK18TriangleFilterBase)  /* 1f34a8 */
    *(.text._ZN9J3DModelX10directDrawEP8J3DModel)  /* 1f38a0 */
    . += 16;
    *(.text._ZN12_GLOBAL__N_1L15transformToClipERKN9JGeometry5TVec3IfEER13HostGfxVertexm)  /* 1f3994 */
    . += 16;
    *(.text._ZN2MR19isInShadeFromTheSunERKN9JGeometry5TVec3IfEEf)  /* 1f3acc */
    . += 52;
    *(.text._ZN6Rabbit7exeTalkEv)  /* 1f3bac */
    *(.text._ZN10SpinDriver7exeWaitEv)  /* 1f3c5c */
    . += 4;
    *(.text._ZN2MR17requestPointLightEPK9LiveActorN9JGeometry5TVec3IfEE6Color8fl)  /* 1f3da8 */
    *(.text._ZNK12ModelManager10getBrkCtrlEv)  /* 1f3e10 */
    . += 4;
    *(.text._ZL10removeDeadR7JPAListI15JPABaseParticleES2_l)  /* 1f3e20 */
    . = ALIGN(8192);
    *(.text._ZN5Mario8mainMoveEv)  /* 1f4000 */
    . = ALIGN(8192);
    *(.text._ZN21StorySequenceExecutor6updateEv)  /* 1f6000 */
    *(.text._ZNK10MarioActor10isDamagingEv)  /* 1f6004 */
    . += 4;
    *(.text._ZN2MR47setLayoutScalePosAtPaneScaleTransIfExecCalcAnimEP11LayoutActorPKS0_PKc)  /* 1f6010 */
    *(.text._ZN2MR18scaleMtxToLocalMtxEPA4_fS1_S1_RKN9JGeometry5TVec3IfEE)  /* 1f6038 */
    *(.text._ZN12_GLOBAL__N_1L10colorInputEmRKNS_6InputsE)  /* 1f6280 */
    . += 48;
    *(.text._ZN15ScenarioStarter19isStartBgmOnWelcomeEv)  /* 1f6658 */
    . += 20;
    *(.text.PSMTXMultVec)  /* 1f6720 */
    *(.text.DCStoreRangeNoSync)  /* 1f679c */
    *(.text._ZN2MR10isExistBpkEPK9LiveActorPKc)  /* 1f67a0 */
    . += 24;
    *(.text._ZN10AudMicWrap9setMicMtxEPA4_fl)  /* 1f6820 */
    *(.text._ZN3Sky7controlEv)  /* 1f6848 */
    . += 24;
    *(.text.gxCmdQueueAdd)  /* 1f68c0 */
    . += 24;
    *(.text._ZN2MR10isExistBvaEPK9LiveActorPKc)  /* 1f69e0 */
    *(.text._ZNK12AstroDomeSky4drawEv)  /* 1f6a48 */
    . += 48;
    *(.text._ZN17ClippingActorInfo13judgeClippingEv)  /* 1f6a80 */
    *(.text._ZN19ImageEffectDirector10updateAutoEv)  /* 1f6b20 */
    . += 176;
    *(.text._ZNK20NrvWaterCameraFilter23WaterCameraFilterNrvAir7executeEP5Spine)  /* 1f6ce8 */
    . += 12;
    *(.text._ZN12TalkNodeCtrl24forwardCurrentBranchNodeEb)  /* 1f6d20 */
    . += 4;
    *(.text._ZNK22SaveDataHandleSequence8isActiveEv)  /* 1f6d80 */
    . += 64;
    *(.text._ZN11RaceManager8movementEv)  /* 1f6ddc */
    *(.text._ZN14LayoutPaneCtrl8movementEv)  /* 1f6de0 */
    *(.text._ZNK11CameraTower15isEnableToResetEv)  /* 1f6e20 */
    *(.text._ZN10CameraAnim4calcEv)  /* 1f6e28 */
    . += 48;
    *(.text._ZN16CometEventKeeper22startCometEventIfExistEv)  /* 1f730c */
    *(.text._ZN25J3DMtxCalcJ3DSysInitBasic4initERK3VecRA3_A4_Kf)  /* 1f7324 */
    . += 32;
    *(.text._ZN2MR10isBckExistEPK9LiveActorPKc)  /* 1f73a8 */
    *(.text._ZN12CreeperPoint15updateLocalAxisEv)  /* 1f73e8 */
    . += 4;
    *(.text.GX_MemoryFill)  /* 1f74a0 */
    . += 16;
    *(.text._ZN19StarPointerFunction15getPastPointNumEl)  /* 1f7524 */
    *(.text._ZN16WPadLeaveWatcher6updateEv)  /* 1f7550 */
    . += 12;
    *(.text.__wrap__ZNK10JUTNameTab8getIndexEPKc)  /* 1f75e0 */
    . += 52;
    *(.text._ZN6Teresa17calcAndSetBaseMtxEv)  /* 1f76c4 */
    . += 8;
    *(.text._ZN16DisplayListMaker12onCurFlagBrkEPK10J3DAnmBase)  /* 1f7724 */
    . += 16;
    *(.text._ZNK6Kanina19isStateStayOnGroundEv)  /* 1f7750 */
    . += 40;
    *(.text._ZN2MR18isInSightFanPlayerEPK9LiveActorRKN9JGeometry5TVec3IfEEfff)  /* 1f7808 */
    . += 12;
    *(.text._ZN16DemoCameraKeeper11executeTypeEPK14DemoCameraInfo)  /* 1f78e4 */
    . += 32;
    *(.text._ZN5Mario18fixWallingPositionEb)  /* 1f79c8 */
    . += 44;
    *(.text._ZNK7NrvCoin16CoinNrvNonActive7executeEP5Spine)  /* 1f7a4c */
    . += 224;
    *(.text._ZN2MR20testCorePadTriggerUpEl)  /* 1f7b68 */
    . += 8;
    *(.text._ZN2MR6Effect25isExistSyncBckDeleteFrameEPK17SyncBckEffectInfo)  /* 1f7b84 */
    . += 4;
    *(.text._ZN19StarPointerFunction17getNumStarPointerEv)  /* 1f7ba0 */
    *(.text._ZN2MR20isStageAstroLocationEv)  /* 1f7ba8 */
    . += 72;
    *(.text._ZNK15CameraTargetMtx10getSideVecEv)  /* 1f7c58 */
    . += 4;
    *(.text._ZNK17NrvStarPieceGroup16HostTypeNrvGroup7executeEP5Spine)  /* 1f7c64 */
    . += 108;
    *(.text._ZN9StarPiece18emitGettableEffectEf)  /* 1f7cd4 */
    *(.text._ZNK8GCapture4drawEv)  /* 1f7da0 */
    *(.text._ZNK14GCaptureRibbon4drawEv)  /* 1f7db0 */
    *(.text._ZN15ScenarioStarter17updateShootMotionEv)  /* 1f7dc0 */
    . += 20;
    *(.text._ZNK10NrvCocoNut14CocoNutNrvWait7executeEP5Spine)  /* 1f7ed0 */
    *(.text._ZNK11MessageData16findMessageIndexEPKc)  /* 1f7ed8 */
    . = ALIGN(8192);
    *(.text._ZN12XanimePlayer7calcAnmEt)  /* 1f8000 */
    . += 24;
    *(.text._ZN18DrawBufferExecuter6removeEP9LiveActor)  /* 1f80c8 */
    . += 4;
    *(.text._ZN5Mario16isEnableBackHangEv.part.0)  /* 1f8134 */
    . += 28;
    *(.text.__wrap__ZN21ParticleEmitterHolder28findAvailableParticleEmitterEv)  /* 1f84c0 */
    . += 48;
    *(.text._ZN30SkeletalFishBossBattleDirector8movementEv)  /* 1f853c */
    *(.text._ZN15JPABaseParticle6calc_pEP18JPAEmitterWorkData)  /* 1f8540 */
    . += 140;
    *(.text._Z26rvl3DSGetNativeTIMGCapturePK7ResTIMGPf)  /* 1f8860 */
    . += 4;
    *(.text._ZN17AudSoundObjHolder6updateEv)  /* 1f89e0 */
    *(.text._ZN14CameraDirector8movementEv)  /* 1f8a18 */
    . += 16;
    *(.text._ZN2MR8startBckEPK9LiveActorPKcS4_)  /* 1f8c00 */
    . += 40;
    *(.text.hostGfxFallingBehind)  /* 1f8c6c */
    . += 12;
    *(.text._ZNK18BaseMatrixFollower16calcFollowMatrixEPN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEE)  /* 1f8c88 */
    . += 40;
    *(.text._ZN13J3DTevBlock1614getIndTevStageEm)  /* 1f8e68 */
    . += 12;
    *(.text._ZN9LiveActor12startClippedEv)  /* 1f8e80 */
    . += 16;
    *(.text._ZNK5Mario16getCurrentStatusEv)  /* 1f8ee4 */
    . += 20;
    *(.text._ZNK20GameSequenceDirector4drawEv)  /* 1f8f08 */
    . += 16;
    *(.text.hostGfxSetBlack)  /* 1f8f44 */
    . += 1320;
    *(.text.__ieee754_asinf)  /* 1f9508 */
    . += 28;
    *(.text._ZN2MR18setBtkFrameAndStopEPK9LiveActorf)  /* 1f9760 */
    . += 4;
    *(.text._ZN2MR20calcReflectionVectorEPN9JGeometry5TVec3IfEERKS2_ff)  /* 1f979c */
    . += 12;
    *(.text._ZNK8ResTable11getFileInfoEm)  /* 1f984c */
    . += 4;
    *(.text._ZNK15LightDataHolder13findAreaLightEPKc)  /* 1f9860 */
    . += 1696;
    *(.text._ZN28MapPartsRailPointPassChecker8movementEv)  /* 1f9f68 */
    . = ALIGN(8192);
    *(.text._ZN20ImageEffectStateImpl16StateBloomSimple12setIntensityEf)  /* 1fa000 */
    . += 12;
    *(.text._ZN5Mario12updateOnSandEv)  /* 1fa034 */
    . += 8;
    *(.text._ZN2MR20reverseRailDirectionEP9LiveActor)  /* 1fa318 */
    *(.text._ZNK9GameScene10drawMirrorEv)  /* 1fa320 */
    . += 4;
    *(.text._ZN11MarioAccess7endRushEPK11RushEndInfo)  /* 1fa3d4 */
    . += 40;
    *(.text.hostFileRead)  /* 1fa420 */
    . += 36;
    *(.text._ZN14PunchingKinoko7controlEv)  /* 1fa744 */
    . += 4;
    *(.text._ZN2MR29nextStepTagProcessorRecursiveEP11LayoutActorPKc)  /* 1fa7a8 */
    . += 20;
    *(.text._ZN16DrawBufferHolder5entryEl)  /* 1fa820 */
    . += 8;
    *(.text._ZN13HanachanParts14receiveMsgPushEP9HitSensorS1_)  /* 1fa85c */
    . += 44;
    *(.text._ZN2MR9showJointEP8J3DJoint)  /* 1faa04 */
    *(.text._ZNK5Mario17isBlendWaitGroundEv)  /* 1faa30 */
    . += 12;
    *(.text._ZN10PartsModel13makeActorDeadEv)  /* 1faa64 */
    . += 8;
    *(.text._ZN2MR16makeRTFromMtxPtrEPN9JGeometry5TVec3IfEES3_PA4_fb)  /* 1faa90 */
    . += 4;
    *(.text._ZN8JASTrack5TList7seqMainEv)  /* 1fac74 */
    . += 44;
    *(.text._ZN15BirikyuWithFace17calcAndSetBaseMtxEv)  /* 1fae04 */
    . += 12;
    *(.text._ZNK16TalkMessageFuncMIP6ButlerMS0_FbmEEclEm)  /* 1fb054 */
    *(.text._ZN10SpinDriver17calcAndSetBaseMtxEv)  /* 1fb074 */
    . += 20;
    *(.text.LightSemaphore_Acquire)  /* 1fb1e8 */
    . += 4;
    *(.text._ZN11CinemaFrame16tryFrameToScreenEv)  /* 1fb280 */
    . += 24;
    *(.text._ZN11ZoneLightID5clearEv)  /* 1fb324 */
    *(.text._ZNK11ZoneLightID11isOutOfAreaEv)  /* 1fb334 */
    *(.text._ZN2MR12isBckPlayingEPK9LiveActorPKc)  /* 1fb340 */
    *(.text._Z14JMAVECScaleAddPK3VecS1_PS_f)  /* 1fb34c */
    *(.text._ZN2MR12diffAngleAbsEff)  /* 1fb380 */
    . += 20;
    *(.text._ZN13J3DTevBlock1611getTevOrderEm)  /* 1fb3ec */
    *(.text._ZNK13J3DTevBlock1614getTevStageNumEv)  /* 1fb3f8 */
    *(.text._ZN2MR29getCurrentRailPointArg0NoInitEPK9LiveActorPf)  /* 1fb400 */
    *(.text._ZN2MR14isPlayerHiddenEv)  /* 1fb440 */
    *(.text._ZN12_GLOBAL__N_1L15findOwnerColorsEPK8J3DModelt)  /* 1fb460 */
    *(.text._ZN2MR23checkPlayerSwingTriggerEv)  /* 1fb500 */
    *(.text._ZNK12XanimePlayer9checkPassEf)  /* 1fb510 */
    . += 28;
    *(.text._ZN18LavaJamboSunPlanet7controlEv)  /* 1fb598 */
    *(.text._ZN21JointControlDelegatorI7KinopioE15calcJointMatrixEPN9JGeometry10TPosition3INS2_9TMatrix34INS2_10SMatrix34CIfEEEEEERK19JointControllerInfo)  /* 1fb5a0 */
    . += 64;
    *(.text._ZN2MR11getJ3DModelEPK9LiveActor)  /* 1fb640 */
    *(.text.rvlGXCategoryEnd)  /* 1fb650 */
    . += 4;
    *(.text._ZNK14CollisionParts18calcForceMovePowerEPN9JGeometry5TVec3IfEERKS2_)  /* 1fb700 */
    . += 36;
    *(.text.hostDebugTevShotDue)  /* 1fb848 */
    . += 8;
    *(.text._ZNK24NrvBlueStarCupsulePlanet28BlueStarCupsulePlanetNrvWait7executeEP5Spine)  /* 1fb884 */
    . += 4;
    *(.text._ZNK18NrvMapPartsRotator14HostTypeRotate7executeEP5Spine)  /* 1fb890 */
    . += 8;
    *(.text._ZN6TDDraw16setDirectScissorEtttt)  /* 1fb8a0 */
    *(.text._ZN21BlueStarCupsulePlanet10updatePoseEv.part.0)  /* 1fb8c4 */
    . += 16;
    *(.text._ZN17StarPointerLayout8calcAnimEv)  /* 1fb9a0 */
    . += 20;
    *(.text._ZN6TDDraw18setDirectDepthModeEbhb)  /* 1fb9e0 */
    . += 92;
    *(.text._ZN12DemoFunction22isDemoLastPartLastStepEv)  /* 1fba68 */
    . += 84;
    *(.text._Z10JMAVECLerpPK3VecS1_PS_f)  /* 1fbb44 */
    . += 16;
    *(.text._ZNK18NrvScenarioStarter23ScenarioStarterRailMove7executeEP5Spine)  /* 1fbb94 */
    . += 12;
    *(.text._ZN2MR16getCameraViewMtxEv)  /* 1fbba8 */
    *(.text._ZN2MR25getJ3DShapePacketUserDataEPK14J3DShapePacket)  /* 1fbbd8 */
    *(.text._ZN2MR15isValidCalcAnimEPK9LiveActor)  /* 1fbbe0 */
    *(.text._ZNK9NrvTakobo15HostTypeNrvMove7executeEP5Spine)  /* 1fbc08 */
    *(.text._ZN10JSUPtrList6appendEP10JSUPtrLink)  /* 1fbc10 */
    . += 64;
    *(.text._ZNK24GameDataAllGalaxyStorage12makeAccessorEPKci)  /* 1fbd2c */
    . += 104;
    *(.text._ZN16CameraFixedThere17updateNormalUpVecERKN9JGeometry5TVec3IfEE)  /* 1fbe0c */
    . = ALIGN(8192);
    *(.text._ZN14CollisionParts25updateBoundingSphereRangeEN9JGeometry5TVec3IfEE)  /* 1fc000 */
    . += 8;
    *(.text._ZN4nw4r2ut14TextWriterBaseIwE13CalcLineWidthEPKwi)  /* 1fc040 */
    *(.text._ZN4nw4r2ut10CharWriterD2Ev)  /* 1fc0b4 */
    . += 16;
    *(.text._ZN12_GLOBAL__N_1L10setupUnitsEPKhmS1_)  /* 1fc0c8 */
    . += 8;
    *(.text._ZNK18ElectricRailHolder4drawEv)  /* 1fc4e8 */
    . += 28;
    *(.text.vramMemAlignAt)  /* 1fc514 */
    . += 80;
    *(.text._ZN2MR25setTextBoxNumberRecursiveEP11LayoutActorPKcl)  /* 1fc7ac */
    *(.text._ZN16MapPartsFunction8setNerveEPK5Nerve)  /* 1fc7bc */
    . += 40;
    *(.text._Z27J3DGetKeyFrameInterpolationIfEffP18J3DAnmKeyTableBasePT_)  /* 1fc7ec */
    . += 12;
    *(.text._ZN15JAISoundHandles17getHandleUserDataEm)  /* 1fc92c */
    . += 184;
    *(.text._ZNK13ClippingJudge21isJudgedToClipFrustumERKN9JGeometry5TVec3IfEEf)  /* 1fca30 */
    *(.text._ZNK12EffectKeeper19isRegisteredEmitterEPKc)  /* 1fcaa0 */
    . += 4;
    *(.text._ZN19NameObjListExecutor15addToDrawBufferEP9LiveActorii)  /* 1fcb00 */
    *(.text.hostGfxClearFrame)  /* 1fcb08 */
    . += 44;
    *(.text._ZNK14NWC24Messenger4drawEv)  /* 1fcc48 */
    *(.text._Z22JPASetDirectProjectionPA4_A4_Kf)  /* 1fcc50 */
    *(.text._ZN15HitSensorKeeper18invalidateBySystemEv)  /* 1fcc60 */
    . += 4;
    *(.text.__sread)  /* 1fcca0 */
    . += 32;
    *(.text._ZN11TalkBalloon11skipMessageEv)  /* 1fcd04 */
    *(.text.hostStreamFrame)  /* 1fcd08 */
    . += 40;
    *(.text._ZN4Coin17calcAndSetBaseMtxEv)  /* 1fce70 */
    . += 16;
    *(.text._ZNK9GameScene6draw3DEv)  /* 1fd204 */
    . += 600;
    *(.text._ZNK12ModelManager10getBtkCtrlEv)  /* 1fd624 */
    *(.text._ZN2MR12isDemoActiveEv)  /* 1fd630 */
    *(.text._ZNK16NrvCollapsePlane20CollapsePlaneNrvWait7executeEP5Spine)  /* 1fd640 */
    . += 44;
    *(.text._ZN15HitSensorKeeper8doObjColEv)  /* 1fd6a0 */
    . += 4;
    *(.text._ZN11MapObjActor17tryEmitWaitEffectEv)  /* 1fd708 */
    *(.text._ZN2MR30hasMapPartsMoveStartSignMotionEl)  /* 1fd798 */
    . += 48;
    *(.text._ZN17WalkerStateWander7exeWaitEv)  /* 1fd7e4 */
    . += 72;
    *(.text.hostGfxDrawAgain)  /* 1fd898 */
    . += 28;
    *(.text._ZN8AudMeMgr12updateEachMeEv)  /* 1fd908 */
    *(.text._ZNK25GameSystemSceneController19isReadyToStartSceneEv)  /* 1fd9d8 */
    . += 88;
    *(.text._ZN11PlantMember7exeHintEv)  /* 1fda6c */
    . += 36;
    *(.text._ZN16JAISeCategoryMgr20JAISeMgr_freeDeadSe_Ev)  /* 1fdae0 */
    . += 108;
    *(.text._ZNK13NrvJumpBeamer17JumpBeamerNrvHide7executeEP5Spine)  /* 1fdbd8 */
    *(.text._ZN2MR14getBtkFrameMaxEPK9LiveActor)  /* 1fdbe0 */
    *(.text._ZN2MR31makeCurrentGalaxyStatusAccessorEv)  /* 1fdbfc */
    . += 4;
    *(.text._ZN11JAUSoundMgr10startSoundE10JAISoundIDP14JAISoundHandlePKN9JGeometry5TVec3IfEE)  /* 1fdc20 */
    . += 40;
    *(.text._ZNK10SwitchArea8isUpdateEv)  /* 1fdd20 */
    . += 36;
    *(.text._ZN2MR14extractMtxYDirEPA4_fPN9JGeometry5TVec3IfEE)  /* 1fddc0 */
    . += 24;
    *(.text._ZNK22NrvWaterPressureBullet25WaterPressureBulletNrvFly7executeEP5Spine)  /* 1fddf4 */
    *(.text._ZL9lookAgainPK13MarioAnimator)  /* 1fddfc */
    . = ALIGN(8192);
    *(.text._ZN15CameraLocalUtil15setGlobalOffsetEP6CameraRKN9JGeometry5TVec3IfEE)  /* 1fe000 */
    . += 4;
    *(.text.__wrap__ZN2MR23getFirstPolyOnLineToMapEPN9JGeometry5TVec3IfEEP8TriangleRKS2_S7_PK24CollisionPartsFilterBasePK18TriangleFilterBase)  /* 1fe024 */
    . += 4;
    *(.text._ZN6Kameck7exeMoveEv)  /* 1fe19c */
    . += 76;
    *(.text._ZN18CameraParamChunkIDC2Ev)  /* 1fe344 */
    . += 40;
    *(.text._ZNK10WPadButton11testButtonCEv)  /* 1fe388 */
    . += 8;
    *(.text._write_r)  /* 1fe3a0 */
    . += 12;
    *(.text._ZN12EffectKeeper21updateAttributeEffectEv)  /* 1fe440 */
    *(.text._ZN14AudSoundObject10setMapCodeEl)  /* 1fe450 */
    . += 20;
    *(.text._ZN2MR25getShadowProjectionLengthEPK9LiveActorPKc)  /* 1fe470 */
    *(.text._ZN4Mogu17calcAndSetBaseMtxEv)  /* 1fe4a0 */
    . += 404;
    *(.text._ZN13HanachanParts7exeWalkEv)  /* 1fe700 */
    . += 8;
    *(.text._ZN13SpotMarkLight17calcAndSetBaseMtxEv)  /* 1fe810 */
    *(.text._ZN8BasaBasa14updateRailTypeEv)  /* 1fe814 */
    . += 44;
    *(.text._ZNK14GameDataHolder22getStockedStarPieceNumEv)  /* 1fe8ac */
    . += 8;
    *(.text.__wrap__ZNK16AreaObjContainer10getManagerEPKc)  /* 1fe8c0 */
    . += 20;
    *(.text._ZN5JAISe7mixOut_ERK14JASSoundParams)  /* 1fe9a0 */
    . += 32;
    *(.text.__wrap__ZN5Mario6updateEv)  /* 1feaa8 */
    . += 208;
    *(.text._ZNK13MarioAnimator15isAnimationStopEv)  /* 1fec10 */
    *(.text._ZN20MultiEmitterCallBack17setSRTFromHostSRTEP14JPABaseEmitterRKNS_7FlagSRTEb)  /* 1fec2c */
    *(.text._ZNK20GalaxyStatusAccessor14getScenarioNumEv)  /* 1fee70 */
    . += 56;
    *(.text._ZN21J3DTexGenBlockPatched11getTexCoordEm)  /* 1feeb0 */
    *(.text.vramSpaceFree)  /* 1feec0 */
    . += 20;
    *(.text._Z22JPAGenCalcTexCrdMtxAnmP18JPAEmitterWorkData)  /* 1feefc */
    . += 12;
    *(.text._ZN14AudSoundObject15startLevelSoundE10JAISoundID)  /* 1ff04c */
    *(.text._ZN9JASDriver10getDacRateEv)  /* 1ff144 */
    *(.text._ZN14AudSoundObject14isLimitedSoundE10JAISoundID)  /* 1ff154 */
    *(.text.CondVar_WakeUp)  /* 1ff24c */
    . += 20;
    *(.text._ZN4FxyzaSERKS_)  /* 1ff384 */
    *(.text._ZN21JointControlDelegatorI13TurnJointCtrlE15calcJointMatrixEPN9JGeometry10TPosition3INS2_9TMatrix34INS2_10SMatrix34CIfEEEEEERK19JointControllerInfo)  /* 1ff3a0 */
    . += 36;
    *(.text._ZN7SurfRay7controlEv)  /* 1ff424 */
    *(.text._ZN9J3DModelX12setDynamicDLEPhm)  /* 1ff4a4 */
    . += 20;
    *(.text._ZNK10MarioActor14selectAutoBindEPKcPh)  /* 1ff4cc */
    *(.text._ZNK19GalaxyMapController4drawEv)  /* 1ff4e0 */
    *(.text.hostInterruptWait)  /* 1ff600 */
    . += 556;
    *(.text._ZN2MR10isExistBrkEPK9LiveActorPKc)  /* 1ff904 */
    . += 20;
    *(.text._ZNK16WPadAcceleration10isBalancedEv)  /* 1ff980 */
    . += 8;
    *(.text._ZN2MR15makeQuatUpFrontEPN9JGeometry6TQuat4IfEERKNS0_5TVec3IfEES7_)  /* 1ff9a8 */
    . += 64;
    *(.text.__wrap__ZN16KCollisionServer24checkSphereWithThicknessEP4FxyzffmPP12KC_PrismDataPfPhf)  /* 1ffbbc */
    . += 16;
    *(.text._ZNK16NrvRotateMoveObj12HostTypeMove7executeEP5Spine)  /* 1ffc10 */
    . += 56;
    *(.text._ZN10MarioActor26updateSpecialModeAnimationEv)  /* 1ffc50 */
    . = ALIGN(8192);
    *(.text._ZNK20J3DAnmVisibilityFull13getVisibilityEtPh)  /* 200000 */
    . += 44;
    *(.text._ZN11BegomanBaby7controlEv)  /* 200094 */
    *(.text._ZN13SceneFunction30executeDrawBufferListNormalXluEv)  /* 2003a4 */
    . += 148;
    *(.text.hostDebugProfile)  /* 2004d0 */
    *(.text._ZN11RunawayTico9exeGuide0Ev)  /* 2004e0 */
    . += 28;
    *(.text._ZNK11OceanSphere23getPlanePointRightUpperEii)  /* 20065c */
    . += 60;
    *(.text._ZN12_GLOBAL__N_1L18calcWaterShadowPosEPN9JGeometry5TVec3IfEERKS2_S5_)  /* 200774 */
    . += 36;
    *(.text._ZNK10MarioActor15drawScreenBlendEv)  /* 200884 */
    . += 52;
    *(.text._ZN16AudCameraWatcher8movementEv)  /* 200b24 */
    . += 36;
    *(.text._ZN14TerritoryMover19decideNextTargetPosEPK9LiveActor)  /* 200ba4 */
    . += 8;
    *(.text._ZN20MultiEmitterCallBack4initEP14JPABaseEmitter)  /* 200c48 */
    . += 44;
    *(.text._ZNK10NrvKinopio13KinopioNrvFar7executeEP5Spine)  /* 200d00 */
    *(.text._ZNK16NrvBreakableCage20BreakableCageNrvWait7executeEP5Spine)  /* 200d08 */
    . += 160;
    *(.text._ZNK5Unizo10getBaseMtxEv)  /* 200db0 */
    . += 16;
    *(.text._ZN14LightPointCtrl17requestPointLightEPK9LiveActorN9JGeometry5TVec3IfEE6Color8fl)  /* 200dc8 */
    . += 28;
    *(.text._ZN13BreakableCage17calcAndSetBaseMtxEv)  /* 200ee0 */
    . += 20;
    *(.text._ZN15JointController27calcJointMatrixAndSetSystemEP8J3DJoint)  /* 201120 */
    . += 20;
    *(.text._Z19rvlNativePointLightv)  /* 2011c8 */
    . += 8;
    *(.text._ZN6Kameck17calcAndSetBaseMtxEv)  /* 2011e8 */
    . += 124;
    *(.text._ZN16MultiEventCamera17endForceAtLandingEv)  /* 2012c0 */
    *(.text._ZN10JSUPtrLinkD2Ev)  /* 201320 */
    *(.text._ZN17JASGenericMemPool4freeEPvm)  /* 201348 */
    . += 12;
    *(.text._ZN2MR13makeMtxSideUpEPN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEERKNS0_5TVec3IfEESB_)  /* 201378 */
    . += 104;
    *(.text._ZN14LightPointCtrl15blendPointLightEP14PointLightInfoRKS0_S3_f)  /* 201474 */
    *(.text._ZN11ValveSwitch7controlEv)  /* 20153c */
    . += 24;
    *(.text.__wrap__ZN17JPAEmitterManager4calcEh)  /* 2015b0 */
    . += 88;
    *(.text._ZNK7NrvTico11TicoNrvTalk7executeEP5Spine)  /* 201cf0 */
    . += 16;
    *(.text._ZNK16SystemWipeHolder14isCurrentAliveEv)  /* 201d60 */
    *(.text._ZN2MR17makeMtxUpFrontPosEPN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEERKNS0_5TVec3IfEESB_SB_)  /* 201de4 */
    . += 12;
    *(.text.C3D_GetAttrInfo)  /* 201e2c */
    *(.text.LightLock_Lock)  /* 201e4c */
    . = ALIGN(8192);
    *(.text._ZN2MR12copyJointPosEPK9LiveActorPKcPN9JGeometry5TVec3IfEE)  /* 202000 */
    . += 16;
    *(.text._ZN10MarioActor12updateEffectEv)  /* 20206c */
    . += 12;
    *(.text._ZN15CoconutTreeLeaf6updateEff)  /* 20252c */
    . += 520;
    *(.text._ZN23CamTranslatorCharmedFix8setParamEPK16CameraParamChunk)  /* 202bc8 */
    . += 60;
    *(.text._ZN12MultiEmitter12setBaseScaleEf)  /* 202cc0 */
    *(.text._ZN12EffectKeeper13deleteEmitterEPKc)  /* 202cc8 */
    *(.text._ZNK10MarioActor13getGravityVecEv)  /* 202cd8 */
    *(.text._ZN2MR11getJointMtxEPK9LiveActorPKc)  /* 202ce0 */
    *(.text._ZNK12ModelManager15getJ3DModelDataEv)  /* 202d28 */
    *(.text._ZN14ActorLightCtrl19tryFindNewAreaLightEb)  /* 202d40 */
    . += 60;
    *(.text._ZN2MR13orthogonalizeEPN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEE)  /* 202f8c */
    . += 500;
    *(.text._ZN6TDDraw11directColorEm)  /* 2032d0 */
    . += 44;
    *(.text._ZN6TDDraw18drawStateTrianglesEPKN9JGeometry5TVec3IfEEPA3_KNS0_5TVec2IfEEPKmRK12HostGfxStatem)  /* 203334 */
    *(.text._ZN2MR13isSensorEnemyEPK9HitSensor)  /* 203464 */
    . += 8;
    *(.text.C3D_FrameBufClear)  /* 203484 */
    . += 60;
    *(.text._ZN15J3DMtxCalcNoAnmI28J3DMtxCalcCalcTransformBasic25J3DMtxCalcJ3DSysInitBasicE4initERK3VecRA3_A4_Kf)  /* 203588 */
    *(.text._ZN8J3DJoint13recursiveCalcEv)  /* 203594 */
    *(.text._ZNK12XanimePlayer5isRunEPKc)  /* 203710 */
    . += 32;
    *(.text._ZN11MarioAccess8isInRushEv)  /* 2037c0 */
    . += 4;
    *(.text._ZN19GameSystemObjHolder6updateEv)  /* 2037f4 */
    . += 140;
    *(.text._ZN2MR21turnDirectionToGroundEPK9LiveActorPN9JGeometry5TVec3IfEE)  /* 203944 */
    *(.text._ZN17JPAEmitterManager4calcEh)  /* 2039e0 */
    . += 4;
    *(.text._ZN10JASPortCmd14execAllCommandEv)  /* 203a80 */
    *(.text.hostNw4cArchive)  /* 203ad4 */
    . += 68;
    *(.text._ZNK11LayoutActor4drawEv)  /* 203b60 */
    *(.text._ZN10MarioActor18stopSpinTicoEffectEb)  /* 203b80 */
    . += 16;
    *(.text._ZN10LavaGeyser15updateHitSensorEP9HitSensor)  /* 203bb4 */
    . += 8;
    *(.text._Z15JPADrawRotationP18JPAEmitterWorkDataP15JPABaseParticle)  /* 203ccc */
    . += 40;
    *(.text._ZN15DemoSoundKeeper6updateEv)  /* 203df0 */
    . += 112;
    *(.text._ZN9AudBgmMgr8movementEv)  /* 203ee8 */
    . = ALIGN(8192);
    *(.text._ZN14CubeCameraArea18setCurrentCategoryEl)  /* 204000 */
    . += 24;
    *(.text._ZL10loadPrjAnmPK18JPAEmitterWorkDataPA4_Kf)  /* 204030 */
    . += 12;
    *(.text._ZN7KoteBug7controlEv)  /* 20419c */
    . += 4;
    *(.text._ZNK23NrvRunawayRabbitCollect27RunawayRabbitCollectNrvWait7executeEP5Spine)  /* 204460 */
    *(.text._ZN12StringSpider8reactDPDEv)  /* 204468 */
    . += 28;
    *(.text._ZN8J3DModel4calcEv)  /* 2046e0 */
    *(.text._ZN10XanimeCore19calcScaleBlendBasicERKN9JGeometry5TVec3IfEES4_)  /* 204808 */
    . += 84;
    *(.text._ZN20GameSequenceDirector6updateEv)  /* 204964 */
    . += 36;
    *(.text._ZNK15TalkMessageInfo11isShortTalkEv)  /* 2049c4 */
    . += 16;
    *(.text._ZN2MR16updateActorStateEP9LiveActorP23ActorStateBaseInterface)  /* 2049e8 */
    . += 48;
    *(.text._ZNK24PauseButtonCheckerInGame19isPermitToPlusPauseEv)  /* 204ad0 */
    . += 20;
    *(.text._ZNK11MarioModule10getCamDirXEv)  /* 204b10 */
    . += 40;
    *(.text._Z21rvlNativeSnapshotKeptPK8J3DModelt)  /* 204b48 */
    . += 28;
    *(.text._ZN13ClippingJudge17calcViewingVolumeEPN9JGeometry12THexahedron3IfEEf)  /* 204c70 */
    . += 2264;
    *(.text._ZN2MR27calcVelocityMoveToDirectionEPN9JGeometry5TVec3IfEEPK9LiveActorRKS2_f)  /* 205824 */
    . += 8;
    *(.text._ZN2MR23isSuccessEventPowerStarEPKcl)  /* 205900 */
    . += 32;
    *(.text._ZN10MarioActor10updateFaceEv)  /* 205954 */
    . += 144;
    *(.text._ZN2MR17getMarioShadowVecEv)  /* 205b74 */
    . += 68;
    *(.text._ZN12_GLOBAL__N_1L14dirTypeEmtrDirEPK18JPAEmitterWorkDataPK15JPABaseParticlePN9JGeometry5TVec3IfEE)  /* 205bc4 */
    *(.text._ZN2MR9isSameMtxEPA4_fS1_)  /* 205be0 */
    . += 8;
    *(.text._ZNK12CameraHolder14getCameraInnerEl)  /* 205c20 */
    *(.text._ZNK14CameraDirector14getDefaultFovyEv)  /* 205c2c */
    *(.text._ZN15SaveDataHandler6updateEv)  /* 205c38 */
    . += 4;
    *(.text._ZN7AreaObj10offSwitchAEv)  /* 205c60 */
    *(.text._ZN2MR19startStartPosCameraEb)  /* 205c68 */
    . += 24;
    *(.text._ZN2MR9makeMtxTREPA4_fRKN9JGeometry5TVec3IfEES6_)  /* 205ca0 */
    . += 4;
    *(.text._ZNK7Kinopio15isRestingFar3DSEv)  /* 205cc0 */
    *(.text.vswprintf)  /* 205df4 */
    . += 40;
    *(.text._ZN2MR15setCollisionMtxEP9LiveActor)  /* 205e40 */
    *(.text._ZN9LiveActor17calcAndSetBaseMtxEv)  /* 205e68 */
    . = ALIGN(8192);
    *(.text._ZN14ActorLightCtrl6updateEb)  /* 206000 */
    *(.text._ZN2MR11getHashCodeEPKc)  /* 206034 */
    *(.text._ZN10MarioActor16updateSwingTimerEv)  /* 206068 */
    *(.text._ZNK18ElectricRailHolder4drawEv.part.0)  /* 206180 */
    . += 44;
    *(.text.hostGfxDepthAge)  /* 2062ac */
    . += 456;
    *(.text._ZN2MR9isInRangeEfff)  /* 206530 */
    . += 4;
    *(.text._ZNK16AreaFormCylinder9calcUpVecEPN9JGeometry5TVec3IfEE)  /* 206590 */
    . += 12;
    *(.text._ZN4nw4r3lyt8Material15SetColorElementEms)  /* 206628 */
    . += 156;
    *(.text._ZN2MR15turnVecToVecCosEPN9JGeometry5TVec3IfEERKS2_S5_fS5_f)  /* 2067e4 */
    . += 48;
    *(.text._ZN8JAISound15start_JAISound_E10JAISoundIDPKN9JGeometry5TVec3IfEEP11JAIAudience)  /* 206ac0 */
    . += 48;
    *(.text._ZN2MR14vecBlendNormalERKN9JGeometry5TVec3IfEES4_PS2_f)  /* 206bec */
    . += 116;
    *(.text._ZN7SeaGull7controlEv)  /* 206df0 */
    . += 104;
    *(.text._ZN23SkeletalFishRailControl11getRailInfoEP20SkeletalFishRailInfof)  /* 207038 */
    . += 72;
    *(.text.prepareEfbCopy.part.0)  /* 207160 */
    . += 12;
    *(.text._ZN10KameckBeam7controlEv)  /* 20729c */
    . += 4;
    *(.text._ZN2MR13getMaterialNoEP12J3DModelDataPKc)  /* 2072a4 */
    . += 4;
    *(.text._ZN13CameraManGame14notifyActivateEv)  /* 2072bc */
    . += 28;
    *(.text._ZNK11MarioModule17calcPolygonAngleDEPK8Triangle)  /* 2072e4 */
    . += 8;
    *(.text._ZNK10MarioActor13isRequestRushEv)  /* 20734c */
    . += 88;
    *(.text.C3D_FrameBegin)  /* 207468 */
    . += 16;
    *(.text._ZNK14AutoEffectInfo7getNameEv)  /* 207560 */
    . += 16;
    *(.text._ZNK10BezierRail15getRailPosCoordEi)  /* 207584 */
    . += 44;
    *(.text._ZNK14NrvSpaceCocoon18SpaceCocoonNrvStop7executeEP5Spine)  /* 207600 */
    *(.text._ZN10WPadRumble12updateRumbleEv)  /* 207644 */
    . += 4;
    *(.text._ZN11RushEndInfoC2EP9LiveActormRKN9JGeometry5TVec3IfEEbm)  /* 2077d4 */
    . += 4;
    *(.text._ZN2MR21startSoundObjectLevelEP14AudSoundObjectPKcl)  /* 207824 */
    . += 4;
    *(.text._ZN20ParticleCalcExecutor14movementNormalEv)  /* 207860 */
    . += 44;
    *(.text._ZN7WoodBox7controlEv)  /* 207984 */
    . += 20;
    *(.text._ZN2MR20addVelocityToGravityEP9LiveActorf)  /* 2079ac */
    . += 4;
    *(.text.PSMTXTrans)  /* 2079e4 */
    *(.text._ZN14KoopaSequencer6updateEv)  /* 207a20 */
    . += 52;
    *(.text.WPADControlMotor)  /* 207a58 */
    . += 16;
    *(.text._ZN15CameraLocalUtil14getLocalOffsetEPK6Camera)  /* 207a6c */
    *(.text._ZNK17CameraTargetActor11getFrontVecEv)  /* 207a78 */
    . += 4;
    *(.text._ZN6TDDraw15setDirectTexGenEmmPA4_Kfb)  /* 207a84 */
    *(.text._ZNK15NrvSoundEmitter22SoundEmitterNrvStandBy7executeEP5Spine)  /* 207ad4 */
    . += 24;
    *(.text._ZN19FollowCollisionArea8movementEv)  /* 207b28 */
    *(.text._ZN6Teresa7exeWalkEv)  /* 207d4c */
    . = ALIGN(8192);
    *(.text._ZN5Mario13createAtFieldEbf)  /* 208000 */
    . += 24;
    *(.text._ZN16MultiEventCamera11startCameraEv)  /* 2084fc */
    . += 8;
    *(.text._ZNK14TriggerChecker13getOffTriggerEv)  /* 208568 */
    . += 12;
    *(.text._ZNK33NrvGameSystemResetAndPowerProcess37GameSystemResetAndPowerProcessPolling7executeEP5Spine)  /* 20858c */
    . += 56;
    *(.text.hostGfxEndFrame)  /* 208630 */
    . += 356;
    *(.text._ZN12_GLOBAL__N_1L17calcRailDirectionEPN9JGeometry5TVec3IfEEPK8RailPartf)  /* 209284 */
    . += 32;
    *(.text._ZN7Birikyu7exeMoveEv)  /* 209378 */
    *(.text._ZNK12_GLOBAL__N_121LensFlareModelNrvHide7executeEP5Spine)  /* 209420 */
    . += 60;
    *(.text._ZN9SnowFloor15updateCheckListEv.part.0)  /* 209488 */
    . += 560;
    *(.text._ZN2MR12setSeVersionEPK9LiveActorm)  /* 209800 */
    . += 4;
    *(.text._ZN20DynamicJointCtrlNode6updateEP9LiveActorPKS_)  /* 209810 */
    . += 8;
    *(.text._Z19rvlNativeBatchFlushv)  /* 209a40 */
    . += 56;
    *(.text._ZN2MR17getFloorCodeIndexERK12JMapInfoIter)  /* 209b0c */
    *(.text._ZN2MR15getGroundNormalEPK9LiveActor)  /* 209b30 */
    *(.text._ZN9RailRider4moveEv)  /* 209b40 */
    . += 16;
    *(.text._ZN13PenguinSkater7exeWaitEv)  /* 209b90 */
    . += 56;
    *(.text._ZN2MR18makeAxisCrossPlaneEPN9JGeometry5TVec3IfEES3_RKS2_)  /* 209cc4 */
    *(.text._ZN2MR22tryTalkNearPlayerAtEndEP15TalkMessageCtrl)  /* 209d80 */
    *(.text._ZN16SmallStoneMember14movementByHostEP10SmallStone)  /* 209dd8 */
    . += 56;
    *(.text._ZN19CameraHeightArrange9resetJumpEv)  /* 209e68 */
    *(.text._ZNK21NrvRosettaPictureBook15HostTypeNrvWait7executeEP5Spine)  /* 209e78 */
    . += 12;
    *(.text._ZN18WaterPlantDrawInit14updateSwingPosEv)  /* 209e8c */
    . = ALIGN(8192);
    *(.text._Z16rvlTrianglesNearRKN9JGeometry5TVec3IfEEfP12TriangleNearm)  /* 20a000 */
    *(.text._ZNK20NrvBeamGoRoundPlanet24BeamGoRoundPlanetNrvWait7executeEP5Spine)  /* 20a664 */
    *(.text._ZN14BenefitItemObj17calcAndSetBaseMtxEv)  /* 20a6a4 */
    . += 4;
    *(.text._ZN18NameObjExecuteInfo13connectToDrawEv)  /* 20a6ac */
    *(.text._ZN6Kanina7exeWalkEv)  /* 20a720 */
    . += 304;
    *(.text._ZN4nw4r3lyt4Pane11AnimateSelfEm)  /* 20ab20 */
    *(.text._ZN13LayoutManager16animateRecursiveERmPN4nw4r3lyt4PaneE)  /* 20ab9c */
    . += 4;
    *(.text._ZN4nw4r3lyt18AnimTransformBasic7AnimateEmPNS0_8MaterialE)  /* 20ac4c */
    *(.text._ZNK20PowerStarEventKeeper7isGreenEPKcl)  /* 20b020 */
    . += 8;
    *(.text._ZN12PressureBase16calcJointCannonVEPN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEERK19JointControllerInfo)  /* 20b098 */
    . += 84;
    *(.text._ZN2MR12showMaterialEPK9LiveActorPKc)  /* 20b328 */
    *(.text._ZN2MR19fillSilhouetteColorEv)  /* 20b388 */
    . += 64;
    *(.text._ZN9StarPiece11exeFloatingEv)  /* 20b440 */
    . += 4;
    *(.text._ZN15CutBushModelObj17calcAndSetBaseMtxEv)  /* 20b594 */
    *(.text._ZN13LayoutManager8calcAnimEv)  /* 20b5c8 */
    . += 28;
    *(.text._ZNK21AudSoundNameConverter10getSoundIDEPKcm)  /* 20b620 */
    . += 44;
    *(.text._ZN19ImageEffectDirector21setDepthOfFieldParamsEP15ImageEffectArea)  /* 20b78c */
    *(.text._ZN9AudSystem9frameWorkEv)  /* 20b804 */
    . += 144;
    *(.text._ZNK15ParallelGravity17isInCylinderRangeERKN9JGeometry5TVec3IfEEPf)  /* 20b970 */
    . += 780;
    *(.text._ZN2MR10diffRadianEff)  /* 20bd44 */
    . = ALIGN(8192);
    *(.text._ZN22ProjmapEffectMtxSetter19updateMtxUseBaseMtxEv)  /* 20c000 */
    . += 32;
    *(.text._ZNK16NrvMarioLauncher20MarioLauncherNrvWait7executeEP5Spine)  /* 20c1c8 */
    *(.text.f32tof31)  /* 20c204 */
    . += 4;
    *(.text._ZN18GameSystemFunction17isResetProcessingEv)  /* 20c240 */
    *(.text._ZN14LayoutPaneCtrl16reflectFollowPosEv)  /* 20c250 */
    . += 4;
    *(.text.C3D_FogColor)  /* 20c424 */
    *(.text._ZN10MarioActor12binderFilterEPK8Triangle)  /* 20c444 */
    *(.text._ZN2MR8blendVecEP3VecRKS0_S3_f)  /* 20c460 */
    . += 32;
    *(.text._ZN4nw4r2ut16TagProcessorBaseIwE8CalcRectEPNS0_4RectEtPNS0_12PrintContextIwEE)  /* 20c4c0 */
    . += 64;
    *(.text._ZN7MemPool8AllocateER8MemChunkmi)  /* 20c690 */
    . += 120;
    *(.text._ZN12TalkFunction17requestTalkSystemEP15TalkMessageCtrlb)  /* 20c880 */
    . += 4;
    *(.text._ZN2MR10blendAngleEfff)  /* 20c900 */
    *(.text._ZN2MR12diffAngleAbsERKN9JGeometry5TVec3IfEES4_)  /* 20ca00 */
    . += 36;
    *(.text._ZN8JAISound13die_JAISound_Ev)  /* 20cac4 */
    *(.text._ZNK12NrvJumpStand16JumpStandNrvWait7executeEP5Spine)  /* 20cb38 */
    *(.text._ZNK20PowerStarEventKeeper5isRedEPKcl)  /* 20cb70 */
    . += 4;
    *(.text._ZN12_GLOBAL__N_1L8refValueERKNS_9MatValuesEPKhPl)  /* 20cbe4 */
    . += 52;
    *(.text._Z16J3DMtxProjConcatPA4_fS0_S0_)  /* 20cd60 */
    . += 8;
    *(.text._ZN12_GLOBAL__N_1L9takeAwakeEPK11SensorGroupPNS_10AwakeGroupEPPNS_5AwakeE)  /* 20cde8 */
    . += 4;
    *(.text._ZN12XanimePlayer19updateAfterMovementEv)  /* 20cea0 */
    *(.text._ZNK12_GLOBAL__N_117ScenarioTitleWait7executeEP5Spine)  /* 20cfac */
    *(.text.rvlGXCategoryMark)  /* 20cfb0 */
    . += 12;
    *(.text._ZN2MR12clearZBufferEv)  /* 20d020 */
    . += 72;
    *(.text._ZN19ImageEffectDirector8movementEv)  /* 20d144 */
    . += 76;
    *(.text._ZN6TDDraw13drawFillBox3DERKN9JGeometry5TVec3IfEES4_S4_S4_m)  /* 20d284 */
    . += 44;
    *(.text._ZN17PurpleCoinCounter13updateCounterEv)  /* 20d568 */
    . += 4;
    *(.text._ZN14JAISoundParams9mixOutAllERK14JASSoundParamsPS0_f)  /* 20d668 */
    . += 64;
    *(.text._ZN6Binder17storeContactPlaneEP7HitInfom)  /* 20d724 */
    . += 96;
    *(.text._ZNK13NrvGameSystem16GameSystemNormal7executeEP5Spine)  /* 20dacc */
    *(.text._ZN2MR9setMicMtxEPA4_fl)  /* 20daf4 */
    . += 4;
    *(.text._ZNK17NrvPlayTimerScene20PlayTimerSceneNormal7executeEP5Spine)  /* 20dafc */
    . += 36;
    *(.text._ZN11ActorShadow21getShadowVolumeSphereEPK9LiveActorPKc)  /* 20db44 */
    . += 12;
    *(.text._ZN2MR8getJointEPK9LiveActort)  /* 20db64 */
    *(.text._ZNK6NrvSky12HostTypeWait7executeEP5Spine)  /* 20db88 */
    *(.text._ZNK23NrvQuakeEffectGenerator12HostTypeWait7executeEP5Spine)  /* 20dbc4 */
    . += 56;
    *(.text._ZNK10CameraInfo4drawEv)  /* 20dc30 */
    . += 16;
    *(.text._ZN9CameraFix4calcEv)  /* 20dc50 */
    . += 28;
    *(.text._ZN5JAISe17JAISeMgr_startID_E10JAISoundIDPKN9JGeometry5TVec3IfEEP11JAIAudience)  /* 20dec4 */
    . += 4;
    *(.text.tolower)  /* 20df20 */
    . += 16;
    *(.text._ZN21OceanFloaterLandParts7controlEv)  /* 20df4c */
    . = ALIGN(8192);
    *(.text._ZN2MR17getGroupFromArrayEPK9LiveActor)  /* 20e000 */
    *(.text._ZN2MR15isCameraInWaterEv)  /* 20e020 */
    . += 4;
    *(.text._ZN16AudCameraWatcher16playAtmosphereSEEv)  /* 20e028 */
    *(.text._ZN21JointControlDelegatorI20DynamicJointCtrlNodeE25calcJointMatrixAfterChildEPN9JGeometry10TPosition3INS2_9TMatrix34INS2_10SMatrix34CIfEEEEEERK19JointControllerInfo)  /* 20e084 */
    . += 172;
    *(.text._ZN5Mario7tryJumpEv)  /* 20e190 */
    . += 268;
    *(.text._ZNK11MarioModule22isPlayerModeInvincibleEv)  /* 20f060 */
    . += 4;
    *(.text._ZNK20ParticleDrawExecutor12drawIndirectEv)  /* 20f080 */
    *(.text._ZN8TicoRail17calcAndSetBaseMtxEv)  /* 20f108 */
    . += 4;
    *(.text._ZN2MR13makeMtxRotateEPA4_fRKN9JGeometry5TVec3IfEE)  /* 20f140 */
    . += 68;
    *(.text._ZNK6Kuribo12isEnableDeadEv)  /* 20f1cc */
    *(.text._ZNK11NrvGCapture15GCaptureNrvWait7executeEP5Spine)  /* 20f274 */
    *(.text._ZN5Mario12pushedByWindEv)  /* 20f2cc */
    . += 312;
    *(.text._ZNK10MarioActor15isNeedDamageFogEv)  /* 20f77c */
    . += 36;
    *(.text._ZN2MR14copyPaneRotateEPN9JGeometry5TVec3IfEEPK11LayoutActorPKc)  /* 20f80c */
    . += 8;
    *(.text._ZN17GameSceneFunction24notifyEndScenarioStarterEv)  /* 20f868 */
    *(.text._ZN2MR19isRedEventPowerStarEPKcl)  /* 20f880 */
    . += 4;
    *(.text._ZN10MarioActor7controlEv)  /* 20f8b8 */
    . += 32;
    *(.text._ZN13CollisionCode18getFloorCodeStringERK8Triangle)  /* 20fa08 */
    . += 48;
    *(.text._ZN2MR23getCurrentStartCameraIdEv)  /* 20fabc */
    *(.text._ZN4nw4r2ut14CharStrmReader17ReadNextCharUTF16Ev)  /* 20facc */
    . += 28;
    *(.text._ZN20SkeletalFishBossHead8movementEv)  /* 20fafc */
    *(.text._ZNK14NrvEarthenPipe18EarthenPipeNrvHide7executeEP5Spine)  /* 20fb9c */
    . += 4;
    *(.text._ZN13CameraManGame13calcSafeUpVecEPN9JGeometry5TVec3IfEERKS2_S5_)  /* 20fba4 */
    . += 168;
    *(.text.__libc_lock_release_recursive)  /* 20ff64 */
    . = ALIGN(8192);
    *(.text._ZN11MarioModule10checkSquatEb)  /* 210000 */
    . += 28;
    *(.text._ZN19ImageEffectDirector20setBloomSimpleParamsEP15ImageEffectArea)  /* 2100d0 */
    . += 12;
    *(.text._ZNK7NrvHalo14HostTypeAppear7executeEP5Spine)  /* 210164 */
    *(.text._ZN10MarioActor8update2DEv)  /* 2101a0 */
    . += 20;
    *(.text._ZNK9RailRider14getTotalLengthEv)  /* 210288 */
    *(.text._ZN14TriggerChecker6updateEb)  /* 210290 */
    . += 4;
    *(.text._ZNK14DemoTimeKeeper9isDemoEndEv)  /* 2102a4 */
    . += 8;
    *(.text._ZN8JUTVideo17waitRetraceIfNeedEv)  /* 210308 */
    *(.text._ZN9JASDriver12getSubFramesEv)  /* 21030c */
    . += 8;
    *(.text._ZN2MR18copyJointAnimationEP8J3DModelS1_)  /* 210324 */
    . += 8;
    *(.text._ZNK11MessageData7getNodeEm)  /* 2103c4 */
    . += 24;
    *(.text._ZN12TalkFunction16onTalkStateEntryEP15TalkMessageCtrl)  /* 2103ec */
    . += 4;
    *(.text._ZNK12ElectricRail4drawEv)  /* 2103fc */
    *(.text._ZNK10MarioActor16getGravityVectorEPN9JGeometry5TVec3IfEE)  /* 210500 */
    . += 28;
    *(.text._ZN11MeterLayout18requestForceAppearEv)  /* 210554 */
    *(.text._ZN2MR21setClippingTypeSphereEP9LiveActorfPKN9JGeometry5TVec3IfEE)  /* 210580 */
    *(.text._ZN12TreasureSpot14switchEmitGlowEv)  /* 2105b4 */
    . += 60;
    *(.text._ZN16SpinDriverCamera3endEv)  /* 210658 */
    *(.text._ZN12_GLOBAL__N_1L9sendPointERKN9JGeometry5TVec3IfEES4_S4_ffmff)  /* 21068c */
    . += 156;
    *(.text._ZN2MR19turnMtxToYDirDegreeEPN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEERKNS0_5TVec3IfEEf)  /* 2107a8 */
    . += 92;
    *(.text._ZNK13NrvDemoRabbit17DemoRabbitNrvDemo7executeEP5Spine)  /* 2108e4 */
    . += 4;
    *(.text._ZN16ShadowController8validateEv)  /* 210934 */
    *(.text._ZNK15HitSensorKeeper13getSensorInfoEPKc)  /* 210940 */
    . += 80;
    *(.text._ZNK10MarioActor14getCarrySensorEv)  /* 210a24 */
    . += 40;
    *(.text.submitOp)  /* 210a60 */
    . += 16;
    *(.text._ZN15MapObjActorUtil18isRailMoverWorkingEPK11MapObjActor)  /* 210b64 */
    *(.text._ZN24CameraShakePatternSingly5startEv)  /* 210b74 */
    . += 4;
    *(.text._ZNK17NrvBenefitItemObj15HostTypeNrvWait7executeEP5Spine)  /* 210b88 */
    . += 16;
    *(.text._ZN11LavaFloater7controlEv)  /* 210ba0 */
    . += 24;
    *(.text._ZNK4nw4r2ut6detail11ResFontBase14GetBaselinePosEv)  /* 210c20 */
    *(.text._ZNK2MR8BitArray4isOnEi)  /* 210c30 */
    . += 24;
    *(.text._ZN2MR6isSameEPK7NameObjS2_)  /* 210c6c */
    . += 40;
    *(.text._ZNK16KCollisionServer7toIndexEPK12KC_PrismData)  /* 210ca4 */
    *(.text._ZN10MarioActor9lockOnDPDEv)  /* 210cbc */
    *(.text._ZN15CameraLocalUtil11setWatchPosEP9CameraManRKN9JGeometry5TVec3IfEE)  /* 210cc0 */
    *(.text._ZNK21GameEventFlagAccessor7getNameEv)  /* 210ce0 */
    . += 52;
    *(.text.gxCmdQueueWait)  /* 210d20 */
    . += 56;
    *(.text._ZN16DrawBufferHolder8deactiveEP9LiveActorll)  /* 210e04 */
    . += 12;
    *(.text._ZNK23MessageEditorMessageTag9getParam8Ei)  /* 210eb0 */
    *(.text._ZN13CameraManGame23requestResetIfNecessaryEP16CameraParamChunk)  /* 210ec0 */
    . += 180;
    *(.text._ZN2MR28setTalkDirectorDrawSyncTokenEv)  /* 211040 */
    . += 12;
    *(.text._ZN10MarioActor20updateTakingPositionEv)  /* 2110a0 */
    . += 72;
    *(.text._ZN14FlexibleSphere7controlEv)  /* 2118f0 */
    . += 20;
    *(.text._ZNK8RailPart15getNearestParamERKN9JGeometry5TVec3IfEEf)  /* 211c40 */
    . += 48;
    *(.text._ZNK19SpinDriverShootPath12calcPositionEPN9JGeometry5TVec3IfEEf)  /* 211d00 */
    . += 12;
    *(.text._ZN21StarPointerController20updateAdditionalInfoEv)  /* 211dc0 */
    . += 28;
    *(.text._ZN18JAISoundParamsMove10moveVolumeEfm)  /* 211e6c */
    *(.text._ZN18RosettaPictureBook7exeWaitEv)  /* 211e9c */
    *(.text._ZN8JASTrack8setParamEmfm)  /* 211f48 */
    . = ALIGN(8192);
    *(.text._ZNK10MarioActor21selectRecoverFlyMeterEPK9HitSensor)  /* 212000 */
    *(.text._ZN9GameScene24notifyEndScenarioStarterEv)  /* 212014 */
    *(.text._ZN2MR27testPadButtonAnyWithoutHomeEl)  /* 212020 */
    . += 12;
    *(.text._ZN2MR35isExistInAttributeGroupSearchTurtleEPK9LiveActor)  /* 212124 */
    . += 8;
    *(.text._ZN2MR16tryStartReactionEP8NPCActor)  /* 212150 */
    . += 20;
    *(.text._ZN5Karon7controlEv)  /* 212400 */
    . += 76;
    *(.text._ZN13SceneFunction22executeDrawImageEffectEv)  /* 212684 */
    *(.text._ZN20GameSequenceProgress4drawEv)  /* 212708 */
    . += 8;
    *(.text._ZN2MR17getPlayerLastMoveEv)  /* 212728 */
    *(.text._ZN2MR12isNearPlayerEPK9LiveActorf)  /* 21272c */
    . += 16;
    *(.text._ZNK9OceanRing4drawEv)  /* 2127ac */
    . += 24;
    *(.text._ZNK15ParticleEmitter7isValidEv)  /* 2127e4 */
    . += 4;
    *(.text._ZNK12ElectricBall10getBaseMtxEv)  /* 2127f8 */
    *(.text._ZN9SnowFloor13calcCoverSnowERKN9JGeometry5TVec2IfEEf)  /* 212800 */
    . += 12;
    *(.text._ZN2MR18isJudgedToNearClipERKN9JGeometry5TVec3IfEEf)  /* 212944 */
    . += 4;
    *(.text._ZN14JPABaseEmitter11createChildEP15JPABaseParticle)  /* 21298c */
    . += 68;
    *(.text._ZN2MR22testCorePadTriggerLeftEl)  /* 212a84 */
    . += 4;
    *(.text._ZN14CameraManEvent5startElPKcRK15CameraTargetArgl)  /* 212a9c */
    . += 68;
    *(.text._ZN2MR26getCurrentMarioStartIdInfoEv)  /* 212b40 */
    . += 8;
    *(.text._ZN2MR23isPlayerTeresaDisappearEv)  /* 212b60 */
    *(.text._ZN11MarioModule11addVelocityERKN9JGeometry5TVec3IfEE)  /* 212b64 */
    *(.text._ZN14NameObjAdaptor8calcAnimEv)  /* 212ba0 */
    *(.text._ZN17MainLoopFramework14waitForRetraceEv)  /* 212bd0 */
    . += 56;
    *(.text._ZN12TalkFunction17isTalkSystemStartEPK15TalkMessageCtrl)  /* 212c2c */
    . += 12;
    *(.text._ZN16ShadowController18projectOnLastPlaneERKN9JGeometry5TVec3IfEES4_)  /* 212c60 */
    . += 44;
    *(.text._ZNK8NPCActor12isPointingSeEv)  /* 212de8 */
    *(.text._ZN16TamakoroTutorial7controlEv)  /* 212e10 */
    . += 44;
    *(.text._ZNK6NrvAir11HostTypeOut7executeEP5Spine)  /* 212e60 */
    . += 24;
    *(.text._ZN12_GLOBAL__N_1L6keptOfE10JAISoundID)  /* 212e80 */
    . += 24;
    *(.text._ZN11MarioAccess13isSwingActionEv)  /* 212f84 */
    . += 84;
    *(.text._ZN14LayoutPaneCtrl20recalcChildGlobalMtxEPN4nw4r3lyt4PaneE)  /* 213028 */
    . += 48;
    *(.text._ZN10MarioActor10doPressingEv)  /* 2130c8 */
    . += 76;
    *(.text._ZN2MR9isInDeathEPK9LiveActorRKN9JGeometry5TVec3IfEE)  /* 213314 */
    . += 36;
    *(.text._Z15JPARegistPrmEnvP18JPAEmitterWorkData)  /* 213384 */
    . += 4;
    *(.text._ZN12SoundEmitter12exePlaySoundEv)  /* 213460 */
    *(.text._ZN21JointControlDelegatorI8TamakoroE15calcJointMatrixEPN9JGeometry10TPosition3INS2_9TMatrix34INS2_10SMatrix34CIfEEEEEERK19JointControllerInfo)  /* 2135c4 */
    . += 16;
    *(.text._ZN6TDDraw12cameraInit3DEv)  /* 213634 */
    . += 68;
    *(.text._ZN11MarioAccess8isFlyingEv)  /* 2136c0 */
    . += 52;
    *(.text._ZN2MR15turnQuatXDirRadEPN9JGeometry6TQuat4IfEERKS2_RKNS0_5TVec3IfEEf)  /* 213730 */
    . += 16;
    *(.text._ZN2MR10isLessStepEPK11LayoutActorl)  /* 2137c0 */
    . += 44;
    *(.text._ZN8BasaBasa22tryClippingAndResetPosEv)  /* 213824 */
    *(.text._ZN20J3DModelXVisibleDrawC2Ev)  /* 21394c */
    *(.text._ZN2MR20calcDistanceToPlayerERKN9JGeometry5TVec3IfEE)  /* 213964 */
    . += 24;
    *(.text._ZN2MR16setEffectHostSRTEP9LiveActorPKcPKN9JGeometry5TVec3IfEES8_S8_)  /* 2139a0 */
    . += 4;
    *(.text._ZN20OceanRingPipeOutside8movementEv)  /* 2139dc */
    *(.text._ZN13MarioAnimator13setWalkWeightEPKf)  /* 213a24 */
    . += 4;
    *(.text._ZN9JAISeqMgr4calcEv)  /* 213a84 */
    . += 132;
    *(.text._ZN4nw4r2ut10CharWriter5PrintEt)  /* 213c40 */
    . += 32;
    *(.text._ZN15CameraLocalUtil7setRollEP9CameraManf)  /* 213d04 */
    . += 4;
    *(.text._ZNK10MarioActor17getTransForCameraEv)  /* 213d14 */
    . += 40;
    *(.text._ZN17ClipAreaDropLaser7controlEv)  /* 213d44 */
    . += 4;
    *(.text._ZNK20NrvMapPartsRailMover29HostTypeStopAtEndBeforeRotate7executeEP5Spine)  /* 213d4c */
    *(.text._ZN2MR35isInitializeStatePlacementSomethingEv)  /* 213d70 */
    *(.text._ZN10CameraInfo8calcAnimEv)  /* 213dc0 */
    *(.text._ZN11ValveSwitch17calcAndSetBaseMtxEv)  /* 213dd0 */
    *(.text._ZN2MR23moveCoordAndFollowTransEP9LiveActorf)  /* 213df4 */
    . += 40;
    *(.text._ZNK22NrvStarPointerGuidance17HostTypeNrvWait1P7executeEP5Spine)  /* 213e68 */
    . += 56;
    *(.text._ZN12JASSeqReader13readMidiValueEv)  /* 213f24 */
    . = ALIGN(8192);
    *(.text._ZN15CameraLocalUtil13setWatchUpVecEP9CameraManRKN9JGeometry5TVec3IfEE)  /* 214000 */
    *(.text._ZNK10MarioActor10getSideVecEPN9JGeometry5TVec3IfEE)  /* 214020 */
    *(.text._ZN5Mario8checkMapEv)  /* 214040 */
    . += 20;
    *(.text._ZN14JPAFieldNewton7prepareEP18JPAEmitterWorkDataP13JPAFieldBlock)  /* 214260 */
    . += 4;
    *(.text._ZN2MR19getInterpolateValueEfff)  /* 2142c8 */
    . += 44;
    *(.text._ZN17AudDopplerAudibleILi4EED0Ev)  /* 214304 */
    *(.text._ZN9EyeBeamer17calcAndSetBaseMtxEv)  /* 214338 */
    . += 4;
    *libgcc.a:_udivsi3.o(.text)  /* 214340 */
    . += 56;
    *(.text._ZN12AudAudience_ILi4E17AudDopplerAudibleILi4EE23AudDopplerAudienceState31AudAudience_withSetting_dopplerE10newAudibleERKN9JGeometry5TVec3IfEE10JAISoundIDPS8_m)  /* 214584 */
    *(.text._ZNK21NrvAirBubbleGenerator25AirBubbleGeneratorNrvWait7executeEP5Spine)  /* 2148d4 */
    . += 16;
    *(.text.ldexpf)  /* 214920 */
    . += 60;
    *(.text._ZNK16KCollisionServer14getEdgeNormal1EPK12KC_PrismData)  /* 2149e8 */
    . += 72;
    *(.text.C3D_BindProgram)  /* 214a48 */
    . += 68;
    *(.text._ZNK17CameraTargetActor8getUpVecEv)  /* 214c20 */
    . += 4;
    *(.text._ZN14AudSoundObject12clearMapCodeEv)  /* 214c2c */
    . += 4;
    *(.text._ZN2MR26separateScalarAndDirectionEPfPN9JGeometry5TVec3IfEERKS3_)  /* 214c40 */
    . += 24;
    *(.text._ZN13CameraManGame28tryShiftToSwimOrWaterSurfaceEv)  /* 214d20 */
    . += 72;
    *(.text._ZNK14AudSoundObject27convertSoundIdFromSeVersionE10JAISoundID)  /* 214df8 */
    . += 36;
    *(.text.fread)  /* 214fa8 */
    . += 68;
    *(.text._ZN2MR27isOnGameEventFlagGalaxyOpenEPKc)  /* 215024 */
    *(.text._ZN2MR30getCurrentAstroOverlookAreaObjEv)  /* 215028 */
    . += 16;
    *(.text._ZN5Mario11checkDamageEv)  /* 215064 */
    . += 56;
    *(.text._ZNK5Spine15getCurrentNerveEv)  /* 2152c0 */
    *(.text._ZNK9LiveActor7isNerveEPK5Nerve)  /* 2152d4 */
    *(.text._ZNK10MarioActor14getSimpleModelEv)  /* 215300 */
    . += 56;
    *(.text._ZN5Mario13updatePostureEPA4_f)  /* 215340 */
    . += 24;
    *(.text._ZN12_GLOBAL__N_1L16writeGridIndicesEPtmm)  /* 2153c4 */
    . += 68;
    *(.text._ZNK21NrvElectricRailMoving25ElectricRailMovingNrvWait7executeEP5Spine)  /* 2154a4 */
    *(.text._ZN5Mario17isEnableStickWallEv)  /* 2154e4 */
    . += 116;
    *(.text._ZN15CameraLocalUtil7getRollEPK9CameraMan)  /* 215aa4 */
    . += 8;
    *(.text._ZN14CameraDirector24calcViewMtxFromPoseParamEPN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEEPK15CameraPoseParam)  /* 215ab8 */
    . += 72;
    *(.text._ZN2MR21makeMtxUpNoSupportPosEPN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEERKNS0_5TVec3IfEESB_)  /* 215db0 */
    *(.text._ZN13ViewGroupCtrl6updateEv)  /* 215e20 */
    . += 4;
    *(.text._ZNK20NrvWalkerStateWander24WalkerStateWanderNrvWalk7executeEP5Spine)  /* 215f34 */
    . += 8;
    *(.text._Z19JPACalcClrIdxRepeatP18JPAEmitterWorkDataP15JPABaseParticle)  /* 215f44 */
    . += 300;
    *(.text._ZN10MarioActor20checkPriorRushTargetEv)  /* 2160ac */
    *(.text._ZN5Mario12checkAllWallERKN9JGeometry5TVec3IfEEf)  /* 216138 */
    . += 20;
    *(.text._ZN12CameraFollow12calcIdealPosEv)  /* 217284 */
    . += 76;
    *(.text._ZN14CameraDirector10startEventElPKcRK15CameraTargetArgl)  /* 2175f4 */
    . += 296;
    *(.text._ZNK12ModelManager12isBtpStoppedEv)  /* 2178b0 */
    . += 8;
    *(.text._ZN4Rock7exeMoveEv)  /* 2178fc */
    . = ALIGN(8192);
    *(.text._ZN13PowerStarList8calcAnimEv)  /* 218000 */
    . += 12;
    *(.text._ZN4nw4r3lyt12_GLOBAL__N_1L14CalcTextureMtxEPNS_4math5MTX34ERKNS0_6TexSRTE)  /* 218034 */
    . += 36;
    *(.text._ZN2MR17getPlayerTriggerCEv)  /* 218128 */
    . += 16;
    *(.text.__wrap__ZN2MR23getFirstPolyOnLineBFastERKN9JGeometry5TVec3IfEES4_PS2_P8Triangle)  /* 218150 */
    *(.text.newTexture)  /* 218364 */
    *(.text._ZN15CollisionShadow16clearAlphaBufferEv)  /* 2183e0 */
    *(.text.gxCmdQueueRun)  /* 218440 */
    *(.text._ZN2MR33cleanEventCameraTarget_temporallyEv)  /* 2184c0 */
    . += 20;
    *(.text._ZN17MapPartsRailMover8movementEv)  /* 218504 */
    . += 48;
    *(.text._ZN2MR27applyVelocityDampAndGravityEP9LiveActorfffff)  /* 218598 */
    . += 16;
    *(.text._ZN8NPCActor12attackSensorEP9HitSensorS1_)  /* 2187b4 */
    . += 20;
    *(.text._ZN12ShootingStar19exeWaitForNextShootEv)  /* 218814 */
    *(.text.__wrap__ZN2MR14updateMaterialEP9LiveActor)  /* 2188e8 */
    . += 100;
    *(.text._ZN6Binder22moveWithCollisionPartsEPN9JGeometry5TVec3IfEES3_)  /* 218984 */
    . += 44;
    *(.text._ZNK12NrvJetTurtle16JetTurtleNrvWait7executeEP5Spine)  /* 218a78 */
    *(.text._ZN2MR19isPlayingStageBgmIDEm)  /* 218a80 */
    . += 44;
    *(.text._ZNK5Mario13isThroughWallEPK8Triangle)  /* 218ba0 */
    . += 20;
    *(.text._ZN2MR17shakeCameraStrongEv)  /* 218c0c */
    . += 4;
    *(.text._ZNK15StageSwitchCtrl19isOnAllSwitchAfterBEi)  /* 218c28 */
    . += 32;
    *(.text._ZN2MR38isGalaxyBlackCometAppearInCurrentStageEv)  /* 218d3c */
    *(.text._ZN9Collision38checkStrikeBallToMapWithMovingReactionERKN9JGeometry5TVec3IfEEfPK24CollisionPartsFilterBasePK18TriangleFilterBase)  /* 218d48 */
    *(.text._ZN26CollisionCategorizedKeeper15checkStrikeBallERKN9JGeometry5TVec3IfEEfbPK24CollisionPartsFilterBasePK18TriangleFilterBase)  /* 218d8c */
    . += 84;
    *(.text._ZNK12ScenarioData15getPowerStarNumEv)  /* 219030 */
    *(.text.rvlGXFramePhase)  /* 2190b0 */
    . += 116;
    *(.text._ZNK9NrvKuribo15KuriboNrvWander7executeEP5Spine)  /* 219288 */
    *(.text.C3Di_LoadShaderUniforms)  /* 219304 */
    . += 28;
    *(.text._ZN4Tico7controlEv)  /* 2193f0 */
    *(.text._ZN2MR12tryRumblePadEPKvPKcl)  /* 21961c */
    . += 956;
    *(.text._ZN12XanimePlayer20changeInterpoleFrameEl)  /* 219a04 */
    . += 12;
    *(.text._Z17rvlDrawKeptStripsPKvRK12RvlStripDraw)  /* 219ac0 */
    *(.text._ZN15HitSensorKeeper5clearEv)  /* 219ba4 */
    . += 36;
    *(.text._ZN12J3DMtxBuffer11calcDrawMtxEmRK3VecRA3_A4_Kf)  /* 219c00 */
    . += 12;
    *(.text._ZN12J3DMtxBuffer13calcBBoardMtxEv)  /* 219e24 */
    . = ALIGN(8192);
    *(.text._ZN12MultiEmitter15getValidEmitterElb)  /* 21a000 */
    *(.text._ZN9LiveActor4killEv)  /* 21a024 */
    *(.text._ZN12MultiEmitter15playCalcEmitterEl)  /* 21a030 */
    . += 4;
    *(.text._ZN2MR17isInvalidClippingEPK9LiveActor)  /* 21a0b4 */
    *(.text._ZN9LiveActor13makeActorDeadEv)  /* 21a0bc */
    *(.text._ZN14CollisionParts28checkStrikeBallWithThicknessEP7HitInfomRKN9JGeometry5TVec3IfEEffPK18TriangleFilterBase)  /* 21a140 */
    . += 8;
    *(.text._ZN12ElectricRail18updateHitSensorPosEv)  /* 21a3c8 */
    *(.text._ZN17MechanicKoopaMini13exeWalkOnRailEv)  /* 21a4d8 */
    . += 60;
    *(.text._ZN15TalkStateNormal4prepEPK15TalkMessageCtrl)  /* 21a6c0 */
    . += 4;
    *(.text._Z19J3DPSMtxArrayConcatPA4_fS0_S0_m)  /* 21a7ec */
    . += 8;
    *(.text._ZN9JASDriver18mixInterleaveTrackEPsmPFS0_lE)  /* 21a838 */
    . += 48;
    *(.text.__wrap__ZN8Triangle8fillDataEP14CollisionPartsmP9HitSensor)  /* 21a8e4 */
    . += 4;
    *(.text._ZNK11NrvTicoRail18TicoRailNrvGoodBye7executeEP5Spine)  /* 21aa20 */
    . += 4;
    *(.text._ZN2MR12isBckPlayingEP12XanimePlayerPKc)  /* 21aa2c */
    . += 20;
    *(.text._ZNK18NrvMorphItemObjNeo22MorphItemObjNeoNrvWait7executeEP5Spine)  /* 21aa90 */
    *(.text._ZN2MR18setBrkFrameAndStopEPK9LiveActorf)  /* 21aa98 */
    *(.text._ZNK9BigBubble11isBindMarioEv)  /* 21aad0 */
    . += 8;
    *(.text._ZN2MR20getMirrorModelTexMtxEv)  /* 21aae8 */
    *(.text._ZN2MR19isDemoPartFirstStepEPKc)  /* 21aaf8 */
    . += 4;
    *(.text._ZN12JAIStreamMgr4calcEv)  /* 21ab24 */
    . += 4;
    *(.text._ZN7LodCtrl13showHighModelEv)  /* 21ac60 */
    . += 44;
    *(.text._ZN16CameraRotChecker6updateEv)  /* 21ad2c */
    . += 36;
    *(.text._ZN20ImageEffectStateImpl16StateBloomNormal13setIntensity1Eh)  /* 21b088 */
    *(.text._ZN10XanimeCore10calcSingleEPN9JGeometry5TVec3IfEES3_)  /* 21b090 */
    . += 32;
    *(.text._ZNK10MarioActor11getJ3DModelEv)  /* 21b36c */
    *(.text._ZNK12ModelManager11getJ3DModelEv)  /* 21b380 */
    *(.text._ZN2MR6isDeadEPK9LiveActor)  /* 21b394 */
    *(.text._ZNK9LiveActor10getBaseMtxEv)  /* 21b39c */
    *(.text._ZN17WaterAreaFunction18getCameraWaterInfoEv)  /* 21b3c0 */
    . += 96;
    *(.text._ZN6TDDraw14drawFillCircleERKN9JGeometry5TVec3IfEEfmmm)  /* 21b448 */
    . += 64;
    *(.text.__syscall_getreent)  /* 21b580 */
    . += 52;
    *(.text._ZNK12MultiEmitter7isValidEv)  /* 21b5e4 */
    . += 48;
    *(.text._ZN2MR22requestCalcActorShadowEP9LiveActor)  /* 21b660 */
    *(.text._ZN7NameObj15executeMovementEv)  /* 21b670 */
    *(.text._ZN2MR13isCalcGravityEPK9LiveActor)  /* 21b698 */
    *libctru.a:linear.o(.text._ZL21addrMapNodeComparatorPK11rbtree_nodeS1_)  /* 21b6a0 */
    . += 28;
    *(.text._ZN9JAISeqMgr12freeDeadSeq_Ev)  /* 21b6e0 */
    . += 36;
    *(.text._ZN13SceneFunction34executeDrawSilhouetteAndFillShadowEv)  /* 21b780 */
    . += 16;
    *(.text._ZNK10WPadButton15testButtonMinusEv)  /* 21b7a4 */
    . += 24;
    *(.text._ZN2MR17setRailCoordSpeedEP9LiveActorf)  /* 21b7cc */
    . += 76;
    *(.text.rbtree_node_next)  /* 21b83c */
    . += 36;
    *(.text._ZN17MapPartsRailMover29setStateStopAtEndBeforeRotateEv)  /* 21b8c0 */
    . += 12;
    *(.text._ZNK20GalaxyStatusAccessor12hasPowerStarEl)  /* 21b950 */
    *(.text._ZNK12AreaFormCube12calcWorldBoxEPN9JGeometry8TDirBox3IfEE)  /* 21b980 */
    . += 16;
    *(.text._ZN2MR38isGalaxyGhostCometAppearInCurrentStageEv)  /* 21bad0 */
    . += 24;
    *(.text.onQueueFinish)  /* 21baf4 */
    . += 260;
    *(.text._ZN19NameObjListExecutor18removeToDrawBufferEP9LiveActorii)  /* 21bcec */
    . += 12;
    *(.text._ZN20ImageEffectStateImpl16StateBloomNormal17setBloomIntensityEh)  /* 21bd00 */
    *(.text._ZN17GameSceneFunction20isExecStageClearDemoEv)  /* 21bd08 */
    . += 4;
    *(.text._ZN18DrawBufferExecuter3addEP9LiveActor)  /* 21bd24 */
    *(.text._ZNK18CameraParamChunkIDgtERKS_)  /* 21bd40 */
    *(.text._ZN12CameraShaker29addSinglyHorizontalTaskOffsetEPN9JGeometry5TVec2IfEE)  /* 21bda8 */
    . += 228;
    *(.text._ZNK26TextBoxRecursiveSetMessage7executeEPN4nw4r3lyt7TextBoxE)  /* 21bef0 */
    *(.text._ZN15FluffWindEffect12startClippedEv)  /* 21bf00 */
    *(.text._ZN2MR11preScaleMtxEPA4_fRKN9JGeometry5TVec3IfEE)  /* 21bf04 */
    . = ALIGN(8192);
    *(.text._ZN15ScenarioStarter18updateBindActorMtxEv.part.0)  /* 21c000 */
    . += 200;
    *(.text._ZN6Petari7controlEv)  /* 21c330 */
    . += 16;
    *(.text._ZN2MR27turnDirectionToPlayerDegreeEPK9LiveActorPN9JGeometry5TVec3IfEEf)  /* 21c720 */
    . += 128;
    *(.text._ZN11IconAButton6isOpenEv)  /* 21c840 */
    . += 12;
    *(.text.recordPretransformed)  /* 21c860 */
    *(.text._Z16J3DCalcBBoardMtxPA4_f)  /* 21c8e4 */
    . += 60;
    *(.text._ZNK20NrvWalkerStateWander24WalkerStateWanderNrvWait7executeEP5Spine)  /* 21c9b8 */
    *(.text._ZN21StarPointerController13updateDpdInfoEv)  /* 21c9c0 */
    . += 32;
    *(.text._ZNK12NrvLavaSteam23HostTypeWaitForSwitchOn7executeEP5Spine)  /* 21cad0 */
    *(.text._ZN8TriangleC2Ev)  /* 21cad4 */
    . += 52;
    *(.text._ZNK9RailRider20getCurrentPointCoordEv)  /* 21cb74 */
    *(.text.__syscall_cond_broadcast)  /* 21cb80 */
    *(.text._ZN4nw4r3lyt6Window11DrawContentERKNS_4math4VEC2ERKNS0_15WindowFrameSizeEh)  /* 21cb94 */
    *(.text._ZN11JumpEmitter12updateRotateEv)  /* 21cc80 */
    . += 52;
    *(.text._ZN4nw4r4math7SinFIdxEf)  /* 21cf40 */
    . += 28;
    *(.text.C_MTXLightPerspective)  /* 21d00c */
    . += 12;
    *(.text._ZN12TornadoMario11setTrHeightERKN9JGeometry5TVec3IfEES4_S4_S4_)  /* 21d0d0 */
    . += 44;
    *(.text._ZN2MR18makeMtxUpNoSupportEPN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEERKNS0_5TVec3IfEE)  /* 21d160 */
    . += 52;
    *(.text._ZNK12ScenarioData14getValueStringEPKclPS1_)  /* 21d258 */
    *(.text._ZN21JointControlDelegatorI19FirePressureRadiateE15calcJointMatrixEPN9JGeometry10TPosition3INS2_9TMatrix34INS2_10SMatrix34CIfEEEEEERK19JointControllerInfo)  /* 21d2e8 */
    . += 52;
    *(.text._ZN8Kabokuri10updatePoseEv)  /* 21d37c */
    . += 60;
    *(.text._ZNK17NrvSphereRailDash21SphereRailDashNrvWait7executeEP5Spine)  /* 21d510 */
    *(.text._ZN2MR16getHashCodeLowerEPKc)  /* 21d524 */
    *(.text._ZN2MR18isPlayerJumpRisingEv)  /* 21d56c */
    . += 8;
    *(.text._ZN18GameSystemFunction23isDisplayStrapReminederEv)  /* 21d584 */
    . += 16;
    *(.text.hostGfxLogPacing)  /* 21d5d8 */
    . += 200;
    *(.text._ZNK11NrvHoneyBee15HoneyBeeNrvWait7executeEP5Spine)  /* 21d7c0 */
    . += 28;
    *(.text._ZN26CollisionCategorizedKeeper16removeFromGlobalEP14CollisionParts)  /* 21d80c */
    *(.text._ZN10SwitchArea8movementEv)  /* 21d880 */
    . += 24;
    *(.text._ZNK5Mario8drawTaskEv)  /* 21d944 */
    . += 4;
    *(.text._ZN16JASRegisterParamC2Ev)  /* 21d984 */
    *(.text._ZN9AudSystem18isEnableStartSoundE10JAISoundID)  /* 21d9a8 */
    . += 20;
    *(.text._ZN15BigBubbleHolder8movementEv)  /* 21da28 */
    *(.text._ZN5Mario18createDirectionMtxEPA4_f)  /* 21da68 */
    . += 44;
    *(.text._ZN2MR30calcClippingRangeIncludeShadowEPN9JGeometry5TVec3IfEEPfPK9LiveActorf)  /* 21dc68 */
    . += 288;
    *(.text._ZN9CameraFix8setParamERKN9JGeometry5TVec3IfEES4_S4_)  /* 21de64 */
    *(.text._ZNK20NrvPhantomShipBridge12HostTypeWait7executeEP5Spine)  /* 21deb0 */
    . += 24;
    *(.text._ZN4nw4r4math7CosFIdxEf)  /* 21decc */
    . = ALIGN(8192);
    *(.text._ZN2MR14isInDarkMatterERKN9JGeometry5TVec3IfEE)  /* 21e000 */
    *(.text._ZN10MarioActor13tryRushInRushEv)  /* 21e044 */
    . += 24;
    *(.text._ZNK4Rock13isMoveEnabledEv)  /* 21e224 */
    *(.text._ZNK10NrvSeaGull19SeaGullNrvHoverLeft7executeEP5Spine)  /* 21e284 */
    *(.text.rbtree_rotate)  /* 21e28c */
    . += 96;
    *(.text._ZN13MarioAnimator9resetTiltEv)  /* 21e37c */
    . += 8;
    *(.text._ZNK14NrvMapObjActor12HostTypeMove7executeEP5Spine)  /* 21e3b0 */
    . += 12;
    *(.text._ZN13LightFunction20initLightRegisterAllEv)  /* 21e3c4 */
    . += 8;
    *(.text.hostDebugCpuClip)  /* 21e3d0 */
    *(.text._ZN2MR12isPlayerDeadEv)  /* 21e3e0 */
    *(.text._ZN2MR28tryStartReactionAndPushNerveEP8NPCActorPK5Nerve)  /* 21e3f8 */
    *(.text._ZNK9BrightObj4drawEv)  /* 21e440 */
    . += 12;
    *(.text._ZN19CameraHeightArrange5resetEv)  /* 21e47c */
    *(.text.rbtree_find)  /* 21e750 */
    . += 68;
    *(.text._ZN17SideSpikeMoveStep7controlEv)  /* 21e808 */
    *(.text._ZN2MR18turnVecToVecDegreeEPN9JGeometry5TVec3IfEERKS2_S5_fS5_)  /* 21e824 */
    . += 4;
    *(.text._ZN9MarioWall8isCancelEv)  /* 21e84c */
    *(.text._Z17rvlDistortionPlanPK7ResTIMGffmmmmmR13RvlDistortionf)  /* 21e8f4 */
    . += 184;
    *(.text._ZN12_GLOBAL__N_1L10dirTypePosEPK18JPAEmitterWorkDataPK15JPABaseParticlePN9JGeometry5TVec3IfEE)  /* 21eef4 */
    . += 16;
    *(.text._ZN12CategoryList17entryDrawBuffer3DEv)  /* 21ef20 */
    . += 184;
    *(.text._ZNK12CameraHolder10getIndexOfEP6Camera)  /* 21f030 */
    . += 32;
    *(.text._ZN2MR28isPowerStarRedInCurrentStageEl)  /* 21f08c */
    . += 20;
    *(.text._ZN2MR22getCameraProjectionMtxEv)  /* 21f0c0 */
    . += 1164;
    *(.text._ZNK11ConeGravity20calcOwnGravityVectorEPN9JGeometry5TVec3IfEEPfRKS2_)  /* 21f580 */
    . = ALIGN(8192);
    *(.text._ZN5Mario9doLandingEv)  /* 220000 */
    *(.text._ZN6TDDraw13drawLineWidthERKN9JGeometry5TVec3IfEES4_mh)  /* 220fd4 */
    . += 4;
    *(.text._ZN13CollisionCode12getSoundCodeERK12JMapInfoIter)  /* 220ff0 */
    . += 8;
    *(.text._ZN4nw4r3lyt12_GLOBAL__N_1L17GetStepCurveValueEfPKNS0_3res7StepKeyEm)  /* 221008 */
    . += 8;
    *(.text._ZNK24NrvAnimationRandomPlayer12HostTypePlay7executeEP5Spine)  /* 2210ec */
    *(.text._ZN17MapPartsRailMover10reachedEndEv)  /* 2210f4 */
    . += 40;
    *(.text.hostGfxTextureCreate)  /* 221190 */
    . += 8;
    *(.text._ZN12_GLOBAL__N_1L13buildFunctionEPKhhhhbRKNS_6InputsEP4Half)  /* 221300 */
    *(.text._ZN10MarioActor13updateLightDLERK6Color8S2_S2_f)  /* 22196c */
    . += 64;
    *(.text._Z14JMAEulerToQuatsssP10Quaternion)  /* 221ae0 */
    . += 24;
    *(.text._ZL18dispatchInterruptsv.part.0)  /* 221ba0 */
    . += 748;
    *(.text._ZN5Mario15damageWallCheckEv)  /* 2220cc */
    . += 24;
    *(.text._ZNK10MarioActor14selectNoShadowEPK9HitSensor)  /* 22228c */
    *(.text.__wrap__ZN16KCollisionServer10checkPointEP4FxyzfPf)  /* 2222a0 */
    . += 328;
    *(.text._ZN10MarioActor10tryGetItemEP9HitSensor)  /* 222594 */
    *(.text._ZN10MarioActor13sendWallTouchEP9HitSensorS1_)  /* 22299c */
    . += 28;
    *(.text._ZN13MarioAnimator13closeCallbackEv)  /* 222a10 */
    . += 96;
    *(.text._ZNK14GameDataHolder17isOnGameEventFlagEPKc)  /* 222af8 */
    *(.text._ZN2MR11isInAreaObjEPKcRKN9JGeometry5TVec3IfEE)  /* 222b00 */
    . += 28;
    *(.text._ZNK15NrvPenguinCoach19PenguinCoachNrvPrep7executeEP5Spine)  /* 222b4c */
    . += 4;
    *(.text._ZN8Hanachan17moveBodyAlongHeadEv)  /* 222b58 */
    *(.text._ZN12MultiEmitter17setGlobalEnvColorEhhhl)  /* 222d2c */
    . += 68;
    *(.text._ZN16CameraFixedThere4calcEv)  /* 222e34 */
    *(.text._ZNK14ActorLightCtrl13getActorLightEv)  /* 222ee4 */
    . += 64;
    *(.text._ZN9MarioSwim16updateUnderWaterEv)  /* 222f84 */
    *(.text._ZN13JASDSPChannel9updateAllEv)  /* 223330 */
    *(.text.hostSemaphoreWait)  /* 2233b8 */
    . += 196;
    *(.text._ZN11JAUSoundMgr4calcEv)  /* 223484 */
    *(.text._ZN24GameSystemDimmingWatcher6updateEv)  /* 2234b0 */
    *(.text._ZN2MR14offDiffFlagBrkEPmPK15J3DAnmTevRegKeyPKc)  /* 223510 */
    . += 48;
    *(.text._ZN21LavaHomeSeesawRotator15updateRotateMtxEv)  /* 22354c */
    *(.text._ZN9MarioSwim19checkUnderWaterFullERKN9JGeometry5TVec3IfEE)  /* 2237c4 */
    . += 48;
    *(.text._ZN13SceneFunction30executeDrawBufferListNormalOpaEv)  /* 22392c */
    . += 136;
    *(.text._ZN6TDDraw14directTexCoordEff)  /* 223a38 */
    . += 24;
    *(.text._ZN10J3DFogInfoaSERKS_)  /* 223a80 */
    . += 48;
    *(.text._ZN2MR9getRandomEff)  /* 223b2c */
    . += 4;
    *(.text._ZL11boxDistanceRK8RailPartRKN9JGeometry5TVec3IfEE)  /* 223b80 */
    . += 44;
    *(.text.__wrap_vsnprintf)  /* 223cb4 */
    . += 36;
    *(.text.hostGfxWaitForJob)  /* 223ce4 */
    . += 20;
    *(.text.hostGfxTakeSubmitStats)  /* 223d08 */
    . += 24;
    *(.text._ZNK16MultiEventCamera5isEndEv)  /* 223dac */
    . += 336;
    *(.text._ZN2MR15isSystemTalkingEv)  /* 223f08 */
    *(.text._ZNK12NrvAstroDome16AstroDomeNrvWait7executeEP5Spine)  /* 223f30 */
    . = ALIGN(8192);
    *(.text._ZN11LayoutActor8setTransERKN9JGeometry5TVec2IfEE)  /* 224000 */
    . += 4;
    *(.text._ZN2MR10isOnGroundEPK9LiveActor)  /* 224040 */
    . += 12;
    *(.text._ZNK13NerveExecutor12getNerveStepEv)  /* 2240cc */
    *(.text._ZN27JAUSeqDataMgr_SeqCollection10getSeqDataE10JAISoundIDP10JAISeqData)  /* 2240d8 */
    . += 20;
    *(.text._ZN12TalkFunction15onTalkStateNoneEP15TalkMessageCtrl)  /* 224110 */
    . += 8;
    *(.text._ZN14PunchingKinoko15ballMtxCallBackEPN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEERK19JointControllerInfo)  /* 224124 */
    . += 16;
    *(.text._ZN18CamTranslatorTower8setParamEPK16CameraParamChunk)  /* 224350 */
    . += 24;
    *(.text._ZN16KCollisionServer10checkPointEP4FxyzfPf)  /* 2243e0 */
    . += 4;
    *(.text._ZNK20GameEventFlagChecker10isOnGalaxyEPKc)  /* 2245c4 */
    . += 24;
    *(.text._ZN13SceneFunction48executeDrawBufferListNormalOpaBeforeVolumeShadowEv)  /* 22466c */
    . += 156;
    *(.text._ZN15JPAFieldGravity4calcEP18JPAEmitterWorkDataP13JPAFieldBlockP15JPABaseParticle)  /* 2247e4 */
    *(.text.__wrap__ZN21ParticleEmitterHolder6updateEb)  /* 2247f0 */
    . += 100;
    *(.text._Z15nw4cGamePrepare10JAISoundIDP10JAISeqData)  /* 2249ac */
    . += 12;
    *(.text._ZN15MapObjConnector7connectEv)  /* 224a2c */
    *(.text._ZN2MR19getPaneAnimFrameMaxEPK11LayoutActorPKcm)  /* 224bd4 */
    . += 92;
    *(.text._ZNK9GameScene19isPermitToPauseMenuEv)  /* 224c60 */
    . += 100;
    *(.text._ZN16GameDataFunction15getStarPieceNumEv)  /* 224d60 */
    . += 8;
    *(.text._ZNK19ClippingActorHolder4findEPK9LiveActor)  /* 224d80 */
    . += 40;
    *(.text.__aeabi_read_tp)  /* 224e00 */
    *(.text.hostDebugGxSkip)  /* 224e0c */
    *(.text._ZN16DisplayListMaker6updateEv)  /* 224e1c */
    . += 20;
    *(.text._ZNK17BloomEffectSimple4drawEv)  /* 224e64 */
    . += 12;
    *(.text._ZN12EffectKeeper21updateAttributeEffectEv.part.0)  /* 225060 */
    *(.text._ZN14AudSoundObject17modifySe_KawamuraEP14JAISoundHandlel)  /* 225120 */
    . += 256;
    *(.text._ZNK13AnmPlayerBase9isPlayingEPKc)  /* 225988 */
    . += 12;
    *(.text._ZN9JASDriver9updateDacEv)  /* 2259cc */
    . += 16;
    *(.text._ZN15CameraLocalUtil14tryCameraResetEv)  /* 225b04 */
    . += 8;
    *(.text._ZN16GameDataFunction22getStockedStarPieceNumEv)  /* 225b40 */
    *(.text._ZNK13BrightObjBase9getBrightEv)  /* 225b68 */
    . += 32;
    *(.text._ZN7MemPool10DeallocateERK8MemChunk)  /* 225b98 */
    . += 16;
    *(.text._ZN14BenefitItemObj27calcAndSetBaseMtxInMovementEv)  /* 225cc0 */
    . += 20;
    *(.text._ZN9Caretaker7controlEv)  /* 225ee8 */
    . += 4;
    *(.text._ZNK20NrvPressureMessenger24PressureMessengerNrvSync7executeEP5Spine)  /* 225f20 */
    . = ALIGN(8192);
    *(.text._ZN11AstroMapObj7exeWaitEv)  /* 226000 */
    . += 72;
    *(.text._ZNK20OceanRingPipeOutside4drawEv)  /* 226228 */
    *(.text._ZNK23NrvKoopaBattleMapPlanet27KoopaBattleMapPlanetNrvWait7executeEP5Spine)  /* 2268fc */
    . += 16;
    *(.text._ZN16SkeletalFishBaby7exeSwimEv)  /* 226938 */
    . += 8;
    *(.text._ZN18GameEventFlagTable12getBeginIterEv)  /* 2269d8 */
    *(.text._ZNK16KCollisionServer13getFaceNormalEPK12KC_PrismData)  /* 2269e0 */
    . += 8;
    *(.text._ZN2MR14isFloorPolygonEf)  /* 226a00 */
    . += 8;
    *(.text._ZN15GraviryFollower6updateEv)  /* 226a48 */
    . += 16;
    *(.text._ZN13HipDropSwitch7controlEv)  /* 226adc */
    . += 44;
    *(.text._ZN13LightFunction19blendActorLightInfoEP14ActorLightInfoRKS0_S3_f)  /* 226b20 */
    . += 76;
    *(.text._ZN11WPadHVSwing6updateEv)  /* 226c0c */
    *(.text._ZNK14CameraManEvent18isInterpolationOffEv)  /* 226c80 */
    . += 60;
    *(.text._ZN6Rabbit17calcAndSetBaseMtxEv)  /* 226d48 */
    . += 28;
    *(.text._ZN12ShootingStar11exeShootingEv)  /* 226dd4 */
    . += 12;
    *(.text._ZNK22SaveDataHandleSequence15isEnablePointerEv)  /* 226f24 */
    . += 12;
    *(.text._ZN2MR11isFirstStepEPK9LiveActor)  /* 226fc8 */
    . += 24;
    *(.text._ZN12DemoFunction31isDemoSuspendOrLastPartLastStepEv)  /* 226ff4 */
    . += 4;
    *(.text._ZNK10WPadButton11testButtonAEv)  /* 227064 */
    . += 20;
    *(.text._ZN6BigFan7controlEv)  /* 227088 */
    . += 4;
    *(.text._ZN2MR23isBindedGroundSinkDeathEPK9LiveActor)  /* 227090 */
    *(.text._ZN5Mario17tryPushToVelocityEv)  /* 227100 */
    . += 20;
    *(.text.hostDebugTevSeen)  /* 227448 */
    . += 8;
    *(.text._ZN26CollisionCategorizedKeeper16checkStrikePointERKN9JGeometry5TVec3IfEEP7HitInfo)  /* 2274cc */
    . += 200;
    *(.text._ZN8TicoRail10exeGoodByeEv)  /* 227790 */
    . += 140;
    *(.text._ZN16StarPieceCounter18updateCounterValueEv)  /* 2278c4 */
    . += 104;
    *(.text._ZNK13MatrixControl8getValueEPKch)  /* 227a64 */
    . += 100;
    *(.text._ZN2MR18calcRailPosAtCoordEPN9JGeometry5TVec3IfEEPK9LiveActorf)  /* 227b04 */
    . += 8;
    *(.text._ZN16SkeletalFishBaby8calcAnimEv)  /* 227b1c */
    *(.text._ZN2MR27tryFrameToScreenCinemaFrameEv)  /* 227b20 */
    . += 56;
    *(.text._ZN2MR19isValidSwitchAppearEPK9LiveActor)  /* 227b70 */
    *(.text._ZN16GlobalGravityObj12updateSwitchEv)  /* 227b80 */
    . += 60;
    *(.text._ZN2MR11calcSideVecEPN9JGeometry5TVec3IfEEPK9LiveActor)  /* 227c4c */
    *(.text._ZNK21DrawBufferShapeDrawer18findLightSortIndexEPK14ActorLightCtrlPb)  /* 227c80 */
    *(.text._ZN2MR25isJudgedToClipFrustum300mERKN9JGeometry5TVec3IfEEf)  /* 227d24 */
    . += 24;
    *(.text._Z11DsyncFrame2mmm)  /* 227d68 */
    . += 36;
    *(.text._ZN18CameraParamChunkID13createStartIDElt)  /* 227e0c */
    *(.text._Z18JPACalcKeyAnmValueftPKf)  /* 227ea8 */
    . = ALIGN(8192);
    *(.text._ZN2MR13isSubPadSwingEl)  /* 228000 */
    *(.text._ZN10MarioActor14updateBehaviorEv)  /* 228014 */
    . += 72;
    *(.text._ZN5Mario12decideSlipUpEv)  /* 2283ec */
    . += 104;
    *(.text._ZN5Gesso14clipAndInitPosEv)  /* 2286e0 */
    . += 4;
    *(.text._ZN4Fish9exeWanderEv)  /* 228788 */
    . += 36;
    *(.text._ZN17MapPartsRailMover12exeStopAtEndEv.part.0)  /* 228884 */
    . += 8;
    *(.text._ZNK10MarioActor28selectInvalidMovingCollisionEPKc)  /* 228900 */
    . += 20;
    *(.text._ZN6Binder19storeCurrentHitInfoEP7HitInfomb)  /* 228944 */
    . += 4;
    *(.text._ZN14SegmentGravity9updateMtxERKN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEE)  /* 228ad0 */
    *(.text._ZNK12MultiEmitter11isEqualNameEt)  /* 228c00 */
    *(.text._ZNK12EffectKeeper10getEmitterEPKc)  /* 228c14 */
    . += 56;
    *(.text._ZNK20NrvPurpleCoinCounter24PurpleCoinCounterNrvWait7executeEP5Spine)  /* 228de0 */
    *(.text._ZNK11NrvNPCActor15NPCActorNrvWait7executeEP5Spine)  /* 228de4 */
    *(.text.strcpy)  /* 228e34 */
    . += 20;
    *(.text._ZN8Tamakoro17calcAndSetBaseMtxEv)  /* 228f38 */
    . += 204;
    *(.text._ZN2MR13getBodySensorEP9LiveActor)  /* 22902c */
    . += 8;
    *(.text._ZN14JPABaseEmitter21processTillStartFrameEv)  /* 229040 */
    . += 32;
    *(.text._ZN12MultiEmitter23setGlobalRotationDegreeERKN9JGeometry5TVec3IfEEl)  /* 2290a0 */
    . += 20;
    *(.text._ZN5Mario16updateBinderInfoEv)  /* 229114 */
    . += 16;
    *(.text._ZNK13LayoutManager11getPaneCtrlEPKc)  /* 229ca0 */
    *(.text._ZN23CounterLayoutController22tryEndTicoEatStarPieceEv)  /* 229cf4 */
    . += 20;
    *(.text._ZN22CameraParamChunkHolder9findChunkERK18CameraParamChunkID)  /* 229d84 */
    . += 44;
    *(.text._ZN7LodCtrl12hideAllModelEv)  /* 229e84 */
    . = ALIGN(8192);
    *(.text._ZN5Mario19saveLastSafetyTransEv)  /* 22a000 */
    *(.text._Z21rvlNativeCountLeftOutv)  /* 22a4e4 */
    . += 48;
    *(.text._ZN12_GLOBAL__N_1L5isHitEPK7KCLFilePK12KC_PrismDataRKN9JGeometry5TVec3IfEESA_Pf.isra.0)  /* 22a52c */
    . += 8;
    *(.text._ZN17StarPointerLayout11updateTouchEv)  /* 22a68c */
    . += 68;
    *(.text._ZN6TDDraw16drawStageIndexedEPKN9JGeometry5TVec3IfEEPKNS0_5TVec2IfEEmPKtmP10JUTTexturemPK12HostGfxStagemPKm)  /* 22a748 */
    . += 572;
    *(.text._ZN17LensFlareDirector8movementEv)  /* 22ad30 */
    . += 56;
    *(.text._ZN2MR15makeAxisFrontUpEPN9JGeometry5TVec3IfEES3_RKS2_S5_)  /* 22ae40 */
    *(.text._ZN15ScenarioStarter20exeShowWelcomeLayoutEv)  /* 22ae80 */
    . += 32;
    *(.text._ZN2MR13calcCubeAxisZEPK7AreaObjPN9JGeometry5TVec3IfEE)  /* 22af64 */
    . += 52;
    *(.text._ZN16DisplayListMaker11isValidDiffEv)  /* 22afe4 */
    *(.text.hostInterruptPeek)  /* 22afec */
    . += 4;
    *(.text.__kernel_tanf)  /* 22b000 */
    . += 24;
    *(.text._ZN14ActorLightCtrl5resetEv)  /* 22b224 */
    . += 44;
    *(.text._ZN2MR19addToClippingTargetEP9LiveActor)  /* 22b33c */
    . += 160;
    *(.text.GPUCMD_Split)  /* 22b400 */
    . += 84;
    *(.text._ZN13SceneFunction22executeDrawAlphaShadowEv)  /* 22b504 */
    *(.text._ZL14captureMatchesRN12_GLOBAL__N_112CaptureEntryEPK10JUTTexture)  /* 22b518 */
    . += 72;
    *(.text._ZNK5Mario9isHangingEv)  /* 22b628 */
    . += 4;
    *(.text._ZN9FlipPanel7exeWaitEv)  /* 22b644 */
    . += 8;
    *(.text._ZNK16CameraFixedThere26isCorrectingErpPositionOffEv)  /* 22b708 */
    *(.text._ZN6JPA3DS10loadTexMtxEPA4_Kf)  /* 22b710 */
    . += 4;
    *(.text._ZNK19OceanRingPipeInside4drawEv)  /* 22b720 */
    *(.text._ZN2MR9makeMtxTREPA4_fPK9LiveActor)  /* 22bc20 */
    . += 8;
    *(.text._ZNK18NrvSuperSpinDriver22SuperSpinDriverNrvWait7executeEP5Spine)  /* 22bc44 */
    . += 4;
    *(.text._ZN12_GLOBAL__N_1L20tryUpdateCameraShakeEPKc)  /* 22bc50 */
    . += 8;
    *(.text._ZNK15StageSwitchCtrl16isOnSwitchAppearEv)  /* 22bd44 */
    . += 8;
    *(.text._ZN16ImageEffectState6updateEv)  /* 22bd54 */
    . += 96;
    *(.text._ZNK22GameSystemErrorWatcher4drawEv)  /* 22bf00 */
    . = ALIGN(8192);
    *(.text._ZN11JPAResource5drawCEP18JPAEmitterWorkData)  /* 22c000 */
    . += 32;
    *(.text._ZN11LayoutActor8movementEv)  /* 22c2e4 */
    . += 40;
    *(.text.hostGfxCaptureToTexture)  /* 22c38c */
    . += 32;
    *(.text._ZN7AudUtil11linerMinMaxElllff)  /* 22c7b0 */
    . += 88;
    *(.text._ZN2MR29calcPerpendicFootToLineInsideEPN9JGeometry5TVec3IfEERKS2_S5_S5_)  /* 22c84c */
    . += 60;
    *(.text._ZN2MR32convertScreenPosToFrameBufferPosEPN9JGeometry5TVec2IfEERKS2_)  /* 22c944 */
    *(.text._ZN8Hanachan7exeWalkEv)  /* 22c9a8 */
    . += 76;
    *(.text.__wrap__ZN26CollisionCategorizedKeeper26createAreaPolygonListArrayEP8TrianglemPN9JGeometry5TVec3IfEEm)  /* 22ca68 */
    . += 8;
    *(.text._ZNK9DeathArea10isInVolumeERKN9JGeometry5TVec3IfEE)  /* 22cca4 */
    . += 4;
    *(.text._ZN9AudSystem16seFanfareProcessEv)  /* 22cce0 */
    . += 156;
    *(.text._ZN9BlackHole17calcAndSetBaseMtxEv)  /* 22d00c */
    . += 44;
    *(.text._ZN10MarioActor15updateBindRatioEv)  /* 22d160 */
    *(.text._Z13JPACalcScaleXP18JPAEmitterWorkDataP15JPABaseParticle)  /* 22d2d0 */
    . += 8;
    *(.text.efbSources)  /* 22d344 */
    . += 16;
    *(.text._fseeko_r)  /* 22d3a8 */
    . += 28;
    *(.text._ZN12_GLOBAL__N_1L12vertexToClipERK16HostGfxTransformRK18HostGfxModelVertexPf)  /* 22d94c */
    . += 48;
    *(.text._ZN13JAISoundChild6mixOutEP8JASTrack)  /* 22da28 */
    . += 24;
    *(.text._ZNK9NrvDossun17DossunNrvOnGround7executeEP5Spine)  /* 22da78 */
    . += 4;
    *(.text._ZN2MR6Effect20getLinkSingleEmitterEPK14JPABaseEmitter)  /* 22da84 */
    *(.text._ZN15DrawBufferGroup5entryEv)  /* 22da8c */
    . += 64;
    *(.text._ZN2MR15isTalkEnableEndEPK15TalkMessageCtrl)  /* 22db00 */
    . += 4;
    *(.text._ZNK11NrvBasaBasa25BasaBasaNrvQuickTurnStart7executeEP5Spine)  /* 22db18 */
    . += 16;
    *(.text._ZN9JASDriver13readDspBufferEPsm)  /* 22dba0 */
    . += 28;
    *(.text._ZN14LightPointCtrl16updatePointLightEv)  /* 22dce0 */
    . += 64;
    *(.text._ZN2MR11calcRotateYEff)  /* 22de60 */
    . = ALIGN(8192);
    *(.text._ZN15CameraLocalUtil15setGlobalOffsetEP9CameraManRKN9JGeometry5TVec3IfEE)  /* 22e000 */
    . += 4;
    *(.text._ZN5Mario14updateCubeCodeEv)  /* 22e024 */
    *(.text._ZNK15NrvGravityLight19GravityLightNrvWait7executeEP5Spine)  /* 22e478 */
    *(.text._ZN17MechanicKoopaMini17calcAndSetBaseMtxEv)  /* 22e47c */
    *(.text._ZN10MarioActor23cylinderHorizontalCheckEP9HitSensor)  /* 22e4d4 */
    *(.text._ZN12CategoryList17entryDrawBuffer2DEv)  /* 22e5e4 */
    . += 36;
    *(.text._ZN7SeaGull13exeHoverRightEv)  /* 22e660 */
    . += 152;
    *(.text._ZNK7AreaObj14isValidSwitchBEv)  /* 22e760 */
    *(.text._ZN16DisplayListMaker13offCurFlagBrkEPK10J3DAnmBase)  /* 22e768 */
    *(.text._ZN2MR13getPlayerLeftEv)  /* 22e778 */
    *(.text.__wrap__ZN2MR25setTextBoxNumberRecursiveEP11LayoutActorPKcl)  /* 22e77c */
    . += 20;
    *(.text.atanf)  /* 22e8d4 */
    . += 160;
    *(.text._ZNK23CounterLayoutController14isPlayerMovingEv)  /* 22eb80 */
    . += 32;
    *(.text._ZNK14CameraManEvent8isActiveEv)  /* 22eca8 */
    *(.text._Z17rvlNativeViewTestPA4_KfmS1_S1_PA4_Khm)  /* 22ece4 */
    . += 36;
    *(.text._ZN16DemoTalkAnimCtrl10updateDemoEv)  /* 22ed88 */
    . += 120;
    *(.text.PSVECMag)  /* 22efe0 */
    . += 48;
    *(.text._ZN2MR14isSensorBinderEPK9HitSensor)  /* 22f030 */
    . += 20;
    *(.text._ZN5Mario19updateCameraPolygonEv)  /* 22f04c */
    . += 164;
    *(.text._ZNK8Triangle6getPosEi)  /* 22f5d0 */
    *(.text._ZN19StarPointerDirector4drawEv)  /* 22f5e0 */
    . += 4;
    *(.text._ZN20ImageEffectLocalUtil16setupDrawTextureEv)  /* 22f62c */
    . += 16;
    *(.text._ZN19ClippingActorHolder19addToClippingTargetEP9LiveActor)  /* 22f6e0 */
    . += 8;
    *(.text._ZN16ClippingDirector8movementEv)  /* 22f764 */
    . += 32;
    *(.text._ZNK26NrvPeachCastleGardenPlanet30PeachCastleGardenPlanetNrvWait7executeEP5Spine)  /* 22f7c0 */
    . += 56;
    *(.text._ZN2MR12isBindedWallEPK9LiveActor)  /* 22f824 */
    . += 4;
    *(.text._ZN12ModelManager8calcAnimEv)  /* 22f84c */
    *(.text._ZNK4nw4r3lyt13AnimTransform10IsLoopDataEv)  /* 22f894 */
    . += 4;
    *(.text._ZNK14NrvLavaFloater13HostTypeFloat7executeEP5Spine)  /* 22f8ac */
    . += 16;
    *(.text._ZN2MR25isDrawSpinDriverPathAtOpaEv)  /* 22f8c4 */
    . += 152;
    *(.text._ZNK8WipeRing7isCloseEv)  /* 22f984 */
    *(.text._ZNK4WPad15getAccelerationEPN9JGeometry5TVec3IfEEm)  /* 22f990 */
    *(.text._ZN18CustomTagProcessor19exeSystemGroupColorEPN4nw4r2ut4RectEiPNS1_12PrintContextIwEE.part.0)  /* 22f9a0 */
    . += 36;
    *(.text._ZNK15CameraShakeTask5isEndEv)  /* 22faa4 */
    *(.text._ZN12CameraShaker21addInfinityTaskOffsetEPN9JGeometry5TVec2IfEE)  /* 22faac */
    *(.text._ZN12MultiEmitter16playDrawParticleEl)  /* 22fb10 */
    . += 4;
    *(.text._ZN2MR6onBindEP9LiveActor)  /* 22fb94 */
    . += 8;
    *(.text._ZNK18CamTranslatorTower9getCameraEv)  /* 22fba8 */
    *(.text._ZNK17ClippingActorInfo15isGroupClippingEv)  /* 22fbb0 */
    . += 4;
    *(.text._ZN14GCaptureTarget7exeWaitEv)  /* 22fbc4 */
    . += 68;
    *(.text._ZNK15NrvShootingStar27HostTypeNrvWaitForNextShoot7executeEP5Spine)  /* 22fca8 */
    *(.text._ZN17JPAEmitterManager4drawEPK11JPADrawInfoh)  /* 22fcb0 */
    *(.text._ZNK14NameObjAdaptor4drawEv)  /* 22fdb4 */
    . += 124;
    *(.text._ZN2MR15normalizeOrZeroERKN9JGeometry5TVec3IfEEPS2_)  /* 22fe60 */
    . += 4;
    *(.text._ZN2MR25connectToSceneTemporarilyEP7NameObj)  /* 22ff00 */
    . = ALIGN(8192);
    *(.text._ZN2MR22tryUpdateHitSensorsAllEP9LiveActor)  /* 230000 */
    *(.text._ZN5Mario13calcShadowPosEv)  /* 23001c */
    . += 8;
    *(.text._ZN12_GLOBAL__N_1L12waitForEarlyEPKc)  /* 2303ac */
    *(.text._ZN22SaveDataHandleSequence18getCurrentUserFileEv)  /* 230460 */
    *(.text._ZN2MR16isOnGroundPlayerEv)  /* 230468 */
    *(.text._ZNK14BezierRailPart7calcPosEPN9JGeometry5TVec3IfEEf)  /* 230470 */
    . += 4;
    *(.text._ZN22SphereSelectorFunction20calcHandledRotateMtxERKN9JGeometry5TVec3IfEEPNS0_10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEE)  /* 230504 */
    . += 24;
    *(.text._ZN2MR28calcVelocityRailMoveOnGroundEPN9JGeometry5TVec3IfEEPK9LiveActor)  /* 230700 */
    . += 20;
    *(.text._ZN12_GLOBAL__N_1L12setLightListERNS_9LightListEmRK14ActorLightInfobPA4_KfPK19RvlNativePointLight)  /* 2307e8 */
    . += 8;
    *(.text._ZN13MarioAnimator12targetWeightEPfff)  /* 230a04 */
    . += 28;
    *(.text._ZNK12NrvAstroCore16AstroCoreNrvWait7executeEP5Spine)  /* 230ac4 */
    . += 24;
    *(.text._ZN15LayoutAnmPlayer8movementEv)  /* 230b00 */
    *(.text._ZN16StarPieceCounter13updateCounterEv)  /* 230b14 */
    . += 84;
    *(.text._ZN2MR29getStarPointerLastPointedPortEPK9LiveActor)  /* 230c4c */
    . += 8;
    *(.text._ZNK11MarioModule9getPlayerEv)  /* 230c60 */
    *(.text.__wrap__ZNK5Mario13getGravityVecEv)  /* 230c6c */
    *(.text._ZN9JASDriver16subframeCallbackEv)  /* 230fa0 */
    . += 4;
    *(.text._Z16DSPSendCommands2PmmPFvtE)  /* 230fb0 */
    *(.text._ZN2MR22loadProjectionMtxFor2DEv)  /* 2310e0 */
    . += 8;
    *(.text._ZNK11NrvChipBase15ChipBaseNrvWait7executeEP5Spine)  /* 231108 */
    . += 32;
    *(.text._ZNK10NrvKinopio14KinopioNrvWait7executeEP5Spine)  /* 231160 */
    *(.text._ZN2MR16getRailDirectionEPK9LiveActor)  /* 231168 */
    . += 52;
    *(.text._ZN2MR21getScreenAlphaTextureEl)  /* 2311a8 */
    *(.text._ZN2MR10isLessStepEPK9LiveActorl)  /* 2311c8 */
    . += 28;
    *(.text._ZN2MR15getSubPadStickXEl)  /* 23120c */
    . += 28;
    *(.text._ZNK9SwingRope8drawStopEv)  /* 23123c */
    . += 32;
    *(.text._ZNK26NrvIronCannonLauncherPoint30IronCannonLauncherPointNrvWait7executeEP5Spine)  /* 2313a0 */
    . += 4;
    *(.text._ZN12CameraFollow17constrainDistanceEPN9JGeometry5TVec3IfEERKS2_)  /* 2313ac */
    . += 12;
    *(.text._ZN18CameraParamChunkID13createEventIDElPKc)  /* 231540 */
    . += 32;
    *(.text._ZN11FireBarBall12startClippedEv)  /* 2315fc */
    . += 4;
    *(.text._ZN17MapPartsRailMover22tryResetPositionRepeatEv)  /* 231628 */
    . += 4;
    *(.text._ZN15ActorAnimKeeper5startEPKc)  /* 231698 */
    . += 292;
    *(.text._ZN10XanimeCore18calcScaleBlendMayaERKN9JGeometry5TVec3IfEES4_)  /* 231a40 */
    . = ALIGN(8192);
    *(.text._ZNK33NrvFloaterFloatingForceTypeSpring12HostTypeWait7executeEP5Spine)  /* 232000 */
    . += 4;
    *(.text._ZN9AudSystem12setFarCameraEb)  /* 23200c */
    . += 20;
    *(.text._ZN2MR8drawInitEv)  /* 232028 */
    *(.text._ZN2MR19isActiveMoviePlayerEv)  /* 23202c */
    . += 16;
    *(.text._ZNK5Mario19getDamageAfterTimerEv)  /* 232064 */
    . += 32;
    *(.text._ZN13SingleEmitter4linkEP15ParticleEmitter)  /* 2320e0 */
    . += 76;
    *(.text._ZN9MarioSwim14checkWaterCubeEb)  /* 232140 */
    . += 52;
    *(.text._ZN5Mario24fixHeadFrontVecByGravityEv)  /* 232790 */
    . += 1352;
    *(.text._ZNK10NrvKinopio15KinopioNrvMount7executeEP5Spine)  /* 23358c */
    *(.text._ZN2MR12getRailCoordEPK9LiveActor)  /* 233594 */
    *(.text._ZNK15NrvPicketSwitch19PicketSwitchNrvWait7executeEP5Spine)  /* 2335a0 */
    . += 4;
    *(.text._ZN2MR17isPlayingSubBgmIDEm)  /* 2335e0 */
    . += 20;
    *(.text._ZN2MR7offBindEP9LiveActor)  /* 2336e8 */
    . += 12;
    *(.text._ZNK15TalkMessageCtrl12getMessageIDEv)  /* 233700 */
    *(.text._ZNK4nw4r2ut14TextWriterBaseIwE13GetLineHeightEv)  /* 233730 */
    . += 84;
    *(.text._ZN8Triangle8fillDataEP14CollisionPartsmP9HitSensor)  /* 2337e4 */
    *(.text._ZN13RotateMoveObj7exeStopEv)  /* 233b00 */
    *(.text._ZThn72_N17AudAnmSoundObject17modifySoundParamsEP14JASSoundParamsPK22JAUSoundAnimationSoundf)  /* 233b44 */
    . += 12;
    *(.text._ZNK16J3DAnmTexPattern8getTexNoEtPt)  /* 233b68 */
    . += 28;
    *(.text._ZNK18CameraTargetPlayer11getPositionEv)  /* 233c00 */
    *(.text._ZN12JAIStreamMgr15freeDeadStream_Ev)  /* 233c08 */
    . += 24;
    *(.text._ZN20ElectricRailFunction11isTouchRailEPK9HitSensorPN9JGeometry5TVec3IfEES6_)  /* 233cb0 */
    . += 8;
    *(.text._ZNK22DemoStartRequestHolder14isExistRequestEv)  /* 233d0c */
    . += 68;
    *(.text.__wrap__ZNK19XanimeResourceTable12getGroupInfoEPKc)  /* 233d60 */
    . += 24;
    *(.text._ZNK10MarioActor14isAnimationRunEPKc)  /* 233e44 */
    *(.text.__wrap__ZNK11MarioModule14isAnimationRunEPKc)  /* 233e4c */
    . += 12;
    *(.text.hostInterruptTakePending)  /* 233f34 */
    . = ALIGN(8192);
    *(.text._ZN15JointController14staticCallBackEP8J3DJointi)  /* 234000 */
    . += 100;
    *(.text.hostGfxTakeGpuTime)  /* 234100 */
    . += 4;
    *(.text._ZN5Mario9doAirWalkEv)  /* 234168 */
    . += 88;
    *(.text._ZN22CameraViewInterpolator13calcCollisionERKN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEE.part.0)  /* 234e80 */
    . += 180;
    *(.text._ZN12_GLOBAL__N_1L13sameLightInfoERK9LightInfoS2_)  /* 235228 */
    . += 72;
    *(.text.sendKeptState.constprop.0)  /* 235320 */
    . += 44;
    *(.text._ZN14SpkSoundHolder9frameworkEv)  /* 2355e4 */
    *(.text._ZN8SaveIcon8calcAnimEv)  /* 2356d4 */
    . += 16;
    *(.text._ZN5Karon10exeFixWaitEv)  /* 235710 */
    . += 4;
    *(.text._ZN11JPAResource14calcWorkData_cEP18JPAEmitterWorkData)  /* 2357a8 */
    . += 180;
    *(.text.hostDebugFarClip)  /* 235a24 */
    *(.text._ZN9HitSensor12addHitSensorEPS_)  /* 235a34 */
    . += 8;
    *(.text._ZN12JASTrackPort4initEv)  /* 235a60 */
    *(.text._ZN2MR18getPlayerCenterPosEv)  /* 235a84 */
    *(.text._ZNK15JAUStdSoundInfo11getCategoryE10JAISoundID)  /* 235a94 */
    *(.text._ZNK11MarioModule14isInputDisableEv)  /* 235a9c */
    . += 32;
    *(.text._ZN2MR11startActionEPK9LiveActorPKc)  /* 235c70 */
    . += 16;
    *(.text._ZN15BeamGoRoundBeam17calcAndSetBaseMtxEv)  /* 235cd8 */
    . += 20;
    *(.text._ZN14PlayTimerScene6updateEv)  /* 235d0c */
    . += 288;
    *(.text._ZN2MR18isMsgAutoRushBeginEm)  /* 235edc */
    *(.text._ZN2MR14setEffectColorEP9LiveActorPKchhhhhh)  /* 235eec */
    . = ALIGN(8192);
    *(.text._ZN11MarioModule15calcWorldPadDirEPN9JGeometry5TVec3IfEEffb)  /* 236000 */
    . += 24;
    *(.text._ZN15JointController37calcJointMatrixAfterChildAndSetSystemEP8J3DJoint)  /* 2361c4 */
    *(.text._ZNK8JMapInfo11findElementIPKcEE12JMapInfoIterS2_T_i)  /* 23624c */
    . += 4;
    *(.text._ZN5Mario12resetTornadoEv)  /* 2362e8 */
    *(.text._ZN17DemoSubPartKeeper6updateEv)  /* 236328 */
    . += 8;
    *(.text._ZN15CollisionShadow14doSortPolygonsEv)  /* 236390 */
    . += 160;
    *(.text._ZN4nw4r3lyt8Material12GetTexSRTAryEv)  /* 236524 */
    . += 48;
    *(.text.linearFree)  /* 23656c */
    . += 24;
    *(.text._ZN2MR27setShadowVolumeSphereRadiusEP9LiveActorPKcf)  /* 2365e0 */
    . += 20;
    *(.text._ZN13MarioAnimator15runningCallbackEv)  /* 236614 */
    . += 4;
    *(.text._ZN6TDDraw12_GLOBAL__N_1L17setMaterialStagesER12HostGfxState)  /* 2366d0 */
    . += 136;
    *(.text._ZN14BenefitItemObj7exeWaitEv)  /* 2367a0 */
    *(.text._ZN2MR16sendArbitraryMsgEmP9HitSensorS1_)  /* 23684c */
    *(.text._ZN2MR13offCalcShadowEP9LiveActorPKc)  /* 23685c */
    *(.text._ZN12AudAudience_ILi4E17AudDopplerAudibleILi4EE23AudDopplerAudienceState31AudAudience_withSetting_dopplerE14getMaxChannelsEv)  /* 2368a4 */
    . += 4;
    *(.text._ZN2MR9isClippedEPK9LiveActor)  /* 2368b0 */
    . += 12;
    *(.text._ZN6Kanina13tryFindPlayerEv)  /* 2368c4 */
    *(.text._ZNK20NrvMechanicKoopaMini15HostTypeNrvWait7executeEP5Spine)  /* 236948 */
    *(.text._ZN9PlanetMap12startClippedEv)  /* 236950 */
    *(.text._ZN12PenguinCoach7exePrepEv)  /* 236980 */
    *(.text._ZN12CategoryList7executeEN2MR8DrawTypeE)  /* 236a8c */
    . += 36;
    *(.text._ZN12AudAudience_ILi4E17AudDopplerAudibleILi4EE23AudDopplerAudienceState31AudAudience_withSetting_dopplerE13mixChannelOutERK14JASSoundParamsP10JAIAudiblei)  /* 236b08 */
    . += 44;
    *(.text._ZN6TDDraw21drawTextureBrightPassERKN9JGeometry5TVec2IfEEP10JUTTextureS4_hPKh)  /* 236f98 */
    *(.text._ZN10RvlGXDelta5mergeERKS_)  /* 237260 */
    . += 52;
    *(.text._ZN2MR14getPlayerUpVecEPN9JGeometry5TVec3IfEE)  /* 2375e0 */
    . += 8;
    *(.text._ZN10JASSeqCtrl9checkIntrEv.part.0)  /* 237608 */
    . += 36;
    *(.text._ZN11AudCallback8callbackEll)  /* 2376a0 */
    . += 24;
    *(.text._ZN16DemoCameraKeeper6updateEv)  /* 237708 */
    . += 44;
    *(.text._ZNK12DemoDirector18getCurrentDemoNameEv)  /* 237784 */
    . += 52;
    *(.text._ZN2MR9startAnimEP11LayoutActorPKcm)  /* 2377cc */
    . += 36;
    *(.text._ZN8PunchBox7controlEv)  /* 23783c */
    *(.text._ZN2MR19turnDirectionDegreeEPK9LiveActorPN9JGeometry5TVec3IfEERKS5_f)  /* 237874 */
    . += 36;
    *(.text._ZN11EarthenPipe7exeWaitEv)  /* 2378e4 */
    *(.text.memmove)  /* 237994 */
    . += 28;
    *(.text._ZN5Gesso7controlEv)  /* 237b58 */
    . += 52;
    *(.text._ZN18TreasureBoxCracked7exeWaitEv)  /* 237d88 */
    *(.text._ZN12_GLOBAL__N_1L11touchGroupsERKNS_10AwakeGroupES2_)  /* 237e40 */
    . += 204;
    *(.text._ZN18NameObjExecuteInfo16disconnectToDrawEv)  /* 23800c */
    *(.text._ZN14AudSoundObject15setMapCodeExtraEl)  /* 238080 */
    . += 8;
    *(.text._ZN5Mario15updateSoundCodeEv)  /* 23809c */
    . += 24;
    *(.text._ZN2MR22tryStartMoveTalkActionEP8NPCActor)  /* 2381c8 */
    . += 40;
    *(.text._ZN2MR22setPlayerRestartIdInfoERK10JMapIdInfo)  /* 238368 */
    *(.text._ZN10WaterPoint9updatePosEfffff)  /* 238384 */
    . += 120;
    *(.text._ZN4nw4r3lyt18AnimTransformBasic4BindEPNS0_4PaneEb)  /* 23852c */
    . += 20;
    *(.text._ZN17MainLoopFramework5endGXEv)  /* 238670 */
    . += 160;
    *(.text._ZNK4nw4r2ut6detail11ResFontBase11GetLineFeedEv)  /* 2387f0 */
    . += 8;
    *(.text._ZN2MR26addVelocityMoveToDirectionEP9LiveActorRKN9JGeometry5TVec3IfEEf)  /* 238804 */
    . += 140;
    *(.text._ZN13AnmPlayerBase12reflectFrameEv)  /* 2388e4 */
    *(.text._ZN12ModelManager8updateDLEb.part.0)  /* 2388f8 */
    . += 32;
    *(.text._ZN18DrawBufferExecuter16calcViewAndEntryEv)  /* 238a0c */
    *(.text._ZN12TalkDirector5startEP15TalkMessageCtrlbbb)  /* 238a40 */
    . += 40;
    *(.text.hostGetTick)  /* 238b44 */
    *(.text._ZN2MR17loadProjectionMtxEv)  /* 238b48 */
    *(.text.memset)  /* 238b4c */
    . += 4;
    *(.text._ZN12CameraShaker27addSinglyVerticalTaskOffsetEPN9JGeometry5TVec2IfEE)  /* 238bf0 */
    . += 4;
    *(.text._ZN12TornadoMario4hideEv)  /* 238c60 */
    . += 4;
    *(.text._ZN10MarioActor18updateRasterScrollEv)  /* 238ca4 */
    . += 44;
    *(.text._ZN2MR16isPlayerSwimmingEv)  /* 238d40 */
    *(.text._ZNK10WPadButton15testTriggerLeftEv)  /* 238d44 */
    *(.text._ZNK10WPadButton16testTriggerRightEv)  /* 238d50 */
    . += 4;
    *(.text._ZNK12CameraFollow12checkDescentEPN9JGeometry5TVec3IfEE)  /* 238d64 */
    . += 52;
    *(.text._ZN2MR39isAlreadyVisitedCurrentStageAndScenarioEv)  /* 238f00 */
    . += 4;
    *(.text._ZN11JPAResource14calcWorkData_dEP18JPAEmitterWorkData)  /* 238f24 */
    . += 76;
    *(.text._ZN10MarioActor20recordScoutingObjectEP9HitSensor)  /* 239004 */
    . += 8;
    *(.text.waitForRun)  /* 239124 */
    *(.text.RecursiveLock_Lock)  /* 23934c */
    . += 56;
    *(.text._ZNK9RailRider20getPointArgS32NoInitEPKcPll)  /* 2393d8 */
    . += 112;
    *(.text._ZNK8Tamakoro18isGroundMomentBallEv)  /* 2394c4 */
    . += 16;
    *(.text._ZN19StopSceneController8movementEv)  /* 239524 */
    *(.text._ZN16SystemWipeHolder8movementEv)  /* 239538 */
    . += 20;
    *(.text._ZN18GameSystemFunction23isOccurredSystemWarningEv)  /* 239604 */
    *(.text._ZN17NWC24MessengerSub9SendState7exeWaitEv)  /* 239618 */
    . += 4;
    *(.text._ZN13LightCylinder17calcAndSetBaseMtxEv)  /* 2396cc */
    . += 8;
    *(.text._ZN2MR30isMoveStartTypePlayerOnStopEndEl)  /* 2396e8 */
    . += 28;
    *(.text._ZN18CameraParamChunkID12createCubeIDElt)  /* 239714 */
    . += 112;
    *(.text._ZN9AstroDome15receiveOtherMsgEmP9HitSensorS1_)  /* 23980c */
    . += 4;
    *(.text._ZN8BasaBasa8exeChaseEv)  /* 2398c0 */
    . += 48;
    *(.text._ZN10MarioActor11initForJumpEv)  /* 239ac4 */
    *(.text._ZNK12PointGravity20calcOwnGravityVectorEPN9JGeometry5TVec3IfEEPfRKS2_)  /* 239ad4 */
    *(.text._ZN2MR20getCoinRotateYMatrixEv)  /* 239bc8 */
    . += 68;
    *(.text._ZNK15TalkMessageCtrl12isNearPlayerEf)  /* 239c24 */
    . += 36;
    *(.text.OSYieldThread)  /* 239e80 */
    . += 8;
    *(.text._ZN12ModelManager4calcEv)  /* 239ee0 */
    . = ALIGN(8192);
    *(.text._ZN15CameraLocalUtil13setUsedTargetEPK9CameraManP15CameraTargetObj)  /* 23a000 */
    *(.text._ZN19CameraHeightArrange10calcOffsetEf)  /* 23a00c */
    . += 4;
    *(.text._Z18J3DCalcViewBaseMtxPA4_fRK3VecRA3_A4_KfS0_)  /* 23a2ec */
    *(.text._ZN8Tamakoro7controlEv)  /* 23a3a0 */
    *(.text._ZN21ParticleEmitterHolder28findAvailableParticleEmitterEv)  /* 23a450 */
    . += 28;
    *(.text._ZN2MR21startGalaxyCometEventEv)  /* 23a4bc */
    *(.text._ZN2MR23isAspectRatioFlag16Per9Ev)  /* 23a4c0 */
    *(.text._ZN2MR14isPlayerInBindEv)  /* 23a4d8 */
    *(.text._ZN2MR14isScreen16Per9Ev)  /* 23a4dc */
    . += 4;
    *(.text._ZN10MarioActor15updateFairyStarEv)  /* 23a4e4 */
    . += 7000;
    *(.text._Z20JPACalcChildScaleOutP18JPAEmitterWorkDataP15JPABaseParticle)  /* 23c174 */
    . += 8;
    *(.text._ZN10PalmIsland8exeFloatEv)  /* 23c1a8 */
    . = ALIGN(8192);
    *(.text._ZN5JAISe16JAISound_tryDie_Ev)  /* 23e000 */
    *(.text._ZN13CollapsePlane10tryDPDStopEv)  /* 23e060 */
    . += 12;
    *(.text._ZN2MR23calcGravityVectorOrZeroEPK7NameObjRKN9JGeometry5TVec3IfEEPS5_P11GravityInfom)  /* 23e0ec */
    . += 8;
    *(.text._ZN2MR34setStarPointerCameraMtxAtGameSceneEv)  /* 23e144 */
    *(.text._ZN13CameraContext14setShakeOffsetEff)  /* 23e154 */
    . += 12;
    *(.text._ZNK18CameraTargetPlayer16isOnWaterSurfaceEv)  /* 23e16c */
    *(.text._ZN20ExterminationChecker7controlEv)  /* 23e170 */
    *(.text._ZNK18NrvFluffWindEffect26FluffWindEffectNrvBrowWind7executeEP5Spine)  /* 23e174 */
    . += 8;
    *(.text._ZN13KoopaFunction20getKoopaSwitchKeeperEP5Koopa)  /* 23e184 */
    *(.text._ZN5Mario17checkWallJumpCodeEv)  /* 23e190 */
    *(.text._ZN2MR16clearAlphaBufferEhRKN9JGeometry5TVec2IfEES4_)  /* 23e360 */
    . += 8;
    *(.text._ZN13HipDropSwitch6exeOffEv)  /* 23e55c */
    *(.text._ZThn4_NK15JAUStdSoundInfo12getAudibleSwE10JAISoundID)  /* 23e664 */
    . += 20;
    *(.text.KPADRead)  /* 23e680 */
    . += 24;
    *(.text._ZN12_GLOBAL__N_1L12viewPlanesInERNS_10PlaneCacheEPA4_Kf)  /* 23ee24 */
    *(.text._ZN5Unizo7controlEv)  /* 23f000 */
    *(.text._ZN19NameObjCategoryList6removeEP7NameObji)  /* 23f13c */
    . += 4;
    *(.text._ZN12DemoFunction15getDemoDirectorEv)  /* 23f1a8 */
    . += 56;
    *(.text._ZN13JointCtrlRate6updateEv)  /* 23f1f4 */
    . += 48;
    *(.text._ZN12XanimePlayer13stopAnimationEPKc)  /* 23f2a4 */
    . += 44;
    *(.text._ZN7Rosetta17calcAndSetBaseMtxEv)  /* 23f2f8 */
    . += 12;
    *(.text._ZNK13PlanetGravity17isInRangeDistanceEf)  /* 23f320 */
    . += 8;
    *(.text._ZN2MR14isFallNextMoveERKN9JGeometry5TVec3IfEES4_S4_fffPK18TriangleFilterBase)  /* 23f35c */
    . += 48;
    *(.text._ZNK11CubeGravity20calcOwnGravityVectorEPN9JGeometry5TVec3IfEEPfRKS2_)  /* 23f4f4 */
    . += 72;
    *(.text._ZL9noLoadPrjPK18JPAEmitterWorkDataPA4_Kf)  /* 23f63c */
    . += 20;
    *(.text._ZN2MR30isRailReachedHorizonCurrentPosEPK9LiveActorf)  /* 23f654 */
    . += 12;
    *(.text._ZN12DemoFunction28getDemoPartTotalStepFunctionEPKc)  /* 23f688 */
    . += 36;
    *(.text._ZN9Butterfly7tryHiveEv)  /* 23f724 */
    . += 84;
    *(.text._ZN9Butterfly17calcAndSetBaseMtxEv)  /* 23f870 */
    . += 8;
    *(.text._ZNK16KCollisionServer12getPrismDataEm)  /* 23f944 */
    . += 28;
    *(.text._ZNK13MarioAnimator24isCancelableAnimationRunEv)  /* 23f974 */
    . += 64;
    *(.text._ZN21GameSceneLayoutHolder25requestForceAppearHPMeterEv)  /* 23fa5c */
    *(.text._ZNK11NrvBasaBasa20BasaBasaNrvQuickTurn7executeEP5Spine)  /* 23fa64 */
    . += 4;
    *(.text.__malloc_unlock)  /* 23fa70 */
    *(.text.__syscall_lock_acquire)  /* 23fa7c */
    *(.text._ZNK19LiveActorGroupArray17getLiveActorGroupEPK9LiveActor)  /* 23fa80 */
    . += 4;
    *(.text._ZN2MR9showModelEP9LiveActor)  /* 23fa88 */
    . += 32;
    *(.text._ZN11ScrewSwitch17calcAndSetBaseMtxEv)  /* 23fb1c */
    . += 40;
    *(.text.PSQUATDotProduct)  /* 23fb68 */
    . += 4;
    *(.text._ZN15CameraLocalUtil13setWatchUpVecEP6CameraRKN9JGeometry5TVec3IfEE)  /* 23fba0 */
    . += 4;
    *(.text._ZN9JGeometry11TPartition3IfE3setERKNS_5TVec3IfEES5_S5_)  /* 23fbc4 */
    . += 16;
    *(.text._ZN10XanimeCore4calcEv)  /* 23fc8c */
    *(.text._ZN7UFOBase7controlEv)  /* 23fdd4 */
    . = ALIGN(8192);
    *(.text._ZN5Mario10inputStickEv)  /* 240000 */
    . += 20;
    *(.text.storeTexels)  /* 2403b4 */
    *(.text._ZN9AudSystem15getNumOfPlayingE10JAISoundID)  /* 240e44 */
    . += 412;
    *(.text._ZNK18J3DAnmTransformKey13calcTransformEftP16J3DTransformInfo)  /* 241030 */
    . += 32;
    *(.text._ZN11RailMoveObj7exeMoveEv)  /* 2413e0 */
    *(.text._ZN8GCapture7controlEv)  /* 241524 */
    *(.text._ZNK10WPadButton14testButtonDownEv)  /* 241650 */
    *(.text._ZNK13NrvDemoRabbit17DemoRabbitNrvWait7executeEP5Spine)  /* 241660 */
    . += 100;
    *(.text._ZN2MR15tryStartAllAnimEPK9LiveActorPKc)  /* 2416cc */
    . += 52;
    *(.text.linearSpaceFree)  /* 241868 */
    *(.text._ZN30GameSystemResetAndPowerProcess7controlEv)  /* 241874 */
    *(.text._ZN9Collision19getStrikeInfoNumMapEv)  /* 2418a0 */
    . += 64;
    *(.text._ZN17MapPartsRailMover14exeStopAtPointEv)  /* 2418f8 */
    . += 40;
    *(.text.__wrap__ZN26CollisionCategorizedKeeper11addToGlobalEP14CollisionParts)  /* 2419c8 */
    . += 4;
    *(.text._ZN21SkeletalFishJointCalc9calcJointEPN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEEPKS6_P23SkeletalFishRailControlRK19JointControllerInfo)  /* 2419e4 */
    *(.text._ZN2MR8hidePaneEP11LayoutActorPKc)  /* 241a78 */
    *(.text._ZN11MarioAccess10isOnGroundEm)  /* 241ac0 */
    . += 36;
    *(.text._ZNK22NrvLavaHomeVolcanoFlow12HostTypeWait7executeEP5Spine)  /* 241b40 */
    *(.text._ZN21DrawBufferShapeDrawer3addEPK14J3DShapePacketPK14ActorLightCtrl)  /* 241b48 */
    *(.text._Z21rvl3DSGlyphBatchFlushv)  /* 241be0 */
    . += 12;
    *(.text._Z27J3DGetKeyFrameInterpolationIsEffP18J3DAnmKeyTableBasePT_)  /* 241cc8 */
    . += 92;
    *(.text._ZNK17MapPartsRailMover6isDoneEv)  /* 241ec8 */
    . += 48;
    *(.text._ZN14LavaHomeSeesaw7controlEv)  /* 241f20 */
    . = ALIGN(8192);
    *(.text._ZN2MR15getPlayerLevelAEv)  /* 242000 */
    *(.text._ZN18WireGravityCreator10getGravityEv)  /* 242018 */
    *(.text._ZNK23NrvExterminationChecker31ExterminationCheckerNrvWatching7executeEP5Spine)  /* 242020 */
    *(.text._ZN7KoteBug9calcJointEPN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEERK19JointControllerInfo)  /* 242028 */
    . += 16;
    *(.text._ZN12TornadoMario9hideForceEv)  /* 2421d4 */
    . += 52;
    *(.text._ZN21JointControlDelegatorI8NPCActorE15calcJointMatrixEPN9JGeometry10TPosition3INS2_9TMatrix34INS2_10SMatrix34CIfEEEEEERK19JointControllerInfo)  /* 242244 */
    . += 16;
    *(.text._ZNK15BigBubbleHolder4drawEv)  /* 2422b4 */
    . += 388;
    *(.text._ZNK9NrvBigFan13BigFanNrvWait7executeEP5Spine)  /* 242478 */
    *(.text._ZN23SceneWipeHolderFunction18getSceneWipeHolderEv)  /* 242480 */
    . += 16;
    *(.text._ZN15ParticleEmitter4initEt)  /* 2424a4 */
    . += 20;
    *(.text._ZNK4nw4r3lyt13AnimTransform12GetFrameSizeEv)  /* 2424d4 */
    . += 16;
    *(.text._ZN11RestartCube25updatePlayerRestartIdInfoEv)  /* 2424f0 */
    *(.text._ZN12PressureBase17calcAndSetBaseMtxEv)  /* 242548 */
    *(.text._ZN2MR13isPlayerSquatEv)  /* 24256c */
    *(.text._ZNK9NrvKuribo18KuriboNrvNonActive7executeEP5Spine)  /* 242570 */
    . += 40;
    *(.text._ZN17StarPointerLayout7exeHideEv)  /* 2425a0 */
    . += 280;
    *(.text._ZN15CollisionShadow6createERKN9JGeometry5TVec3IfEES4_S4_)  /* 242850 */
    *(.text._ZN5Mario15doExtraServicesEv)  /* 243138 */
    *(.text._Z19JPACalcClrIdxNormalP18JPAEmitterWorkDataP15JPABaseParticle)  /* 243400 */
    . += 44;
    *(.text._ZNK9OceanRing24calcCurrentFlowSpeedRateEf)  /* 243454 */
    . += 32;
    *(.text._ZNK18J3DAnmTransformKey7getKindEv)  /* 243520 */
    *(.text._Z13rvlCalcSinglePK18J3DAnmTransformKeytP10XjointInfobfPN9JGeometry5TVec3IfEES7_PA4_f)  /* 243528 */
    . += 120;
    *(.text._ZN11MarioAccess17getCameraCubeCodeEv)  /* 243968 */
    . += 24;
    *(.text._ZN2MR37isOnGameEventFlagOffAstroDomeGuidanceEv)  /* 243998 */
    . += 8;
    *(.text._ZN16DisplayListMaker12onCurFlagBtpEPK10J3DAnmBase)  /* 2439a8 */
    *(.text._ZN5Scene4initEv)  /* 2439c4 */
    *(.text._ZN2MR20captureScreenIfAllowEPKc)  /* 2439c8 */
    *(.text._ZN9SpaceMine7exeWaitEv)  /* 2439e4 */
    . += 8;
    *(.text._ZN9StarPiece11changeScaleEf)  /* 243bc0 */
    . += 44;
    *(.text._ZN15CameraLocalUtil11recalcUpVecEPN9JGeometry5TVec3IfEERKS2_)  /* 243ca0 */
    *(.text._ZN13BatteryLayout7controlEv)  /* 243ce0 */
    . += 8;
    *(.text._ZNK14FlexibleSphere4drawEv)  /* 243d04 */
    . += 88;
    *(.text._ZN13HanachanParts17calcAndSetBaseMtxEv)  /* 243e08 */
    . = ALIGN(8192);
    *(.text._ZN14StarPieceGroup7exeFlowEv)  /* 244000 */
    . += 16;
    *(.text._ZNK16NrvTsukidashikun21TsukidashikunNrvRelax7executeEP5Spine)  /* 2440d4 */
    . += 8;
    *(.text._ZNK10NrvPenguin14PenguinNrvDive7executeEP5Spine)  /* 244108 */
    *(.text._ZN4nw4r2ut10CharWriter10PrintGlyphEfffRKNS0_5GlyphE)  /* 244110 */
    . += 76;
    *(.text._ZN12_GLOBAL__N_1L15makeTextureRoomEv)  /* 24464c */
    . += 56;
    *(.text._ZN2MR22getLayoutMessageDirectEPKc)  /* 2446f4 */
    *(.text.fmodf)  /* 244720 */
    *(.text._ZNK24CameraShakePatternSingly5isEndEv)  /* 244794 */
    *(.text._ZN2MR16isPlayerDamagingEv)  /* 2447a8 */
    . += 8;
    *(.text._ZNK5Mario13getGravityVecEv)  /* 2447c0 */
    *(.text.PSVECAdd)  /* 244800 */
    . += 8;
    *(.text._ZN10MarioActor13updateRealMtxEv)  /* 24483c */
    . += 64;
    *(.text._ZN2MR26getCurrentDemoPartNameMainEPKc)  /* 244ca0 */
    *(.text._ZN2MR12setBaseTRMtxEP9LiveActorRKN9JGeometry10TPosition3INS2_9TMatrix34INS2_10SMatrix34CIfEEEEEE)  /* 244ca4 */
    . += 228;
    *(.text._ZN9BvaPlayer4calcEv)  /* 244da4 */
    *(.text._ZN2MR16startEventCameraEPK15ActorCameraInfoPKcRK15CameraTargetArgl)  /* 244e2c */
    . += 20;
    *(.text._ZN10MarioActor7endRushEPK11RushEndInfo)  /* 244e78 */
    . += 1880;
    *(.text._ZN15MapPartsRotator9exeRotateEv)  /* 245e48 */
    . = ALIGN(8192);
    *(.text._ZN2MR23calcNerveEaseInOutValueEPK9LiveActorlff)  /* 246000 */
    . += 24;
    *(.text._ZN5Metbo12exeNonActiveEv)  /* 2460a4 */
    *(.text._ZN10DrawBuffer3addEPK9LiveActor)  /* 246168 */
    . += 8;
    *(.text._ZNK10MarioActor11getFrontVecEPN9JGeometry5TVec3IfEE)  /* 246200 */
    . += 44;
    *(.text._ZN18AudRhythmSeqParser14execNoteOnMidiEP8JASTrackmmm)  /* 24624c */
    . += 68;
    *(.text._ZNK15DrawBufferGroup7drawOpaEv)  /* 246464 */
    *(.text._ZN14JASCallbackMgr8callbackEv)  /* 2464c4 */
    . += 440;
    *(.text._ZN25GameSystemSceneController11updateSceneEv)  /* 2466c0 */
    . += 40;
    *(.text.BufInfo_Init)  /* 246784 */
    . += 12;
    *(.text._ZN21ActorPadAndCameraCtrl13updateInfoBckEv.part.0)  /* 2467b4 */
    . += 60;
    *(.text._ZNK13NrvMarioActor17MarioActorNrvWait7executeEP5Spine)  /* 246850 */
    . += 4;
    *(.text._ZNK12TalkDirector15isNormalTalkingEv)  /* 24685c */
    *(.text._ZN6TDDraw17setDirectCullModeEh)  /* 246880 */
    . += 4;
    *(.text._ZN20ParticleDrawExecutor8initDrawEv)  /* 246894 */
    . += 4;
    *(.text._ZN10JUTTexture4loadE11_GXTexMapID)  /* 24689c */
    *(.text._ZN10GameSystem21updateSceneControllerEv)  /* 2468a0 */
    . += 68;
    *(.text._ZN2MR14isFloorPolygonERKN9JGeometry5TVec3IfEES4_)  /* 2469e4 */
    . += 36;
    *(.text._ZN12EffectSystem13createEmitterEthh)  /* 246aa4 */
    *(.text._ZN2MR11isOnSwitchBEPK9LiveActor)  /* 246b2c */
    *(.text._ZN2MR28isStarPointerInScreenAnyPortEPl)  /* 246b34 */
    . += 16;
    *(.text._ZN16CameraFixedPoint4calcEv)  /* 246b9c */
    . += 740;
    *(.text._ZNK10MarioActor20getNearestJumpTargetEv)  /* 247264 */
    . += 108;
    *(.text._Z23JPADrawParticleCallBackP18JPAEmitterWorkDataP15JPABaseParticle)  /* 247448 */
    . += 40;
    *(.text._ZN9LotusLeaf7exeWaitEv)  /* 2474b0 */
    *(.text._ZN2MR19isBindedGroundBrakeEPK9LiveActor)  /* 247500 */
    . += 64;
    *(.text._ZN2MR13calcNerveRateEPK9LiveActorll)  /* 2475b0 */
    . += 24;
    *(.text._ZN5Mario25doSpinPunchAroundPolygonsEv)  /* 247628 */
    *(.text._ZNK21ClippingActorInfoList10findOrNoneEPK9LiveActor)  /* 2477e0 */
    . += 12;
    *(.text._ZN12StringSpider8calcAnimEv)  /* 247824 */
    . += 24;
    *(.text.hostVLog)  /* 247868 */
    . = ALIGN(8192);
    *(.text._ZN2MR29executeRequirementConnectDrawEv)  /* 248000 */
    . += 36;
    *(.text._ZN5Mario20checkAndTryForceJumpEv)  /* 2480a4 */
    . += 16;
    *(.text._free_r)  /* 248438 */
    *(.text._ZN13CameraContext10setViewMtxERKN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEEbbRKNS0_5TVec3IfEE)  /* 24874c */
    . += 12;
    *(.text._ZNK12ModelManager12isBtpPlayingEPKc)  /* 2487a4 */
    *(.text._ZN13CollisionArea8movementEv)  /* 2487ac */
    . += 64;
    *(.text._ZN2MR16addTransMtxLocalEPA4_fRKN9JGeometry5TVec3IfEE)  /* 248a70 */
    . += 40;
    *(.text._ZN13SwitchWatcher8movementEv)  /* 248b20 */
    . += 224;
    *(.text._ZN12EffectKeeper15updateFloorCodeEv)  /* 248ca0 */
    . += 44;
    *(.text._ZN2MR15turnQuatZDirRadEPN9JGeometry6TQuat4IfEERKS2_RKNS0_5TVec3IfEEf)  /* 248d44 */
    . += 8;
    *(.text.PSQUATMultiply)  /* 248dcc */
    *(.text._ZNK12NrvGameScene24GameSceneScenarioStarter7executeEP5Spine)  /* 248e40 */
    *(.text._ZNK14ActorLightCtrl11isSameLightEPKS_)  /* 248e50 */
    . += 4;
    *(.text._ZN12MultiEmitter21playEmitterOffClippedEv)  /* 248e78 */
    . += 64;
    *(.text._ZN2MR19isNullOrEmptyStringEPKc)  /* 248f88 */
    . += 4;
    *(.text._ZN21JointControlDelegatorI7KoteBugE15calcJointMatrixEPN9JGeometry10TPosition3INS2_9TMatrix34INS2_10SMatrix34CIfEEEEEERK19JointControllerInfo)  /* 248fa4 */
    *(.text._ZN13ChooChooTrain7controlEv)  /* 249004 */
    . += 8;
    *(.text._Z13rvlTevCompileRK10RvlTevDescR13RvlTevProgram)  /* 249228 */
    *(.text._Z19rvlNativeViewToClipPm)  /* 249ee4 */
    . = ALIGN(8192);
    *(.text._Z20JPACalcChildAlphaOutP18JPAEmitterWorkDataP15JPABaseParticle)  /* 24a000 */
    . += 28;
    *(.text._ZNK10MarioActor12isJumpRisingEv)  /* 24a064 */
    . += 4;
    *(.text._ZN12_GLOBAL__N_1L6searchEP16KCollisionServerP4FxyzffbmPP12KC_PrismDataPfPhf)  /* 24a080 */
    *(.text._ZNK16KCollisionServer6getPosEPK12KC_PrismDatai)  /* 24a9dc */
    . += 36;
    *(.text._ZN8BasaBasa12exeQuickTurnEv)  /* 24ab64 */
    . += 112;
    *(.text._ZN3Air6exeOutEv)  /* 24ac6c */
    . += 80;
    *(.text._ZNK19SpinDriverShootPath13calcDirectionEPN9JGeometry5TVec3IfEEff)  /* 24adc0 */
    . += 16;
    *(.text._ZN9HitSensor16validateBySystemEv)  /* 24ae80 */
    . += 4;
    *(.text._Z17JPAGetYZRotateMtxssPA4_f)  /* 24aee0 */
    *(.text._ZNK30FloaterFloatingForceTypeNormal15updateHostTransEPN9JGeometry5TVec3IfEE)  /* 24af60 */
    . += 24;
    *(.text._ZNK20GalaxyStatusAccessor20getActivePowerStarIdEl)  /* 24afb0 */
    . += 12;
    *(.text._ZN8PunchBox17calcAndSetBaseMtxEv)  /* 24afec */
    *(.text._ZN21BlueStarCupsulePlanet10endClippedEv)  /* 24b03c */
    . += 12;
    *(.text._ZL13isCeilingFreePK5Mario)  /* 24b068 */
    . += 96;
    *(.text.OSGetCurrentThread)  /* 24b280 */
    *(.text.__wrap__ZN9LiveActor8calcAnimEv)  /* 24b290 */
    *(.text._ZN2MR19turnMtxToXDirDegreeEPN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEERKNS0_5TVec3IfEEf)  /* 24b310 */
    . += 1072;
    *(.text._ZN17AudRhythmMeSystem6updateEv)  /* 24b820 */
    *(.text._ZN8AudMeMgr10freeDeadMeEv)  /* 24b870 */
    . += 16;
    *(.text._Z21rvlNativePacketInViewP14J3DShapePacket)  /* 24b900 */
    *(.text._ZN7KoteBug13exeNoCalcWaitEv)  /* 24bb5c */
    . += 16;
    *(.text._ZN2MR11calcGravityEP9LiveActor)  /* 24bbec */
    *(.text._ZN12PressureBase7exeWaitEv)  /* 24bc44 */
    *(.text._ZN12PenguinRacer7controlEv)  /* 24bcac */
    . += 24;
    *(.text.hostDebugNative)  /* 24bd84 */
    *(.text._Z20rvlNativeLoadedLightv)  /* 24bd94 */
    *(.text._ZN6Camera10setZoneMtxEl)  /* 24bda4 */
    . += 20;
    *(.text._ZNK17ClippingActorInfo14isJudgedToClipEv)  /* 24beb4 */
    *(.text._ZN2MR17isDeviceFreeStyleEPK10KPADStatus)  /* 24bf00 */
    . = ALIGN(8192);
    *(.text.C_QUATMtx)  /* 24c000 */
    *(.text._ZN2MR14getScreenWidthEv)  /* 24c1c0 */
    *(.text._ZN2MR11isFirstStepEPK13NerveExecutor)  /* 24c1d8 */
    *(.text._ZN2MR17isEqualStringCaseEPKcS1_)  /* 24c1ec */
    . += 36;
    *(.text.sbrk)  /* 24c224 */
    . += 28;
    *(.text._ZN16ShadowController16offCalcCollisionEv)  /* 24c260 */
    . += 8;
    *(.text._ZN11MarioModule15stopEffectForceEPKc)  /* 24c274 */
    . += 4;
    *(.text._ZN15CollisionShadow10setViewMtxERKN9JGeometry5TVec3IfEE)  /* 24c280 */
    . += 32;
    *(.text._ZNK12AreaFormCube10isInVolumeERKN9JGeometry5TVec3IfEE)  /* 24c480 */
    *(.text._ZN2MR12getPlayerPosEv)  /* 24c5c0 */
    *(.text._ZNK7AreaObj10isInVolumeERKN9JGeometry5TVec3IfEE)  /* 24c5d0 */
    *(.text._ZN2MR19getAreaObjContainerEv)  /* 24c604 */
    *(.text._ZNK13CameraContext13getInvViewMtxEv)  /* 24c618 */
    *(.text.lflush)  /* 24c620 */
    . += 12;
    *(.text._ZN15HitSensorKeeper8validateEv)  /* 24c664 */
    . += 4;
    *(.text._ZNK12NrvItemBlock19ItemBlockNrvStandby7executeEP5Spine)  /* 24c6a4 */
    . += 12;
    *(.text._ZN23CounterLayoutController7controlEv)  /* 24c6e0 */
    *(.text._ZN2MR22testCorePadTriggerDownEl)  /* 24c6ec */
    *(.text._ZN11MarioAccess19getGroundingPolygonEm)  /* 24c700 */
    . += 28;
    *(.text._ZN2MR19getZonePlacementMtxERK12JMapInfoIter)  /* 24c7bc */
    . += 16;
    *(.text._ZNK17VolumeModelDrawer4drawEv)  /* 24c7f0 */
    . += 36;
    *(.text._ZN2MR8reinitGXEv)  /* 24ca20 */
    . += 4;
    *(.text._ZN12CategoryList7drawXluEN2MR14DrawBufferTypeE)  /* 24ca28 */
    . += 16;
    *(.text._ZN2MR14updateMaterialEP9LiveActor)  /* 24ca90 */
    . += 36;
    *(.text._ZN10PlantGroup7controlEv)  /* 24cac0 */
    . += 60;
    *(.text._ZNK21NrvBigBubbleGenerator30BigBubbleGeneratorNrvNonActive7executeEP5Spine)  /* 24cc04 */
    . += 52;
    *(.text._ZN12_GLOBAL__N_1L10viewToClipEv)  /* 24cc84 */
    . += 28;
    *(.text._ZN11PackunPetit11tryDPDSwoonEv)  /* 24cddc */
    . += 36;
    *(.text._Z10JPACalcPrmP18JPAEmitterWorkDataP15JPABaseParticle)  /* 24cee0 */
    . += 40;
    *(.text._Z25rvlNativeProjectionScaleYv)  /* 24cf28 */
    . += 8;
    *(.text._ZN11MapObjActor19tryDeleteWaitEffectEv)  /* 24cf60 */
    *(.text._ZN10MarioActor13calcCenterPosEv)  /* 24d004 */
    . += 208;
    *(.text._ZNK10MarioActor13isRequestJumpEv)  /* 24d264 */
    . += 40;
    *(.text._ZN6JPA3DS8setExTexEbb)  /* 24d2c8 */
    *(.text._ZN17PhantomShipBridge8calcAnimEv)  /* 24d35c */
    . += 32;
    *(.text._ZN4nw4r2ut10CharWriter11SetFontSizeEff)  /* 24d3a0 */
    . += 124;
    *(.text._ZN8JASProbe4stopEl)  /* 24d488 */
    *(.text.C3D_FrameDrawOn)  /* 24d4a8 */
    . += 16;
    *(.text._ZN2MR21setupShadowVolumeDrawEv)  /* 24d500 */
    . += 64;
    *(.text._ZN14J2DGrafContext10setScissorEv)  /* 24d57c */
    *(.text._ZN12JointRumbler6updateEv)  /* 24d94c */
    . += 16;
    *(.text._ZN5Spine8setNerveEPK5Nerve)  /* 24da14 */
    . += 16;
    *(.text._ZN14CollisionParts14makeEqualScaleEPA4_f)  /* 24da70 */
    . += 124;
    *(.text._ZN17LensFlareDirector12controlFlareElb)  /* 24dc74 */
    . = ALIGN(8192);
    *(.text._Z15rvlGatherAroundRKN9JGeometry5TVec3IfEE)  /* 24e000 */
    . = ALIGN(8192);
    *(.text._ZN15CameraLocalUtil6setPosEP6CameraRKN9JGeometry5TVec3IfEE)  /* 250000 */
    . += 24;
    *(.text._ZNK11NrvKabokuri15KabokuriNrvWalk7executeEP5Spine)  /* 250038 */
    *(.text.PSMTXInverse)  /* 250040 */
    . += 36;
    *(.text._ZN11MarioModule15changeAnimationEPKcS1_)  /* 2501c4 */
    . += 32;
    *(.text.textureFormat)  /* 250240 */
    . += 16;
    *(.text._ZN14CameraDirector13createViewMtxEv)  /* 250304 */
    *(.text.PSVECDistance)  /* 250368 */
    . += 48;
    *(.text.osTickCounterRead)  /* 2503d0 */
    . += 24;
    *(.text._ZN2MR39tryTalkNearPlayerAndStartMoveTalkActionEP8NPCActor)  /* 250420 */
    . += 4;
    *(.text.__wrap__ZN26CollisionCategorizedKeeper28checkStrikeBallWithThicknessERKN9JGeometry5TVec3IfEEffPK24CollisionPartsFilterBasePK18TriangleFilterBase)  /* 25043c */
    . += 276;
    *(.text._ZN9LiveActor16calcViewAndEntryEv)  /* 2507a4 */
    *(.text._ZN4WPad6updateEv)  /* 2507c0 */
    *(.text._ZN16JAUSoundAnimator10ageSounds_Ev)  /* 250840 */
    . += 8;
    *(.text._ZN9RailRider8setCoordEf)  /* 2508ec */
    . += 44;
    *(.text._ZNK24NrvCounterLayoutAppearer28CounterLayoutAppearerNrvHide7executeEP5Spine)  /* 250940 */
    *(.text._ZN21CounterLayoutAppearer6updateEv)  /* 250944 */
    *(.text._ZNK26NrvCounterLayoutController38CounterLayoutControllerNrvPlayerMoving7executeEP5Spine)  /* 250948 */
    *(.text._ZNK14NrvMeterLayout18MeterLayoutNrvWait7executeEP5Spine)  /* 250950 */
    *(.text._ZN18CountUpPaneRumbler6updateEv)  /* 250958 */
    *(.text._ZNK15TalkMessageCtrl13inMessageAreaEv)  /* 250980 */
    . += 76;
    *(.text._ZNK15HitSensorKeeper16getNthSensorInfoEi)  /* 250a44 */
    *(.text._ZN2MR11isValidDrawEPK9LiveActor)  /* 250a50 */
    . += 36;
    *(.text._ZN2MR10isExistBtpEPK9LiveActorPKc)  /* 250a9c */
    . += 20;
    *(.text.strlen)  /* 250b18 */
    . += 128;
    *(.text._ZNK18CameraTargetPlayer15isCameraStateOnEm)  /* 250c24 */
    *(.text._ZN15CameraLocalUtil7getFovyEPK6Camera)  /* 250c2c */
    *(.text._ZN15CameraLocalUtil25testCameraPadTriggerResetEv)  /* 250c38 */
    *(.text._ZNK14AstroEffectObj14isSyncClippingEv)  /* 250c5c */
    . += 8;
    *(.text._ZN13MessageSystem19getSceneMessageDataEv)  /* 250c6c */
    . += 8;
    *(.text._ZNK16WPadReadDataInfo19getValidStatusCountEv)  /* 250c88 */
    *(.text._ZNK11WPadPointer18getEnablePastCountEv)  /* 250c90 */
    *(.text._ZN2MR27isStarPointerModeHomeButtonEv)  /* 250c98 */
    . += 20;
    *(.text._ZNK19LightZoneDataHolder26getAreaLightNameInZoneDataERK11ZoneLightID)  /* 250cd8 */
    . += 8;
    *(.text._ZNK15ParticleEmitter20isContinuousParticleEv)  /* 250d44 */
    *(.text._ZNK13SingleEmitter9isOneTimeEv)  /* 250d5c */
    *(.text._ZN2MR16blendQuatUpFrontEPN9JGeometry6TQuat4IfEERKNS0_5TVec3IfEES7_ff)  /* 250d90 */
    . += 128;
    *(.text._ZN7AudWrap9getSystemEv)  /* 250e20 */
    *(.text._ZN14AudSoundObject11isPlayingIDE10JAISoundID)  /* 250e30 */
    . += 4;
    *(.text._ZN9StarPiece12startClippedEv)  /* 250e64 */
    . += 32;
    *(.text._ZN9JASDriver9updateDSPEv)  /* 250ee0 */
    . += 76;
    *(.text._ZN14GCaptureTarget15emitNerveEffectEv)  /* 251020 */
    . += 24;
    *(.text._ZNK24GameDataAllGalaxyStorage23calcCurrentPowerStarNumEv)  /* 251158 */
    . += 40;
    *(.text._ZNK10BezierRail28calcCurrentRailCtrlPointIterEP12JMapInfoIterfb)  /* 2511e8 */
    *(.text._ZNK10BezierRail14getTotalLengthEv)  /* 25120c */
    . += 32;
    *(.text._ZN2MR11isWipeBlankEv)  /* 251240 */
    . += 8;
    *(.text._ZN2MR11isBckLoopedEPK9LiveActor)  /* 251260 */
    . += 36;
    *(.text._ZN13HipDropSwitch8calcAnimEv)  /* 2512a0 */
    . += 48;
    *(.text._ZN13HashSortTable6searchEmPm)  /* 2513c8 */
    *(.text._ZN14AudSoundObject15setCutoffToPortEP14JAISoundHandle10JAISoundID.part.0)  /* 251454 */
    . += 32;
    *(.text._ZNK13NrvKuriboMini19KuriboMiniNrvWander7executeEP5Spine)  /* 2515a0 */
    . += 12;
    *(.text._ZNK21WalkerStateFindPlayer15isInSightPlayerEv)  /* 2515b4 */
    . += 4;
    *(.text._ZN15StageSwitchCtrl9onSwitchBEv)  /* 2515c4 */
    *(.text._ZNK19BigBubbleCameraArea10isInVolumeERKN9JGeometry5TVec3IfEE)  /* 2515cc */
    . += 20;
    *(.text._ZN2MR31calcDistanceHorizonToCurrentPosEPK9LiveActor)  /* 251608 */
    . += 4;
    *(.text._ZN10XanimeCore8doFreezeEv)  /* 251684 */
    . += 12;
    *(.text._ZN2MR13setPaneRotateEPK11LayoutActorfffPKc)  /* 2516a4 */
    . += 8;
    *(.text._ZN8JASTrack7seqMainEv)  /* 251708 */
    . += 32;
    *(.text._ZN12PlayerSeArea8movementEv)  /* 251c10 */
    . += 12;
    *(.text._ZN12DemoFunction26getCurrentDemoPartNameMainEPKc)  /* 251c70 */
    *(.text._ZN2MR11isTalkEntryEPK15TalkMessageCtrl)  /* 251cac */
    . += 8;
    *(.text._ZN18CameraTargetPlayer8movementEv)  /* 251cc8 */
    *(.text._Z20rvlNativeSetViewportPA4_KfPS_PKt)  /* 251e84 */
    . = ALIGN(8192);
    *(.text._ZN13CameraManGame16keepAwayWatchPosEPN9JGeometry5TVec3IfEERKS2_)  /* 252000 */
    *(.text._ZNK12_GLOBAL__N_133SaveDataHandleSequenceNoOperation7executeEP5Spine)  /* 252140 */
    . += 4;
    *(.text._ZNK12_GLOBAL__N_125StorySequenceExecutorIdle7executeEP5Spine)  /* 252158 */
    . += 12;
    *(.text._ZNK17NrvBeeFlowerHover21BeeFlowerHoverNrvWait7executeEP5Spine)  /* 252168 */
    . += 4;
    *(.text._ZNK15CameraTargetMtx16getGravityVectorEv)  /* 25219c */
    . += 4;
    *(.text._ZN2MR16restrictVelocityEP9LiveActorf)  /* 2521a8 */
    . += 76;
    *(.text._ZN17ClipAreaDropLaser7exeMoveEv)  /* 252260 */
    . += 20;
    *(.text._ZN15MapPartsRotator15updateRotateMtxENS_8AxisTypeEf)  /* 252410 */
    . += 68;
    *(.text._ZN8BasaBasa15controlVelocityEv)  /* 2526a0 */
    . += 12;
    *(.text._ZN4nw4r3lyt12_GLOBAL__N_1L13GetLBTexCoordEPNS_4math4VEC2ERKNS0_4SizeES7_h.isra.0)  /* 252920 */
    . += 8;
    *(.text._ZN2MR10getBrkCtrlEPK9LiveActor)  /* 252a20 */
    *(.text._ZNK13NrvPlayerLeft17PlayerLeftNrvHide7executeEP5Spine)  /* 252a28 */
    *(.text._ZN5Mario19updateWallFloorCodeEv)  /* 252a70 */
    . += 16;
    *(.text._ZN15AudBgmConductor21movementPinchEventBgmEv)  /* 252b10 */
    . += 64;
    *(.text.__wrap__ZNK21AudSoundNameConverter10getSoundIDEPKcm)  /* 252c64 */
    *(.text._ZN8NPCActor12turnToPlayerEfff)  /* 252d48 */
    . += 24;
    *(.text._Z14JPADrawStripeXP18JPAEmitterWorkData)  /* 252e84 */
    . += 2972;
    *(.text._ZNK12_GLOBAL__N_121LensFlareModelNrvShow7executeEP5Spine)  /* 253f28 */
    . = ALIGN(8192);
    *(.text._ZN9TalkPeekZ16drawSyncCallbackEt)  /* 254000 */
    *(.text._ZN2MR30addVelocityKeepHeightUseShadowEP9LiveActorffffPKc)  /* 2541a8 */
    . += 8;
    *(.text._ZN23CamTranslatorFixedPoint8setParamEPK16CameraParamChunk)  /* 254268 */
    . += 4;
    *(.text._ZN2MR18copyJointAnimationEP9LiveActorPKS0_)  /* 254280 */
    . += 12;
    *(.text.hostDebugGpuKick)  /* 2542e0 */
    *(.text._ZN7AudWrap11getSceneMgrEv)  /* 2542f0 */
    . += 4;
    *(.text._ZN5Mario8execTaskEv)  /* 254308 */
    *(.text._ZN12JPAFieldSpin4calcEP18JPAEmitterWorkDataP13JPAFieldBlockP15JPABaseParticle)  /* 254360 */
    *(.text.__wrap_gspSubmitGxCommand)  /* 254428 */
    . += 108;
    *(.text._ZNK15StageSwitchCtrl19isValidSwitchAppearEv)  /* 254520 */
    . += 16;
    *(.text._ZN18AudMeTrackCallback8callbackEll)  /* 254540 */
    . += 20;
    *(.text._ZNK9SwingRope4drawEv)  /* 254568 */
    *(.text._ZN2MR19updateHitSensorsAllEP9LiveActor)  /* 2545e4 */
    *(.text._ZN10PartsModel16calcViewAndEntryEv)  /* 2545ec */
    . += 36;
    *(.text._ZL15basePlaneTypeXZPA4_fff)  /* 254620 */
    . += 20;
    *(.text._ZN2MR35tryTalkNearPlayerAndStartTalkActionEP8NPCActor)  /* 254680 */
    . += 12;
    *(.text.linearMemAlign)  /* 2546a4 */
    . += 12;
    *(.text._ZN13GameDataConst27getPowerStarNumToOpenGalaxyEPKc)  /* 2547dc */
    . += 4;
    *(.text._ZNK10DrawBuffer7drawOpaEv)  /* 254870 */
    . += 68;
    *(.text._ZN5Mario16beeMarioOnGroundEv)  /* 254928 */
    *(.text._ZN15JPABaseParticle6init_pEP18JPAEmitterWorkData)  /* 2549a8 */
    . += 24;
    *(.text._ZN16CameraFixedThere11updateUpVecERKN9JGeometry5TVec3IfEE)  /* 255064 */
    . += 16;
    *(.text._ZN2MR27isRegisteredDemoActionNerveEPK9LiveActor)  /* 255228 */
    *(.text._ZN10MarioActor11calcHeadPosEv)  /* 25522c */
    . += 48;
    *(.text._ZN13BrightObjBase12checkVisibleEPNS_8CheckArgERKN9JGeometry5TVec3IfEERKNS2_10TPosition3INS2_9TMatrix34INS2_10SMatrix34CIfEEEEEERKNS2_12TProjection3INS2_9TMatrix44INS2_10SMatrix44CIfEEEEEE)  /* 2552c0 */
    *(.text._ZN12GravityLight7controlEv)  /* 25542c */
    . += 52;
    *(.text._ZN13SingleEmitter6unlinkEv)  /* 255608 */
    . += 344;
    *(.text._ZN10MarioActor14receiveMsgPushEP9HitSensorS1_)  /* 255780 */
    . += 32;
    *(.text._ZN2MR34calcVelocityAreaOrRailMoveOnGroundEPN9JGeometry5TVec3IfEEPK9LiveActor)  /* 255b50 */
    . += 36;
    *(.text._ZN2MR12deleteEffectEP9LiveActorPKc)  /* 255be4 */
    . += 8;
    *(.text._ZN14ActorLightCtrl16updateLightBlendEv)  /* 255bf4 */
    . += 36;
    *(.text._ZNK10BezierRail13calcDirectionEPN9JGeometry5TVec3IfEEf)  /* 255d50 */
    . += 16;
    *(.text._ZN19CameraHeightArrange11arrangeVPanEv)  /* 255da4 */
    . += 88;
    *(.text._ZN15J3DMtxCalcNoAnmI27J3DMtxCalcCalcTransformMaya24J3DMtxCalcJ3DSysInitMayaE4calcEv)  /* 255f2c */
    . += 432;
    *(.text._ZN12_GLOBAL__N_1L6runJobEPv)  /* 2560f0 */
    . += 284;
    *(.text._ZNK24NrvLavaHomeSeesawRotator12HostTypeStay7executeEP5Spine)  /* 2577a4 */
    . += 12;
    *(.text._ZN20ImageEffectStateImpl16StateBloomNormal13setIntensity2Eh)  /* 257840 */
    *(.text._ZNK10NrvSurfRay20SurfRayNrvWaitPlayer7executeEP5Spine)  /* 257848 */
    . += 20;
    *(.text._ZN6Teresa7controlEv)  /* 257864 */
    . += 48;
    *(.text._ZN9JGeometry6TQuat4IfE5slerpERKS1_f)  /* 2579b0 */
    . += 12;
    *(.text._ZN8JMapInfo6attachEPKv)  /* 257c34 */
    *(.text._ZN10MarioActor16updateCameraInfoEv)  /* 257c4c */
    . += 20;
    *(.text._ZNK16CameraParamChunk13isAntiBlurOffEv)  /* 257de0 */
    *(.text._ZN15CameraLocalUtil11getWatchPosEPK9CameraMan)  /* 257df0 */
    *(.text._ZNK15NrvElectricRail19ElectricRailNrvWait7executeEP5Spine)  /* 257dfc */
    . += 24;
    *(.text._ZNK13MatrixControl14getValueOrNoneEPKchPh)  /* 257e4c */
    *(.text._ZN18JAISoundParamsMove9movePitchEfm)  /* 257ea4 */
    . += 48;
    *(.text._ZN2MR14isSensorMapObjEPK9HitSensor)  /* 257f04 */
    . = ALIGN(8192);
    *(.text._ZN18RosettaPictureBook7controlEv)  /* 258000 */
    *(.text._ZN2MR36isGalaxyRedCometAppearInCurrentStageEv)  /* 25800c */
    . += 12;
    *(.text._ZNK11MarioModule11getFrontVecEv)  /* 258024 */
    . += 12;
    *(.text._ZN5Mario19checkForceGroundingEv)  /* 258040 */
    . += 36;
    *(.text._Balloc)  /* 2584ac */
    . += 20;
    *(.text._ZN2MR23calcGravityVectorOrZeroEPK9LiveActorPN9JGeometry5TVec3IfEEP11GravityInfom)  /* 258548 */
    . += 44;
    *(.text.OSSleepThread)  /* 2585c4 */
    . += 68;
    *(.text._ZN13KoopaFunction14getKoopaPlanetEP5Koopa)  /* 258708 */
    . += 16;
    *(.text._ZN2MR21turnDirectionToTargetEPK9LiveActorPN9JGeometry5TVec3IfEERKS5_f)  /* 258724 */
    . += 12;
    *(.text.setChangedRows)  /* 258784 */
    . += 100;
    *(.text._ZN14CameraDirector15setTargetPlayerEPK10MarioActor)  /* 258844 */
    *(.text._ZN5Mario8stopJumpEv)  /* 25884c */
    *(.text._ZN2MR15isNormalBloomOnEv)  /* 258944 */
    *libctru.a:vram.o(.text._ZL21addrMapNodeComparatorPK11rbtree_nodeS1_)  /* 258978 */
    . += 20;
    *(.text._ZNK9EyeBeamer4drawEv)  /* 2589b0 */
    . += 36;
    *(.text._ZNK10MarioActor4drawEv)  /* 2589e4 */
    . += 60;
    *(.text._ZNK14BezierRailPart9getLengthEffi)  /* 258ad0 */
    . += 928;
    *(.text._ZN11MarioEffect12doCubeEffectEv)  /* 2590d0 */
    *(.text._ZN5Mario17checkLockOnHomingEv)  /* 259224 */
    . += 72;
    *(.text._ZN2MR11isTalkStartEPK15TalkMessageCtrl)  /* 259300 */
    *(.text._ZN2MR24isPowerStarGetDemoActiveEv)  /* 259304 */
    *(.text._ZNK10MarioActor19isEnableNerveChangeEv)  /* 259308 */
    . += 52;
    *(.text._ZN2MR18isGroundCodeDamageEPK8Triangle)  /* 25936c */
    . += 24;
    *(.text._ZN10MarioState4procEm)  /* 2593cc */
    . += 224;
    *(.text._ZN14TalkTextFormer13updateTalkingEv)  /* 259550 */
    *(.text._ZN2MR16getPurpleCoinNumEv)  /* 25955c */
    . += 52;
    *(.text._ZN13HanachanParts12attackSensorEP9HitSensorS1_)  /* 2595a8 */
    *(.text._ZN20PlayerActionGuidance7controlEv)  /* 259748 */
    . += 52;
    *(.text._ZNK13NrvCameraInfo17CameraInfoNrvHide7executeEP5Spine)  /* 2598c0 */
    . += 8;
    *(.text._Z18nw4cChannelsUpdatev)  /* 2598ec */
    . += 300;
    *(.text._ZNK15StageSwitchCtrl11isOnSwitchAEv)  /* 259de4 */
    . += 4;
    *(.text._ZN2MR22getMapPartsArgStopTimeEPlPK9LiveActor)  /* 259df0 */
    *(.text._ZNK14WipeHolderBase7isCloseEv)  /* 259e00 */
    . += 16;
    *(.text._ZNK5Mario10isSwimmingEv)  /* 259e20 */
    *(.text._ZN7JGadget11getHashCodeEPKc)  /* 259e48 */
    *(.text._ZNK8JMapInfo12getValueTypeEPKc)  /* 259e7c */
    *(.text._ZN2MR17getRailCoordSpeedEPK9LiveActor)  /* 259ef0 */
    *(.text._ZN2MR14validateShadowEP9LiveActorPKc)  /* 259efc */
    *(.text._ZNK11MarioModule18isPlayerModeHopperEv)  /* 259f44 */
    *(.text._ZNK18CameraWonderPlanet15isEnableToResetEv)  /* 259f60 */
    . = ALIGN(8192);
    *(.text._ZN2MR13onDiffFlagBrkEPmPK15J3DAnmTevRegKeyPKc)  /* 25a000 */
    *(.text._ZN2MR10setBrkRateEPK9LiveActorf)  /* 25a00c */
    . += 32;
    *(.text._ZN6Kanina17calcAndSetBaseMtxEv)  /* 25a050 */
    . += 384;
    *(.text._ZN9OceanBowl8movementEv)  /* 25a688 */
    . += 96;
    *(.text._ZN2MR28calcMovingDirectionAlongRailEP9LiveActorPN9JGeometry5TVec3IfEERKS4_fbPb)  /* 25a9d8 */
    *(.text._ZN14DemoWipeKeeper11executeTypeEPK12DemoWipeInfo)  /* 25ab90 */
    . += 12;
    *(.text._ZN13EventFunction17isStartCometEventEPKc)  /* 25ac10 */
    . += 16;
    *(.text._ZNK14NrvAstroMapObj18AstroMapObjNrvDead7executeEP5Spine)  /* 25ac44 */
    *(.text._ZN6JPA3DS11setIndirectEPKfa)  /* 25ac4c */
    . += 40;
    *(.text._ZN14LensFlareModel6updateEbb)  /* 25ad10 */
    *(.text._ZN16MultiEventCamera12changeTargetERK15CameraTargetArg)  /* 25adf8 */
    . += 20;
    *(.text._ZN2MR24turnDirectionAndGravityHEPN9JGeometry6TQuat4IfEEPK9LiveActorRKNS0_5TVec3IfEEff)  /* 25ae60 */
    . += 4;
    *(.text._ZN19WalkerStateFunction15isInSightPlayerEPK9LiveActorRKN9JGeometry5TVec3IfEEPK16WalkerStateParam)  /* 25b02c */
    . += 8;
    *(.text._ZNK4Rock11calcBaseMtxEPN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEE)  /* 25b044 */
    *(.text._Z23JPADrawEmitterCallBackBP18JPAEmitterWorkData)  /* 25b28c */
    . += 12;
    *(.text._ZNK13MatrixControl12getBitOrNoneEPKch)  /* 25b2c4 */
    . += 8;
    *(.text._ZN10JASSeqCtrl4initEv)  /* 25b320 */
    . += 60;
    *(.text._ZN11OceanSphere7controlEv)  /* 25b3a0 */
    . += 4;
    *(.text._ZN15ParallelGravity9updateMtxERKN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEE)  /* 25b4ec */
    *(.text._ZN25GameSystemSceneController13calcAnimSceneEv)  /* 25b7a4 */
    *(.text._ZN20ParticleCalcExecutor21movementIgnorePause2DEv)  /* 25b810 */
    . += 24;
    *(.text._ZN2MR22calcAndSetFloatBaseMtxEP8NPCActorf)  /* 25b86c */
    *(.text._ZN2MR18setUpBigBubbleDrawEv)  /* 25b924 */
    . += 16;
    *(.text._ZN15BombHeiLauncher7controlEv)  /* 25b964 */
    *(.text._ZN14JASAudioThread3runEv)  /* 25b978 */
    *(.text.malloc)  /* 25ba80 */
    *(.text.mallinfo)  /* 25bac0 */
    *(.text._ZNK12XanimePlayer21getMainAnimationTransEmPN9JGeometry5TVec3IfEE)  /* 25bae0 */
    . += 32;
    *(.text._Z15DSPReleaseHalt2m)  /* 25bbec */
    *(.text._ZN14CameraDirector8calcPoseEv)  /* 25bc20 */
    . += 136;
    *(.text._ZN10RvlGXDelta11setAmbColorEmhhhh)  /* 25bee4 */
    . = ALIGN(8192);
    *(.text._ZN14CameraManEvent10checkResetEPNS_13ChunkFIFOItemE)  /* 25c000 */
    . += 68;
    *(.text._ZN12CameraHolder13getTranslatorEl)  /* 25c120 */
    *(.text._ZN8JAISeMgr6mixOutEv)  /* 25c12c */
    *(.text.PSMTXMultVecSR)  /* 25c160 */
    *(.text.hostVBlankCount)  /* 25c1c4 */
    . += 24;
    *(.text._ZN10MarioActor16playCommonEffectEPKc)  /* 25c1ec */
    . += 24;
    *(.text._ZN12_GLOBAL__N_1L10findAroundEP16KCollisionServerRK4Fxyzff)  /* 25c718 */
    *(.text._ZN10MarioActor15stopEffectForceEPKc)  /* 25c994 */
    . += 36;
    *(.text._ZN9EyeBeamer12attackSensorEP9HitSensorS1_)  /* 25ca48 */
    . += 8;
    *(.text._ZN21DrawBufferShapeDrawer6removeEPK14J3DShapePacket)  /* 25caa4 */
    . += 12;
    *(.text._ZN12_GLOBAL__N_1L9findFirstERKN9JGeometry5TVec3IfEES4_PS2_P8Triangle)  /* 25cb64 */
    . += 32;
    *(.text._ZN12CameraShaker13shakeVerticalENS_20ESinglyVerticalPowerE)  /* 25d26c */
    *(.text._ZN12MultiEmitter20createOneTimeEmitterEv)  /* 25d298 */
    . += 32;
    *(.text._Z19rvl3DSGetJUTTexturePK10JUTTexture)  /* 25d314 */
    . += 380;
    *(.text._ZN2MR17getAreaObjManagerEPKc)  /* 25dba0 */
    . += 20;
    *(.text._ZN15TrickRabbitSnow15receiveOtherMsgEmP9HitSensorS1_)  /* 25dbd4 */
    *(.text._ZNK9NrvTakobo15HostTypeNrvMove12executeOnEndEP5Spine)  /* 25dcac */
    . += 4;
    *(.text.hostMainLoop)  /* 25dce0 */
    . += 4;
    *(.text._ZN10MarioActor11touchSensorEP9HitSensor)  /* 25dd74 */
    . += 40;
    *(.text._ZN18NameObjExecuteInfo14connectToSceneEv)  /* 25de58 */
    . += 4;
    *(.text._ZN6TDDraw17makeParticleStateER12HostGfxStateP10JUTTextureS3_mPK12HostGfxStagemh)  /* 25decc */
    . = ALIGN(8192);
    *(.text.__wrap__ZN26CollisionCategorizedKeeper15checkStrikeBallERKN9JGeometry5TVec3IfEEfbPK24CollisionPartsFilterBasePK18TriangleFilterBase)  /* 25e000 */
    *(.text._ZN17DummyDisplayModel17calcAndSetBaseMtxEv)  /* 25e2a0 */
    . += 96;
    *(.text._ZN12_GLOBAL__N_1L13computeBoundsEPKhmmRNS_11GroupBoundsE)  /* 25e4e4 */
    *(.text._ZN7MemPool12GetFreeSpaceEv)  /* 25e6f4 */
    . += 96;
    *(.text._ZN9Butterfly13updatePostureEv)  /* 25e784 */
    *(.text._ZN11ValveSwitch7exeWaitEv)  /* 25eaec */
    . += 20;
    *(.text._ZN2MR14orderRotateMtxEsRKN9JGeometry5TVec3IfEEPA4_f)  /* 25eb68 */
    . += 28;
    *(.text.hostVBlankTick)  /* 25ec40 */
    . += 20;
    *(.text._ZN2MR19moveAndTurnToTargetEP9LiveActorRKN9JGeometry5TVec3IfEEffff)  /* 25ec64 */
    . += 28;
    *(.text.__wrap__ZN14CollisionParts9updateMtxEv)  /* 25ed40 */
    . += 108;
    *(.text.renderWorker)  /* 25eea8 */
    . += 8;
    *(.text._ZNK15NrvPenguinRacer19PenguinRacerNrvWait7executeEP5Spine)  /* 25f00c */
    . += 16;
    *(.text._ZN19NameObjListExecutor13addToCalcAnimEP7NameObji)  /* 25f078 */
    *(.text._ZN17JPAEmitterManager21createSimpleEmitterIDERKN9JGeometry5TVec3IfEEthhP18JPAEmitterCallBackP19JPAParticleCallBack)  /* 25f080 */
    . += 64;
    *(.text._ZNK13NrvDeadLeaves17DeadLeavesNrvWait7executeEP5Spine)  /* 25f184 */
    *(.text.__wrap__ZN14CollisionParts11resetAllMtxERKN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEE)  /* 25f188 */
    *(.text._ZNK9LiveActor9getSensorEPKc)  /* 25f1a0 */
    . += 12;
    *(.text._ZNK11OceanSphere10drawSphereEbb)  /* 25f1bc */
    . += 44;
    *(.text._Z13rvlIsLineFreeRKN9JGeometry5TVec3IfEES3_)  /* 25f474 */
    *(.text._ZNK10MarioActor15getGravityRatioEv)  /* 25f9d8 */
    *(.text._ZNK16WPadAcceleration19getPastAccelerationEPN9JGeometry5TVec3IfEEl)  /* 25f9e0 */
    . += 100;
    *(.text._ZN20ExterminationChecker11exeWatchingEv)  /* 25fa9c */
    . += 32;
    *(.text._ZN2MR12calcJ3DModelEP9LiveActor)  /* 25fb64 */
    . += 4;
    *(.text._ZN10DemoRabbit7exeWaitEv)  /* 25fbac */
    . += 20;
    *(.text._ZNK4WPad13getKPadStatusEm)  /* 25fc40 */
    *(.text._ZNK5JMath10TAtanTableILl1024EfE6atan2_Eff)  /* 25fc48 */
    . += 132;
    *(.text._ZNK20NrvAstroDomeBlueStar24AstroDomeBlueStarNrvWait7executeEP5Spine)  /* 25fe94 */
    . += 8;
    *(.text._ZN12J3DJointTree4calcEP12J3DMtxBufferRK3VecRA3_A4_Kf)  /* 25fea4 */
    . = ALIGN(8192);
    *(.text._ZN5Mario15beforeJumping2DEv)  /* 260000 */
    . += 16;
    *(.text._ZNK16NrvRotateMoveObj12HostTypeWait7executeEP5Spine)  /* 260034 */
    . += 44;
    *(.text._ZNK24NrvCounterLayoutAppearer28CounterLayoutAppearerNrvShow7executeEP5Spine)  /* 260064 */
    . += 12;
    *(.text._ZN20MultiEmitterCallBack7executeEP14JPABaseEmitter)  /* 2600c4 */
    . += 128;
    *(.text._ZNK5Mario12isInvincibleEv)  /* 260184 */
    . += 60;
    *(.text._ZN15JPAFieldGravity7prepareEP18JPAEmitterWorkDataP13JPAFieldBlock)  /* 260200 */
    . += 8;
    *(.text._Z17rvlNativeSetDeltaPK10RvlGXDelta)  /* 2602a0 */
    . += 36;
    *(.text._ZN15StarPointerBlur7hideAllEv)  /* 2602e8 */
    . += 36;
    *(.text.GX_DisplayTransfer)  /* 260344 */
    . += 20;
    *(.text._Z16rvlIsConstantBrkPK15J3DAnmTevRegKey)  /* 2603cc */
    . += 20;
    *(.text._ZNK5Unizo17isEnablePointBindEv)  /* 260524 */
    . += 44;
    *(.text._ZN12EffectKeeper9changeBckEv)  /* 2605e0 */
    . += 152;
    *(.text._ZN10JumpBeamer7exeHideEv)  /* 260688 */
    . += 40;
    *(.text._ZN23CounterLayoutController15exePlayerMovingEv)  /* 260788 */
    . += 516;
    *(.text._ZNK5Mario4drawEv)  /* 260a20 */
    . += 56;
    *(.text._ZN15CameraLocalUtil8setUpVecEP9CameraManRKN9JGeometry5TVec3IfEE)  /* 260c60 */
    . += 24;
    *(.text._ZN11JPAResource6calc_cEP18JPAEmitterWorkDataP15JPABaseParticle)  /* 260c98 */
    . += 60;
    *(.text._ZNK14TriggerChecker8getLevelEv)  /* 260d20 */
    *(.text._ZNK10WPadButton15testTriggerHomeEv)  /* 260d28 */
    *(.text._ZNK18CameraTargetPlayer11isWaterModeEv)  /* 260d34 */
    *(.text._ZN21GameScenePauseControl17tryStartPauseMenuEv)  /* 260d38 */
    . += 80;
    *(.text._ZN9EyeBeamer18updatePoseAndTransEv)  /* 260e1c */
    . += 16;
    *(.text._ZNK12_GLOBAL__N_135GameSystemStationedArchiveLoaderEnd7executeEP5Spine)  /* 261060 */
    *(.text.__wrap__ZN2MR32executeRequirementDisconnectDrawEv)  /* 261064 */
    . += 24;
    *(.text._ZN5Mario10actionMainEv.part.0)  /* 2610c0 */
    *(.text._ZNK5Mario15isNonFixHeadVecEv)  /* 261280 */
    . += 368;
    *(.text._ZN4nw4r3lyt6detail13MultipleAlphaENS_2ut5ColorEh)  /* 2614ac */
    . += 4;
    *(.text._ZNK10NrvSeaGull20SeaGullNrvHoverRight7executeEP5Spine)  /* 2614e0 */
    . += 4;
    *(.text._ZNK9NrvKameck13KameckNrvMove7executeEP5Spine)  /* 2614ec */
    *(.text._ZN5Mario19checkBaseTransPointEv)  /* 2614f4 */
    . += 16;
    *(.text.__sprint_r)  /* 2617ec */
    . += 8;
    *(.text._ZN2MR22turnVecToVecCosOnPlaneEPN9JGeometry5TVec3IfEERKS2_S5_f)  /* 261824 */
    *(.text._ZN13MarioAnimator14setBlendWeightEPKff)  /* 261834 */
    . += 40;
    *(.text.C_MTXOrtho)  /* 2618e8 */
    . += 28;
    *(.text.scalbnf)  /* 26198c */
    . += 8;
    *(.text._ZN7LodCtrl6updateEv)  /* 261ac0 */
    . += 44;
    *(.text._ZNK12ScenarioData14getScenarioNumEv)  /* 261d44 */
    . += 8;
    *(.text._ZN7Trapeze7exeStopEv)  /* 261dcc */
    *(.text._ZN30SceneNameObjMovementController8movementEv)  /* 261e00 */
    . += 32;
    *(.text._ZN10DrawBuffer6removeEPK9LiveActor)  /* 261e60 */
    . += 16;
    *(.text._ZN12TalkFunction18onTalkStateTalkingEP15TalkMessageCtrl)  /* 261eec */
    . += 16;
    *(.text._ZN6TDDraw20beginDirectPrimitiveEmm)  /* 261f08 */
    . = ALIGN(8192);
    *(.text._ZNK10MarioActor11drawPreWipeEv)  /* 262000 */
    . += 40;
    *(.text._ZN2MR15extractMtxTransEPA4_fPN9JGeometry5TVec3IfEE)  /* 262104 */
    . += 8;
    *(.text._ZN5Mario14checkSidePressEv)  /* 262128 */
    *(.text._ZN14JPAFieldVortex7prepareEP18JPAEmitterWorkDataP13JPAFieldBlock)  /* 262e14 */
    . += 132;
    *(.text._ZN12_GLOBAL__N_1L10validImageEmmmm)  /* 262ee8 */
    . += 56;
    *(.text._ZNK10PlantStalk4drawEv)  /* 262fa4 */
    . += 4;
    *(.text._ZNK18CaptureScreenActor4drawEv)  /* 262fe8 */
    *(.text._ZN6JPA3DS9setTexGenEm)  /* 262ff0 */
    . += 56;
    *(.text._ZN5Mario11postureCtrlEPA4_f)  /* 263038 */
    *(.text._ZThn140_N9BrightSun14calcBrightInfoEtRK13BrightCamInfo)  /* 263548 */
    . += 12;
    *(.text._ZN18NameObjExecuteInfo17disconnectToSceneEv)  /* 263588 */
    . += 128;
    *(.text._ZN12TalkFunction15isTalkSystemEndEPK15TalkMessageCtrl)  /* 263678 */
    . += 32;
    *(.text._ZN15HitSensorKeeper16validateBySystemEv)  /* 2636c0 */
    . += 8;
    *(.text._ZN6JPA3DS9takeSidesEv)  /* 263704 */
    . += 52;
    *(.text._ZN2MR24connectToDrawTemporarilyEP7NameObj)  /* 263884 */
    *(.text._ZN5Metbo11tryDPDSwoonEv)  /* 2638fc */
    . += 96;
    *(.text._ZN13AudSeStrategyD0Ev)  /* 263a94 */
    . += 4;
    *(.text._ZNK17SyncBckEffectInfo15isRegisteredBckEPKc)  /* 263ac4 */
    . += 96;
    *(.text._ZN19ClippingActorHolder8movementEv)  /* 263b80 */
    . += 36;
    *(.text._ZN10JSUPtrLinkC2EPv)  /* 263bec */
    . += 112;
    *(.text._ZN12EffectKeeper20stopEmitterOnClippedEv)  /* 263c70 */
    . += 228;
    *(.text._ZN7AudWrap9getSubBgmEv)  /* 263d80 */
    . += 4;
    *(.text._ZN16RumbleCalculator4calcEv)  /* 263d98 */
    . += 456;
    *(.text._ZNK10MarioActor11swapTextureEPKch)  /* 2640e0 */
    . += 64;
    *(.text._ZN5Mario18checkVerticalPressEb.part.0)  /* 2641c4 */
    . += 740;
    *(.text._ZN19NameObjCategoryList7executeEi)  /* 264980 */
    *(.text._ZNK18AudRhythmSeqParser8getTempoEv)  /* 264a8c */
    . += 4;
    *(.text._ZN17MainLoopFramework20calcCombinationRatioEv)  /* 264ab8 */
    *(.text._ZNK13ClipAreaShape8isInAreaERKN9JGeometry5TVec3IfEEfRKNS0_10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEES4_)  /* 264b24 */
    . += 80;
    *(.text._ZNK12NrvUFOKinoko12HostTypeWait7executeEP5Spine)  /* 264dbc */
    *(.text._ZN14CollisionParts9updateMtxEv)  /* 264dc0 */
    . += 24;
    *(.text._ZN18ElectricRailMoving18updateHitSensorPosEv)  /* 264f54 */
    . += 4;
    *(.text._ZN10MarioActor16calcBaseFrontVecERKN9JGeometry5TVec3IfEE)  /* 2650e8 */
    . += 4;
    *(.text._ZNK5Mario12isEnableRushEv)  /* 265264 */
    . += 24;
    *(.text._Z24rvlNativeDrawSimpleModelP12J3DModelDataPA4_KfRK12HostGfxStatem)  /* 2652f8 */
    . += 4;
    *(.text._ZN8Meramera7controlEv)  /* 26531c */
    *(.text._ZNK8NrvSyati9SyatiWait7executeEP5Spine)  /* 2653ac */
    *(.text._Z16JPACalcScaleCopyP18JPAEmitterWorkDataP15JPABaseParticle)  /* 2653b4 */
    *(.text._ZNK5Mario27checkCurrentFloorCodeSevereEm)  /* 2653c0 */
    . += 40;
    *(.text._ZN10JASPortCmd9TPortHead15execCommandOnceEv)  /* 265404 */
    . += 40;
    *(.text._ZNK15NrvClipAreaDrop19ClipAreaDropNrvWait7executeEP5Spine)  /* 265480 */
    *(.text._ZN2MR17isUseTexMtxEnvMapEP11J3DMaterial)  /* 265488 */
    . += 60;
    *(.text._ZN9RailRider16moveToNearestPosERKN9JGeometry5TVec3IfEE)  /* 26555c */
    . += 4;
    *(.text._ZN18AudRhythmSeqParser14getNextNoteOffEP8JASTrackm)  /* 265580 */
    *(.text._ZN15TalkMessageCtrl7endTalkEv)  /* 265668 */
    *(.text._ZNK19StarPointerDirector20getStarPointerLayoutEl)  /* 26566c */
    *(.text._ZN9LiveActor12attackSensorEP9HitSensorS1_)  /* 26567c */
    *(.text._ZN13HitSensorInfo6updateEv)  /* 265680 */
    *(.text._ZN2MR14makeMtxRotateYEPA4_ff)  /* 265838 */
    . += 56;
    *(.text._ZNK28MapPartsRailPointPassChecker12isReachedEndEv)  /* 2658e0 */
    . += 28;
    *(.text._ZN2MR13makeMtxRotateEPA4_fsss)  /* 265904 */
    . += 60;
    *(.text.DVDGetDriveStatus)  /* 265a00 */
    *(.text._ZNK20NrvStarPointerLayout23HostTypeNrvNotConnected7executeEP5Spine)  /* 265a08 */
    *(.text._ZN9AudBgmMgr18releaseStoppingBgmEl)  /* 265a10 */
    . += 20;
    *(.text.hostGfxDrawNativeIndexed)  /* 265ae8 */
    . += 20;
    *(.text.__wrap__ZN14CollisionParts25updateBoundingSphereRangeEN9JGeometry5TVec3IfEE)  /* 265b94 */
    . += 68;
    *(.text._ZN21JointControlDelegatorI14PunchingKinokoE25calcJointMatrixAfterChildEPN9JGeometry10TPosition3INS2_9TMatrix34INS2_10SMatrix34CIfEEEEEERK19JointControllerInfo)  /* 265c20 */
    . += 244;
    *(.text._ZN15TalkStateNormal12updateButtonEv)  /* 265d74 */
    . = ALIGN(8192);
    *(.text._ZN2MR30tryToUpdatePlayerRestartIdInfoERKN9JGeometry5TVec3IfEE)  /* 266000 */
    . += 4;
    *(.text._ZN6TDDraw22setDirectProjectionMtxERA4_A4_Kf)  /* 266040 */
    *(.text._Z12JPAGetDirMtxRKN9JGeometry5TVec3IfEEPA4_f)  /* 266080 */
    . += 32;
    *(.text.flushWrittenData)  /* 2661ac */
    *(.text._ZN14SpkSpeakerCtrl22continuousUsingProcessEl)  /* 2664e8 */
    . += 24;
    *(.text._ZNK4Pole10getBaseMtxEv)  /* 266548 */
    . += 104;
    *(.text._ZN6Takobo7exeMoveEv)  /* 2665c8 */
    . += 28;
    *(.text._ZN10JumpBeamer7controlEv)  /* 266850 */
    *(.text._ZN8TicoRail7controlEv)  /* 266a94 */
    *(.text.__ieee754_atan2f)  /* 266a9c */
    *(.text._ZL15requestSubframem)  /* 266c54 */
    . += 24;
    *(.text._ZNK18NrvBombHeiLauncher15HostTypeNrvStop7executeEP5Spine)  /* 266fb0 */
    . += 32;
    *(.text._ZN10MarioActor17updateSearchLightEv)  /* 267020 */
    . += 16;
    *(.text._ZN5Mario19decDamageAfterTimerEv)  /* 2670e4 */
    . += 12;
    *(.text._ZN2MR17calcGravityVectorEPK9LiveActorPN9JGeometry5TVec3IfEEP11GravityInfom)  /* 267168 */
    . += 4;
    *(.text._ZNK15ActorAnimKeeper12findAnimInfoEPKc)  /* 2671bc */
    . += 32;
    *(.text._ZNK11OceanSphere23getPlanePointRightLowerEii)  /* 267244 */
    *(.text._ZN18TreasureBoxCracked7controlEv)  /* 267320 */
    . += 48;
    *(.text._ZN11SpaceCocoon8tryTouchEv.part.0)  /* 267434 */
    *(.text._ZN12MultiEmitter14setGlobalScaleERKN9JGeometry5TVec3IfEEl)  /* 267590 */
    . += 280;
    *(.text._ZN15SimpleMirrorObj17calcAndSetBaseMtxEv)  /* 267770 */
    . += 12;
    *(.text._ZNK18ScenePlayingResult10getCoinNumEv)  /* 267800 */
    . += 76;
    *(.text._ZNK9EyeBeamer8isOnBeamEv)  /* 267868 */
    *(.text._ZN9OceanRing18updatePointsInLineEllll)  /* 2678b0 */
    *(.text._ZN16DemoPlayerKeeper6updateEv)  /* 267984 */
    . += 8;
    *(.text._ZN18ElectricRailHolder7controlEv)  /* 267a00 */
    *(.text._ZNK17NrvGCaptureTarget21GCaptureTargetNrvWait7executeEP5Spine)  /* 267a8c */
    *(.text._ZN17SideSpikeMoveStep17calcAndSetBaseMtxEv)  /* 267a94 */
    *(.text._ZN15JointController16registerCallBackEv)  /* 267b00 */
    . += 156;
    *(.text._ZN20ImageEffectLocalUtil11drawTextureEP10JUTTexturellhNS_12ETexDrawTypeE)  /* 267bd4 */
    *(.text._ZN10MarioActor17calcViewBlurModelEv)  /* 267d68 */
    . = ALIGN(8192);
    *(.text._Z15rvlNativePacketP14J3DShapePacketPK14ActorLightInfob)  /* 268000 */
    . = ALIGN(8192);
    *(.text._ZNK11MarioModule8getTransEv)  /* 26a000 */
    . += 16;
    *(.text._ZN10MarioActor14updateDarkMaskEt)  /* 26a020 */
    . += 24;
    *(.text._ZN12_GLOBAL__N_1L10drawPointsERKN9JGeometry5TVec3IfEES4_S4_fffff6Color8S5_fff)  /* 26a0dc */
    *(.text._ZN7AreaObj9onSwitchAEv)  /* 26a1d0 */
    *(.text._ZNK8NrvGesso12GessoNrvWait7executeEP5Spine)  /* 26a1d8 */
    . += 32;
    *(.text._ZN2MR15rotateMtxMomentEPN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEERKS6_RKNS0_5TVec3IfEE)  /* 26a200 */
    . += 5988;
    *(.text._ZN9GalaxyMap8calcAnimEv)  /* 26bc40 */
    . += 56;
    *(.text._ZN17CamTranslatorAnim8setParamEPK16CameraParamChunk)  /* 26bdac */
    . += 4;
    *(.text._ZN2MR13isEqualStringEPKcS1_)  /* 26bdc4 */
    . += 4;
    *(.text._ZL8movingOfPKc)  /* 26bddc */
    . = ALIGN(8192);
    *(.text._ZN15AudBgmConductor8movementEv)  /* 26c000 */
    . += 8;
    *(.text.hostGetTickFrequency)  /* 26c0e0 */
    *(.text.OSGetTime)  /* 26c0f0 */
    . += 12;
    *(.text._ZN18DiskGravityCreator10getGravityEv)  /* 26c1d0 */
    *(.text._ZN2MR18getPlayerHitRadiusEv)  /* 26c1d8 */
    . += 12;
    *(.text._ZN10MarioActor17updateThrowVectorEv)  /* 26c210 */
    . += 104;
    *(.text._ZThn140_NK9BrightSun12getNowCenterEPN9JGeometry5TVec2IfEE)  /* 26c4a4 */
    . += 4;
    *(.text._ZNK18CameraTargetPlayer9isJumpingEv)  /* 26c4e0 */
    *(.text._ZN26StarPointerOnOffController6updateEv)  /* 26c4e8 */
    *(.text._ZN19GameSystemObjHolder17updateAudioSystemEv)  /* 26c530 */
    *(.text._ZN25KoopaBattleMapDamagePlate17calcAndSetBaseMtxEv)  /* 26c540 */
    . += 68;
    *(.text._ZNK13NrvLavaGeyser21HostTypeNrvWaitSwitch7executeEP5Spine)  /* 26c58c */
    . += 24;
    *(.text._ZN20GameSequenceFunction30isActiveSaveDataHandleSequenceEv)  /* 26c5ac */
    . += 8;
    *(.text._ZNK12_GLOBAL__N_123SkeletalFishBabyNrvSwim7executeEP5Spine)  /* 26c5cc */
    . += 48;
    *(.text._ZNK16WPadAcceleration15getAccelerationEPN9JGeometry5TVec3IfEE)  /* 26c604 */
    *(.text._ZNK19NrvTamakoroTutorial16HostTypeNrvFirst7executeEP5Spine)  /* 26c658 */
    *(.text._ZN8JASTrack8tickProcEv)  /* 26c660 */
    *(.text._ZNK11MarioModule21isDefaultAnimationRunEPKc)  /* 26c7a8 */
    . += 24;
    *(.text._ZN14JPAFieldNewton4calcEP18JPAEmitterWorkDataP13JPAFieldBlockP15JPABaseParticle)  /* 26c7cc */
    . += 92;
    *(.text._ZN12_GLOBAL__N_1L9drawBatchERNS_5BatchE)  /* 26c8f8 */
    . += 828;
    *(.text.hostFileClose)  /* 26d14c */
    . += 8;
    *(.text.__wrap__ZN2MR18isRegisteredEffectEPK9LiveActorPKc)  /* 26d1ac */
    . += 24;
    *(.text._ZN5Mario11doFrontStepEv)  /* 26d2a8 */
    . += 16;
    *(.text._ZNK12XanimePlayer11isTerminateEPKc)  /* 26d484 */
    . += 28;
    *(.text._ZN12_GLOBAL__N_1L12registerTermEmbbRKNS_6InputsE.part.0.isra.0)  /* 26d4d4 */
    . += 20;
    *(.text._ZN7SeaGull11updateHoverEv)  /* 26d82c */
    . += 52;
    *(.text.LightEvent_Clear)  /* 26dc48 */
    *(.text._ZNK20MultiEmitterCallBack11isFollowSRTEPNS_7FlagSRTEb)  /* 26dd00 */
    . = ALIGN(8192);
    *(.text._Z14rvlNativeBeginP11J3DMaterialP14J3DShapePacketb)  /* 26e000 */
    *(.text._ZN13MarioAnimator13updateWalkBasEPKcf)  /* 26fc90 */
    . += 32;
    *(.text.hostInputGet)  /* 26fe34 */
}
.rodata : {
    *(.rodata.def)
    *(.rodata._ZZN12_GLOBAL__N_1L4quadEPKNS_6VertexEE5kQuad)
    *(.rodata._ZN12J3DFrameCtrl6updateEv)
    *(.rodata.kList)
    *(.rodata._ZN12_GLOBAL__N_1L12refComponentElh)
    *build/3ds/obj/src/JSystem/J3DGraphAnimator/J3DJoint.o(.rodata)
    *(.rodata._ZN12_GLOBAL__N_1L9kIdentityE)
    *(.rodata._ZZ49__wrap__ZN12J3DMtxBuffer21calcWeightEnvelopeMtxEvE5zeros)
    *(.rodata._ZNK8JMapInfo12getValueFastEiiPm)
    *(.rodata.runNextOp)
    *(.rodata._ZTV18J3DAnmTransformKey)
    *(.rodata._ZTVN4nw4r2ut7ResFontE)
    *(.rodata.kSameRows)
    *(.rodata._ZTV15LayoutAnmPlayer)
    *(.rodata._ZN21J3DTexGenBlockPatched4calcEPA4_Kf)
    *(.rodata._ZN9J3DTexMtx10calcTexMtxEPA4_Kf)
    *(.rodata._ZTV10XanimeCore)
    *(.rodata._ZNK15ParallelGravity12isInBoxRangeERKN9JGeometry5TVec3IfEEPf)
    *(.rodata._ZTV8J3DModel)
    *(.rodata._ZTV11J3DMaterial)
    *(.rodata._ZN6JPA3DS15setAlphaCompareE10_GXCompareh10_GXAlphaOpS0_h)
    *(.rodata._ZTV19J3DTexGenBlockBasic)
    *(.rodata._ZZN4nw4r3lyt6detail8DrawQuadERKNS_4math4VEC2ERKNS0_4SizeEhPA4_S4_PKNS_2ut5ColorEE7kCorner)
    *(.rodata._ZL5p_prj)
    *(.rodata._ZTV28MultiEmitterParticleCallBack)
    *(.rodata._ZTV12AreaFormCube)
    *(.rodata._ZN5JAISe8prepare_Ev)
    *(.rodata._ZTV12FlashingCtrl)
    *(.rodata._ZZN12_GLOBAL__N_1L18drawShadowPolygonsERK15CollisionShadowbbE9kTriangle)
    *(.rodata._ZTV12J3DJointTree)
    *(.rodata._ZNK14ActorLightCtrl9loadLightEv)
    *(.rodata._ZN14CollisionParts19calcCollidePositionEPN9JGeometry5TVec3IfEERK12KC_PrismDatah)
    *(.rodata._ZTV15ParallelGravity)
    *(.rodata._ZTV15J3DMtxCalcNoAnmI28J3DMtxCalcCalcTransformBasic25J3DMtxCalcJ3DSysInitBasicE)
    *(.rodata._ZN12_GLOBAL__N_1L22kParticleConstantWhiteE)
    *(.rodata._ZTV14JPAFieldVortex)
    *(.rodata._ZTV14JPAFieldNewton)
    *build/3ds/obj/src/Game/MapObj/SnowFloor.o(.rodata)
    *(.rodata._ZTVN4nw4r3lyt4PaneE)
    *(.rodata._ZN8JASTrack12sPitchEnvOscE)
    *(.rodata._ZN8JASTrack7sEnvOscE)
    *(.rodata._ZL12sDefaultAdsr)
    *(.rodata._ZTV13SwitchWatcher)
    *(.rodata._ZTV12MatColorCtrl)
    *(.rodata._ZTV17AudAnmSoundObject)
    *(.rodata._ZN12_GLOBAL__N_1L11decodeImageEPKhmmmS1_mPmm)
    *(.rodata._ZTV9StarPiece)
    *(.rodata._ZTVN4nw4r3lyt18AnimTransformBasicE)
    *(.rodata._ZTVN4nw4r3lyt7PictureE)
    *(.rodata._ZTVN4nw4r3lyt8MaterialE)
    *(.rodata._ZTV20MultiEmitterCallBack)
    *(.rodata.depthFmtSizes)
    *(.rodata.colorFmtSizes)
    *(.rodata._ZN12_GLOBAL__N_1L4p_dlE)
    *(.rodata._ZTV11IconAButton)
    *(.rodata._ZTVN12NrvStarPiece19HostTypeNrvFloatingE)
    *(.rodata._ZTV15J3DIndBlockFull)
    *(.rodata.kOrders.14)
    *(.rodata._ZTV21StopSceneDelayRequest)
    *(.rodata._ZN2MR14orderRotateMtxEsRKN9JGeometry5TVec3IfEEPA4_f)
    *(.rodata._ZTV11JPAFieldAir)
    *(.rodata.gHostShowcase)
    *(.rodata._ZN14LayoutPaneCtrl16reflectFollowPosEv)
    *(.rodata._ZTVN22NrvAnimScaleController26AnimScaleControllerNrvStopE)
    *(.rodata._ZZL13countForPlaceRK16JPADynamicsBlockE6COUNTS)
    *(.rodata._ZTV15JPAFieldGravity)
    *(.rodata._ZZN12ModelManager15findMovingFlagsEvE5flags)
    *(.rodata._ZZN11GXToCitro3D17destinationFactorEmE12kDestination)
    *(.rodata._ZZN11GXToCitro3D12sourceFactorEmE7kSource)
    *(.rodata._ZTV14JPAFieldRandom)
    *(.rodata._ZZN11GXToCitro3D9depthTestEmE6kDepth)
    *(.rodata._ZTV11AudAudienceILi4EE)
    *(.rodata._ZN6JAISeq17JAISeqMgr_mixOut_ERK14JASSoundParams16JAISoundActivity)
    *(.rodata._ZZN12_GLOBAL__N_1L10validImageEmmmmE12bitsPerPixel)
    *(.rodata._ZN12_GLOBAL__N_1L5p_prjE)
    *(.rodata._ZN12_GLOBAL__N_1L7p_planeE)
    *(.rodata._ZTV11PlantMember)
    *(.rodata._ZTV12JPAFieldDrag)
    *(.rodata._ZN12_GLOBAL__N_1L20kParticleSecondStageE)
    *(.rodata._ZTV10SwitchArea)
    *(.rodata._ZTV16AudSeStrategyMgr)
    *(.rodata._ZN13ViewGroupCtrl6updateEv)
    *(.rodata._ZTV14J3DPEBlockFull)
    *(.rodata._ZTVN7NrvCoin10CoinNrvFixE)
    *(.rodata._ZTVN2MR10FunctorV0MIP20ParticleCalcExecutorMS1_FvvEEE)
    *(.rodata._ZN12_GLOBAL__N_1L20kParticleColorStagesE)
    *(.rodata._ZTV9DeathArea)
    *(.rodata._ZN2MR13getAreaObjArgEPK7AreaObjl)
    *(.rodata._ZTV13SysInfoWindow)
    *(.rodata._ZN12_GLOBAL__N_1L11p_directionE)
    *(.rodata._ZTV7AreaObj)
    *(.rodata.kStrip)
    *(.rodata._ZTV5JAISe)
    *(.rodata._ZTVN2MR10FunctorV0FE)
    *(.rodata._ZTVN4nw4r3lyt7TextBoxE)
    *(.rodata._ZTVN2MR10FunctorV0MIPK20ParticleDrawExecutorMS1_KFvvEEE)
    *(.rodata._ZTVN2MR10FunctorV0MIPK10MarioActorMS1_KFvvEEE)
    *(.rodata._ZTVN22NrvStarPointerGuidance18HostTypeNrvEndWaitE)
    *(.rodata._ZTV4Coin)
    *(.rodata._ZTVN24NrvCounterLayoutAppearer28CounterLayoutAppearerNrvHideE)
    *(.rodata._ZTV10PartsModel)
    *(.rodata._ZTV8ModelObj)
    *(.rodata._ZN12_GLOBAL__N_1L5p_rotE)
    *(.rodata._ZTV14NameObjAdaptor)
    *(.rodata._ZTV17ElectricRailPoint)
    *(.rodata._ZNK10MarioActor15checkButtonTypeEtb)
    *(.rodata._ZTV17AudDopplerAudibleILi4EE)
    *(.rodata._ZTV13AudSeStrategy)
    *(.rodata._ZTV15J3DMtxCalcNoAnmI27J3DMtxCalcCalcTransformMaya24J3DMtxCalcJ3DSysInitMayaE)
    *(.rodata._ZTVN12NrvStarPiece15HostTypeNrvFallE)
    *(.rodata._ZTV12PointGravity)
    *(.rodata._ZTV16TalkBalloonShort)
    *(.rodata._ZN11JPAResource7calcKeyEP18JPAEmitterWorkData)
    *(.rodata._ZTV17StarPointerLayout)
    *(.rodata._ZTVN16NrvCollapsePlane20CollapsePlaneNrvWaitE)
    *(.rodata._ZTV14SubMeterLayout)
    *(.rodata._ZTV18JAUDisposerObject_I15JAUStdSoundInfoE)
    *(.rodata._ZZN20ImageEffectLocalUtil11drawTextureEP10JUTTexturellhNS_12ETexDrawTypeEE9kNoOffset)
    *build/3ds/obj/src/Game/Util/DrawUtil.o(.rodata)
    *(.rodata._ZNK15CollisionShadow4drawEv)
    *(.rodata._ZNK14ActorLightCtrl13getActorLightEv)
    *(.rodata._ZTVN19NrvStarPieceShooter15HostTypeNrvWaitE)
    *(.rodata._ZTV27JAUSeqDataMgr_SeqCollection)
    *(.rodata._ZTV9J3DModelX)
    *(.rodata._ZTV11DiskGravity)
    *(.rodata._ZTV12JPAFieldSpin)
    *(.rodata._ZTV14SwingRopePoint)
    *(.rodata._ZTV18JPAFieldConvection)
    *(.rodata._ZTV17MapPartsRailMover)
    *(.rodata._ZTV14CubeCameraArea)
    *(.rodata._ZTV26CollisionCategorizedKeeper)
    *(.rodata._ZTV15AreaObjFollower)
    *(.rodata._ZTV13ScenarioTitle)
    *(.rodata._ZN12_GLOBAL__N_1L11cTimingInfoE)
    *(.rodata._ZTVN12NrvStarPiece19HostTypeNrvRailMoveE)
    *(.rodata._ZTV22ProjmapEffectMtxSetter)
    *(.rodata._ZN6TDDraw18endDirectPrimitiveEv)
    *(.rodata._ZTV15MapPartsRotator)
    *(.rodata._ZTV11WireGravity)
    *(.rodata._ZTVN4nw4r3lyt6LayoutE)
    *(.rodata._ZTV9LightArea)
    *build/3ds/obj/src/Game/Player/MarioAnimator.o(.rodata)
    *(.rodata._ZTV14CollectCounter)
    *(.rodata._ZTV5Mario)
    *(.rodata._ZTV15GraviryFollower)
    *build/3ds/obj/src/Game/Util/DirectDraw.o(.rodata)
    *(.rodata._ZTV16AreaFormCylinder)
    *(.rodata._ZTVN7NrvFish13FishNrvWanderE)
    *(.rodata._ZNK12_GLOBAL__N_129GameSystemErrorWatcherNoError7executeEP5Spine)
    *(.rodata._ZN9J3DTexMtx14calcPostTexMtxEPA4_Kf)
    *(.rodata._ZTV11DrawAdaptor)
    *(.rodata._ZTVN14NrvAstroMapObj18AstroMapObjNrvDeadE)
    *(.rodata._ZTV14AreaFormSphere)
    *(.rodata._ZN19ImageEffectDirector10updateAutoEv)
    *(.rodata._ZTV9GameScene)
    *(.rodata._ZTV14PlayTimerScene)
    *(.rodata._ZTVN20NrvMapPartsRailMover12HostTypeMoveE)
    *(.rodata._ZTVN12NrvSpaceMine12HostTypeWaitE)
    *(.rodata._ZTV13BatteryLayout)
    *(.rodata._ZTV16StarPieceShooter)
    *(.rodata._ZTV7FireBar)
    *(.rodata._ZTV10CameraInfo)
    *(.rodata._ZTV11CoinCounter)
    *(.rodata._ZTV23CounterLayoutController)
    *(.rodata._ZTV11MeterLayout)
    *(.rodata._ZTV10PlayerLeft)
    *(.rodata._ZTV16StarPieceCounter)
    *(.rodata._ZTV17DummyDisplayModel)
    *(.rodata._ZTV8WipeFade)
    *(.rodata._ZTVN13NrvMarioActor17MarioActorNrvWaitE)
    *(.rodata._ZTV14NWC24Messenger)
    *(.rodata._ZTVN17NWC24MessengerSub12_GLOBAL__N_116SendStateNrvWaitE)
    *(.rodata._ZTVN12_GLOBAL__N_127GameScenePauseControlNormalE)
    *(.rodata._ZTVN17NrvPlayTimerScene20PlayTimerSceneNormalE)
    *(.rodata._ZTV19ScenarioSelectScene)
    *(.rodata._ZTVN22NrvScenarioSelectScene30ScenarioSelectSceneNrvDeactiveE)
    *(.rodata._ZTVN12_GLOBAL__N_125StopSceneStateControlNoneE)
    *(.rodata._ZTVN12_GLOBAL__N_118BatteryInfoEnoughtE)
    *(.rodata._ZTVN12_GLOBAL__N_119BatteryInfoNoneHideE)
    *(.rodata._ZTVN19NrvHomeButtonLayout24HomeButtonLayoutDeactiveE)
    *(.rodata._ZTVN20NrvStarPointerLayout23HostTypeNrvNotConnectedE)
    *(.rodata._ZTVN12_GLOBAL__N_126GameSequenceProgressNormalE)
    *(.rodata._ZTVN13NrvGameSystem16GameSystemNormalE)
    *(.rodata._ZTVN12_GLOBAL__N_129GameSystemErrorWatcherNoErrorE)
    *(.rodata._ZTVN33NrvGameSystemResetAndPowerProcess37GameSystemResetAndPowerProcessPollingE)
    *(.rodata._ZTVN28NrvGameSystemSceneController31GameSystemSceneControllerNormalE)
    *(.rodata._ZTVN12_GLOBAL__N_135GameSystemStationedArchiveLoaderEndE)
    *(.rodata._ZTVN12_GLOBAL__N_132SaveDataBannerCreatorNoOperationE)
    *(.rodata._ZTVN12_GLOBAL__N_133SaveDataHandleSequenceNoOperationE)
    *(.rodata._ZTVN12_GLOBAL__N_119SaveDataHandlerWaitE)
    *(.rodata._ZTVN12_GLOBAL__N_125StorySequenceExecutorIdleE)
    *(.rodata._ZTV11CinemaFrame)
    *(.rodata._ZTV11CubeGravity)
    *(.rodata._ZTV11FireBarBall)
    *(.rodata._ZTVN13NrvCameraInfo17CameraInfoNrvHideE)
    *(.rodata._ZTVN14NrvCoinCounter18CoinCounterNrvHideE)
    *(.rodata._ZTVN26NrvCounterLayoutController38CounterLayoutControllerNrvPlayerMovingE)
    *(.rodata._ZTVN14NrvMeterLayout18MeterLayoutNrvWaitE)
    *(.rodata._ZTVN13NrvPlayerLeft17PlayerLeftNrvHideE)
    *(.rodata._ZTVN19NrvStarPieceCounter23StarPieceCounterNrvHideE)
    *(.rodata._ZTVN20NrvStarPointerLayout26HostTypeNrvHideImmediatelyE)
    *(.rodata._ZTV9BlackHole)
    *(.rodata._ZTV10PlantGroup)
    *(.rodata._ZTV4Fish)
    *(.rodata._ZTVN6NrvSky12HostTypeWaitE)
    *(.rodata.Zero)
    *(.rodata._ZTV24StarPointerCommandStream)
    *(.rodata._ZTV16SystemWipeHolder)
    *(.rodata._ZTVN15NrvTalkDirector19TalkDirectorNrvWaitE)
    *(.rodata._ZTV13ChangeBgmCube)
    *(.rodata._ZTV19ClipAreaShapeSphere)
    *(.rodata._ZTV21JointControlDelegatorI14PunchingKinokoE)
    *(.rodata._ZTV26ViewProjmapEffectMtxSetter)
    *(.rodata._ZTVN14NrvRailMoveObj12HostTypeMoveE)
    *(.rodata._ZTVN15NrvSoundEmitter24SoundEmitterNrvPlaySoundE)
    *(.rodata._ZTV23ElectricRailMovingPoint)
    *(.rodata._ZTV9FootPrint)
    *(.rodata._ZTV25KameckBeamCollisionFilter)
    *(.rodata._ZTVN4nw4r3lyt6WindowE)
    *(.rodata._ZTV7SeaGull)
    *(.rodata._ZTVN7NrvFish15FishNrvApproachE)
    *(.rodata._ZTV15StarPointerBlur)
    *(.rodata._ZTV11ConeGravity)
    *(.rodata._ZTV18ErrorMessageWindow)
    *(.rodata._ZTV16HomeButtonLayout)
    *(.rodata._ZTV18InformationMessage)
    *(.rodata._ZTV10OneUpBoard)
    *(.rodata._ZTV14PlayerMissLeft)
    *(.rodata._ZTV8SaveIcon)
    *(.rodata._ZTV11YesNoLayout)
    *(.rodata._ZTV30GameSystemResetAndPowerProcess)
    *(.rodata._ZTVN18NrvMapPartsRotator14HostTypeRotateE)
    *(.rodata._ZTV10MissLayout)
    *(.rodata._ZTV18SimpleEffectLayout)
    *(.rodata._ZTV11StarCounter)
    *(.rodata._ZTV16SuddenDeathMeter)
    *(.rodata._ZTVN10NrvSeaGull20SeaGullNrvHoverRightE)
    *(.rodata._ZTV14CameraManEvent)
    *(.rodata._ZTV7Kinopio)
    *(.rodata._ZTV21JointControlDelegatorI7KinopioE)
    *(.rodata._ZTV26CollisionPartsFilterSensor)
    *(.rodata._ZTV12SimpleLayout)
    *(.rodata._ZTVN14NrvCinemaFrame19CinemaFrameNrvFrameE)
    *(.rodata._ZTV13CollisionArea)
    *(.rodata._ZTVN10NrvFireBar14FireBarNrvWaitE)
    *(.rodata._ZL4p_dl)
    *(.rodata._ZTVN10NrvSeaGull19SeaGullNrvHoverLeftE)
    *(.rodata._ZTVN18NrvSimpleEffectObj12HostTypeWaitE)
    *(.rodata._ZTVN12NrvGameScene24GameSceneScenarioStarterE)
    *(.rodata._ZTVN18NrvScenarioStarter23ScenarioStarterRailMoveE)
    *(.rodata._ZTVN12_GLOBAL__N_117ScenarioTitleWaitE)
    *(.rodata._ZTVN18NrvSimpleEffectObj12HostTypeMoveE)
    *(.rodata._ZN12_GLOBAL__N_1L12sSpeedTableAE)
    *(.rodata._ZN12_GLOBAL__N_1L15hDistNoCalcWaitE)
    *(.rodata._ZTV9TalkPeekZ)
    *(.rodata._ZZN11GXToCitro3D9alphaTestEmE6kAlpha)
    *(.rodata._ZTV16StarPointerPeekZ)
    *(.rodata._ZTV12TalkDirector)
    *(.rodata._ZTV19StarPointerGuidance)
    *(.rodata._ZTVN11NrvPunchBox15PunchBoxNrvWaitE)
    *(.rodata._ZTVN12NrvBlackHole16BlackHoleNrvWaitE)
    *(.rodata._ZTV14PunchingKinoko)
    *(.rodata._ZTV11CameraCover)
    *(.rodata._ZTV18AudRhythmSeqParser)
    *(.rodata._ZTV23TriangleFilterDelegatorI5MarioE)
    *(.rodata._ZTV15ScenarioStarter)
    *(.rodata._ZTV18SwitchSynchronizer)
    *(.rodata._ZTV9AudSystem)
    *(.rodata._ZTVN12_GLOBAL__N_121LensFlareModelNrvHideE)
    *(.rodata._ZTV9BrkPlayer)
    *(.rodata._ZTVN10NrvSeaGull20SeaGullNrvHoverFrontE)
    *(.rodata._ZTV16SmallStoneMember)
    *(.rodata._ZTV8WipeRing)
    *(.rodata._ZTVN7NrvTico11TicoNrvWaitE)
    *(.rodata._ZTVN16NrvRotateMoveObj12HostTypeMoveE)
    *(.rodata._ZTV8PunchBox)
    *(.rodata._ZN12_GLOBAL__N_1L17kOceanSphereSizesE)
    *(.rodata._ZTV7FogCtrl)
    *(.rodata._ZTV15GalaxyNamePlate)
    *(.rodata._ZZN4nw4r3lyt12_GLOBAL__N_1L18GetTexutreFlipInfoEhE9flipInfos)
    *(.rodata._ZTV11TimerSwitch)
    *(.rodata._ZTVN20ImageEffectStateImpl9StateNullE)
    *(.rodata._ZL7p_plane)
    *(.rodata._ZTV9PauseMenu)
    *(.rodata._ZTV16TalkBalloonEvent)
    *(.rodata._ZTV15TalkBalloonSign)
    *(.rodata._ZTV15TalkBalloonIcon)
    *(.rodata._ZTV12WipeGameOver)
    *(.rodata._ZTV9WipeKoopa)
    *(.rodata._ZTV12ShootingStar)
    *(.rodata._ZTVN9NrvKuribo18KuriboNrvNonActiveE)
    *(.rodata._ZN9LiveActor14receiveMessageEmP9HitSensorS1_)
    *(.rodata._ZTVN12NrvFlipPanel17FlipPanelNrvFrontE)
    *(.rodata._ZTVN17NrvStarPieceGroup16HostTypeNrvGroupE)
    *(.rodata._ZTV22CameraParamChunkID_Tmp)
    *(.rodata._ZTVN15NrvShootingStar27HostTypeNrvWaitForNextShootE)
    *(.rodata._ZTV21JointControlDelegatorI8NPCActorE)
    *(.rodata._ZTVN17NrvPunchingKinoko21PunchingKinokoNrvWaitE)
    *(.rodata._ZTVN20ImageEffectStateImpl16StateBloomNormalE)
    *(.rodata._ZNK11CubeGravity15calcFaceGravityERKN9JGeometry5TVec3IfEElPS2_Pf)
    *(.rodata._ZTV28MapPartsRailPointPassChecker)
    *(.rodata._ZTV14CameraDirector)
    *(.rodata._ZTV12CameraShaker)
    *(.rodata._ZTV12DemoDirector)
    *(.rodata._ZTV16AudCameraWatcher)
    *(.rodata._ZTV17AudEffectDirector)
    *(.rodata._ZTV19ClippingActorHolder)
    *(.rodata._ZTV16ClippingDirector)
    *(.rodata._ZTV19ClippingGroupHolder)
    *(.rodata._ZTV13ClippingJudge)
    *(.rodata._ZTV16SensorHitChecker)
    *(.rodata._ZTV22ShadowControllerHolder)
    *(.rodata._ZTV17CollisionDirector)
    *(.rodata._ZTV13LightDirector)
    *(.rodata._ZTV21SleepControllerHolder)
    *(.rodata._ZTV19SwitchWatcherHolder)
    *(.rodata._ZTV30SceneNameObjMovementController)
    *(.rodata._ZTV19StopSceneController)
    *(.rodata._ZTV21GameSceneLayoutHolder)
    *(.rodata._ZTVN11NrvChipBase15ChipBaseNrvWaitE)
    *(.rodata._ZN12SoundEmitter12exePlaySoundEv)
    *(.rodata._ZTVN14NrvEarthenPipe18EarthenPipeNrvWaitE)
    *(.rodata._ZTVN10NrvPenguin14PenguinNrvWaitE)
    *(.rodata._ZTV6Kuribo)
    *(.rodata._ZTV16MarioSearchLight)
    *(.rodata._ZTV12TornadoMario)
    *(.rodata._ZTV15AudBgmConductor)
    *(.rodata._ZTV17StarPieceDirector)
    *(.rodata._ZTV14MarioMessenger)
    *(.rodata._ZTV14EventSequencer)
    *(.rodata._ZTVN10NrvKinopio14KinopioNrvWaitE)
    *(.rodata._ZTV13J2DOrthoGraph)
    *(.rodata._ZTV10DemoRabbit)
    *(.rodata._ZTVN15NrvElectricRail19ElectricRailNrvWaitE)
    *(.rodata._ZTVN21NrvSimpleBreakableObj12HostTypeWaitE)
    *(.rodata._ZTV19J2DOrthoGraphSimple)
    *(.rodata._ZTV21JointControlDelegatorI20DynamicJointCtrlNodeE)
    *(.rodata._ZTV21JointControlDelegatorI19FirePressureRadiateE)
    *(.rodata._ZTVN14NrvCrystalCage18CrystalCageNrvWaitE)
    *(.rodata._ZN12_GLOBAL__N_1L16sWalkTargetTableE)
    *(.rodata._ZTV11CrystalCage)
    *(.rodata._ZTV11CoinRotater)
    *(.rodata._ZTV13CameraManGame)
    *(.rodata._ZTVN12NrvGameScene15GameSceneActionE)
    *(.rodata._ZTV20AstroChangeStageCube)
    *(.rodata._ZTV14MsgSharedGroup)
    *(.rodata._ZTV15AudioEffectArea)
    *(.rodata._ZTV14SegmentGravity)
    *(.rodata._ZTVN17NrvBenefitItemObj15HostTypeNrvWaitE)
    *(.rodata._ZTVN15NrvQuestionCoin12HostTypeWaitE)
    *(.rodata._ZTV23CamTranslatorCharmedFix)
    *(.rodata._ZZN6TDDraw21drawTextureBrightPassERKN9JGeometry5TVec2IfEEP10JUTTextureS4_hPKhE8kChannel)
    *(.rodata._ZTVN12NrvButterfly12HostTypeWaitE)
    *(.rodata._ZTVN15NrvShootingStar19HostTypeNrvShootingE)
    *(.rodata._ZTV11BloomEffect)
    *(.rodata._ZTV14J3DAnmColorKey)
    *(.rodata._ZTV4Tico)
    *(.rodata._ZL5p_rot)
    *(.rodata._ZTVN18NrvMapPartsRotator12HostTypeWaitE)
    *(.rodata._ZTV14MovieSubtitles)
    *(.rodata._ZTV16ProjectionMapSky)
    *(.rodata._ZTVN10NrvKinopio13KinopioNrvFarE)
    *(.rodata._ZTV15BeamGoRoundBeam)
    *(.rodata._ZN15TalkMessageCtrl11rootNodePreEb)
    *(.rodata._ZTV12SoundEmitter)
    *(.rodata._ZTV16CameraCharmedFix)
    *(.rodata._ZTV11ChipCounter)
    *(.rodata._ZTVN15NrvClipAreaDrop19ClipAreaDropNrvWaitE)
    *(.rodata._ZTV16ClipAreaShapeBox)
    *(.rodata._ZTVN12_GLOBAL__N_121LensFlareModelNrvShowE)
    *(.rodata._ZTVN13NrvKuriboMini19KuriboMiniNrvWanderE)
    *(.rodata._ZTVN12NrvItemBlock19ItemBlockNrvStandbyE)
    *(.rodata._ZTV3Sky)
    *(.rodata._ZTV17WalkerStateWander)
    *(.rodata._ZTV18CustomTagProcessor)
    *(.rodata._ZTV19PointGravityCreator)
    *(.rodata._ZTVN20NrvWaterCameraFilter23WaterCameraFilterNrvAirE)
    *(.rodata._ZTVN10NrvWoodBox14WoodBoxNrvWaitE)
    *(.rodata._ZTVN22NrvAnimStampController14HostNrvAnimEndE)
    *(.rodata._ZTV19ImageEffectDirector)
    *(.rodata._ZN12_GLOBAL__N_1L13buildFunctionEPKhhhhbRKNS_6InputsEP4Half)
    *(.rodata._ZTV9Butterfly)
    *(.rodata._ZTV7Penguin)
    *(.rodata._ZTV12QuestionCoin)
    *(.rodata._ZN12_GLOBAL__N_1L14sDontMoveParamE)
    *build/3ds/obj/src/Game/Player/MarioShadow.o(.rodata)
    *(.rodata._ZTVN10NrvBirikyu12HostTypeMoveE)
    *(.rodata._ZTV21JointControlDelegatorI7KoteBugE)
    *(.rodata._ZZNK17BloomEffectSimple4drawEvE8kWeights)
    *(.rodata._ZN4nw4r2ut14TextWriterBaseIwE9PrintImplEPKwi)
    *(.rodata._ZN19ImageEffectDirector20setBloomSimpleParamsEP15ImageEffectArea)
    *(.rodata._ZN4nw4r2ut14TextWriterBaseIwE16CalcLineRectImplEPNS0_4RectEPPKwi)
    *(.rodata._ZTV19FirePressureRadiate)
    *(.rodata._ZTV5Fluff)
    *(.rodata._ZTV10KuriboMini)
    *(.rodata._ZTV12ElectricRail)
    *(.rodata._ZTV9Sandstorm)
    *(.rodata._ZTVN11NrvGCapture15GCaptureNrvWaitE)
    *(.rodata._ZTVN14NrvSpaceCocoon18SpaceCocoonNrvStopE)
    *(.rodata._ZTVN13NrvSpinDriver17SpinDriverNrvWaitE)
    *(.rodata._ZTVN9NrvBigFan13BigFanNrvWaitE)
    *(.rodata._ZTV7WoodBox)
    *(.rodata._ZTV18CaptureScreenActor)
    *(.rodata._ZTV15ScreenPreserver)
    *(.rodata._ZTV14FurDrawManager)
    *(.rodata._ZTV15CollisionShadow)
    *(.rodata._ZZ51__wrap__ZNK21AudSoundNameConverter10getSoundIDEPKcmE11kFirstGroup)
    *(.rodata._ZTV9LavaSteam)
    *(.rodata._ZTV11EarthenPipe)
    *(.rodata._ZTV3Sun)
    *(.rodata._ZTV20CameraParamChunkGame)
    *(.rodata._ZTVN22NrvFirePressureRadiate27FirePressureRadiateNrvRelaxE)
    *(.rodata._ZTVN12_GLOBAL__N_131PlayerActionGuidanceWaitFocusInE)
    *(.rodata._ZTVN12NrvSignBoard16SignBoardNrvWaitE)
    *(.rodata._ZTVN11NrvTicoRail15TicoRailNrvTalkE)
    *(.rodata._ZZNK11OceanSphere10drawSphereEbbE6planes)
    *(.rodata._ZTV9ItemBlock)
    *(.rodata._ZN10MarioActor16playCommonEffectEPKc)
    *(.rodata._ZTV21CamTranslatorParallel)
    *(.rodata._ZTV8TicoRail)
    *(.rodata._ZTVN20NrvWalkerStateWander24WalkerStateWanderNrvWaitE)
    *(.rodata._ZTV11SpaceCocoon)
    *(.rodata._ZTV6BigFan)
    *(.rodata._ZTV19FollowCollisionArea)
    *(.rodata._ZTV15SuperSpinDriver)
    *(.rodata._ZTV24CamTranslatorObjParallel)
    *(.rodata._ZTVN10NrvKoteBug21HostTypeNrvNoCalcWaitE)
    *(.rodata._ZTVN14NrvPackunPetit23PackunPetitNrvNonActiveE)
    *(.rodata._ZTVN12NrvJetTurtle16JetTurtleNrvWaitE)
    *(.rodata._ZTVN13NrvLavaGeyser21HostTypeNrvWaitSwitchE)
    *(.rodata._ZTVN12NrvSandstorm21SandstormNrvNonActiveE)
    *(.rodata._ZTVN15NrvSoundEmitter22SoundEmitterNrvStandByE)
    *(.rodata._ZTVN11NrvHoneyBee15HoneyBeeNrvWaitE)
    *(.rodata._ZTVN17NrvSubmarineSteam13HostTypeSteamE)
    *(.rodata._ZTVN17NrvGCaptureTarget21GCaptureTargetNrvWaitE)
    *(.rodata._ZTV15SceneWipeHolder)
    *(.rodata._ZTV8BlueChip)
    *(.rodata._ZTV17GamePauseSequence)
    *(.rodata._ZTV12TimeUpLayout)
    *(.rodata._ZTV15TimeLimitLayout)
    *(.rodata._ZTV9EyeBeamer)
    *(.rodata._ZTVN14NrvPlantMember15HostTypeNrvHintE)
    *(.rodata._ZTVN20NrvMapPartsRailMover29HostTypeStopAtEndBeforeRotateE)
    *(.rodata._ZTVN6NrvAir10HostTypeInE)
    *(.rodata._ZTVN12NrvLavaSteam23HostTypeWaitForSwitchOnE)
    *(.rodata._ZTV8UFOSolid)
    *(.rodata._ZTVN9NrvRabbit13RabbitNrvTalkE)
    *(.rodata._ZTV15TrickRabbitSnow)
    *(.rodata._ZTV7WarpPod)
    *(.rodata._ZTV17LensFlareDirector)
    *(.rodata._ZTV17CameraObjParallel)
    *(.rodata._ZTV8GCapture)
    *(.rodata._ZTV10SpinDriver)
    *(.rodata._ZTV22MapPartsRailGuidePoint)
    *(.rodata._ZTV14StarPieceGroup)
    *(.rodata._ZL12sBlinkStates)
    *(.rodata._ZTV24PlaneInBoxGravityCreator)
    *(.rodata._ZTV13SpotMarkLight)
    *(.rodata._ZNK11CubeGravity17calcCornerGravityERKN9JGeometry5TVec3IfEElPS2_Pf)
    *(.rodata._ZTV10YellowChip)
    *(.rodata._ZTV9SignBoard)
    *(.rodata._ZTV7CocoNut)
    *(.rodata._ZTV23CamTranslatorFixedPoint)
    *(.rodata._ZTVN21NrvBigBubbleGenerator30BigBubbleGeneratorNrvNonActiveE)
    *(.rodata._ZTVN20NrvFlipPanelObserver24FlipPanelObserverNrvWaitE)
    *(.rodata._ZTVN26NrvIronCannonLauncherPoint30IronCannonLauncherPointNrvWaitE)
    *(.rodata._ZTVN12NrvLavaSteam16HostTypeSteamEndE)
    *(.rodata._ZTVN17NrvStarPieceGroup15HostTypeNrvFlowE)
    *(.rodata._ZTVN18NrvSuperSpinDriver22SuperSpinDriverNrvWaitE)
    *(.rodata._ZTVN10NrvUFOBase14UFOBaseNrvMoveE)
    *(.rodata._ZTVN13NrvDemoRabbit17DemoRabbitNrvDemoE)
    *(.rodata._ZTVN11NrvNPCActor15NPCActorNrvWaitE)
    *(.rodata._ZTVN20NrvMapPartsRailMover12HostTypeWaitE)
    *(.rodata._ZTVN20NrvWalkerStateWander24WalkerStateWanderNrvWalkE)
    *(.rodata._ZTV13HanachanParts)
    *(.rodata.dotab_stdnull)
    *build/3ds/obj/src/Game/Map/Flag.o(.rodata)
    *(.rodata._ZTV28BaseMatrixFollowTargetHolder)
    *(.rodata._ZTV26TextBoxRecursiveSetMessage)
    *(.rodata._ZN10MarioState4procEm)
    *(.rodata._ZTV7KoteBug)
    *(.rodata._ZTV4Flag)
    *(.rodata._ZTV16GlobalGravityObj)
    *(.rodata._ZTVN20NrvMapPartsRailMover28HostTypeStopAtEndAfterRotateE)
    *(.rodata._ZTV20PlayerActionGuidance)
    *(.rodata._ZTV12ClipAreaDrop)
    *(.rodata._ZTV21JointControlDelegatorI13TurnJointCtrlE)
    *(.rodata._ZTV18SoundEmitterSphere)
    *(.rodata._ZTV19CamTranslatorFollow)
    *(.rodata._ZTV25CamTranslatorWonderPlanet)
    *(.rodata._ZTVN8NrvGesso12GessoNrvWaitE)
    *(.rodata._ZTVN10NrvTakoHei19TakoHeiNrvNonActiveE)
    *(.rodata._ZTVN21NrvElectricRailMoving25ElectricRailMovingNrvWaitE)
    *(.rodata._ZTVN15NrvGravityLight19GravityLightNrvWaitE)
    *(.rodata._ZTVN15NrvPicketSwitch19PicketSwitchNrvWaitE)
    *(.rodata._ZTVN21NrvTreasureBoxCracked25TreasureBoxCrackedNrvWaitE)
    *(.rodata._ZTVN20ImageEffectStateImpl16StateBloomSimpleE)
    *(.rodata._ZTV18CamTranslatorTower)
    *(.rodata._ZTV10TexMtxCtrl)
    *(.rodata._ZTVN14NrvRailMoveObj12HostTypeWaitE)
    *(.rodata._ZTVN16NrvRotateMoveObj12HostTypeWaitE)
    *(.rodata._ZTVN28NrvKoopaBattleMapDamagePlate32KoopaBattleMapDamagePlateNrvWaitE)
    *(.rodata._ZTVN13NrvPalmIsland18PalmIslandNrvFloatE)
    *(.rodata._ZN14ActorLightCtrl16updateLightBlendEv)
    *(.rodata._ZTV18GroupSwitchWatcher)
    *(.rodata._ZTV5Metbo)
    *(.rodata._ZTV18BigBubbleGenerator)
    *(.rodata._ZTV15MorphItemNeoBee)
    *(.rodata._ZTV13GroundChecker)
    *(.rodata._ZTV20MoviePlayingSequence)
    *(.rodata._ZTVN18NrvFluffWindEffect26FluffWindEffectNrvBrowWindE)
    *(.rodata._ZTV14CameraParallel)
    *(.rodata._ZTV20CoconutTreeLeafGroup)
    *(.rodata._ZTV8HoneyBee)
    *(.rodata._ZTV13FullnessMeter)
    *(.rodata._ZTV19StageResultInformer)
    *(.rodata._ZTV21JointControlDelegatorI16SkeletalFishBabyE)
    *(.rodata._ZTV21JointControlDelegatorI11BegomanBabyE)
    *(.rodata._ZTV21JointControlDelegatorI11BegomanBaseE)
    *(.rodata._ZTV21JointControlDelegatorI12PressureBaseE)
    *(.rodata._ZTV9SnowFloor)
    *(.rodata._ZTV11PackunPetit)
    *(.rodata._ZN14AudSoundObject13limitVoiceOneE10JAISoundID)
    *(.rodata._ZTV17VolumeModelDrawer)
    *(.rodata._ZTV15WaterAreaHolder)
    *(.rodata._ZN12_GLOBAL__N_1L12sSpeedTableBE)
    *(.rodata._ZTV7TakoHei)
    *(.rodata._ZTV10PalmIsland)
    *(.rodata._ZTVN11NrvHanachan20HanachanPartsNrvWalkE)
    *(.rodata._ZTVN9NrvKanina12HostTypeWalkE)
    *(.rodata._ZTVN24NrvAnimationRandomPlayer12HostTypePlayE)
    *(.rodata._ZTVN14NrvOceanSphere18OceanSphereNrvWaitE)
    *(.rodata._ZTVN14NrvRaceManager18RaceManagerNrvWaitE)
    *(.rodata._ZTV15ClipAreaMovable)
    *(.rodata._ZTVN10NrvCocoNut14CocoNutNrvWaitE)
    *(.rodata._ZTVN13NrvDeadLeaves17DeadLeavesNrvWaitE)
    *(.rodata._ZTVN18NrvMorphItemObjNeo22MorphItemObjNeoNrvWaitE)
    *(.rodata._ZTVN22NrvWaterPressureBullet25WaterPressureBulletNrvFlyE)
    *(.rodata._ZTVN12NrvNoteFairy16NoteFairyNrvHideE)
    *(.rodata._ZTV11MirrorActor)
    *(.rodata._ZTV19InvisiblePolygonObj)
    *(.rodata._ZN5Mario16damageFloorCheckEv)
    *(.rodata._ZTV15YellowChipGroup)
    *(.rodata._ZTV6Rabbit)
    *(.rodata._ZTV16DepthOfFieldBlur)
    *(.rodata._ZTV10LavaGeyser)
    *(.rodata._ZTV17RaceManagerLayout)
    *(.rodata._ZTV14AudSoundObject)
    *(.rodata._ZTV23CamTranslatorFixedThere)
    *(.rodata._ZTVN8NrvMetbo17MetboNrvNonActiveE)
    *(.rodata._ZTV21KeyCamAnmDataAccessor)
    *(.rodata._ZTV12GravityLight)
    *(.rodata._ZTV18TreasureBoxCracked)
    *(.rodata._ZTV16CameraFixedPoint)
    *(.rodata._ZTV9WaterArea)
    *(.rodata._ZTV9BloomArea)
    *(.rodata._ZTV5Gesso)
    *(.rodata._ZTV12PicketSwitch)
    *(.rodata._ZTV10SmallStone)
    *(.rodata._ZTV25KoopaBattleMapDamagePlate)
    *(.rodata._ZTVN9NrvTakobo15HostTypeNrvMoveE)
    *(.rodata._ZTV6Kanina)
    *(.rodata._ZTV4Rock)
    *(.rodata._ZTV19WaterPressureBullet)
    *(.rodata._ZTV17WaterCameraFilter)
    *(.rodata._ZTV9FishGroup)
    *(.rodata.kFormats.18)
    *(.rodata._ZL15kAlphaChannelOp)
    *(.rodata._ZTV16CameraFixedThere)
    *(.rodata._ZTVN14NrvBegomanBaby21HostTypeNrvNoCalcWaitE)
    *(.rodata._ZTVN18NrvBombHeiLauncher15HostTypeNrvStopE)
    *(.rodata._ZTVN9NrvDossun17DossunNrvOnGroundE)
    *(.rodata._ZTVN12NrvEyeBeamer16EyeBeamerNrvWaitE)
    *(.rodata._ZTVN11NrvMeramera15MerameraNrvWaitE)
    *(.rodata._ZTVN6NrvAir11HostTypeOutE)
    *(.rodata._ZTVN11NrvBallRail15BallRailNrvWaitE)
    *(.rodata._ZTVN16NrvBreakableCage20BreakableCageNrvWaitE)
    *(.rodata._ZTVN20NrvClipAreaDropLaser24ClipAreaDropLaserNrvMoveE)
    *(.rodata._ZTV18ElectricRailMoving)
    *(.rodata._ZTVN22NrvFirePressureRadiate29FirePressureRadiateNrvRadiateE)
    *(.rodata._ZTVN33NrvFloaterFloatingForceTypeSpring12HostTypeWaitE)
    *(.rodata._ZTVN26NrvPeachCastleGardenPlanet30PeachCastleGardenPlanetNrvWaitE)
    *(.rodata._ZTVN15NrvPressureBase19PressureBaseNrvWaitE)
    *(.rodata._ZTVN7NrvRock11RockNrvMoveE)
    *(.rodata._ZTVN28NrvSubmarineVolcanoBigColumn32SubmarineVolcanoBigColumnNrvWaitE)
    *(.rodata._ZN4Tico17sFloatSeMinVolumeE)
    *(.rodata._ZTVN8NrvFluff24FluffNrvFreeWaitOnGroundE)
    *(.rodata._ZTVN8NrvUnizo12UnizoNrvWaitE)
    *(.rodata._ZTVN15NrvStringSpider15HostTypeNrvWaitE)
    *(.rodata._ZTVN19NrvTalkBalloonShort23TalkBalloonShortNrvTalkE)
    *(.rodata._ZTVN15NrvTalkDirector19TalkDirectorNrvTalkE)
    *(.rodata._ZTV17BloomEffectSimple)
    *(.rodata._ZTV18ElectricRailHolder)
    *(.rodata._ZTV30FloaterFloatingForceTypeSpring)
    *libg.a:libc_a-vfprintf.o(.rodata.zeroes.0)
    *(.rodata._ZTV11CameraTower)
    *(.rodata._ZTV14SubmarineSteam)
    *(.rodata._ZTV15BombHeiLauncher)
    *(.rodata._ZTV6Dossun)
    *(.rodata._ZTV8Meramera)
    *(.rodata._ZTV6Takobo)
    *(.rodata._ZTV13BreakableCage)
    *(.rodata._ZTV25SubmarineVolcanoBigColumn)
    *(.rodata._ZTV12PlayerSeArea)
    *(.rodata._ZN12_GLOBAL__N_1L10colorInputEmRKNS_6InputsE)
    *(.rodata._ZTV9NoteGroup)
    *(.rodata._ZL10lightColor)
    *(.rodata._ZTV12CameraFollow)
    *(.rodata._ZTV18CameraWonderPlanet)
    *(.rodata._ZTV7Rosetta)
    *(.rodata._ZTV15SurfingGuidance)
    *(.rodata._ZTV16CamTranslatorFix)
    *(.rodata._ZTVN25NrvBegomanAttackPermitter15HostTypeNrvWaitE)
    *(.rodata._ZTVN11NrvKabokuri15KabokuriNrvWalkE)
    *(.rodata._ZTVN11NrvKarikari21HostTypeNrvNoCalcWaitE)
    *(.rodata._ZTV16DiskTorusGravity)
    *(.rodata._ZTVN24NrvBlueStarCupsulePlanet28BlueStarCupsulePlanetNrvWaitE)
    *(.rodata._ZTVN7NrvCoin16CoinNrvNonActiveE)
    *(.rodata._ZTVN19NrvGravityLightRoad23GravityLightRoadNrvWaitE)
    *(.rodata._ZTVN18NrvMapPartsRotator17HostTypeStopAtEndE)
    *(.rodata._ZTVN12NrvPowerStar16PowerStarNrvWaitE)
    *(.rodata._ZTVN16NrvRotateMoveObj12HostTypeStopE)
    *(.rodata._ZTVN17NrvSphereRailDash21SphereRailDashNrvWaitE)
    *(.rodata._ZTVN12NrvCaretaker16CaretakerNrvTalkE)
    *(.rodata._ZTVN10NrvKinopio15KinopioNrvMountE)
    *(.rodata._ZTVN15NrvPenguinRacer19PenguinRacerNrvWaitE)
    *(.rodata._ZTVN16NrvRunawayRabbit24RunawayRabbitNrvNoActiveE)
    *(.rodata._ZTVN23NrvRunawayRabbitCollect27RunawayRabbitCollectNrvWaitE)
    *(.rodata._ZTVN21NrvTrickRabbitFreeRun26TrickRabbitSnowNrvWaitSnowE)
    *(.rodata._ZTVN10NrvTrapeze14TrapezeNrvStopE)
    *(.rodata._ZN9JASDriver9sMixFuncsE)
    *(.rodata._ZTVN12NrvAstroCore16AstroCoreNrvWaitE)
    *(.rodata._ZTVN22NrvAstroCountDownPlate26AstroCountDownPlateNrvDeadE)
    *(.rodata._ZTVN14NrvEarthenPipe18EarthenPipeNrvHideE)
    *(.rodata._ZTVN18NrvSuperSpinDriver27SuperSpinDriverNrvEmptyWaitE)
    *(.rodata._ZTVN7NrvPole11PoleNrvFreeE)
    *(.rodata._ZTVN7NrvHalo14HostTypeAppearE)
    *(.rodata._ZTVN20NrvPhantomShipBridge12HostTypeWaitE)
    *(.rodata._ZTVN12_GLOBAL__N_119MogucchiHillNrvMoveE)
    *(.rodata._ZTVN13NrvDemoRabbit17DemoRabbitNrvWaitE)
    *(.rodata._ZTV13ChooChooTrain)
    *(.rodata._ZTV17PhantomShipBridge)
    *(.rodata._ZTV5Unizo)
    *(.rodata._ZTV12StringSpider)
    *(.rodata._ZTV18StringSpiderString)
    *(.rodata._ZTVN18NrvScenarioStarter32ScenarioStarterShowWelcomeLayoutE)
    *(.rodata._ZTV17FlipPanelObserver)
    *(.rodata._ZNK20GameEventFlagChecker5canOnEPKc)
    *(.rodata._ZTV14DemoWipeKeeper)
    *(.rodata._ZTV8Kabokuri)
    *(.rodata._ZTV8Karikari)
    *(.rodata._ZTV11CoconutTree)
    *(.rodata._ZTV16GravityLightRoad)
    *(.rodata._ZTV4Pole)
    *(.rodata._ZTV8BasaBasa)
    *(.rodata._ZTVN17NrvBeeFlowerHover21BeeFlowerHoverNrvWaitE)
    *(.rodata._ZTV6Butler)
    *(.rodata._ZTV12JASSeqParser)
    *(.rodata._ZN17NWC24MessengerSub9SendState13appearSysInfoEPKcl.str2.4)
    *(.rodata._ZTV19MarioLauncherLayout)
    *(.rodata._ZTV14PrologueLetter)
    *(.rodata._ZTV19ProloguePictureBook)
    *(.rodata._ZTV18CubeGravityCreator)
    *(.rodata.__ssvfscanf_r.str1.1)
    *(.rodata._ZTV14BeeFlowerHover)
    *(.rodata._ZTV9PowerStar)
    *(.rodata._ZTV9Caretaker)
    *(.rodata._ZN14ActorLightCtrl21resetCurrentLightInfoEv)
    *(.rodata._ZN14ActorLightCtrl5resetEv)
    *(.rodata._ZTVN15NrvShootingStar22HostTypeNrvPreShootingE)
    *(.rodata._ZTVN8NrvMetbo12MetboNrvWaitE)
    *(.rodata._ZN12_GLOBAL__N_1L19sCategoryNamePrefixE)
    *(.rodata.storeTexels)
    *(.rodata._ZTV16GlaringLightArea)
    *(.rodata._ZTV23TripodBossStepStartArea)
    *(.rodata._ZTV17CamTranslatorAnim)
    *(.rodata._ZTVN13NrvJumpBeamer17JumpBeamerNrvHideE)
    *(.rodata._ZTVN8NrvKaron18HostTypeNrvFixWaitE)
    *(.rodata._ZTVN12NrvAirBubble16AirBubbleNrvMoveE)
    *(.rodata._ZTVN14NrvAnmModelObj12HostTypeWaitE)
    *(.rodata._ZTVN14NrvCandlestand16HostTypeWaitFireE)
    *(.rodata._ZTVN14NrvCandlestand12HostTypeBurnE)
    *(.rodata._ZTV13BlueChipGroup)
    *(.rodata._ZTVN15NrvElectricBall12HostTypeMoveE)
    *(.rodata._ZTVN33NrvFloaterFloatingForceTypeNormal21HostTypeMoveOffPlayerE)
    *(.rodata._ZTVN14NrvLavaFloater13HostTypeFloatE)
    *(.rodata._ZTVN22NrvLavaHomeVolcanoFlow12HostTypeWaitE)
    *(.rodata._ZTVN12NrvLotusLeaf12HostTypeWaitE)
    *(.rodata._ZTVN14NrvMapObjActor12HostTypeMoveE)
    *(.rodata._ZTVN26NrvMapPartsRailGuideDrawer15HostTypeDrawAllE)
    *(.rodata._ZTVN22NrvMapPartsRailRotator12HostTypeWaitE)
    *(.rodata._ZTVN16NrvMarioLauncher20MarioLauncherNrvWaitE)
    *(.rodata._ZTVN14NrvRockCreator20RockCreatorNrvActiveE)
    *(.rodata._ZTVN14NrvRockCreator22RockCreatorNrvDeactiveE)
    *(.rodata._ZTVN20NrvSideSpikeMoveStep24SideSpikeMoveStepNrvWaitE)
    *(.rodata._ZTVN10NrvSnowMan14SnowManNrvWaitE)
    *(.rodata._ZTVN14NrvCollectTico18CollectTicoNrvWaitE)
    *(.rodata._ZTVN10NrvPenguin14PenguinNrvDiveE)
    *(.rodata._ZTVN15NrvPenguinCoach19PenguinCoachNrvPrepE)
    *(.rodata._ZTVN16NrvPenguinMaster20PenguinMasterNrvWaitE)
    *(.rodata._ZTVN14NrvRunawayTico20RunawayTicoNrvGuide0E)
    *(.rodata._ZTVN10NrvSurfRay20SurfRayNrvWaitPlayerE)
    *(.rodata._ZZN20ImageEffectLocalUtil11drawTextureEP10JUTTexturellhNS_12ETexDrawTypeEE6kModes)
    *(.rodata._ZTVN20ImageEffectStateImpl17StateDepthOfFieldE)
    *(.rodata._ZTVN20NrvStarPointerLayout21HostTypeNrvInvalidateE)
    *(.rodata._ZTV10BackButton)
    *(.rodata._ZTVN11NrvTicoRail18TicoRailNrvGoodByeE)
    *(.rodata._ZTV13MarioSideStep)
    *(.rodata._ZTVN14NrvScrewSwitch18ScrewSwitchNrvWaitE)
    *(.rodata._ZTVN12NrvUFOKinoko12HostTypeWaitE)
    *(.rodata._ZTVN19NrvDesertMovingLand15HostTypeWaitTopE)
    *libm.a:libm_a-sf_atan.o(.rodata.atanlo)
    *libm.a:libm_a-sf_atan.o(.rodata.atanhi)
    *(.rodata._ZTV5Karon)
    *(.rodata._ZTV15ClipFieldSwitch)
    *(.rodata._ZTV11LavaFloater)
    *(.rodata._ZTV9NoteFairy)
    *(.rodata._ZTV19GalaxyMapController)
    *(.rodata._ZTV30FloaterFloatingForceTypeNormal)
    *(.rodata._ZTV23IronCannonLauncherPoint)
    *(.rodata._ZTV19AstroCountDownPlate)
    *(.rodata._ZTV10CameraAnim)
    *(.rodata._ZTV9CameraFix)
    *(.rodata._ZTV21SegmentGravityCreator)
    *(.rodata._ZTV18WireGravityCreator)
    *(.rodata._ZTV7Trapeze)
    *(.rodata._ZTV8BallRail)
    *(.rodata._ZTV9LotusLeaf)
    *(.rodata._ZTV13MarioLauncher)
    *(.rodata._ZTV7SnowMan)
    *(.rodata._ZTV13PenguinMaster)
    *(.rodata._ZTV13RunawayRabbit)
    *(.rodata._ZTV7SurfRay)
    *(.rodata._ZTV14FlexibleSphere)
    *(.rodata._ZTV16SoundEmitterCube)
    *(.rodata._ZTV24CameraShakePatternSingly)
    *(.rodata._ZTV11OceanSphere)
    *(.rodata._ZTV16TalkMessageFuncMIP6ButlerMS0_FbmEE)
    *(.rodata._ZTV10WarpPodMgr)
    *(.rodata._ZTV14TalkStateShort)
    *(.rodata._ZTV10JumpBeamer)
    *(.rodata._ZTV27MarioShadowProjmapMtxSetter)
    *(.rodata._ZTV19MapPartsRailRotator)
    *(.rodata._ZTVN2MR10FunctorV0MIPK18PlantStalkDrawInitMS1_KFvvEEE)
    *(.rodata._ZTVN2MR10FunctorV0MIPK19TrapezeRopeDrawInitMS1_KFvvEEE)
    *(.rodata._ZTV18WaterPlantDrawInit)
    *(.rodata._ZTV15FluffWindEffect)
    *(.rodata._ZTV18MorphItemNeoTeresa)
    *(.rodata._ZTV9AirBubble)
    *(.rodata._ZTV11RunawayTico)
    *(.rodata._ZTV11ScrewSwitch)
    *(.rodata._ZTV21JointControlDelegatorI5SyatiE)
    *(.rodata._ZTV21JointControlDelegatorI8TamakoroE)
    *(.rodata._ZN12_GLOBAL__N_1L10sTextColorE)
    *(.rodata._ZTV23TriangleFilterDelegatorI10MarioActorE)
    *(.rodata._ZTV17BegomanSpringHead)
    *(.rodata._ZTV11RaceManager)
    *(.rodata._ZTV17ClipAreaDropLaser)
    *(.rodata._ZTV14SphereRailDash)
    *(.rodata._ZNK11CubeGravity15calcEdgeGravityERKN9JGeometry5TVec3IfEElPS2_Pf.part.0)
    *(.rodata._ZTV9GalaxyMap)
    *(.rodata._ZTV19GalaxyMapBackground)
    *(.rodata._ZTV21GalaxyMapSelectButton)
    *(.rodata._ZTV13PowerStarList)
    *(.rodata._ZTV5Syati)
    *(.rodata._ZTV17MechanicKoopaMini)
    *(.rodata._ZTV15BigBubbleHolder)
    *(.rodata._ZTV16HeatHazeDirector)
    *(.rodata._ZTV6Petari)
    *(.rodata._ZTV12ElectricBall)
    *(.rodata._ZTV19LavaHomeVolcanoFlow)
    *(.rodata._ZTV14SnowplowSwitch)
    *(.rodata._ZTV17PurpleCoinCounter)
    *(.rodata._ZTV23MapPartsRailGuideDrawer)
    *(.rodata._ZTV21LavaHomeSeesawRotator)
    *(.rodata._ZTV14LavaProminence)
    *(.rodata._ZTV11RockCreator)
    *(.rodata._ZN11MarioModule11startPadVibEm)
    *(.rodata._ZTVN21NrvDinoPackunEggshell25DinoPackunEggShellNrvWaitE)
    *(.rodata._ZTVN20NrvKoopaSequencerVs330KoopaSequencerVs3NrvWaitPlayerE)
    *(.rodata._ZTVN12_GLOBAL__N_123SkeletalFishBabyNrvSwimE)
    *(.rodata._ZTVN13NrvTripodBoss22TripodBossNrvNonActiveE)
    *(.rodata._ZTVN11NrvHanachan23HanachanNrvHanachanWalkE)
    *(.rodata._ZTVN14NrvJumpGuarder18JumpGuarderNrvHideE)
    *(.rodata._ZTVN9NrvKameck13KameckNrvMoveE)
    *(.rodata._ZTVN13NrvKameckBeam18KameckBeamNrvShootE)
    *(.rodata._ZTVN9NrvKuribo15KuriboNrvWanderE)
    *(.rodata._ZTVN7NrvMogu19HostTypeNrvHideWaitE)
    *(.rodata._ZTVN12_GLOBAL__N_113PetariNrvLurkE)
    *(.rodata._ZTVN9NrvTeresa13TeresaNrvWalkE)
    *(.rodata._ZTVN23NrvQuakeEffectGenerator12HostTypeWaitE)
    *(.rodata._ZTVN21NrvAirBubbleGenerator25AirBubbleGeneratorNrvWaitE)
    *(.rodata._ZTVN12NrvAstroDome16AstroDomeNrvWaitE)
    *(.rodata._ZTVN20NrvAstroDomeBlueStar24AstroDomeBlueStarNrvWaitE)
    *(.rodata._ZTVN15NrvAstroDomeSky19AstroDomeSkyNrvHideE)
    *(.rodata._ZTVN13NrvBallOpener17BallOpenerNrvWaitE)
    *(.rodata._ZTVN20NrvBeamGoRoundPlanet24BeamGoRoundPlanetNrvWaitE)
    *(.rodata._ZTVN15NrvElectricBall12HostTypeWaitE)
    *(.rodata._ZTVN23NrvExterminationChecker31ExterminationCheckerNrvWatchingE)
    *(.rodata._ZTVN17NrvHipDropMoveObj12HostTypeWaitE)
    *(.rodata._ZTVN16NrvHipDropSwitch19HipDropSwitchNrvOffE)
    *(.rodata._ZTVN11NrvJumpHole15JumpHoleNrvWaitE)
    *(.rodata._ZTVN12NrvJumpStand16JumpStandNrvWaitE)
    *(.rodata._ZTVN24NrvLavaHomeSeesawRotator12HostTypeStayE)
    *(.rodata._ZTVN21NrvLavaJamboSunPlanet12HostTypeWaitE)
    *(.rodata._ZTVN17NrvLavaProminence15HostTypeNrvWaitE)
    *(.rodata._ZTVN17NrvLavaProminence15HostTypeNrvSignE)
    *(.rodata._ZN17MapPartsRailMover12restartAtEndEv)
    *(.rodata._ZTVN20NrvMapPartsRailMover31HostTypeStopAtPointBeforeRotateE)
    *(.rodata._ZTVN20NrvMapPartsRailMover30HostTypeStopAtPointAfterRotateE)
    *(.rodata._ZTVN24NrvOceanFloaterLandParts12HostTypeWaitE)
    *(.rodata._ZTVN15NrvPhantomTorch12HostTypeWaitE)
    *(.rodata._ZTVN20NrvPressureMessenger24PressureMessengerNrvSyncE)
    *(.rodata._ZTVN14NrvRailMoveObj12HostTypeDoneE)
    *(.rodata._ZTVN7NrvRock13RockNrvAppearE)
    *(.rodata._ZTVN21NrvRosettaPictureBook15HostTypeNrvWaitE)
    *(.rodata._ZTVN20NrvSnowCapsulePlanet29SnowCapsulePlanetNrvCloseWaitE)
    *(.rodata._ZTVN18NrvSuperSpinDriver27SuperSpinDriverNrvNonActiveE)
    *(.rodata._ZTVN15NrvTreasureSpot19TreasureSpotNrvWaitE)
    *(.rodata._ZTVN16NrvTsukidashikun21TsukidashikunNrvRelaxE)
    *(.rodata._ZTVN10NrvUFOBase14UFOBaseNrvWaitE)
    *(.rodata._ZTVN14NrvValveSwitch18ValveSwitchNrvWaitE)
    *(.rodata._ZTVN11NrvHoneyBee22HoneyBeeNrvDropLectureE)
    *(.rodata._ZTVN15NrvPenguinCoach19PenguinCoachNrvWaitE)
    *(.rodata._ZTVN16NrvPenguinSkater20PenguinSkaterNrvWaitE)
    *(.rodata._ZTVN8NrvSyati9SyatiWaitE)
    *(.rodata._ZTVN8NrvSyati16SyatiHideOnShoreE)
    *(.rodata._ZTVN7NrvTico11TicoNrvTalkE)
    *(.rodata._ZTVN28NrvTrickRabbitFreeRunCollect29TrickRabbitSnowCollectNrvWaitE)
    *(.rodata._ZTV10PlantStalk)
    *(.rodata._ZTVN12NrvSwingRope16SwingRopeNrvStopE)
    *(.rodata._ZTVN11NrvTamakoro26TamakoroNrvStandByTutorialE)
    *(.rodata._ZTVN19NrvTamakoroTutorial16HostTypeNrvFirstE)
    *(.rodata._ZTVN24NrvCounterLayoutAppearer28CounterLayoutAppearerNrvShowE)
    *(.rodata._ZTVN20NrvPurpleCoinCounter24PurpleCoinCounterNrvWaitE)
    *(.rodata._ZTVN22NrvStarPointerGuidance17HostTypeNrvWait1PE)
    *(.rodata._dtoa_r)
    *(.rodata._ZTVN15NrvTalkDirector19TalkDirectorNrvPrepE)
    *(.rodata._ZTVN23NrvKoopaBattleMapPlanet27KoopaBattleMapPlanetNrvWaitE)
    *(.rodata._ZTVN11NrvBasaBasa16BasaBasaNrvChaseE)
    *(.rodata._ZTVN11NrvBasaBasa25BasaBasaNrvQuickTurnStartE)
    *(.rodata._ZTVN11NrvBasaBasa20BasaBasaNrvQuickTurnE)
    *(.rodata._ZTV13HipDropSwitch)
    *(.rodata._ZTV14LavaHomeSeesaw)
    *(.rodata._ZTV8Tamakoro)
    *(.rodata._ZTV16TamakoroTutorial)
    *(.rodata._ZTV19BigBubbleCameraArea)
    *(.rodata._ZTV15SimpleBloomArea)
    *(.rodata._ZTV6Teresa)
    *(.rodata._ZTV18AirBubbleGenerator)
    *(.rodata._ZTV10BallOpener)
    *(.rodata._ZTV8JumpHole)
    *(.rodata._ZTV9JumpStand)
    *(.rodata._ZTV18LavaJamboSunPlanet)
    *(.rodata._ZTV21OceanFloaterLandParts)
    *(.rodata._ZTV14SpiderMapBlock)
    *(.rodata._ZN11MarioModule11startCamVibEm)
    *(.rodata._ZTV16KarikariDirector)
    *(.rodata._ZTV21GalaxyNamePlateDrawer)
    *(.rodata._ZTV15TalkStateNormal)
    *(.rodata._ZTV9MarioSwim)
    *(.rodata.CSWTCH.19)
    *(.rodata._ZTV22BegomanAttackPermitter)
    *(.rodata._ZTV6Kameck)
    *(.rodata._ZTV17AstroDomeBlueStar)
    *(.rodata._ZTV14GCaptureRibbon)
    *(.rodata._ZTV20RunawayRabbitCollect)
    *(.rodata._ZTV16AstroOverlookObj)
    *(.rodata._ZTV9IconComet)
    *(.rodata._ZTV15BombTimerLayout)
    *(.rodata._ZTV19GalaxyConfirmLayout)
    *(.rodata._ZTV22GalaxySelectBackButton)
    *(.rodata._ZTV16GalaxySelectInfo)
    *(.rodata._ZTV22PictureBookCloseButton)
    *(.rodata._ZTV17PictureBookLayout)
    *(.rodata._ZTVN14NrvCinemaFrame27CinemaFrameNrvFrameToScreenE)
    *(.rodata._ZTVN12_GLOBAL__N_116ScenarioTitleEndE)
    *(.rodata._ZTVN20NrvMechanicKoopaMini21HostTypeNrvWalkOnRailE)
    *(.rodata._ZTV18DinoPackunEggShell)
    *(.rodata._ZTV11JumpGuarder)
    *(.rodata._ZTV12RosettaChair)
    *(.rodata._ZTV18RosettaPictureBook)
    *(.rodata._ZTV11ValveSwitch)
    *(.rodata._ZTV17MoviePlayerSimple)
    *(.rodata._ZTV9BtpPlayer)
    *(.rodata._ZTV15DemoSoundKeeper)
    *(.rodata._ZTV5Koopa)
    *(.rodata._ZTV12AstroDomeSky)
    *(.rodata._ZTV13PenguinSkater)
    *(.rodata._ZTV16DepthOfFieldArea)
    *(.rodata._ZTV12DemoExecutor)
    *(.rodata._ZTV16FallOutFieldDraw)
    *(.rodata._ZTV16SkeletalFishBaby)
    *(.rodata._ZTV4Mogu)
    *(.rodata._ZTV9OceanRing)
    *(.rodata._ZTV20LavaProminenceTriple)
    *(.rodata._ZTV9SwingRope)
    *(.rodata._ZTV18DiskGravityCreator)
    *(.rodata._ZTV19PlaneGravityCreator)
    *(.rodata._ZTV29PlaneInCylinderGravityCreator)
    *(.rodata._ZN5Mario20checkAndTryForceJumpEv)
    *(.rodata._ZTV18PlantStalkDrawInit)
    *(.rodata._ZTV19TrapezeRopeDrawInit)
    *(.rodata._ZTV10KameckBeam)
    *(.rodata._ZTV21MirrorReflectionModel)
    *(.rodata._ZTV11CollectTico)
    *(.rodata._ZTV20KoopaBattleMapPlanet)
    *(.rodata._ZTV25MirrorReflectionMtxSetter)
    *(.rodata._ZTVN10NrvCreeper14CreeperNrvFreeE)
    *(.rodata._ZTVN2MR10FunctorV0MIPK14SwingRopeGroupMS1_KFvvEEE)
    *(.rodata._ZTVN20NrvMechanicKoopaMini15HostTypeNrvWaitE)
    *(.rodata._ZTV30SkeletalFishBossBattleDirector)
    *(.rodata._ZTV12MirrorCamera)
    *(.rodata._ZTV16OceanHomeMapCtrl)
    *(.rodata._ZTV10TripodBoss)
    *(.rodata._ZTV11KuriboChief)
    *(.rodata._ZTV9OceanBowl)
    *(.rodata._ZTV16CollisionBlocker)
    *(.rodata._ZTV12PhantomTorch)
    *(.rodata._ZTV17PressureMessenger)
    *(.rodata._ZTV17KoopaSequencerVs3)
    *(.rodata._ZTV8HazeCube)
    *(.rodata._ZTV11MessageArea)
    *(.rodata._ZTV15QuakeEffectArea)
    *(.rodata._ZTV11RestartCube)
    *(.rodata._ZN5Mario9doLandingEv)
    *(.rodata._ZTV12OtaKingMagma)
    *(.rodata._ZTV20SkeletalFishBossHead)
    *(.rodata._ZTV8Hanachan)
    *(.rodata._ZTV20OceanRingPipeOutside)
    *(.rodata._ZTV20QuakeEffectGenerator)
    *(.rodata._ZTV20ExterminationChecker)
    *(.rodata._ZTV22TrickRabbitSnowCollect)
    *(.rodata._ZTV7Creeper)
    *(.rodata._ZN5Mario7tryJumpEv)
    *(.rodata._ZN10MarioActor7endRushEPK11RushEndInfo)
    *(.rodata._ZTV14SwingRopeGroup)
    *(.rodata._ZN3rvl12formatStringIcEEjPT_jPKS1_St9__va_list)
    *(.rodata._ZTV10DinoPackun)
    *(.rodata._ZTV13OceanRingPipe)
    *(.rodata._ZTV19OceanRingPipeInside)
}
.data : {
    *(.data.sInterruptsEnabled)
    *(.data.sNextFrameDrawn)
    *(.data.sOpsRun)
    *(.data.sOpsRecorded)
    *(.data._ZN12_GLOBAL__N_1L16sDirectWriteMaskE)
    *(.data._ZN12_GLOBAL__N_1L20sDirectAlphaTestFuncE)
    *(.data._ZN12_GLOBAL__N_1L16sDirectDepthFuncE)
    *(.data._ZN12_GLOBAL__N_1L15sDirectBlendDstE)
    *(.data._ZL12sExpectCount)
    *(.data.sSpeakers)
    *(.data._ZN12_GLOBAL__N_1L15sDirectBlendSrcE)
    *(.data._ZL12sDeliverable)
    *(.data.sFlushIndexLo)
    *(.data.sFlushVertexLo)
    *(.data.sPersistentIndexDirtyLo)
    *(.data.sPersistentDirtyLo)
    *(.data.sNative)
    *(.data.sBoundWindow)
    *(.data._ZN12_GLOBAL__N_1L7sSerialE)
    *(.data._ZN12_GLOBAL__N_1L11sDeltaAlphaE)
    *(.data.sKickCheckEvery)
    *(.data.sRunLock)
    *(.data._ZL19sCaptureImagesEpoch)
    *(.data._ZN12_GLOBAL__N_1L4sPrmE)
    *(.data._ZL11sNameTables)
    *(.data._ZN12_GLOBAL__N_1L15sDirectViewModeE)
    *(.data._ZL6jpa_dl)
    *(.data._ZN12_GLOBAL__N_1L13sPartsChangesE)
    *(.data.sBoundLayout)
    *(.data._ZN12_GLOBAL__N_1L8sFarPassE)
    *(.data.sDrawnAgainFirst)
    *(.data._ZZN9J3DTexMtx10calcTexMtxEPA4_KfE5qMtx2)
    *(.data._ZL7jpa_crd)
    *(.data._ZN12_GLOBAL__N_1L14sDirectScissorE)
    *(.data.sPerfDetail)
    *(.data._ZN6TDDraw12_GLOBAL__N_1L21sImmediateVertexColorE)
    *(.data._ZN9JASDriver10sSubFramesE)
    *(.data._ZL13sGravityCount)
    *(.data._ZN9JASDriver8sDacRateE)
    *(.data._ZL6sLinks)
    *(.data._ZN12_GLOBAL__N_1L10sColorModeE)
    *(.data.sGpuKick)
    *(.data.sMerge)
    *(.data._ZN12NrvStarPiece19HostTypeNrvFloating9sInstanceE)
    *(.data._ZZN9J3DTexMtx10calcTexMtxEPA4_KfE4qMtx)
    *(.data._ZN22NrvAnimScaleController26AnimScaleControllerNrvStop9sInstanceE)
    *(.data._ZN12_GLOBAL__N_1L8sMeSoundE)
    *(.data.sEfbDoneFrame)
    *(.data._ZL9tmpmtx_ry)
    *(.data._ZN12_GLOBAL__N_1L10sAlphaHighE)
    *(.data._ZN12_GLOBAL__N_1L8jpa_dl_xE)
    *(.data._ZN7NrvCoin10CoinNrvFix9sInstanceE)
    *(.data._ZN12_GLOBAL__N_1L6jpa_dlE)
    *(.data.sEfbCopyFrame)
    *(.data.sFrameMs)
    *(.data._ZN22NrvStarPointerGuidance18HostTypeNrvEndWait9sInstanceE)
    *(.data._ZL9tmpmtx_rz)
    *(.data._ZL9tmpmtx_rx)
    *(.data._ZN24NrvCounterLayoutAppearer28CounterLayoutAppearerNrvHide9sInstanceE)
    *(.data._ZN12NrvStarPiece15HostTypeNrvFall9sInstanceE)
    *(.data._ZN16NrvCollapsePlane20CollapsePlaneNrvWait9sInstanceE)
    *(.data.framerateCounter)
    *(.data.framerate)
    *(.data.sClearColor)
    *(.data.sWorkMs)
    *(.data.sLastEfbReadFrame)
    *(.data._ZL14DSP_MIXERLEVEL)
    *(.data._ZN19NrvStarPieceShooter15HostTypeNrvWait9sInstanceE)
    *(.data.sLogThreadRunning)
    *(.data.sConsoleLog)
    *(.data.sUndrawnLoopMs)
    *(.data.sDrawnLoopMs)
    *(.data._ZN12NrvStarPiece19HostTypeNrvRailMove9sInstanceE)
    *(.data._ZZN9JASDriver9updateDSPEvE7history)
    *(.data._ZN7NrvFish13FishNrvWander9sInstanceE)
    *(.data._ZN14NrvAstroMapObj18AstroMapObjNrvDead9sInstanceE)
    *(.data._ZN20NrvMapPartsRailMover12HostTypeMove9sInstanceE)
    *(.data._ZN12NrvSpaceMine12HostTypeWait9sInstanceE)
    *(.data.sLastBeginVBlank)
    *(.data.sDepthKeptFrame)
    *(.data.sLastFrameVBlank)
    *(.data._ZN13NrvMarioActor17MarioActorNrvWait9sInstanceE)
    *(.data._ZN17NWC24MessengerSub12_GLOBAL__N_116SendStateNrvWait9sInstanceE)
    *(.data._ZN12_GLOBAL__N_127GameScenePauseControlNormal9sInstanceE)
    *(.data._ZN17NrvPlayTimerScene20PlayTimerSceneNormal9sInstanceE)
    *(.data._ZN22NrvScenarioSelectScene30ScenarioSelectSceneNrvDeactive9sInstanceE)
    *(.data._ZN12_GLOBAL__N_119BatteryInfoNoneHide9sInstanceE)
    *(.data._ZN12_GLOBAL__N_118BatteryInfoEnought9sInstanceE)
    *(.data._ZN19NrvHomeButtonLayout24HomeButtonLayoutDeactive9sInstanceE)
    *(.data._ZN20NrvStarPointerLayout23HostTypeNrvNotConnected9sInstanceE)
    *(.data._ZN12_GLOBAL__N_126GameSequenceProgressNormal9sInstanceE)
    *(.data._ZN13NrvGameSystem16GameSystemNormal9sInstanceE)
    *(.data._ZN12_GLOBAL__N_129GameSystemErrorWatcherNoError9sInstanceE)
    *(.data._ZN33NrvGameSystemResetAndPowerProcess37GameSystemResetAndPowerProcessPolling9sInstanceE)
    *(.data._ZN28NrvGameSystemSceneController31GameSystemSceneControllerNormal9sInstanceE)
    *(.data._ZN12_GLOBAL__N_135GameSystemStationedArchiveLoaderEnd9sInstanceE)
    *(.data._ZN12_GLOBAL__N_132SaveDataBannerCreatorNoOperation9sInstanceE)
    *(.data._ZN12_GLOBAL__N_133SaveDataHandleSequenceNoOperation9sInstanceE)
    *(.data._ZN12_GLOBAL__N_119SaveDataHandlerWait9sInstanceE)
    *(.data._ZN12_GLOBAL__N_125StorySequenceExecutorIdle9sInstanceE)
    *(.data._ZL12sOutputLevel)
    *(.data._ZN12_GLOBAL__N_125StopSceneStateControlNone9sInstanceE)
    *(.data._ZN13NrvCameraInfo17CameraInfoNrvHide9sInstanceE)
    *(.data._ZN14NrvCoinCounter18CoinCounterNrvHide9sInstanceE)
    *(.data._ZN26NrvCounterLayoutController38CounterLayoutControllerNrvPlayerMoving9sInstanceE)
    *(.data._ZN14NrvMeterLayout18MeterLayoutNrvWait9sInstanceE)
    *(.data._ZN13NrvPlayerLeft17PlayerLeftNrvHide9sInstanceE)
    *(.data._ZN19NrvStarPieceCounter23StarPieceCounterNrvHide9sInstanceE)
    *(.data._ZN20NrvStarPointerLayout26HostTypeNrvHideImmediately9sInstanceE)
    *(.data._ZN6NrvSky12HostTypeWait9sInstanceE)
    *(.data._ZN15NrvTalkDirector19TalkDirectorNrvWait9sInstanceE)
    *(.data._ZN12JPABaseShape4st_cE)
    *(.data._ZN14NrvRailMoveObj12HostTypeMove9sInstanceE)
    *(.data._ZN15NrvSoundEmitter24SoundEmitterNrvPlaySound9sInstanceE)
    *(.data._ZN7NrvFish15FishNrvApproach9sInstanceE)
    *(.data._ZN6TDDraw12_GLOBAL__N_1L15sImmediateKonstE)
    *(.data._ZN12JPABaseShape5st_bmE)
    *(.data._ZN18NrvMapPartsRotator14HostTypeRotate9sInstanceE)
    *(.data._ZN10NrvSeaGull20SeaGullNrvHoverRight9sInstanceE)
    *(.data._ZN14NrvCinemaFrame19CinemaFrameNrvFrame9sInstanceE)
    *(.data._ZN10NrvFireBar14FireBarNrvWait9sInstanceE)
    *(.data._ZN10NrvSeaGull19SeaGullNrvHoverLeft9sInstanceE)
    *(.data._ZN18NrvSimpleEffectObj12HostTypeWait9sInstanceE)
    *(.data._ZN12NrvGameScene24GameSceneScenarioStarter9sInstanceE)
    *(.data._ZN18NrvScenarioStarter23ScenarioStarterRailMove9sInstanceE)
    *(.data._ZN12_GLOBAL__N_117ScenarioTitleWait9sInstanceE)
    *(.data._ZN18NrvSimpleEffectObj12HostTypeMove9sInstanceE)
    *(.data._ZN11NrvPunchBox15PunchBoxNrvWait9sInstanceE)
    *(.data._ZN12NrvBlackHole16BlackHoleNrvWait9sInstanceE)
    *(.data._ZZN9J3DTexMtx14calcPostTexMtxEPA4_KfE5qMtx2)
    *(.data._ZN12JPABaseShape5st_aoE)
    *(.data._ZN12_GLOBAL__N_121LensFlareModelNrvHide9sInstanceE)
    *(.data._ZN10NrvSeaGull20SeaGullNrvHoverFront9sInstanceE)
    *(.data._ZN7NrvTico11TicoNrvWait9sInstanceE)
    *(.data._ZN16NrvRotateMoveObj12HostTypeMove9sInstanceE)
    *(.data.sDrawnDetail)
    *(.data.sLinearMinFree.4)
    *(.data._ZN12JPABaseShape5st_bfE)
    *(.data._ZN9NrvKuribo18KuriboNrvNonActive9sInstanceE)
    *(.data._ZN12NrvFlipPanel17FlipPanelNrvFront9sInstanceE)
    *(.data._ZN17NrvStarPieceGroup16HostTypeNrvGroup9sInstanceE)
    *(.data._ZN15NrvShootingStar27HostTypeNrvWaitForNextShoot9sInstanceE)
    *(.data._ZN17NrvPunchingKinoko21PunchingKinokoNrvWait9sInstanceE)
    *(.data._ZN11NrvChipBase15ChipBaseNrvWait9sInstanceE)
    *(.data._ZN14NrvEarthenPipe18EarthenPipeNrvWait9sInstanceE)
    *(.data._ZN10NrvPenguin14PenguinNrvWait9sInstanceE)
    *(.data._ZN10NrvKinopio14KinopioNrvWait9sInstanceE)
    *(.data._ZN15NrvElectricRail19ElectricRailNrvWait9sInstanceE)
    *(.data._ZN21NrvSimpleBreakableObj12HostTypeWait9sInstanceE)
    *(.data._ZN14NrvCrystalCage18CrystalCageNrvWait9sInstanceE)
    *(.data._ZN12NrvGameScene15GameSceneAction9sInstanceE)
    *(.data.sJobKeptEpoch)
    *(.data._ZN17NrvBenefitItemObj15HostTypeNrvWait9sInstanceE)
    *(.data._ZN15NrvQuestionCoin12HostTypeWait9sInstanceE)
    *(.data._ZN12NrvButterfly12HostTypeWait9sInstanceE)
    *(.data._ZN15NrvShootingStar19HostTypeNrvShooting9sInstanceE)
    *(.data._ZN18NrvMapPartsRotator12HostTypeWait9sInstanceE)
    *(.data._ZN10NrvKinopio13KinopioNrvFar9sInstanceE)
    *(.data._ZN15NrvClipAreaDrop19ClipAreaDropNrvWait9sInstanceE)
    *(.data._ZN12_GLOBAL__N_121LensFlareModelNrvShow9sInstanceE)
    *(.data._ZN13NrvKuriboMini19KuriboMiniNrvWander9sInstanceE)
    *(.data._ZN12NrvItemBlock19ItemBlockNrvStandby9sInstanceE)
    *(.data._ZN20NrvWaterCameraFilter23WaterCameraFilterNrvAir9sInstanceE)
    *(.data._ZN10NrvWoodBox14WoodBoxNrvWait9sInstanceE)
    *(.data._ZN22NrvAnimStampController14HostNrvAnimEnd9sInstanceE)
    *(.data._ZZN9J3DTexMtx14calcPostTexMtxEPA4_KfE4qMtx)
    *(.data._ZN10NrvBirikyu12HostTypeMove9sInstanceE)
    *(.data._ZN12_GLOBAL__N_1L11sSwingWidthE)
    *(.data._ZN18CustomTagProcessor4Impl19sGroupFunctionTableE)
    *(.data.__stdout_handle)
    *(.data._ZN11NrvGCapture15GCaptureNrvWait9sInstanceE)
    *(.data._ZN14NrvSpaceCocoon18SpaceCocoonNrvStop9sInstanceE)
    *(.data._ZN13NrvSpinDriver17SpinDriverNrvWait9sInstanceE)
    *(.data._ZN9NrvBigFan13BigFanNrvWait9sInstanceE)
    *(.data._ZN22NrvFirePressureRadiate27FirePressureRadiateNrvRelax9sInstanceE)
    *(.data._ZN12_GLOBAL__N_131PlayerActionGuidanceWaitFocusIn9sInstanceE)
    *(.data._ZN12NrvSignBoard16SignBoardNrvWait9sInstanceE)
    *(.data._ZN11NrvTicoRail15TicoRailNrvTalk9sInstanceE)
    *(.data._ZN12_GLOBAL__N_1L9sFootStepE)
    *(.data._ZN20NrvWalkerStateWander24WalkerStateWanderNrvWait9sInstanceE)
    *(.data._ZN10NrvKoteBug21HostTypeNrvNoCalcWait9sInstanceE)
    *(.data._ZN14NrvPackunPetit23PackunPetitNrvNonActive9sInstanceE)
    *(.data._ZN12NrvJetTurtle16JetTurtleNrvWait9sInstanceE)
    *(.data._ZN13NrvLavaGeyser21HostTypeNrvWaitSwitch9sInstanceE)
    *(.data._ZN12NrvSandstorm21SandstormNrvNonActive9sInstanceE)
    *(.data._ZN15NrvSoundEmitter22SoundEmitterNrvStandBy9sInstanceE)
    *(.data._ZN11NrvHoneyBee15HoneyBeeNrvWait9sInstanceE)
    *(.data._ZN12_GLOBAL__N_1L12sThanksIndexE)
    *(.data._ZN17NrvSubmarineSteam13HostTypeSteam9sInstanceE)
    *(.data._ZN17NrvGCaptureTarget21GCaptureTargetNrvWait9sInstanceE)
    *(.data._ZN14NrvPlantMember15HostTypeNrvHint9sInstanceE)
    *(.data._ZN20NrvMapPartsRailMover29HostTypeStopAtEndBeforeRotate9sInstanceE)
    *(.data._ZN6NrvAir10HostTypeIn9sInstanceE)
    *(.data._ZN12_GLOBAL__N_1L11sSwingSpeedE)
    *(.data._ZN12NrvLavaSteam23HostTypeWaitForSwitchOn9sInstanceE)
    *(.data._ZN9NrvRabbit13RabbitNrvTalk9sInstanceE)
    *(.data.jname_chest)
    *(.data._ZN21NrvBigBubbleGenerator30BigBubbleGeneratorNrvNonActive9sInstanceE)
    *(.data._ZN20NrvFlipPanelObserver24FlipPanelObserverNrvWait9sInstanceE)
    *(.data._ZN26NrvIronCannonLauncherPoint30IronCannonLauncherPointNrvWait9sInstanceE)
    *(.data._ZN12NrvLavaSteam16HostTypeSteamEnd9sInstanceE)
    *(.data._ZN17NrvStarPieceGroup15HostTypeNrvFlow9sInstanceE)
    *(.data._ZN18NrvSuperSpinDriver22SuperSpinDriverNrvWait9sInstanceE)
    *(.data._ZN10NrvUFOBase14UFOBaseNrvMove9sInstanceE)
    *(.data._ZN13NrvDemoRabbit17DemoRabbitNrvDemo9sInstanceE)
    *(.data._ZN11NrvNPCActor15NPCActorNrvWait9sInstanceE)
    *(.data._ZN20NrvMapPartsRailMover12HostTypeWait9sInstanceE)
    *(.data._ZN20NrvWalkerStateWander24WalkerStateWanderNrvWalk9sInstanceE)
    *(.data._ZN20NrvMapPartsRailMover28HostTypeStopAtEndAfterRotate9sInstanceE)
    *(.data._ZL9tmpmtx_sc)
    *(.data._ZN8NrvGesso12GessoNrvWait9sInstanceE)
    *(.data._ZN10NrvTakoHei19TakoHeiNrvNonActive9sInstanceE)
    *(.data._ZN21NrvElectricRailMoving25ElectricRailMovingNrvWait9sInstanceE)
    *(.data._ZN15NrvGravityLight19GravityLightNrvWait9sInstanceE)
    *(.data._ZN15NrvPicketSwitch19PicketSwitchNrvWait9sInstanceE)
    *(.data._ZN21NrvTreasureBoxCracked25TreasureBoxCrackedNrvWait9sInstanceE)
    *(.data._ZN14NrvRailMoveObj12HostTypeWait9sInstanceE)
    *(.data._ZN16NrvRotateMoveObj12HostTypeWait9sInstanceE)
    *(.data._ZN28NrvKoopaBattleMapDamagePlate32KoopaBattleMapDamagePlateNrvWait9sInstanceE)
    *(.data._ZN13NrvPalmIsland18PalmIslandNrvFloat9sInstanceE)
    *(.data._ZN18NrvFluffWindEffect26FluffWindEffectNrvBrowWind9sInstanceE)
    *(.data._ZN11NrvHanachan20HanachanPartsNrvWalk9sInstanceE)
    *(.data._ZN9NrvKanina12HostTypeWalk9sInstanceE)
    *(.data._ZN24NrvAnimationRandomPlayer12HostTypePlay9sInstanceE)
    *(.data._ZN14NrvOceanSphere18OceanSphereNrvWait9sInstanceE)
    *(.data.sOceanSphereKColor0Face)
    *(.data._ZN14NrvRaceManager18RaceManagerNrvWait9sInstanceE)
    *(.data._ZN10NrvCocoNut14CocoNutNrvWait9sInstanceE)
    *(.data._ZN13NrvDeadLeaves17DeadLeavesNrvWait9sInstanceE)
    *(.data._ZN18NrvMorphItemObjNeo22MorphItemObjNeoNrvWait9sInstanceE)
    *(.data._ZN22NrvWaterPressureBullet25WaterPressureBulletNrvFly9sInstanceE)
    *(.data._ZN12NrvNoteFairy16NoteFairyNrvHide9sInstanceE)
    *(.data._ZN8NrvMetbo17MetboNrvNonActive9sInstanceE)
    *(.data._ZN9NrvTakobo15HostTypeNrvMove9sInstanceE)
    *(.data._ZN14NrvBegomanBaby21HostTypeNrvNoCalcWait9sInstanceE)
    *(.data._ZN18NrvBombHeiLauncher15HostTypeNrvStop9sInstanceE)
    *(.data._ZN9NrvDossun17DossunNrvOnGround9sInstanceE)
    *(.data._ZN12NrvEyeBeamer16EyeBeamerNrvWait9sInstanceE)
    *(.data._ZN11NrvMeramera15MerameraNrvWait9sInstanceE)
    *(.data._ZN6NrvAir11HostTypeOut9sInstanceE)
    *(.data._ZN11NrvBallRail15BallRailNrvWait9sInstanceE)
    *(.data._ZN16NrvBreakableCage20BreakableCageNrvWait9sInstanceE)
    *(.data._ZN20NrvClipAreaDropLaser24ClipAreaDropLaserNrvMove9sInstanceE)
    *(.data._ZN22NrvFirePressureRadiate29FirePressureRadiateNrvRadiate9sInstanceE)
    *(.data._ZN33NrvFloaterFloatingForceTypeSpring12HostTypeWait9sInstanceE)
    *(.data._ZN26NrvPeachCastleGardenPlanet30PeachCastleGardenPlanetNrvWait9sInstanceE)
    *(.data._ZN15NrvPressureBase19PressureBaseNrvWait9sInstanceE)
    *(.data._ZN7NrvRock11RockNrvMove9sInstanceE)
    *(.data._ZN28NrvSubmarineVolcanoBigColumn32SubmarineVolcanoBigColumnNrvWait9sInstanceE)
    *(.data._ZN8NrvFluff24FluffNrvFreeWaitOnGround9sInstanceE)
    *(.data._ZN8NrvUnizo12UnizoNrvWait9sInstanceE)
    *(.data._ZN15NrvStringSpider15HostTypeNrvWait9sInstanceE)
    *(.data._ZN19NrvTalkBalloonShort23TalkBalloonShortNrvTalk9sInstanceE)
    *(.data._ZN15NrvTalkDirector19TalkDirectorNrvTalk9sInstanceE)
    *(.data._ZN25NrvBegomanAttackPermitter15HostTypeNrvWait9sInstanceE)
    *(.data._ZN11NrvKabokuri15KabokuriNrvWalk9sInstanceE)
    *(.data._ZN11NrvKarikari21HostTypeNrvNoCalcWait9sInstanceE)
    *(.data._ZN24NrvBlueStarCupsulePlanet28BlueStarCupsulePlanetNrvWait9sInstanceE)
    *(.data._ZN7NrvCoin16CoinNrvNonActive9sInstanceE)
    *(.data._ZN19NrvGravityLightRoad23GravityLightRoadNrvWait9sInstanceE)
    *(.data._ZN18NrvMapPartsRotator17HostTypeStopAtEnd9sInstanceE)
    *(.data._ZN12NrvPowerStar16PowerStarNrvWait9sInstanceE)
    *(.data._ZN16NrvRotateMoveObj12HostTypeStop9sInstanceE)
    *(.data._ZN17NrvSphereRailDash21SphereRailDashNrvWait9sInstanceE)
    *(.data._ZN12NrvCaretaker16CaretakerNrvTalk9sInstanceE)
    *(.data._ZN10NrvKinopio15KinopioNrvMount9sInstanceE)
    *(.data._ZN15NrvPenguinRacer19PenguinRacerNrvWait9sInstanceE)
    *(.data._ZN16NrvRunawayRabbit24RunawayRabbitNrvNoActive9sInstanceE)
    *(.data._ZN23NrvRunawayRabbitCollect27RunawayRabbitCollectNrvWait9sInstanceE)
    *(.data._ZN21NrvTrickRabbitFreeRun26TrickRabbitSnowNrvWaitSnow9sInstanceE)
    *(.data._ZN10NrvTrapeze14TrapezeNrvStop9sInstanceE)
    *(.data._ZN9JASDriver8sMixModeE)
    *(.data._ZN12NrvAstroCore16AstroCoreNrvWait9sInstanceE)
    *(.data._ZN22NrvAstroCountDownPlate26AstroCountDownPlateNrvDead9sInstanceE)
    *(.data._ZN14NrvEarthenPipe18EarthenPipeNrvHide9sInstanceE)
    *(.data._ZN18NrvSuperSpinDriver27SuperSpinDriverNrvEmptyWait9sInstanceE)
    *(.data._ZN7NrvPole11PoleNrvFree9sInstanceE)
    *(.data._ZN7NrvHalo14HostTypeAppear9sInstanceE)
    *(.data._ZN20NrvPhantomShipBridge12HostTypeWait9sInstanceE)
    *(.data._ZN12_GLOBAL__N_119MogucchiHillNrvMove9sInstanceE)
    *(.data._ZN13NrvDemoRabbit17DemoRabbitNrvWait9sInstanceE)
    *(.data._ZN18NrvScenarioStarter32ScenarioStarterShowWelcomeLayout9sInstanceE)
    *(.data.sOceanSphereTevReg0Face)
    *(.data._ZN17NrvBeeFlowerHover21BeeFlowerHoverNrvWait9sInstanceE)
    *(.data._ZN12_GLOBAL__N_1L10sBurnSoundE)
    *(.data._ZN15NrvShootingStar22HostTypeNrvPreShooting9sInstanceE)
    *(.data._ZN8NrvMetbo12MetboNrvWait9sInstanceE)
    *(.data._ZN13NrvJumpBeamer17JumpBeamerNrvHide9sInstanceE)
    *(.data._ZN8NrvKaron18HostTypeNrvFixWait9sInstanceE)
    *(.data.sOceanSphereTevReg0Env)
    *(.data._ZN12NrvAirBubble16AirBubbleNrvMove9sInstanceE)
    *(.data._ZN14NrvAnmModelObj12HostTypeWait9sInstanceE)
    *(.data._ZN14NrvCandlestand12HostTypeBurn9sInstanceE)
    *(.data._ZN14NrvCandlestand16HostTypeWaitFire9sInstanceE)
    *(.data._ZN15NrvElectricBall12HostTypeMove9sInstanceE)
    *(.data._ZN33NrvFloaterFloatingForceTypeNormal21HostTypeMoveOffPlayer9sInstanceE)
    *(.data._ZN14NrvLavaFloater13HostTypeFloat9sInstanceE)
    *(.data._ZN22NrvLavaHomeVolcanoFlow12HostTypeWait9sInstanceE)
    *(.data._ZN12NrvLotusLeaf12HostTypeWait9sInstanceE)
    *(.data._ZN14NrvMapObjActor12HostTypeMove9sInstanceE)
    *(.data._ZN26NrvMapPartsRailGuideDrawer15HostTypeDrawAll9sInstanceE)
    *(.data._ZN22NrvMapPartsRailRotator12HostTypeWait9sInstanceE)
    *(.data._ZN16NrvMarioLauncher20MarioLauncherNrvWait9sInstanceE)
    *(.data._ZN14NrvRockCreator22RockCreatorNrvDeactive9sInstanceE)
    *(.data._ZN14NrvRockCreator20RockCreatorNrvActive9sInstanceE)
    *(.data._ZN20NrvSideSpikeMoveStep24SideSpikeMoveStepNrvWait9sInstanceE)
    *(.data._ZN10NrvSnowMan14SnowManNrvWait9sInstanceE)
    *(.data._ZN14NrvCollectTico18CollectTicoNrvWait9sInstanceE)
    *(.data._ZN10NrvPenguin14PenguinNrvDive9sInstanceE)
    *(.data._ZN15NrvPenguinCoach19PenguinCoachNrvPrep9sInstanceE)
    *(.data._ZN16NrvPenguinMaster20PenguinMasterNrvWait9sInstanceE)
    *(.data._ZN14NrvRunawayTico20RunawayTicoNrvGuide09sInstanceE)
    *(.data._ZN10NrvSurfRay20SurfRayNrvWaitPlayer9sInstanceE)
    *(.data._ZN12_GLOBAL__N_128StopSceneStateControlStopped9sInstanceE)
    *(.data._ZN20NrvStarPointerLayout21HostTypeNrvInvalidate9sInstanceE)
    *(.data._ZN12_GLOBAL__N_1L12sWeightTableE)
    *(.data._ZN11NrvTicoRail18TicoRailNrvGoodBye9sInstanceE)
    *(.data._ZN14NrvScrewSwitch18ScrewSwitchNrvWait9sInstanceE)
    *(.data._ZN12NrvUFOKinoko12HostTypeWait9sInstanceE)
    *(.data._ZN19NrvDesertMovingLand15HostTypeWaitTop9sInstanceE)
    *(.data._ZL12morph_bitmap)
    *(.data.sPacingVBlank)
    *(.data._ZN21NrvDinoPackunEggshell25DinoPackunEggShellNrvWait9sInstanceE)
    *(.data._ZN20NrvKoopaSequencerVs330KoopaSequencerVs3NrvWaitPlayer9sInstanceE)
    *(.data._ZN12_GLOBAL__N_123SkeletalFishBabyNrvSwim9sInstanceE)
    *(.data._ZN13NrvTripodBoss22TripodBossNrvNonActive9sInstanceE)
    *(.data._ZN11NrvHanachan23HanachanNrvHanachanWalk9sInstanceE)
    *(.data._ZN14NrvJumpGuarder18JumpGuarderNrvHide9sInstanceE)
    *(.data._ZN9NrvKameck13KameckNrvMove9sInstanceE)
    *(.data._ZN13NrvKameckBeam18KameckBeamNrvShoot9sInstanceE)
    *(.data._ZN9NrvKuribo15KuriboNrvWander9sInstanceE)
    *(.data._ZN7NrvMogu19HostTypeNrvHideWait9sInstanceE)
    *(.data._ZN12_GLOBAL__N_113PetariNrvLurk9sInstanceE)
    *(.data._ZN9NrvTeresa13TeresaNrvWalk9sInstanceE)
    *(.data.sOceanSphereKColor0Back)
    *(.data._ZN23NrvQuakeEffectGenerator12HostTypeWait9sInstanceE)
    *(.data._ZN21NrvAirBubbleGenerator25AirBubbleGeneratorNrvWait9sInstanceE)
    *(.data._ZN12NrvAstroDome16AstroDomeNrvWait9sInstanceE)
    *(.data._ZN20NrvAstroDomeBlueStar24AstroDomeBlueStarNrvWait9sInstanceE)
    *(.data._ZN15NrvAstroDomeSky19AstroDomeSkyNrvHide9sInstanceE)
    *(.data._ZN13NrvBallOpener17BallOpenerNrvWait9sInstanceE)
    *(.data._ZN20NrvBeamGoRoundPlanet24BeamGoRoundPlanetNrvWait9sInstanceE)
    *(.data._ZN15NrvElectricBall12HostTypeWait9sInstanceE)
    *(.data._ZN23NrvExterminationChecker31ExterminationCheckerNrvWatching9sInstanceE)
    *(.data._ZN17NrvHipDropMoveObj12HostTypeWait9sInstanceE)
    *(.data._ZN16NrvHipDropSwitch19HipDropSwitchNrvOff9sInstanceE)
    *(.data._ZN11NrvJumpHole15JumpHoleNrvWait9sInstanceE)
    *(.data._ZN12NrvJumpStand16JumpStandNrvWait9sInstanceE)
    *(.data._ZN24NrvLavaHomeSeesawRotator12HostTypeStay9sInstanceE)
    *(.data._ZN21NrvLavaJamboSunPlanet12HostTypeWait9sInstanceE)
    *(.data._ZN17NrvLavaProminence15HostTypeNrvSign9sInstanceE)
    *(.data._ZN17NrvLavaProminence15HostTypeNrvWait9sInstanceE)
    *(.data._ZN20NrvMapPartsRailMover30HostTypeStopAtPointAfterRotate9sInstanceE)
    *(.data._ZN20NrvMapPartsRailMover31HostTypeStopAtPointBeforeRotate9sInstanceE)
    *(.data._ZN24NrvOceanFloaterLandParts12HostTypeWait9sInstanceE)
    *(.data._ZN15NrvPhantomTorch12HostTypeWait9sInstanceE)
    *(.data._ZN20NrvPressureMessenger24PressureMessengerNrvSync9sInstanceE)
    *(.data._ZN14NrvRailMoveObj12HostTypeDone9sInstanceE)
    *(.data._ZN7NrvRock13RockNrvAppear9sInstanceE)
    *(.data._ZN21NrvRosettaPictureBook15HostTypeNrvWait9sInstanceE)
    *(.data._ZN20NrvSnowCapsulePlanet29SnowCapsulePlanetNrvCloseWait9sInstanceE)
    *(.data._ZN18NrvSuperSpinDriver27SuperSpinDriverNrvNonActive9sInstanceE)
    *(.data._ZN15NrvTreasureSpot19TreasureSpotNrvWait9sInstanceE)
    *(.data._ZN16NrvTsukidashikun21TsukidashikunNrvRelax9sInstanceE)
    *(.data._ZN10NrvUFOBase14UFOBaseNrvWait9sInstanceE)
    *(.data._ZN14NrvValveSwitch18ValveSwitchNrvWait9sInstanceE)
    *(.data._ZN11NrvHoneyBee22HoneyBeeNrvDropLecture9sInstanceE)
    *(.data._ZN15NrvPenguinCoach19PenguinCoachNrvWait9sInstanceE)
    *(.data._ZN16NrvPenguinSkater20PenguinSkaterNrvWait9sInstanceE)
    *(.data._ZN8NrvSyati16SyatiHideOnShore9sInstanceE)
    *(.data._ZN8NrvSyati9SyatiWait9sInstanceE)
    *(.data._ZN7NrvTico11TicoNrvTalk9sInstanceE)
    *(.data._ZN28NrvTrickRabbitFreeRunCollect29TrickRabbitSnowCollectNrvWait9sInstanceE)
    *(.data._ZN12NrvSwingRope16SwingRopeNrvStop9sInstanceE)
    *(.data._ZN11NrvTamakoro26TamakoroNrvStandByTutorial9sInstanceE)
    *(.data._ZN19NrvTamakoroTutorial16HostTypeNrvFirst9sInstanceE)
    *(.data._ZN24NrvCounterLayoutAppearer28CounterLayoutAppearerNrvShow9sInstanceE)
    *(.data._ZN20NrvPurpleCoinCounter24PurpleCoinCounterNrvWait9sInstanceE)
    *(.data._ZN22NrvStarPointerGuidance17HostTypeNrvWait1P9sInstanceE)
    *(.data._ZN15NrvTalkDirector19TalkDirectorNrvPrep9sInstanceE)
    *(.data.scale)
    *(.data._ZN23NrvKoopaBattleMapPlanet27KoopaBattleMapPlanetNrvWait9sInstanceE)
    *(.data._ZN11NrvBasaBasa20BasaBasaNrvQuickTurn9sInstanceE)
    *(.data._ZN11NrvBasaBasa25BasaBasaNrvQuickTurnStart9sInstanceE)
    *(.data._ZN11NrvBasaBasa16BasaBasaNrvChase9sInstanceE)
    *(.data._ZN14NrvCinemaFrame27CinemaFrameNrvFrameToScreen9sInstanceE)
    *(.data._ZN12_GLOBAL__N_116ScenarioTitleEnd9sInstanceE)
    *(.data._ZN20NrvMechanicKoopaMini21HostTypeNrvWalkOnRail9sInstanceE)
    *(.data.sLowestGain)
    *(.data.sOceanSphereTevReg0Back)
    *(.data._ZN10NrvCreeper14CreeperNrvFree9sInstanceE)
    *(.data._ZN20NrvMechanicKoopaMini15HostTypeNrvWait9sInstanceE)
    *(.data.__sglue)
    *(.data._ZL12sMixCoreName)
}
.bss : {
    *(.bss.gGXProfileNow)
    *(.bss._ZN12_GLOBAL__N_1L12sViewportSetE)
    *(.bss.sProfileTicks)
    *(.bss.sLastStateValid)
    *(.bss._ZN12_GLOBAL__N_1L15sDeferredTexMtxE)
    *(.bss._ZN12_GLOBAL__N_1L13sCpuPositionsE)
    *(.bss._ZN12_GLOBAL__N_1L9sSkinningE)
    *(.bss._ZN12_GLOBAL__N_1L19sDeferredTexInvalidE)
    *(.bss._ZN12_GLOBAL__N_1L12sHasUserDataE)
    *(.bss._ZL12sInInterrupt)
    *(.bss.sInFrame)
    *(.bss.sLocMaskAmb)
    *(.bss._ZN12_GLOBAL__N_1L12sGlyphFilterE)
    *(.bss._ZL5sIdle)
    *(.bss._ZN12_GLOBAL__N_1L8sCullAllE)
    *(.bss._ZN12_GLOBAL__N_1L12sZCompBeforeE)
    *(.bss._ZN12_GLOBAL__N_1L12sBatchesOpenE)
    *(.bss.sLocMaskMat)
    *(.bss.sLocAmbient)
    *(.bss.sPendingDraw)
    *(.bss._ZN12_GLOBAL__N_1L12sSkinNormalsE)
    *(.bss.gRvl3DSSkipJointCalc)
    *(.bss.sHelping)
    *(.bss.sHelps)
    *(.bss._ZN12_GLOBAL__N_1L11sAlphaSplitE)
    *(.bss.sBoundProjection.16)
    *(.bss._ZN12_GLOBAL__N_1L23sPreviousTransformValidE)
    *(.bss._ZN12_GLOBAL__N_1L21sDirectDstAlphaEnableE)
    *(.bss._ZN12_GLOBAL__N_1L9sClipMadeE)
    *(.bss.sStencilAppliedValid)
    *(.bss.sTopUnlinked.11)
    *(.bss.sBufferAlpha.12)
    *(.bss._ZN15SingletonHolderI10GameSystemE9sInstanceE)
    *(.bss.sDrawOneInThree)
    *(.bss.sTransformValid)
    *(.bss.sFrameLost)
    *(.bss.sWorker)
    *(.bss.sSubmitVectors)
    *(.bss.sEndPending)
    *(.bss.sBufferRgb.13)
    *(.bss.gRvl3DSMaterialAnmsWritten)
    *(.bss._ZN12_GLOBAL__N_1L14sGlyphBatchingE)
    *(.bss._ZN12_GLOBAL__N_1L11sIsLiveReadE)
    *(.bss._ZN12_GLOBAL__N_1L17sDirectDepthWriteE)
    *(.bss.sLocMaskLit)
    *(.bss.gRvl3DSKeepsViewJoint)
    *(.bss.sLocNrmPalette)
    *(.bss._ZN12_GLOBAL__N_1L15sDirectCullModeE)
    *(.bss._ZN12_GLOBAL__N_1L12sDeltaStagesE)
    *(.bss.sSkipFrame)
    *(.bss.sLocMaterial)
    *(.bss.sLocClip)
    *(.bss.sLocSrtg)
    *(.bss.sLocLights)
    *(.bss.sLocTexMtx)
    *(.bss.sDrawOneInFour)
    *(.bss._ZN6J3DSys11mCurrentMtxE)
    *(.bss.gMovedPartsOnly)
    *(.bss.gMarioAsks)
    *(.bss.C3D_BoolUnifsDirty)
    *build/3ds/obj/src/Game/Util/DirectDraw.o(.bss._ZN12_GLOBAL__N_1L17sDirectProjectionE)
    *(.bss._ZN10J3DMtxCalc6mJointE)
    *(.bss._ZN12_GLOBAL__N_1L16sFrameDrewModelsE)
    *(.bss._ZN12_GLOBAL__N_1L15sDirectAlphaRefE)
    *(.bss.sOnWorker)
    *(.bss.sLocTexPost)
    *(.bss._ZN12_GLOBAL__N_1L22sCameraContextOverrideE)
    *(.bss.sSent)
    *(.bss._ZN12_GLOBAL__N_1L6sDeltaE)
    *(.bss._ZN12_GLOBAL__N_1L9sTexturesE)
    *(.bss._ZN12_GLOBAL__N_1L8mViewMtxE)
    *(.bss._ZN6J3DSys9mCurrentSE)
    *(.bss.sPendingIrqs)
    *(.bss._ZN12_GLOBAL__N_1L6sModelE)
    *(.bss._ZN12_GLOBAL__N_1L14sBegunMaterialE)
    *(.bss._ZN12_GLOBAL__N_1L13sPendingCountE)
    *(.bss._ZN12_GLOBAL__N_1L12sGlyphHeightE)
    *(.bss._ZN12_GLOBAL__N_1L11sGlyphWidthE)
    *(.bss._ZN12_GLOBAL__N_1L5sClipE)
    *(.bss._ZN12_GLOBAL__N_1L15sUploadKeyExactE)
    *(.bss._ZN12_GLOBAL__N_1L14sAlphaSplitRefE)
    *(.bss._ZN12_GLOBAL__N_1L10sGenTexMtxE)
    *(.bss._ZN10J3DMtxCalc10mMtxBufferE)
    *(.bss._ZN12_GLOBAL__N_1L10sUnitCoordE)
    *(.bss._ZN6J3DSys8mParentSE)
    *(.bss._ZL9sIsUnseen)
    *(.bss.sLocNrmCofactor)
    *(.bss.sGxSkip)
    *(.bss._ZN12_GLOBAL__N_1L8sUnitMapE)
    *(.bss._ZN8J3DJoint15mCurrentMtxCalcE)
    *(.bss._ZN12_GLOBAL__N_1L4sFurE)
    *(.bss.sLocPalette)
    *(.bss.sLoopLate)
    *(.bss._ZN12_GLOBAL__N_1L11sClipSourceE)
    *(.bss._ZN12_GLOBAL__N_1L8sUnitRowE)
    *(.bss.sGpuFrameEndCount)
    *(.bss.gRvl3DSStillMaterials)
    *(.bss._ZN12_GLOBAL__N_1L8sUnitStqE)
    *(.bss._ZN12_GLOBAL__N_1L9sUnitAbc1E)
    *(.bss.__OSCurrentThread)
    *(.bss._ZN12_GLOBAL__N_1L10sUploadKeyE)
    *(.bss._ZN12_GLOBAL__N_1L13sCaptureEpochE)
    *(.bss._ZL9sMixReady)
    *(.bss._ZL14sMixStartTried)
    *(.bss._ZN12_GLOBAL__N_1L15sDirectDstAlphaE)
    *(.bss._ZN12_GLOBAL__N_1L7sModelsE)
    *(.bss._ZZN12_GLOBAL__N_1L9findModelEPK12J3DModelDataE5sLast)
    *(.bss._ZN12_GLOBAL__N_1L10sPassCountE)
    *(.bss.sFlushIndexHi)
    *(.bss.sFlushVertexHi)
    *(.bss._ZN12_GLOBAL__N_1L15sOverrideMatrixE)
    *(.bss.sOpsUnsignaled)
    *(.bss.sPersistentIndexDirtyHi)
    *(.bss.sPersistentDirtyHi)
    *(.bss.sWorkerOps)
    *(.bss.sTransformVersion)
    *(.bss._ZN12_GLOBAL__N_1L10sPositionsE)
    *(.bss._ZZN14WaterRender3DS6cameraEvE7sCamera)
    *(.bss._ZN12_GLOBAL__N_1L7sPosMtxE)
    *(.bss.sKickHolds)
    *(.bss._ZL12RunQueueBits)
    *(.bss._ZN12_GLOBAL__N_1L15sBuiltTransformE)
    *(.bss._ZN12_GLOBAL__N_1L11sModelCountE)
    *(.bss._ZN12_GLOBAL__N_1L16sDirectDepthTestE)
    *(.bss.sDrawCallsThisFrame)
    *(.bss.sMode)
    *(.bss._ZL12RunQueueHint)
    *(.bss.sKickCheckCount)
    *(.bss._ZN12_GLOBAL__N_1L20sDirectBlendEquationE)
    *(.bss.sLocLit)
    *(.bss._ZN12_GLOBAL__N_1L12sLastTextureE)
    *(.bss.sWorkerQuit)
    *(.bss._ZN12_GLOBAL__N_1L11sAlphaKnownE)
    *(.bss._ZN12_GLOBAL__N_1L16sShapeStateKnownE)
    *(.bss._ZN12_GLOBAL__N_1L7sMeHeldE)
    *(.bss._ZN12_GLOBAL__N_1L11sTextureUseE)
    *(.bss._ZN12_GLOBAL__N_1L10sTexCoordsE)
    *(.bss._ZN2MR11MutexHolderILi0EE6sMutexE)
    *(.bss._ZN12_GLOBAL__N_1L15sAlphaSplitFuncE)
    *(.bss._ZL10Reschedule)
    *(.bss._ZN12_GLOBAL__N_1L6sBatchE)
    *(.bss.sTransientUsed)
    *(.bss._ZN12_GLOBAL__N_1L10sPrimitiveE)
    *(.bss._ZN12_GLOBAL__N_1L21sPersistentBoundCountE)
    *(.bss._ZN12_GLOBAL__N_1L10sSnapshotsE)
    *(.bss.sNativeDrawsThisFrame)
    *(.bss._ZN12_GLOBAL__N_1L17sLastCaptureEpochE)
    *(.bss._ZN12_GLOBAL__N_1L13sLeftOutCountE)
    *(.bss._ZN12_GLOBAL__N_1L8sNextJobE)
    *(.bss._ZN12_GLOBAL__N_1L10sDrawsSentE)
    *(.bss._ZN12_GLOBAL__N_1L8sAppliedE)
    *(.bss.sSubmitCalls)
    *(.bss.C3D_BoolUnifs)
    *(.bss._ZL12sHaveCommand)
    *(.bss.sIndexCount)
    *(.bss._ZN12_GLOBAL__N_1L11sBatchCountE)
    *(.bss._ZN12_GLOBAL__N_1L12sLeftOutNextE)
    *(.bss.sSubmitBinds)
    *(.bss._ZN12_GLOBAL__N_1L11sGlyphCountE)
    *(.bss._ZL8sChanges)
    *(.bss._ZN12_GLOBAL__N_1L7sTexGenE)
    *(.bss._ZN12_GLOBAL__N_1L19sSubmittedTrianglesE)
    *(.bss._ZN12_GLOBAL__N_1L10sSubLookedE)
    *(.bss.sBlackScreen)
    *(.bss.sLocTexFinal)
    *(.bss.sDrawNextFrame)
    *(.bss.sNativeBudgetReported)
    *(.bss._ZN12_GLOBAL__N_1L16sBatchIndexCountE)
    *(.bss._ZN12_GLOBAL__N_1L12sLoadedLightE)
    *(.bss._ZN6TDDraw12_GLOBAL__N_1L15sImmediateCountE)
    *(.bss.gRvl3DSViewJointOf)
    *(.bss.sCpuClip)
    *(.bss.C3D_IVUnifDirty)
    *(.bss._ZL13sReplyPending)
    *(.bss.sIndicesPublished)
    *(.bss.sTransientPublished)
    *(.bss.sVariant)
    *(.bss._ZZN12TalkDirector7requestEP15TalkMessageCtrlbE5sTurn)
    *(.bss._ZN12_GLOBAL__N_1L16sModeDeltasReadyE)
    *(.bss._ZL12lbl_806B75B9)
    *(.bss._ZL16DspRunningStatus)
    *(.bss._ZN12_GLOBAL__N_1L10sLoneShapeE)
    *(.bss._ZN12_GLOBAL__N_1L9sIndirectE)
    *(.bss._ZN12_GLOBAL__N_1L7sSecondE)
    *(.bss.sBoundSwap)
    *(.bss.sDrawnList)
    *(.bss._ZN12_GLOBAL__N_1L12sBatchUploadE)
    *(.bss._ZN12_GLOBAL__N_1L11sClipSerialE)
    *(.bss.sStencilAmbient)
    *(.bss._ZN12_GLOBAL__N_1L13sSubFrameMadeE)
    *(.bss._ZN12_GLOBAL__N_1L14sCopyLossStageE)
    *(.bss._ZN12_GLOBAL__N_1L4sMatE)
    *(.bss.sBufferBase)
    *(.bss._ZN12_GLOBAL__N_1L13sTicksBatchesE)
    *(.bss.sArenaFrame)
    *(.bss.sStencilApplied)
    *(.bss._ZN12_GLOBAL__N_1L11sGlyphImageE)
    *(.bss._ZN12_GLOBAL__N_1L11sPointLightE)
    *(.bss._ZN12_GLOBAL__N_1L10sGlyphModeE)
    *(.bss._ZN12_GLOBAL__N_1L12sGlyphFormatE)
    *(.bss._ZN12_GLOBAL__N_1L15sTexMtxOverrideE)
    *(.bss._ZN12_GLOBAL__N_1L9sGlyphMinE)
    *(.bss._ZN12_GLOBAL__N_1L9sGlyphMaxE)
    *(.bss.sOpsReady)
    *(.bss._ZN12_GLOBAL__N_1L14sTicksVerticesE)
    *(.bss._ZN12_GLOBAL__N_1L25sPreviousTransformVersionE)
    *(.bss._ZL18sCaptureImageCount)
    *(.bss._ZL15sStillMaterials)
    *(.bss._ZN12_GLOBAL__N_1L6sFrameE)
    *(.bss._ZL10sViewJoint)
    *build/3ds/obj/platform/3ds/gx/particle.o(.bss._ZN12_GLOBAL__N_1L11sStripCountE)
    *(.bss.sTimeInitialized)
    *build/3ds/obj/platform/3ds/host/gpu_commands.o(.bss.sConstants)
    *(.bss.sVBlankCount)
    *(.bss.sStartsDone)
    *(.bss.sStartsAsked)
    *(.bss._ZN12_GLOBAL__N_1L10sStatQuadsE)
    *(.bss._ZN9AudSystem7msBasicE)
    *build/3ds/obj/platform/3ds/host/stream.o(.bss.sLock)
    *(.bss.sEngineLock)
    *(.bss._ZL10sJobsMixed)
    *(.bss._ZL11sJobsQueued)
    *(.bss._ZN12_GLOBAL__N_1L4sEnvE)
    *(.bss._ZN8JUTVideo8sManagerE)
    *(.bss._ZZN6JPA3DS15setAlphaCompareE10_GXCompareh10_GXAlphaOpS0_hE4sRef)
    *(.bss._ZZN6JPA3DS15setAlphaCompareE10_GXCompareh10_GXAlphaOpS0_hE5sFunc)
    *(.bss._ZZN6JPA3DS15setAlphaCompareE10_GXCompareh10_GXAlphaOpS0_hE5sRef1)
    *(.bss._ZZN6JPA3DS15setAlphaCompareE10_GXCompareh10_GXAlphaOpS0_hE5sRef0)
    *(.bss._ZN17JASGlobalInstanceI13JAUSoundTableE9sInstanceE)
    *(.bss.sDebugTraceSequence)
    *(.bss._ZN12_GLOBAL__N_1L14sDirectStencilE)
    *(.bss._ZN12_GLOBAL__N_1L8sPendingE)
    *(.bss.gRvl3DSSkipLayoutMtx)
    *(.bss.gMarioSkinPending3DS)
    *(.bss._ZN12_GLOBAL__N_1L11sIsDisabledE)
    *(.bss._ZL16sFloorPending3DS)
    *(.bss.sDirectCalls)
    *(.bss._ZN14JASAudioThread10snIntCountE)
    *(.bss.sPendingIndexCount)
    *(.bss.sIndices)
    *(.bss.sLocLightLoop)
    *(.bss._ZL7sOutput)
    *(.bss._ZL8sRunning)
    *(.bss._ZL10sMailCount)
    *(.bss._ZN12_GLOBAL__N_1L11sAppliedRefE)
    *(.bss._ZN12_GLOBAL__N_1L12sAppliedFuncE)
    *(.bss._ZN12_GLOBAL__N_1L24sDirectFillScreenStencilE)
    *(.bss._ZN12_GLOBAL__N_1L27sDirectFillScreenAlphaBlendE)
    *(.bss.sDirectTicks)
    *(.bss._ZL10sMailsLeft)
    *(.bss._ZN12_GLOBAL__N_1L7sShapesE)
    *(.bss.sLocHasLights)
    *(.bss.sJ3dSkip)
    *(.bss._ZN6JPA3DS6sSidesE)
    *(.bss._ZN12_GLOBAL__N_1L17sSkinVertexBufferE)
    *(.bss._ZL12sEffectNames)
    *(.bss.sPendingFirstIndex)
    *build/3ds/obj/platform/3ds/host/stream.o(.bss.sQuit)
    *build/3ds/obj/platform/3ds/host/stream.o(.bss.sReady)
    *(.bss.sNoteMailNew)
    *(.bss._ZL9sMixOwner)
    *(.bss._ZN18JPAResourceManager14sLoadedTextureE)
    *(.bss.sStartPending)
    *(.bss._ZN12_GLOBAL__N_1L14sBatchTexturesE)
    *(.bss._ZL18sGravityPlacesBusy)
    *(.bss.sDirectRecordTicks)
    *(.bss.sTurboArmed)
    *(.bss._ZL11sStarBitKey)
    *(.bss._ZL13sPointerShown)
    *(.bss.sOwnsTop)
    *(.bss.sStarted)
    *(.bss.sIrqEvent)
    *(.bss.sIndexBufferSize)
    *(.bss.sTurbo)
    *(.bss.sWorkerBusyTicks)
    *(.bss._ZL6sReply)
    *(.bss._ZN12_GLOBAL__N_1L15sBatchedPacketsE)
    *(.bss._ZN8J3DShape13sOldVcdVatCmdE)
    *(.bss.sBegunVBlank)
    *(.bss.isTopStereo)
    *(.bss.needSwapBot)
    *(.bss.needSwapTop)
    *(.bss.measureGpuTime)
    *(.bss.sArena)
    *build/3ds/obj/platform/3ds/host/stream.o(.bss.sWake)
    *(.bss.inFrame)
    *(.bss._ZN12_GLOBAL__N_1L16sDebugFramePhaseE)
    *(.bss.sSubframe)
    *(.bss.sJobIndexUsed)
    *(.bss._ZL10sAnnounced)
    *(.bss._ZN12_GLOBAL__N_1L15sCameraPositionE)
    *(.bss.sIrqThreadsRunning)
    *(.bss._ZL14sBackShownEver)
    *(.bss._ZL13sLastShakeKey)
    *(.bss._ZZN12_GLOBAL__N_1L11waitForTickEmtE16countInitialized)
    *(.bss._ZN6TDDraw12_GLOBAL__N_1L22sImmediateTexComponentE)
    *(.bss.sArenaResetPending)
    *(.bss.sWindowsLeft)
    *(.bss._ZL16sLastCaptureDone)
    *(.bss._ZL8sCommand)
    *(.bss._ZN12_GLOBAL__N_1L7sTexMtxE)
    *(.bss._ZN12_GLOBAL__N_1L11sStatCulledE)
    *(.bss._ZN12_GLOBAL__N_1L13sSubTrianglesE)
    *(.bss._ZN17JASGlobalInstanceI12JAUSoundInfoE9sInstanceE)
    *(.bss._ZN12_GLOBAL__N_1L11sBatchDrawsE)
    *(.bss._ZL9sMixTicks)
    *(.bss._ZL13sMixSemaphore)
    *(.bss._ZL10sFrameNext)
    *(.bss._ZZN9JASDriver9updateDSPEvE8old_time)
    *(.bss._ZN9JASDriver16sSubFrameCounterE)
    *(.bss._ZN6JASDsp6CH_BUFE)
    *(.bss.sLinked)
    *(.bss.sAccel)
    *(.bss.sCstick)
    *(.bss._ZN12_GLOBAL__N_1L12sHandoffTickE)
    *(.bss._ZN12_GLOBAL__N_1L10gAcosTableE)
    *(.bss.sBlankTexture)
    *(.bss.sBaseTick)
    *(.bss.sBaseTime)
    *(.bss.sProjectionTexture.15)
    *(.bss.sLastTransient)
    *(.bss._ZZN8JASTrack5TList7seqMainEvE10sSubFrames)
    *(.bss.sStarter)
    *(.bss.sDrawPartRuns)
    *(.bss.gJPAUndrawnGroups)
    *(.bss.gRvl3DSAreaChanges)
    *(.bss._ZN12_GLOBAL__N_1L10sLastEntryE)
    *(.bss.sFrameNumber)
    *(.bss._ZN12_GLOBAL__N_1L12sEarlyCulledE)
    *(.bss._ZZN6JPA3DS15setAlphaCompareE10_GXCompareh10_GXAlphaOpS0_hE6sKnown)
    *(.bss.sStartsReady)
    *(.bss.sLastIndices)
    *(.bss._ZN12_GLOBAL__N_1L11sTextureMapE)
    *(.bss._ZN12_GLOBAL__N_1L13sVisibleDrawsE)
    *(.bss._ZN12_GLOBAL__N_1L10sFadeCountE)
    *(.bss._ZN18JASPoolAllocObjectI13AudSeStrategyE8memPool_E)
    *(.bss._ZN18JASPoolAllocObjectI17AudDopplerAudibleILi4EEE8memPool_E)
    *(.bss._ZN18JASPoolAllocObjectI5JAISeE8memPool_E)
    *(.bss.sLastKickTick)
    *(.bss._ZN12_GLOBAL__N_1L11sPhaseStartE)
    *(.bss.sKickTicks)
    *(.bss._ZL15sFrameSubframes)
    *(.bss._ZL11sFrameLevel)
    *build/3ds/obj/platform/3ds/host/audio.o(.bss.sReady)
    *(.bss._ZL11sFrameRight)
    *(.bss._ZL10sFrameLeft)
    *(.bss._ZN17JASGlobalInstanceI14JASAudioThreadE9sInstanceE)
    *(.bss.sLocDivide)
    *(.bss.sTarget)
    *(.bss._ZN12_GLOBAL__N_1L10sAlphaModeE)
    *(.bss._ZN12_GLOBAL__N_1L14sStatHostDrawsE)
    *(.bss._ZN12_GLOBAL__N_1L12sStatBatchesE)
    *(.bss._ZN12_GLOBAL__N_1L12sTicksRecordE)
    *(.bss._ZN12_GLOBAL__N_1L10sTicksHostE)
    *(.bss._ZN12_GLOBAL__N_1L11sTicksSetupE)
    *(.bss._ZN12_GLOBAL__N_1L11sFarPacketsE)
    *(.bss._ZN12_GLOBAL__N_1L11sTicksWholeE)
    *(.bss._ZN12_GLOBAL__N_1L11sSessionEndE)
    *(.bss._ZL13sRetraceCount)
    *(.bss.sPlayed)
    *(.bss.sFrames)
    *(.bss.sPlayedPart)
    *(.bss.sVoiceCount)
    *(.bss.sPendingAny)
    *(.bss.sDirectUsed)
    *(.bss._ZL5sTask)
    *build/3ds/obj/platform/3ds/snd/JASAramStream.o(.bss._ZN12_GLOBAL__N_1L5sLiveE)
    *(.bss._ZN10JASChannel20sBankDisposeListSizeE)
    *(.bss._ZN6JASDsp6FX_BUFE)
    *(.bss._ZN12_GLOBAL__N_1L17sRippleIndexCountE)
    *(.bss._ZN12_GLOBAL__N_1L5sLensE)
    *(.bss._ZN12_GLOBAL__N_1L24sReadyGameCapturePendingE)
    *(.bss._ZN12_GLOBAL__N_1L22sInitialCapturePendingE)
    *(.bss.gRvl3DSPictureBookOpen)
    *(.bss.sFinishAsked)
    *(.bss.sStallReported)
    *(.bss.inSafeTransfer)
    *(.bss.sJobKeptFull)
    *(.bss.sAttrWhole)
    *(.bss._ZN17JASGlobalInstanceI8JAISeMgrE9sInstanceE)
    *(.bss._ZN9JASDriver17sDspDacReadBufferE)
    *build/3ds/obj/platform/3ds/host/bcsar.o(.bss.sReady)
    *(.bss.sTried)
    *(.bss.sLocVtxMtx)
    *(.bss._ZN18AudSingletonHolderI21AudSoundNameConverterE9sInstanceE)
    *(.bss._ZN12_GLOBAL__N_1L13sSessionStartE)
    *(.bss.sIdleTicks)
    *(.bss._ZZ18rvlNativeFarPacketP14J3DShapePacketPK14ActorLightInfoE10sFarMatrix)
    *(.bss._ZN9JASDriver18sDspDacWriteBufferE)
    *(.bss.sEfbReads)
    *(.bss._ZN14CubeCameraArea13sCubeCategoryE)
    *(.bss.sLocView)
    *(.bss._ZN6JASLfo11sFreeRunLfoE)
    *(.bss._ZN12_GLOBAL__N_1L12sOwnerColorsE)
    *(.bss._ZN15SingletonHolderI30GameSystemResetAndPowerProcessE9sInstanceE)
    *build/3ds/obj/src/JSystem/JParticle/JPAEmitterManager.o(.bss._ZN12_GLOBAL__N_1L17sDirectProjectionE)
    *(.bss._ZN6TDDraw12_GLOBAL__N_1L16sIsKeepingStripsE)
    *(.bss._ZL17sNextGravityPlace)
    *(.bss._ZL14sCaptureImages)
    *(.bss._ZN10WPadRumble20sInstanceForCallbackE)
    *(.bss._ZZN17MainLoopFramework8endFrameEvE12lbl_806B6ED4)
    *(.bss._ZN17MainLoopFramework8sManagerE)
    *(.bss._ZL13data_80451544)
    *(.bss._ZN6JUTXfb8sManagerE)
    *(.bss._ZN12_GLOBAL__N_1L11sCoreCulledE)
    *(.bss._ZZN9JASDriver9updateDacEvE4dacp)
    *(.bss._ZN9JASDriver13sDspDacBufferE)
    *(.bss.sIndicesFlushed)
    *(.bss.sTransientFlushed)
    *(.bss._ZN12_GLOBAL__N_1L12sRippleCountE)
    *(.bss._ZN6TDDraw12_GLOBAL__N_1L17sImmediateCombineE)
    *(.bss._ZN12_GLOBAL__N_1L9sClipJobsE)
    *(.bss._ZN17JASGlobalInstanceI12JAISoundInfoE9sInstanceE)
    *(.bss._ZN12_GLOBAL__N_1L11sShapeStateE)
    *(.bss.sHead)
    *(.bss.sTail)
    *build/3ds/obj/platform/3ds/host/nw4c_io.o(.bss.sReady)
    *(.bss.sTried.1)
    *(.bss.sEfbCopy)
    *(.bss._ZL6sTexts)
    *(.bss._ZN12_GLOBAL__N_1L12sIndirectMtxE)
    *(.bss._ZN12_GLOBAL__N_1L13sSwappedDrawsE)
    *(.bss.sJobKeptUsed)
    *(.bss._ZZ14rvl3DSEndFramevE11sFrameCount)
    *(.bss._ZZN12_GLOBAL__N_1L11waitForTickEmtE9nextCount)
    *(.bss._ZN8JUTVideo14sVideoLastTickE)
    *(.bss._ZN12_GLOBAL__N_1L16sViewportScissorE)
    *(.bss.sQueued)
    *(.bss._ZL7sLength)
    *(.bss._ZL6sStart)
    *(.bss._ZN9JASDriver12lastRspMadepE)
    *(.bss._ZN9JASDriver10sDspStatusE)
    *(.bss._ZZL13isCeilingFreePK5MarioE7sIsFree)
    *(.bss.sJobTransientUsed)
    *(.bss._ZZN6JPA3DS15setAlphaCompareE10_GXCompareh10_GXAlphaOpS0_hE5sHigh)
    *(.bss._ZZN6JPA3DS15setAlphaCompareE10_GXCompareh10_GXAlphaOpS0_hE6sComp0)
    *(.bss.sUndrawnLoops)
    *(.bss.sJobIndexFlushed)
    *(.bss.sDrawnFrame)
    *(.bss.sLogLock)
    *(.bss._ZL7sPlaces)
    *(.bss._ZZN6JPA3DS15setAlphaCompareE10_GXCompareh10_GXAlphaOpS0_hE3sOp)
    *(.bss._ZZN6JPA3DS15setAlphaCompareE10_GXCompareh10_GXAlphaOpS0_hE6sComp1)
    *(.bss._ZN12_GLOBAL__N_1L12sAppliedHighE)
    *(.bss.sJobTransientFlushed)
    *(.bss._ZN10JASPortCmd16sCommandListStayE)
    *(.bss._ZN10JASPortCmd16sCommandListOnceE)
    *(.bss._ZN6TDDraw12_GLOBAL__N_1L17sImmediateTextureE)
    *(.bss._ZN4nw4r3lyt6detailL15sNativeMaterialE)
    *(.bss.__hndl_lock)
    *(.bss._ZN12_GLOBAL__N_1L19sViewportProjectionE)
    *(.bss._ZN6TDDraw12_GLOBAL__N_1L19sImmediatePrimitiveE)
    *(.bss.sPacingLate)
    *(.bss.sPacingDrawn)
    *(.bss.sPacingLoops)
    *(.bss._ZN12_GLOBAL__N_1L18sObjectSampleFrameE)
    *(.bss._ZN12_GLOBAL__N_1L15sFrameDrawsMarkE)
    *(.bss.sFrames.0)
    *(.bss.sLastFrameVBlank)
    *(.bss._ZL6sReads)
    *(.bss._ZL9sLastHold)
    *(.bss._ZL16sNextFrameBuffer)
    *(.bss._ZN12_GLOBAL__N_1L14sUpdateCounterE)
    *(.bss._ZN12JUTAssertion12_GLOBAL__N_1L12sMessageLifeE)
    *(.bss._ZN17JUTConsoleManager8sManagerE)
    *(.bss._ZN14JUTDirectPrint12sDirectPrintE)
    *(.bss._ZZN8JUTVideo14preRetraceProcEmE11frameBuffer)
    *(.bss._ZN8JUTVideo14sVideoIntervalE)
    *(.bss.frameCounter)
    *(.bss._ZZ17rvlNativeEndFramevE15sEarlyLogFrames)
    *(.bss.sGpuWaitTicks)
    *(.bss._ZN12_GLOBAL__N_1L9sFarDrawnE)
    *(.bss._ZZL9logMixingmE7sFrames)
    *(.bss.sDump)
    *(.bss._ZL12sPointerIdle)
    *(.bss.sSlots)
    *(.bss._ZL6sMails)
    *(.bss._ZN8JASProbe11sProbeTableE)
    *(.bss.sJobKeptFlushed)
    *(.bss.sFrameOps)
    *(.bss._ZL5sPose)
    *(.bss._ZN12_GLOBAL__N_1L11sPhaseTicksE)
    *(.bss.sAttrCompact)
    *(.bss.sPendingDeleteCount)
    *(.bss._ZN4nw4r2ut10CharWriter15mLoadingTextureE)
    *(.bss.sLastFrameEndTick)
    *(.bss.sIndicesFrom)
    *(.bss.sTransientFrom)
    *(.bss.sStartEnds)
    *(.bss.sDroppedDrawsThisFrame)
    *(.bss._ZN8JASTrack10sTrackListE)
    *(.bss._ZL6sSteps)
    *(.bss._ZN17JASGlobalInstanceI15JAISoundStarterE9sInstanceE)
    *(.bss.gIsLuigi)
    *(.bss._ZN12_GLOBAL__N_1L10sNextBatchE)
    *(.bss._ZN12_GLOBAL__N_1L12sCulledDrawsE)
    *(.bss._ZN12_GLOBAL__N_1L9sSubFrameE)
    *(.bss._ZN12_GLOBAL__N_1L12sStatRippledE)
    *(.bss._ZN12_GLOBAL__N_1L11sRippleUsedE)
    *(.bss.gpuTime)
    *(.bss.sLogLength)
    *(.bss.C3D_IVUnif)
    *(.bss._ZZL13isCeilingFreePK5MarioE5sStep)
    *(.bss._ZZL13isCeilingFreePK5MarioE9sPosition)
    *(.bss._ZL13sWritesNumber)
    *(.bss._ZZL13isCeilingFreePK5MarioE5sDown)
    *(.bss._ZN12_GLOBAL__N_1L22sDirectFillScreenColorE)
    *(.bss._ZN12_GLOBAL__N_1L17sUploadCacheBytesE)
    *(.bss._ZZ14rvl3DSEndFramevE12sLastLogTick)
    *(.bss._ZN12_GLOBAL__N_1L17sLongestDrawTicksE)
    *(.bss._ZN12_GLOBAL__N_1L11sFrameDrawsE)
    *(.bss.sGpuDrawSamples)
    *(.bss.sGpuDrawMsMax)
    *(.bss.sGpuDrawMsSum)
    *(.bss.sGpuFrameBeginCount)
    *(.bss._ZN12_GLOBAL__N_1L20sTransientBoundCountE)
    *(.bss._ZN12_GLOBAL__N_1L16sLongDrawReportsE)
    *(.bss.sLoadingEnd.2)
    *(.bss.sPressCount)
    *(.bss.sFramesDrawn)
    *(.bss.sSkipped.5)
    *(.bss.sDrawRecordCount)
    *(.bss.sPeakCmdWords)
    *(.bss.sFrameCmdBase)
    *(.bss.sJobKeptBefore)
    *(.bss.sVBlankTick)
    *(.bss._ZL7sStickX)
    *(.bss._ZL12sShakeFrames)
    *(.bss._ZL19sCurrentFrameBuffer)
    *(.bss._ZL20sPostRetraceCallback)
    *(.bss._ZL19sPreRetraceCallback)
    *(.bss._ZN17JASGlobalInstanceI17AudRhythmMeSystemE9sInstanceE)
    *(.bss._ZN12_GLOBAL__N_1L10sThresholdE)
    *(.bss._ZN12_GLOBAL__N_1L17sHasLastPositionsE)
    *(.bss.sWorkerGpuTicks)
    *(.bss._ZZNK10MarioActor10drawShadowEvE13sCaptureCount)
    *(.bss.sFarClip)
    *(.bss._ZGVZN4nw4r3lyt8Material14SetupNativeTevEbhE5sQuad)
    *(.bss.sGpuBusyFrames)
    *(.bss.sStartDeletes)
    *(.bss.sStartOp)
    *(.bss.sCompletedFrames)
    *(.bss._ZN9JASDriver13sDmaDacBufferE)
    *(.bss._ZN12_GLOBAL__N_1L11sUploadIdleE)
    *(.bss._ZL9sCallback)
    *(.bss._ZN9JASDriver14extMixCallbackE)
    *(.bss._ZN9JASDriver15dacCallbackFuncE)
    *(.bss._ZN9JASDriver15sDspDacCallbackE)
    *(.bss.__malloc_recursive_mutex)
    *(.bss.cpuTime)
    *(.bss._ZN10JASChannel16sBankDisposeMsgQE)
    *(.bss._ZN12_GLOBAL__N_1L12sDecorHiddenE)
    *(.bss._ZZNK10MarioActor14drawSilhouetteEvE9sIsBehind)
    *(.bss._ZN12_GLOBAL__N_1L8sSubMadeE)
    *(.bss._ZN12_GLOBAL__N_1L13sFlushReasonsE)
    *(.bss.sEfbCopySize)
    *(.bss._ZGVZL13isCeilingFreePK5MarioE5sDown)
    *(.bss._ZGVZL13isCeilingFreePK5MarioE9sPosition)
    *(.bss._ZN12_GLOBAL__N_1L11sGridWindowE)
    *(.bss._ZN12_GLOBAL__N_1L12sRippleFrameE)
    *(.bss._ZN12_GLOBAL__N_1L9sSubDrawsE)
    *(.bss._ZN12_GLOBAL__N_1L13sPassOwnUnitsE)
    *(.bss._ZN12_GLOBAL__N_1L13sIndirectRowsE)
    *(.bss._ZN12_GLOBAL__N_1L10sClipTicksE)
    *(.bss._ZN12_GLOBAL__N_1L15sSubSubmitTicksE)
    *(.bss.sLogWrites)
    *(.bss.sLogTicks)
    *(.bss.sToVideoCount)
    *(.bss._ZN12_GLOBAL__N_1L9sPassIdleE)
    *(.bss._ZN12_GLOBAL__N_1L6sColorE)
    *(.bss.gRvl3DSLodShown)
    *(.bss._ZZN12_GLOBAL__N_1L11gridIndicesEmE5sMade)
    *(.bss._ZN12_GLOBAL__N_1L11sLastVBlankE)
    *(.bss._ZN2MRL10mDrawTimerE)
    *(.bss.mShadowVec)
    *(.bss.sMovingCount)
    *(.bss._ZN12_GLOBAL__N_1L15sFrameReadTicksE)
    *(.bss.sMovingFrame)
    *(.bss._ZN12_GLOBAL__N_1L17sFramesSinceSceneE)
    *(.bss.sShotsTaken)
    *(.bss.sTevShotDue)
    *(.bss.sShotCount)
    *(.bss.sShotFrame)
    *(.bss.sSubmittedRecordCount)
    *(.bss.sSubmittedOps)
    *(.bss._ZL13sRetraceQueue)
    *(.bss._ZN12_GLOBAL__N_1L15sCaptureRequestE)
    *(.bss.frameEndCb)
    *(.bss.linkedTarget)
    *(.bss._ZN12_GLOBAL__N_1L19sInvalidMatrixDrawsE)
    *(.bss._ZN12_GLOBAL__N_1L17sInvalidTrianglesE)
    *(.bss._ZN6TDDraw12_GLOBAL__N_1L20sImmediateStageCountE)
    *(.bss._ZN12_GLOBAL__N_1L9sCellSizeE)
    *(.bss._ZN6TDDraw12_GLOBAL__N_1L17sImmediateHandlesE)
    *(.bss.sLogFilling)
    *(.bss._ZZNK10MarioActor14drawSilhouetteEvE5sTurn)
    *(.bss._ZN12_GLOBAL__N_1L12sCrystalNextE)
    *(.bss._ZZ19rvlNativeMoveFacetsRK7RvlLensR13RvlNativeDrawE5sRows)
    *(.bss.sLogFile)
    *(.bss._ZN12_GLOBAL__N_1L15sSubWholePassesE)
    *(.bss._ZN12_GLOBAL__N_1L13sSubLoopTicksE)
    *(.bss._ZN12_GLOBAL__N_1L14sSubSetupTicksE)
    *(.bss.sLogCardLock)
    *(.bss._ZN12_GLOBAL__N_1L9sStampNowE)
    *(.bss._ZL9audiotask)
    *(.bss.sSlotSilence)
    *(.bss.sSlotData)
    *(.bss._ZN12_GLOBAL__N_1L13sPassChannelsE)
    *(.bss._ZN12_GLOBAL__N_1L10sSubReusedE)
    *(.bss._ZN12_GLOBAL__N_1L14sBloomSyncStepE)
    *build/3ds/obj/src/Game/MapObj/ItemBlock.o(.bss._ZN12_GLOBAL__N_1L11hPointLightE)
    *(.bss.sEfbCopyEntry)
    *(.bss._ZN12_GLOBAL__N_1L14sMatrixReportsE)
    *(.bss.gGXProfile)
    *(.bss.sTevSeen)
    *build/3ds/obj/src/Game/Ride/Trapeze.o(.bss._ZN12_GLOBAL__N_1L12sColorMinusXE)
    *build/3ds/obj/src/Game/Ride/Trapeze.o(.bss._ZN12_GLOBAL__N_1L11sColorPlusXE)
    *build/3ds/obj/src/Game/Ride/Trapeze.o(.bss._ZN12_GLOBAL__N_1L11sColorPlusZE)
    *(.bss._ZN12_GLOBAL__N_1L10sSubCopiedE)
    *(.bss._ZN12_GLOBAL__N_1L16sListsGenerationE)
    *(.bss._ZN12_GLOBAL__N_1L8sLeftOutE)
    *(.bss._ZN12_GLOBAL__N_1L10sCornerMapE)
    *(.bss.sLastTime.5)
    *(.bss._ZN6TDDraw12_GLOBAL__N_1L16sImmediateStagesE)
    *(.bss._ZN15DrawSyncManager9sInstanceE)
    *(.bss._ZN12_GLOBAL__N_1L11cSpdRotateYE)
    *(.bss._ZN12_GLOBAL__N_1L11sThanksDataE)
    *(.bss.__pthread_once_lock)
    *build/3ds/obj/src/Game/Ride/Creeper.o(.bss._ZN12_GLOBAL__N_1L12sColorMinusXE)
    *build/3ds/obj/src/Game/Ride/Creeper.o(.bss._ZN12_GLOBAL__N_1L11sColorPlusXE)
    *build/3ds/obj/src/Game/Ride/Creeper.o(.bss._ZN12_GLOBAL__N_1L11sColorPlusZE)
    *(.bss.sInOrder)
    *(.bss.sPackTried)
    *(.bss._ZN12_GLOBAL__N_1L19sCaptureDeltasReadyE)
    *(.bss._ZN12_GLOBAL__N_1L11sShapeColorE)
    *(.bss._ZN12_GLOBAL__N_1L18sOceanSphereListedE)
    *(.bss._ZN4nw4r3lyt4Pane8typeInfoE)
    *(.bss._ZN12_GLOBAL__N_1L16sPassCaptureMaskE)
    *build/3ds/obj/src/Game/Camera/CameraFollow.o(.bss._ZN12_GLOBAL__N_1L14sRoundIntervalE)
    *build/3ds/obj/src/Game/Camera/CameraTower.o(.bss._ZN12_GLOBAL__N_1L14sRoundIntervalE)
    *(.bss._ZN10JASSeqCtrl14sDefaultParserE)
    *(.bss._ZN12_GLOBAL__N_1L8sDecodesE)
    *(.bss.sKeepFrom)
    *(.bss._ZN12_GLOBAL__N_1L12sDecodeTicksE)
    *(.bss._ZN12_GLOBAL__N_1L12sPassRecordsE)
    *(.bss._ZL6sSlope)
    *(.bss._ZN15SingletonHolderI26GameEventFlagTableInstanceE9sInstanceE)
    *(.bss.sDropReasons)
    *(.bss._ZN12_GLOBAL__N_1L7sCornerE)
    *(.bss._ZN12_GLOBAL__N_1L8sDrawVecE)
    *(.bss._ZN12_GLOBAL__N_1L10fake_mutexE)
    *(.bss.sShotRequested)
    *(.bss.sShotNextFrame)
    *(.bss._ZN12_GLOBAL__N_1L14sLookDownAngleE)
    *(.bss._ZN26THPSimplePlayerStaticAudio7mPlayerE)
    *build/3ds/obj/src/Game/Enemy/KuriboMini.o(.bss._ZN12_GLOBAL__N_1L6sParamE)
    *(.bss.sStartTime)
    *(.bss.sReadCount)
    *(.bss.sOpenCount)
    *(.bss._ZN12_GLOBAL__N_1L10sFillColorE)
    *(.bss._ZN12_GLOBAL__N_1L13hBinderOffsetE)
    *(.bss._ZN12_GLOBAL__N_1L12static_mutexE)
    *(.bss.sArenaPool)
    *(.bss.sShotPending)
    *(.bss.sPackLock)
    *(.bss._ZN12_GLOBAL__N_1L12sRunCullSentE)
    *(.bss._ZN12_GLOBAL__N_1L13sRunCullTestsE)
    *(.bss._ZN12_GLOBAL__N_1L17sRunCullTrianglesE)
    *(.bss._ZN12_GLOBAL__N_1L13sRunCullDrawsE)
    *(.bss._ZN12_GLOBAL__N_1L14sClipTrianglesE)
    *(.bss._ZN12_GLOBAL__N_1L10sClipDrawsE)
    *(.bss._ZZ14rvl3DSEndFramevE9sLogCount)
    *(.bss._ZZ14rvl3DSEndFramevE13sLastLogFrame)
    *(.bss._ZN12_GLOBAL__N_1L13sLogDrawsMarkE)
    *(.bss._ZN12_GLOBAL__N_1L10sListsUsedE)
    *(.bss._ZN12_GLOBAL__N_1L12sEarlyNoRoomE)
    *(.bss._ZN12_GLOBAL__N_1L11sEarlyWaitsE)
    *(.bss._ZN12_GLOBAL__N_1L11sEarlyFilesE)
    *(.bss._ZN12_GLOBAL__N_1L10sEarlyUsedE)
    *(.bss.sGameReads)
    *(.bss.heap_start.0)
    *(.bss.sReadBytes)
    *(.bss.sReadTicks)
    *(.bss.sOpenTicks)
    *(.bss._ZN12_GLOBAL__N_1L17sUploadCacheClockE)
    *(.bss.__malloc_current_mallinfo)
    *(.bss._ZN12_GLOBAL__N_1L16sUploadFileTicksE)
    *(.bss._ZN12_GLOBAL__N_1L17sUploadedVerticesE)
    *(.bss._ZN12_GLOBAL__N_1L18sPersistentUploadsE)
    *(.bss.sMovedBytes)
    *(.bss.sMovedTextures)
    *build/3ds/obj/src/Game/Enemy/Teresa.o(.bss._ZN12_GLOBAL__N_1L16sPointLightColorE)
    *(.bss._ZN12_GLOBAL__N_1L12sEnvMatTransE)
    *(.bss._ZN12_GLOBAL__N_1L10sTevColor0E)
    *(.bss._ZN12_GLOBAL__N_1L10sEdgeColorE)
    *build/3ds/obj/src/Game/MapObj/TreasureBoxCracked.o(.bss._ZN12_GLOBAL__N_1L16sPointLightColorE)
    *build/3ds/obj/src/Game/Ride/SwingRope.o(.bss._ZN12_GLOBAL__N_1L12sColorMinusXE)
    *build/3ds/obj/src/Game/Ride/SwingRope.o(.bss._ZN12_GLOBAL__N_1L11sColorPlusXE)
    *build/3ds/obj/src/Game/Ride/SwingRope.o(.bss._ZN12_GLOBAL__N_1L11sColorPlusZE)
    *(.bss._ZN6TDDraw12_GLOBAL__N_1L18sImmediateTexturesE)
    *(.bss._ZN12_GLOBAL__N_1L11sNextAroundE)
    *(.bss._ZGVZL15isFarFromOceansPK15WaterAreaHolderRKN9JGeometry5TVec3IfEEE6sKnown)
    *(.bss._ZZL15isFarFromOceansPK15WaterAreaHolderRKN9JGeometry5TVec3IfEEE6sKnown)
    *(.bss._ZZN12_GLOBAL__N_1L16get_static_mutexEvE4once)
    *(.bss._ZN12_GLOBAL__N_1L9hRaiseAccE)
    *(.bss.sArenaEpoch)
    *(.bss._ZN12_GLOBAL__N_1L21sPersistentBoundEpochE)
    *(.bss._ZN12_GLOBAL__N_1L24sPersistentBoundCapacityE)
    *(.bss.sArenaPieces)
    *(.bss.sAheadStart)
    *(.bss.sAheadFile)
    *(.bss._ZN12_GLOBAL__N_1L17sRunCullCopyTicksE)
    *(.bss._ZN12_GLOBAL__N_1L17sRunCullTestTicksE)
    *(.bss._ZN12_GLOBAL__N_1L15sInvalidReportsE)
    *(.bss.sProfile)
    *(.bss.sSubmitDrawTicks)
    *(.bss.sSubmitStateTicks)
    *(.bss._ZN12_GLOBAL__N_1L9fake_condE)
    *(.bss._ZN12_GLOBAL__N_1L11sEarlyBytesE)
    *(.bss.fake_heap_end)
    *(.bss._ZN12_GLOBAL__N_1L15sUploadFileHitsE)
    *(.bss._ZN12_GLOBAL__N_1L16sUploadFileReadsE)
    *(.bss.sLastFileEnd)
    *(.bss.sPack)
    *(.bss.sAheadEnd)
    *(.bss.sInPeak)
    *(.bss.sPeak)
    *(.bss._ZL9sMixWaits)
    *(.bss._ZZN12_GLOBAL__N_1L15get_static_condEvE4once)
    *(.bss._ZN12_GLOBAL__N_1L11static_condE)
    *(.bss.sLastEpoch)
    *(.bss._ZN12_GLOBAL__N_1L13sCompareTicksE)
    *(.bss._ZN12_GLOBAL__N_1L12sMatrixTicksE)
    *(.bss._ZN12_GLOBAL__N_1L11sLightTicksE)
    *(.bss._ZN12_GLOBAL__N_1L14sHandoverTicksE)
    *(.bss._ZN12_GLOBAL__N_1L14sSlotWaitTicksE)
    *(.bss._ZN12_GLOBAL__N_1L15sAudioPollTicksE)
    *(.bss._ZN12_GLOBAL__N_1L11sBuildTicksE)
    *(.bss._ZN12_GLOBAL__N_1L13sPrepareTicksE)
    *(.bss._ZN12_GLOBAL__N_1L16sVisibilityTicksE)
    *(.bss.sLastGameRead)
    *(.bss._ZL12sLongestWait)
    *(.bss._ZL10sWaitTicks)
    *(.bss.sWindowsFreed)
    *build/3ds/obj/src/Game/Enemy/Kuribo.o(.bss._ZN12_GLOBAL__N_1L6sParamE)
    *(.bss.sMoving)
}
