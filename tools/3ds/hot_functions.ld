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
    *(.text.hostGfxRunNativeJob)  /* 100100 */
    . += 20;
    *(.text.__wrap_vsnprintf)  /* 100184 */
    . += 48;
    *(.text.GPUCMD_Split)  /* 1001c0 */
    . += 20;
    *(.text._ZN15MapObjActorUtil18isRailMoverWorkingEPK11MapObjActor)  /* 100284 */
    . += 44;
    *(.text._ZNK16KCollisionServer26isInsideMinMaxInLocalSpaceERKNS_3V3uE)  /* 1002c0 */
    . += 4;
    *(.text._ZN12AudAudience_ILi4E17AudDopplerAudibleILi4EE23AudDopplerAudienceState31AudAudience_withSetting_dopplerE14getMaxChannelsEv)  /* 100308 */
    . += 4;
    *(.text._ZN4nw4r3lyt6Window11AnimateSelfEm)  /* 100314 */
    . += 12;
    *(.text.rvlDspOutputLevel)  /* 100380 */
    *(.text._ZN7Birikyu7exeMoveEv)  /* 1003a0 */
    *(.text.vswprintf)  /* 100448 */
    . += 8;
    *(.text._ZN8BasaBasa11tryComeHomeEv)  /* 100474 */
    . += 48;
    *(.text._ZN2MR12isInClipAreaERKN9JGeometry5TVec3IfEEf)  /* 10052c */
    . += 8;
    *(.text._ZN17MapPartsRailMover10reachedEndEv)  /* 10057c */
    *(.text._Z18JPACalcTexIdxMergeP18JPAEmitterWorkDataP15JPABaseParticle)  /* 1005f0 */
    . += 24;
    *(.text._ZN23IronCannonLauncherPoint7exeWaitEv)  /* 100660 */
    . += 76;
    *(.text._ZL17JPAVolumeCylinderP18JPAEmitterWorkData)  /* 10071c */
    . += 96;
    *(.text.fseek)  /* 1008b8 */
    . += 28;
    *(.text._ZN6JPA3DS15setAlphaCompareE10_GXCompareh10_GXAlphaOpS0_h)  /* 100908 */
    . += 8;
    *(.text._ZN16StarPieceShooter8tryShootEv)  /* 100e2c */
    . += 28;
    *(.text._ZN12_GLOBAL__N_1L22findOceanSphereIndicesEl)  /* 10117c */
    . += 28;
    *(.text._ZN15JPABaseParticle6calc_pEP18JPAEmitterWorkData)  /* 101480 */
    . += 16;
    *(.text._ZN2MR19turnMtxToYDirDegreeEPN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEERKNS0_5TVec3IfEEf)  /* 101724 */
    *(.text._ZN18AudRhythmSeqParser14getNextNoteOffEP8JASTrackm)  /* 101804 */
    *(.text._ZNK16MapPartsFunction7isNerveEPK5Nerve)  /* 1018ec */
    *(.text._ZN10JSUPtrLinkD2Ev)  /* 101918 */
    *(.text._ZN7JGadget13TNodeLinkList6RemoveEPNS_13TLinkListNodeE)  /* 101940 */
    . += 104;
    *(.text._ZN10CameraInfo7controlEv)  /* 101a40 */
    *(.text._ZNK20ShadowControllerList13getControllerEPKc)  /* 101a60 */
    *(.text._ZN12TornadoMario11setTrHeightERKN9JGeometry5TVec3IfEES4_S4_S4_)  /* 101adc */
    . += 4;
    *(.text._ZNK12XanimePlayer20isAnimationRunSimpleEv)  /* 101b44 */
    . += 4;
    *(.text._ZN22CameraViewInterpolator16setInterpolationEm)  /* 101b7c */
    . += 8;
    *(.text._ZN2MR29getShadowNearProjectionLengthEPK9LiveActor)  /* 101bb4 */
    *(.text._ZN2MR10isExistBckEPK9LiveActorPKc)  /* 101c44 */
    . += 44;
    *(.text._ZN16GlaringLightArea8movementEv)  /* 101cd8 */
    . += 28;
    *(.text._ZN2MR13isAnimStoppedEPK11LayoutActorm)  /* 101d60 */
    . += 20;
    *(.text._ZNK12CameraFollow13isWallForwardEv)  /* 101d94 */
    . = ALIGN(8192);
    *(.text._ZNK10NrvTakoHei19TakoHeiNrvNonActive7executeEP5Spine)  /* 102000 */
    *(.text._ZNK10BezierRail10calcPosDirEPN9JGeometry5TVec3IfEES3_f)  /* 102008 */
    *(.text._ZN19ClippingActorHolder24removeFromClippingTargetEP9LiveActor)  /* 102060 */
    . += 16;
    *(.text._ZN16SkeletalFishBaby17calcAndSetBaseMtxEv)  /* 1020d0 */
    . += 52;
    *(.text._ZN14AudSoundObject15modifySe_GoharaEP14JAISoundHandlell)  /* 10232c */
    . += 8;
    *(.text._ZN14JASAudioThread11DMACallbackEv)  /* 1024c4 */
    . += 12;
    *(.text._ZN18AudRhythmSeqParser14execNoteOnMidiEP8JASTrackmmm)  /* 10250c */
    *(.text._ZNK10MarioActor20selectJumpRushSensorEPKc)  /* 1026e0 */
    . += 52;
    *(.text._ZN12DemoFunction26getCurrentDemoPartNameMainEPKc)  /* 102744 */
    *(.text._ZN21GameScenePauseControl17tryStartPauseMenuEv)  /* 102780 */
    . += 76;
    *(.text._ZNK18ScenePlayingResult10getCoinNumEv)  /* 102860 */
    . += 36;
    *(.text._ZNK18DrawBufferExecuter7drawXluEv)  /* 1028a0 */
    *(.text._ZN13SceneFunction18executeDrawListOpaEv)  /* 1028dc */
    . += 16;
    *(.text.LightEvent_Signal)  /* 1029c0 */
    . += 4;
    *(.text._ZNK9GameScene19isPermitToPauseMenuEv)  /* 102aa0 */
    . += 8;
    *(.text._ZN9CameraMan8movementEv)  /* 102b44 */
    . += 64;
    *(.text._ZN22CameraViewInterpolator15updateCalcStateEPK15CameraTargetObj)  /* 102bd8 */
    . += 32;
    *(.text._ZNK8NrvFluff24FluffNrvFreeWaitOnGround7executeEP5Spine)  /* 102d40 */
    . += 28;
    *(.text._ZNK22DemoStartRequestHolder14isExistRequestEv)  /* 102db0 */
    *(.text._ZN19ClippingActorHolder19addToClippingTargetEP9LiveActor)  /* 102dc0 */
    . += 36;
    *(.text._ZNK20NrvPressureMessenger24PressureMessengerNrvSync7executeEP5Spine)  /* 102e60 */
    . += 4;
    *(.text._ZNK21DrawBufferShapeDrawer4drawEv.part.0)  /* 102ec0 */
    *(.text._ZN21JointControlDelegatorI8NPCActorE15calcJointMatrixEPN9JGeometry10TPosition3INS2_9TMatrix34INS2_10SMatrix34CIfEEEEEERK19JointControllerInfo)  /* 103048 */
    *(.text._ZN19CameraHeightArrange12calcWatchPosEP15CameraTargetObj)  /* 1030a8 */
    . += 88;
    *(.text._ZN2MR15getSubPadStickYEl)  /* 1031c8 */
    . += 8;
    *(.text._ZN2MR17enableGroupAttackEP9LiveActorff)  /* 1031e4 */
    *(.text.GPUCMD_Add)  /* 1032b8 */
    . += 20;
    *(.text._ZN10JUTTexture7captureEii9_GXTexFmtbh)  /* 103408 */
    *(.text._ZL13captureRegionP10JUTTextureffffb.part.0)  /* 10340c */
    . += 4;
    *(.text._ZN19ImageEffectDirector25updatePlayerSyncIntensityEP15ImageEffectAreaP16ImageEffectState)  /* 103664 */
    . += 28;
    *(.text._ZNK8ResTable10isExistResEPKc)  /* 1037a4 */
    . += 4;
    *(.text._ZN2MR21setupShadowVolumeDrawEv)  /* 1037fc */
    . += 8;
    *(.text._ZN4Rock9exeAppearEv)  /* 103840 */
    *(.text._ZNK9EyeBeamer8isOnBeamEv)  /* 103b14 */
    . += 4;
    *(.text._ZN12_GLOBAL__N_1L6keptOfE10JAISoundID)  /* 103b60 */
    *(.text._ZNK18CameraWonderPlanet15isEnableToResetEv)  /* 103c4c */
    . += 4;
    *(.text._ZN15CameraLocalUtil21tryCameraResetTriggerEv)  /* 103c58 */
    . += 4;
    *(.text._ZL11isAnotherOnPK11MarioModulePKc)  /* 103ca0 */
    *(.text._ZNK11MarioModule10calcAngleDERKN9JGeometry5TVec3IfEE)  /* 103ce4 */
    . += 48;
    *(.text._ZN19CameraHeightArrange11arrangeVPanEv)  /* 103dc8 */
    . += 476;
    *(.text._ZNK10MarioActor15getGravityLevelEv)  /* 1040d4 */
    . += 8;
    *(.text._ZN2MR15getGroundNormalEPK9LiveActor)  /* 1040e4 */
    *(.text._ZN2MR26getBindedFixReactionVectorEPK9LiveActor)  /* 1040f4 */
    . += 12;
    *(.text.hostDebugTevShotDue)  /* 10410c */
    . += 12;
    *(.text._ZNK16CamTranslatorFix9getCameraEv)  /* 10414c */
    . += 12;
    *(.text._ZNK5Mario12isRunningBasEPKc)  /* 104160 */
    *(.text._ZN17GameEventFlagIter6goNextEv)  /* 104180 */
    . += 36;
    *(.text._dtoa_r)  /* 1041b8 */
    . += 1896;
    *(.text._ZN11CoinRotater8movementEv)  /* 105d40 */
    . += 572;
    *(.text._ZN5Gesso11tryDPDSwoonEv)  /* 106030 */
    . += 32;
    *(.text._ZN2MR18turnVecToVecDegreeEPN9JGeometry5TVec3IfEERKS2_S5_fS5_)  /* 1060e4 */
    . += 32;
    *(.text._ZN2MR30isRailReachedHorizonCurrentPosEPK9LiveActorf)  /* 106128 */
    . += 4;
    *(.text._ZN12ModelManager17writeMaterialAnmsEPKb)  /* 106154 */
    . += 48;
    *(.text._ZN8JAISound19initTrack_JAISound_EP8JASTrack)  /* 106738 */
    . += 8;
    *(.text._ZN18NameObjExecuteInfo36executeRequirementDisconnectMovementEv)  /* 1067e8 */
    *(.text._ZNK12_GLOBAL__N_135GameSystemStationedArchiveLoaderEnd7executeEP5Spine)  /* 1067f8 */
    *(.text._ZN11CameraCover8movementEv)  /* 1067fc */
    *(.text._Z16J3DCalcBBoardMtxPA4_f)  /* 1068a8 */
    . += 32;
    *(.text._ZN17MechanicKoopaMini7controlEv)  /* 106960 */
    *(.text._ZN21BlueStarCupsulePlanet10updatePoseEv.part.0)  /* 106a48 */
    . += 24;
    *(.text._ZN14SubMeterLayout7controlEv)  /* 106b2c */
    . += 2964;
    *(.text.nw4cEchoSet)  /* 1078e0 */
    . += 16;
    *(.text._ZN21StarPointerController21storePastPointingDataEv)  /* 10791c */
    . += 28;
    *(.text._ZL12SelectThreadi.part.0.isra.0)  /* 1079c4 */
    . += 188;
    *(.text._ZN7LodCtrl12hideAllModelEv)  /* 107d08 */
    . += 20;
    *(.text.__locale_mb_cur_max)  /* 107da0 */
    *(.text._ZN7LodCtrl15showMiddleModelEv)  /* 107dc4 */
    *(.text._ZN14MsgSharedGroup8movementEv)  /* 107e68 */
    . += 20;
    *(.text.rbtree_rotate)  /* 107ee0 */
    . = ALIGN(8192);
    *(.text._ZN9J3DModelX9viewCalc3EmPA4_f)  /* 108000 */
    . += 24;
    *(.text._ZNK8NrvMetbo17MetboNrvNonActive7executeEP5Spine)  /* 1080e8 */
    *(.text._ZN2MR19updateHitSensorsAllEP9LiveActor)  /* 1080f0 */
    . += 16;
    *(.text._ZNK20GameEventFlagChecker4isOnEPKc)  /* 108108 */
    . += 60;
    *(.text._ZN21MirrorReflectionModel17calcAndSetBaseMtxEv)  /* 1081b0 */
    . += 12;
    *(.text._Z26rvl3DSGetNativeTIMGTexturePK7ResTIMG)  /* 108240 */
    . += 120;
    *(.text._ZN12QuestionCoin17calcAndSetBaseMtxEv)  /* 1089e8 */
    . += 304;
    *(.text._ZNK24GameDataAllGalaxyStorage15isExistAccessorEPKci)  /* 108d04 */
    . += 4;
    *(.text._ZNK11NrvTicoRail15TicoRailNrvTalk7executeEP5Spine)  /* 108da0 */
    *(.text._ZN2MR6Effect21deleteParticleEmitterEP15ParticleEmitter)  /* 108da8 */
    *(.text._ZNK17NrvHipDropMoveObj12HostTypeWait7executeEP5Spine)  /* 108ddc */
    . += 44;
    *(.text._ZN16DisplayListMaker18findStillMaterialsEm)  /* 108e0c */
    *(.text._ZN13AnmPlayerBase4stopEv)  /* 108f20 */
    . += 24;
    *(.text._ZNK25GameSystemSceneController17getSceneObjHolderEv)  /* 108f80 */
    *(.text._ZN15ActorAnimKeeper6updateEv)  /* 108f8c */
    *(.text._ZN2MR17getSceneObjHolderEv)  /* 108f90 */
    *(.text.PSMTXCopy)  /* 108fa4 */
    *(.text._ZNK25GameSystemSceneController22getNameObjListExecutorEv)  /* 108fd4 */
    *(.text._ZN21DrawBufferShapeDrawer14resetLightSortEPK14ActorLightCtrl)  /* 108fe0 */
    . += 44;
    *(.text._ZN2MR16setEffectHostSRTEP9LiveActorPKcPKN9JGeometry5TVec3IfEES8_S8_)  /* 109080 */
    . += 8;
    *(.text.__wrap__ZN2MR27disconnectToDrawTemporarilyEP7NameObj)  /* 1090c0 */
    *(.text._ZN5Mario16damageFloorCheckEv)  /* 109120 */
    . += 24;
    *(.text._ZN11JumpEmitter17updateEventCameraEv)  /* 109284 */
    . += 12;
    *(.text._ZNK7NrvTico11TicoNrvTalk7executeEP5Spine)  /* 1092a0 */
    . += 4;
    *(.text._ZN2MR18isDemoPartLastStepEPKc)  /* 109304 */
    *(.text._ZN2MR25setLensFlareDrawSyncTokenEv)  /* 109340 */
    . += 28;
    *(.text._ZN10MarioActor23cylinderHorizontalCheckEP9HitSensor)  /* 109384 */
    *(.text._ZN2MR9normalizeEPN9JGeometry5TVec2IfEE)  /* 109494 */
    . += 8;
    *(.text._ZL11isFloorOnlyPK5MarioRKN9JGeometry5TVec3IfEEfS6_f)  /* 1094e4 */
    . += 36;
    *(.text._ZN12_GLOBAL__N_1L15transformToClipERKN9JGeometry5TVec3IfEER13HostGfxVertexm)  /* 1095c0 */
    . += 24;
    *(.text.setVec)  /* 109700 */
    . += 20;
    *(.text._Z16J3DMtxProjConcatPA4_fS0_S0_)  /* 1097e0 */
    *(.text._ZN6TDDraw16setDirectScissorEtttt)  /* 109860 */
    . += 12;
    *(.text._ZN9Butterfly10tryRunAwayEv)  /* 109890 */
    *(.text._ZN17AudRhythmMeSystem6updateEv)  /* 1099c0 */
    *(.text._ZN8AudMeMgr10freeDeadMeEv)  /* 109a10 */
    *(.text.C3D_ImmSendAttrib)  /* 109a90 */
    . += 40;
    *(.text._ZNK12NrvGameScene15GameSceneAction7executeEP5Spine)  /* 109b60 */
    . += 4;
    *(.text._ZN15TrickRabbitSnow15receiveOtherMsgEmP9HitSensorS1_)  /* 109b74 */
    . += 20;
    *(.text._ZNK18CameraParamChunkIDgtERKS_)  /* 109c60 */
    . += 12;
    *(.text._ZN7SurfRay17calcAndSetBaseMtxEv)  /* 109cd4 */
    *(.text._ZN2MR11isFirstStepEPK11LayoutActor)  /* 109dec */
    . += 64;
    *(.text._ZN14JPABaseEmitter17deleteAllParticleEv)  /* 109e40 */
    . = ALIGN(8192);
    *(.text._ZL10loadPrjAnmPK18JPAEmitterWorkDataPA4_Kf)  /* 10a000 */
    . += 12;
    *(.text._ZN20DynamicJointCtrlNode6updateEP9LiveActorPKS_)  /* 10a16c */
    . += 948;
    *(.text._ZN9LiveActor12startClippedEv)  /* 10a748 */
    . += 8;
    *(.text.__libc_lock_acquire)  /* 10a7a4 */
    . += 48;
    *(.text.loadFile)  /* 10a7f0 */
    . += 16;
    *(.text._ZN12_GLOBAL__N_1L7getNextEP7JPANodeI15JPABaseParticleE)  /* 10a864 */
    . += 20;
    *(.text._ZN2MR15calcFloatOffsetEPK8NPCActorff)  /* 10a880 */
    . += 28;
    *(.text._ZN20ImageEffectStateImpl16StateBloomNormal6updateEv)  /* 10aa24 */
    . += 4;
    *(.text._ZN2MR19isValidSwitchAppearEPK9LiveActor)  /* 10abec */
    . += 4;
    *(.text._ZNK10MarioActor11drawPreWipeEv)  /* 10ac00 */
    . += 88;
    *(.text._ZNK4nw4r2ut6detail11ResFontBase9GetAscentEv)  /* 10ad34 */
    . += 12;
    *(.text._ZNK10MarioActor13selectPushOffEPK9HitSensor)  /* 10ad4c */
    *(.text._ZN6TDDraw27drawNativeTexturedTrianglesEPKN9JGeometry5TVec3IfEEPKNS0_5TVec2IfEEPKmPKvttmSC_mthhhmmmm)  /* 10ad60 */
    . += 128;
    *(.text._ZN16SkeletalFishBaby7controlEv)  /* 10b24c */
    . += 120;
    *(.text._ZN17MapPartsRailMover14exeStopAtPointEv)  /* 10b344 */
    . += 24;
    *(.text._ZN5Mario8addTransERKN9JGeometry5TVec3IfEEPKc)  /* 10b404 */
    . += 36;
    *(.text._ZN8NPCActor14updateReactionEv)  /* 10b500 */
    *(.text.finitef)  /* 10b5c0 */
    . += 96;
    *(.text._ZNK24NrvCounterLayoutAppearer28CounterLayoutAppearerNrvShow7executeEP5Spine)  /* 10b640 */
    . += 16;
    *(.text._ZN4nw4r3lyt4Pane7LoadMtxERKNS0_8DrawInfoE)  /* 10b6a4 */
    *(.text._ZNK4nw4r2ut14TextWriterBaseIwE14CalcStringRectEPNS0_4RectEPKwi)  /* 10b798 */
    *(.text._ZN23SkeletalFishRailControl11getRailInfoEP20SkeletalFishRailInfof)  /* 10b7e0 */
    *(.text._ZNK4nw4r2ut6detail11ResFontBase8GetGlyphEPNS0_5GlyphEt)  /* 10b8c0 */
    . += 32;
    *(.text._ZNK4WPad23getEnableAccelPastCountEm)  /* 10b960 */
    . += 16;
    *(.text._ZN2MR10isOnPlayerEPK9HitSensor)  /* 10b984 */
    . += 56;
    *(.text._ZNK14NrvCinemaFrame27CinemaFrameNrvFrameToScreen7executeEP5Spine)  /* 10b9e4 */
    *(.text._ZN11WPadPointer6updateEv)  /* 10ba24 */
    . += 56;
    *(.text._ZN12AreaFormCube11getBaseSizeEv)  /* 10bc00 */
    *(.text._ZN11MarioAccess17isTeresaDisappearEv)  /* 10bc0c */
    *(.text._ZN2MR23requestBlueStarGuidanceEv)  /* 10bc50 */
    *(.text._ZN7LodCtrl6updateEv)  /* 10bca0 */
    . += 12;
    *(.text._ZN5Gesso17calcAndSetBaseMtxEv)  /* 10bf04 */
    . = ALIGN(8192);
    *(.text._ZN15AudBgmConductor8movementEv)  /* 10c000 */
    . += 16;
    *(.text._ZNK16AreaFormCylinder10isInVolumeERKN9JGeometry5TVec3IfEE)  /* 10c0e8 */
    . += 8;
    *(.text._ZN2MR6onBindEP9LiveActor)  /* 10c208 */
    *(.text._ZN5Mario13checkWallPushEv)  /* 10c214 */
    . += 24;
    *(.text._ZN12PressureBase7exeWaitEv)  /* 10c420 */
    . += 24;
    *(.text._ZN5Mario24moveRelativePositionWallEv)  /* 10c4a0 */
    . += 16;
    *(.text.regionsIn.constprop.0)  /* 10c66c */
    . += 48;
    *(.text._ZN2MR32reboundVelocityFromEachCollisionEP9LiveActorffff)  /* 10c900 */
    . += 4;
    *(.text._ZN2MR13tmpMtxRotZRadEf)  /* 10caa4 */
    . += 12;
    *(.text._ZN5Mario13updateOnimasuEv)  /* 10cb34 */
    . += 68;
    *(.text._ZNK25GameSystemSceneController21isExistSceneObjHolderEv)  /* 10d780 */
    *(.text._ZN9WaterInfoC2Ev)  /* 10d79c */
    . += 8;
    *(.text._ZN4nw4r4math7CosFIdxEf)  /* 10d80c */
    . += 32;
    *(.text._ZNK12AreaFormCube12calcWorldMtxEPN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEE)  /* 10d8d0 */
    *(.text._ZN12J3DFrameCtrl6updateEv)  /* 10d930 */
    . += 12;
    *(.text._ZN9EyeBeamer18updatePoseAndTransEv)  /* 10dbfc */
    . += 16;
    *(.text._ZN11BatteryInfo10exeEnoughtEv)  /* 10de40 */
    . += 80;
    *(.text._ZNK19StopSceneController14isSceneStoppedEv)  /* 10df28 */
    . += 52;
    *(.text._ZN19NameObjListExecutor9addToDrawEP7NameObji)  /* 10df70 */
    . = ALIGN(8192);
    *(.text.beginDraw)  /* 10e000 */
    *(.text._ZN8BasaBasa14updateRailTypeEv)  /* 1105cc */
    . += 16;
    *(.text._ZN6Takobo7controlEv)  /* 110648 */
    . += 28;
    *(.text._ZNK8NrvMetbo12MetboNrvWait7executeEP5Spine)  /* 11080c */
    *(.text._ZNK13MarioAnimator24isCancelableAnimationRunEv)  /* 110814 */
    . += 12;
    *(.text._ZN2MR16setCameraViewMtxERKN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEEbbRKNS0_5TVec3IfEE)  /* 1108c8 */
    . += 4;
    *(.text._ZN11BegomanBase22checkTouchElectricRailEb)  /* 110928 */
    . += 8;
    *(.text._ZN9AudSystem12setFarCameraEb)  /* 110a88 */
    *(.text._ZN32GameSystemStationedArchiveLoader6updateEv)  /* 110a90 */
    *(.text._ZN9LiveActor14receiveMessageEmP9HitSensorS1_)  /* 110a94 */
    *(.text._ZN4nw4r3lyt12_GLOBAL__N_1L13GetLTTexCoordEPNS_4math4VEC2ERKNS0_4SizeES7_h.isra.0)  /* 110bf4 */
    . += 4;
    *(.text._ZN12TalkFunction26getBranchAstroGalaxyResultEt)  /* 110ce4 */
    . += 28;
    *(.text._ZN2MR27tryFrameToScreenCinemaFrameEv)  /* 110d50 */
    . += 12;
    *(.text._ZNK19OceanRingPartDrawer11drawDynamicEv)  /* 110d74 */
    . += 40;
    *(.text._ZN15CamHeliEffector6updateEP9CameraMan)  /* 111584 */
    . += 40;
    *(.text._ZN2MR20calcDistanceToPlayerEPK9LiveActor)  /* 111a60 */
    . += 60;
    *(.text._ZN15CameraLocalUtil7getFovyEPK9CameraMan)  /* 111ad4 */
    *(.text._ZNK12JPAFieldBase14calcFadeAffectEP13JPAFieldBlockf)  /* 111ae0 */
    . += 24;
    *(.text._ZN15TalkMessageCtrl16updateBalloonPosEv)  /* 111ba0 */
    *(.text._ZN2MR36calcNormalizedScreenPositionFromViewEPN9JGeometry5TVec3IfEERKS2_)  /* 111cb8 */
    . += 4;
    *(.text._ZN20ParticleCalcExecutor14movementNormalEv)  /* 111de0 */
    . += 8;
    *(.text._Z13JPALoadTexAnmP18JPAEmitterWorkDataP15JPABaseParticle)  /* 111ee0 */
    . += 4;
    *(.text._ZN6TDDraw19setDirectBlendStateEhhh)  /* 111f40 */
    . = ALIGN(8192);
    *(.text._ZN8J3DModel12calcMaterialEv)  /* 112000 */
    . += 36;
    *(.text._ZN20ImageEffectStateImpl17StateDepthOfField14setBlurMaxDistEl)  /* 112160 */
    . += 8;
    *(.text._ZN6TDDraw17drawTextureStagesERKN9JGeometry5TVec2IfEEP10JUTTextureS4_PK12HostGfxStagemb)  /* 112184 */
    *(.text._ZNK15StageDataHolder28makeCurrentMarioJMapInfoIterEv)  /* 112304 */
    . += 12;
    *(.text._ZN11MarioAccess7isSquatEv)  /* 1123a0 */
    . += 16;
    *(.text.C3Di_SplitFrame)  /* 1123e8 */
    . += 56;
    *(.text._ZN17MapPartsRailMover8movementEv)  /* 112500 */
    . += 12;
    *(.text._ZN11AudRemixMgr6updateEv)  /* 112570 */
    *(.text._ZNK12AudSoundInfo11isFanfareSeE10JAISoundID)  /* 112578 */
    *(.text._ZN8JAISound14calc_JAISound_Ev)  /* 1125bc */
    *(.text._ZNK16DrawBufferHolder7drawXluEl)  /* 112864 */
    . += 12;
    *(.text._ZN2MR15isTalkEnableEndEPK15TalkMessageCtrl)  /* 11288c */
    . += 48;
    *(.text._ZN9Butterfly7exeWaitEv)  /* 1128d0 */
    *(.text._ZN12TalkFunction15onTalkStateNoneEP15TalkMessageCtrl)  /* 112af4 */
    *(.text._ZN4Fish9exeWanderEv)  /* 112b00 */
    *(.text._ZN17PhantomShipBridge8calcAnimEv)  /* 112bd8 */
    . += 108;
    *(.text._ZN2MR21turnDirectionToTargetEPK9LiveActorPN9JGeometry5TVec3IfEERKS5_f)  /* 112c68 */
    . += 4;
    *(.text._ZN2MR20isShadowProjectedAnyEPK9LiveActor)  /* 112cc0 */
    *(.text._ZN20MultiEmitterCallBack17setSRTFromHostMtxEP14JPABaseEmitterPA4_fRKNS_7FlagSRTEb)  /* 112d08 */
    . += 48;
    *(.text._ZN2MR24turnDirectionAndGravityHEPN9JGeometry6TQuat4IfEEPK9LiveActorRKNS0_5TVec3IfEEff)  /* 112fbc */
    *(.text._ZN2MR23isSuccessEventPowerStarEPKcl)  /* 113184 */
    . += 20;
    *(.text._ZN2MR24turnDirectionAndGravityHEP9LiveActorRKN9JGeometry5TVec3IfEEff)  /* 1131cc */
    *(.text._ZN2MR29calcPerpendicFootToLineInsideEPN9JGeometry5TVec3IfEERKS2_S5_S5_)  /* 1133c4 */
    . += 32;
    *(.text._ZNK28MapPartsRailPointPassChecker8isPassedEv)  /* 1134a0 */
    *(.text._Z18rvlNativeFarPacketP14J3DShapePacketPK14ActorLightInfo)  /* 1134c0 */
    . += 28;
    *(.text._ZN13JAISoundChild6mixOutEP8JASTrack)  /* 113d20 */
    *(.text._ZN2MR16stopPlayerFpViewEv)  /* 113d58 */
    *(.text._ZN9SpkSystem9frameworkEv)  /* 113d5c */
    . += 32;
    *(.text._ZN18GroupSwitchWatcher7controlEv)  /* 113da0 */
    . += 60;
    *(.text._ZNK23MessageEditorMessageTag13getSkipLengthEv)  /* 113ee0 */
    . += 20;
    *(.text._ZN10JUTTexture4loadE11_GXTexMapID)  /* 113f08 */
    . += 56;
    *(.text._ZN2MR20getCollisionDirectorEv)  /* 113f44 */
    *(.text._ZN2MR17getSoundCodeIndexERK12JMapInfoIter)  /* 113f58 */
    . = ALIGN(8192);
    *(.text._ZN4nw4r3lyt7Picture8DrawSelfERKNS0_8DrawInfoE)  /* 114000 */
    . += 64;
    *(.text.cosf)  /* 1140e0 */
    *(.text._ZNK10MarioActor21getFloorMaterialIndexEm)  /* 11433c */
    . += 16;
    *(.text._ZN5JAISe8prepare_Ev)  /* 114560 */
    . += 8;
    *(.text._ZN14AudSoundObject17modifySe_TakezawaEP14JAISoundHandlell)  /* 114600 */
    *(.text._ZN10MarioActor20updateTakingPositionEv)  /* 115200 */
    . += 72;
    *(.text._ZNK12AudSoundInfo19isLimitCountPlayingE10JAISoundID)  /* 115a50 */
    . += 20;
    *(.text._ZN15StageSwitchCtrl10offSwitchAEv)  /* 115aec */
    . += 20;
    *(.text._ZNK14BezierRailPart9getLengthEffi)  /* 115b08 */
    . += 24;
    *(.text._ZN9AudBgmMgr12volDownLevelEb)  /* 115d80 */
    *(.text._ZN13CameraContext19updateProjectionMtxEv)  /* 115db4 */
    . += 28;
    *(.text._ZNK16KCollisionServer13getAttributesEm)  /* 115f20 */
    *(.text._ZN2MR33getSceneNameObjMovementControllerEv)  /* 115f40 */
    . += 4;
    *(.text._ZNK13MarioAnimator15isAnimationStopEv)  /* 115f58 */
    . += 448;
    *(.text._ZL11buildHalves4TermS_S_S_mbmbP4Half.isra.0)  /* 116134 */
    . = ALIGN(8192);
    *(.text._ZN19SwitchWatcherHolder8movementEv)  /* 118000 */
    . += 4;
    *(.text._ZN13SwitchWatcher11checkSwitchEP19SwitchEventListenermb)  /* 118038 */
    . += 44;
    *(.text._ZN2MR10isTalkNoneEPK15TalkMessageCtrl)  /* 1180ec */
    *(.text._ZN19AnimScaleController6updateEv)  /* 1180fc */
    *(.text._ZN10MarioActor19updateActionTriggerEv)  /* 118100 */
    . += 4;
    *(.text._ZN5Mario12checkTornadoEv)  /* 118184 */
    . += 12;
    *(.text._ZN5Mario20moveRelativePositionEm)  /* 1181a8 */
    . += 32;
    *(.text._ZN9JASDriver13readDspBufferEPsm)  /* 118480 */
    . += 32;
    *(.text.hostFileOpen)  /* 1185c4 */
    . += 8;
    *(.text._ZN2MR18setBckFrameAndStopEPK9LiveActorf)  /* 118768 */
    . += 24;
    *(.text._ZN12ShootingStar11exeShootingEv)  /* 1187b8 */
    . += 4;
    *(.text._ZNK15TalkMessageInfo13isBalloonSignEv)  /* 118900 */
    . += 16;
    *(.text._ZNK16DepthOfFieldArea14getBlurMaxDistEv)  /* 118924 */
    *(.text._ZN10DemoRabbit7controlEv)  /* 11892c */
    *(.text._ZN6Binder21moveAlongHittedPlanesEPN9JGeometry5TVec3IfEES3_S3_RKS2_S5_P7HitInfomPb)  /* 1189a0 */
    *(.text.__wrap_fmodf)  /* 118ac4 */
    *(.text._ZN2MR28reboundVelocityFromCollisionEP9LiveActorfff)  /* 118b10 */
    . += 16;
    *(.text._ZN20MultiEmitterCallBack12setBaseScaleEf)  /* 118b68 */
    . += 4;
    *(.text._ZN14MarioMessenger8movementEv)  /* 118b84 */
    *(.text._ZN9DeathArea8movementEv)  /* 118bd0 */
    . += 52;
    *(.text._ZN12MirrorCamera8movementEv)  /* 118c94 */
    . += 32;
    *(.text._ZN16GameDataFunction36isOnGalaxyScenarioFlagAlreadyVisitedEPKcl)  /* 118ce4 */
    *(.text._ZNK9TalkState13isLostMessageEPK15TalkMessageCtrl)  /* 118d24 */
    *(.text._ZN7Trapeze7exeStopEv)  /* 118d6c */
    *(.text.vramAlloc)  /* 118da0 */
    . += 4;
    *(.text._ZN12MogucchiHill7exeMoveEv)  /* 118db0 */
    *(.text._ZN2MR18isStarPointerValidEl)  /* 118f08 */
    . += 48;
    *(.text._ZNK11SpaceCocoon4drawEv)  /* 118f64 */
    . += 52;
    *(.text._ZN21JointControlDelegatorI13TurnJointCtrlE25calcJointMatrixAfterChildEPN9JGeometry10TPosition3INS2_9TMatrix34INS2_10SMatrix34CIfEEEEEERK19JointControllerInfo)  /* 11913c */
    . += 4;
    *(.text._ZNK5Mario32isCurrentShadowFloorDangerActionEv)  /* 1191a0 */
    . += 184;
    *(.text._ZN16MultiEventCamera12changeTargetERK15CameraTargetArg)  /* 1192e0 */
    . += 12;
    *(.text.free)  /* 119340 */
    . += 8;
    *(.text._ZNK15NrvTreasureSpot19TreasureSpotNrvWait7executeEP5Spine)  /* 119368 */
    . += 20;
    *(.text._ZN15CollisionShadow8calcViewEP9J3DModelXmS1_)  /* 119380 */
    . += 32;
    *(.text._ZNK13JAUSoundTable7getDataE10JAISoundID)  /* 1194dc */
    . += 12;
    *(.text._ZN15BirikyuWithFace17calcAndSetBaseMtxEv)  /* 119574 */
    . += 68;
    *(.text._ZN13MessageSystem22getLayoutMessageDirectEP15TalkMessageInfoPKc)  /* 1197fc */
    . += 44;
    *(.text.drawDirect)  /* 119884 */
    . = ALIGN(8192);
    *(.text.__wrap__ZN5Mario16checkPressDamageEv)  /* 11a000 */
    . += 236;
    *(.text._ZN18SoundEmitterSphere8movementEv)  /* 11a2f4 */
    *(.text._Z13rvlNativeBendRK7RvlLensR13RvlNativeDrawm)  /* 11a420 */
    . += 68;
    *(.text.__wrap__ZN5Mario13createAtFieldEbf)  /* 11afe8 */
    . += 140;
    *(.text._ZN15BigBubbleHolder13sortDrawOrderEv)  /* 11b240 */
    . += 24;
    *(.text._ZN15CameraLocalUtil9getTargetEPK9CameraMan)  /* 11b34c */
    *(.text._ZNK10MarioActor9isJumpingEv)  /* 11b354 */
    *(.text._ZNK12ModelManager12isBtpStoppedEv)  /* 11b438 */
    *(.text._ZN4nw4r3lyt18AnimTransformBasic4BindEPNS0_4PaneEb)  /* 11b47c */
    *(.text.smgMain)  /* 11b5ac */
    *(.text._ZNK18ElectricRailMoving4drawEv)  /* 11b680 */
    . += 24;
    *(.text._ZNK14NrvPlantMember15HostTypeNrvHint7executeEP5Spine)  /* 11b7b8 */
    . += 4;
    *(.text._ZN6Binder17storeContactPlaneEP7HitInfom)  /* 11b7c4 */
    *(.text._ZN21BlueStarCupsulePlanet7exeWaitEv)  /* 11bb0c */
    . += 20;
    *(.text._ZN14CameraManEvent12changeCameraEv)  /* 11bb80 */
    . += 36;
    *(.text._ZN2MR42turnDirectionToTargetUseGroundNormalDegreeEPK9LiveActorPN9JGeometry5TVec3IfEERKS5_f)  /* 11bc08 */
    . += 60;
    *(.text._ZNK28MapPartsRailPointPassChecker12isReachedEndEv)  /* 11bd04 */
    *(.text._ZNK24NrvOceanFloaterLandParts12HostTypeWait7executeEP5Spine)  /* 11bd0c */
    *(.text._ZN2MR13scaleMtxToDirEPN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEERKNS0_5TVec3IfEESB_)  /* 11bd10 */
    . += 24;
    *(.text._ZN19CameraHeightArrange7arrangeEv)  /* 11be38 */
    . += 4;
    *(.text.hostAudioSlotFree)  /* 11bee0 */
    *(.text.rvlSetInterruptLevel)  /* 11bf2c */
    . += 36;
    *(.text._ZNK16MultiEventCamera5isEndEv)  /* 11bf60 */
    *(.text._ZN2MR13isEqualStringEPKcS1_)  /* 11bf6c */
    . = ALIGN(8192);
    *(.text._ZN15CameraLocalUtil15setGlobalOffsetEP6CameraRKN9JGeometry5TVec3IfEE)  /* 11c000 */
    . += 4;
    *(.text._ZN10MarioActor8control2Ev)  /* 11c024 */
    . += 4;
    *(.text._ZN9AirBubble7controlEv)  /* 11c1e8 */
    *(.text._ZN10MarioActor14calcSpinEffectEv)  /* 11c1ec */
    . += 8;
    *(.text._ZN26CollisionCategorizedKeeper15checkStrikeLineERKN9JGeometry5TVec3IfEES4_lPK24CollisionPartsFilterBasePK18TriangleFilterBase)  /* 11c2c8 */
    *(.text._ZNK8Triangle9getNormalEi)  /* 11c630 */
    . += 4;
    *(.text._ZN2MR21isStarPointerInScreenEl)  /* 11c644 */
    *(.text._ZN19StarPointerFunction22getStarPointerDirectorEv)  /* 11c668 */
    *(.text._ZN2MR23endEventCameraAtLandingEPK15ActorCameraInfoPKcl)  /* 11c680 */
    . += 12;
    *(.text._ZN13SceneFunction19executeMovementListEv)  /* 11c6bc */
    *(.text._ZN14JAUSoundObject7processEv)  /* 11c900 */
    *(.text._ZN15JAISoundHandles6setPosERKN9JGeometry5TVec3IfEE)  /* 11c918 */
    *(.text._ZN10XanimeCore9setWeightEhf)  /* 11c970 */
    *(.text._ZN9PowerStar7exeWaitEv)  /* 11c980 */
    . += 16;
    *(.text._ZNK19J3DAnmTextureSRTKey13calcTransformEftP17J3DTextureSRTInfo)  /* 11ca00 */
    . += 20;
    *(.text._ZN16CameraCharmedFix4calcEv)  /* 11cc3c */
    . += 36;
    *(.text._ZN2MR23executeTextBoxRecursiveEP11LayoutActorPKcRK25TextBoxRecursiveOperation)  /* 11cf4c */
    . += 68;
    *(.text.PSMTXTransApply)  /* 11d100 */
    . += 12;
    *(.text._ZN5Mario12checkKeyLockEv)  /* 11d164 */
    . += 12;
    *(.text._ZN10CameraInfo8calcAnimEv)  /* 11d1ec */
    . += 12;
    *(.text._ZN2MR6Effect22getEffectAttributeNameEl)  /* 11d208 */
    . += 56;
    *(.text._ZN5Spine6updateEv)  /* 11d260 */
    *(.text._ZN2MR18actorSoundMovementEP9LiveActor)  /* 11d304 */
    *(.text._ZN15HitSensorKeeper6updateEv)  /* 11d3a8 */
    *(.text._ZNK10BezierRail24getCurrentCtrlPointIndexEfb)  /* 11d3e0 */
    . += 20;
    *(.text._ZN19StarPointerGuidance14checkRequest1PEv)  /* 11d52c */
    *(.text._ZN2MR22isBindedGroundAreaMoveEPK9LiveActor)  /* 11d7a0 */
    . += 12;
    *(.text._ZN17MapPartsRailMover11updateAccelEv)  /* 11d81c */
    *(.text.__wrap__ZNK11MarioModule14isInputDisableEv)  /* 11d8a4 */
    . += 16;
    *(.text._ZNK10DrawBuffer7drawXluEv)  /* 11d9c8 */
    . += 12;
    *(.text._ZN6Teresa7exeWalkEv)  /* 11da44 */
    . += 12;
    *(.text._Z19JPACalcClrIdxRandomP18JPAEmitterWorkDataP15JPABaseParticle)  /* 11dbc8 */
    . += 12;
    *(.text._ZN12CategoryList17entryDrawBuffer2DEv)  /* 11dc08 */
    *(.text._ZNK20NrvWalkerStateWander24WalkerStateWanderNrvWalk7executeEP5Spine)  /* 11dc60 */
    *(.text._ZN2MR17isNearAngleDegreeERKN9JGeometry5TVec3IfEES4_f)  /* 11dc68 */
    . += 8;
    *(.text._ZNK13SingleEmitter7isValidEv)  /* 11dc80 */
    . += 72;
    *(.text._ZN2MR10emitEffectEP9LiveActorPKc)  /* 11dce4 */
    . += 8;
    *(.text._ZNK5Mario16getGroundPolygonEv)  /* 11dcf4 */
    . += 4;
    *(.text._ZN15CameraLocalUtil13setWatchUpVecEP9CameraManRKN9JGeometry5TVec3IfEE)  /* 11dd00 */
    . += 68;
    *(.text._ZNK20ImageEffectStateImpl9StateNull9getEffectEv)  /* 11dd64 */
    *(.text._Z17modifyDiffFlagBrkPmPK15J3DAnmTevRegKeybPKc)  /* 11dd6c */
    . += 8;
    *(.text._ZN12TalkDirector7exeTalkEv)  /* 11de20 */
    . = ALIGN(8192);
    *(.text._ZNK8RailPart9getLengthEffi)  /* 11e000 */
    *(.text._ZN6Kuribo7controlEv)  /* 11e024 */
    *(.text._ZN2MR10isBtpExistEPK9LiveActorPKc)  /* 11e134 */
    . += 24;
    *(.text._ZNK20NrvMapPartsRailMover29HostTypeStopAtEndBeforeRotate7executeEP5Spine)  /* 11e18c */
    . += 20;
    *(.text._ZNK12EffectKeeper19isRegisteredEmitterEPKc)  /* 11e1c4 */
    . += 16;
    *(.text._ZN18CustomTagProcessor8CalcRectEPN4nw4r2ut4RectEtPNS1_12PrintContextIwEE)  /* 11e230 */
    . += 60;
    *(.text.pthread_mutex_lock)  /* 11e3e0 */
    . += 32;
    *(.text._ZN15MapPartsRotator15updateRotateMtxENS_8AxisTypeEf)  /* 11e460 */
    . += 28;
    *(.text._ZNK11OceanSphere4drawEv)  /* 11e6c8 */
    . += 28;
    *(.text._ZN2MR30isFaceToTargetHorizontalDegreeEPK9LiveActorRKN9JGeometry5TVec3IfEES7_f)  /* 11e990 */
    *(.text._ZN19ImageEffectDirector10updateAutoEv)  /* 11ea60 */
    . += 56;
    *(.text._ZN8JAISound4stopEv)  /* 11ebb0 */
    . += 32;
    *(.text._ZN17LensFlareDirector12controlFlareElb)  /* 11ebf8 */
    *(.text._ZNK19ClippingActorHolder4findEPK9LiveActor)  /* 11ee60 */
    . += 8;
    *(.text._ZN4nw4r3lyt6Layout12CalculateMtxERKNS0_8DrawInfoE)  /* 11eec0 */
    . += 12;
    *(.text._ZN15CameraLocalUtil21setUpVecAndWatchUpVecEP6CameraRKN9JGeometry5TVec3IfEE)  /* 11eee4 */
    . += 36;
    *(.text._ZN14CameraDirector15setTargetPlayerEPK10MarioActor)  /* 11ef40 */
    . += 16;
    *(.text._ZNK14GameDataHolder23calcCurrentPowerStarNumEv)  /* 11ef58 */
    . += 4;
    *(.text._ZN15ParallelGravity9updateMtxERKN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEE)  /* 11ef64 */
    . += 100;
    *(.text._ZL8mayTouchRK12TriangleNearRKN9JGeometry5TVec3IfEEfPf)  /* 11f280 */
    . += 28;
    *(.text._ZN12_GLOBAL__N_1L10sendVertexERKN9JGeometry5TVec3IfEES4_S4_ffmff)  /* 11f368 */
    *(.text._ZN7WarpPod7controlEv)  /* 11f3e8 */
    . += 4;
    *(.text._ZN12XanimePlayer20updateBeforeMovementEv)  /* 11f4e0 */
    . += 32;
    *(.text._Z17rvlNativeEndFramev)  /* 11f5a0 */
    . += 24;
    *(.text._ZN16CameraFixedThere11updateUpVecERKN9JGeometry5TVec3IfEE)  /* 11f6c0 */
    . += 16;
    *(.text.C3D_FogGasMode)  /* 11f884 */
    *(.text.C3D_FogLutBind)  /* 11f8d0 */
    . += 8;
    *(.text._ZN21SegmentGravityCreator10getGravityEv)  /* 11f908 */
    . += 16;
    *(.text._ZNK9WPadStick9isChangedEv)  /* 11f920 */
    *(.text._ZN2MR22testCorePadTriggerHomeEl)  /* 11f940 */
    . += 60;
    *(.text._ZNK12NrvNoteFairy16NoteFairyNrvHide7executeEP5Spine)  /* 11f990 */
    *(.text._ZN5Mario15resetSleepTimerEv)  /* 11f998 */
    . += 128;
    *(.text._ZN12_GLOBAL__N_1L18blendActorLightPosERK9LightInfoS2_PS0_f)  /* 11fa4c */
    . += 12;
    *(.text._ZN16SpinDriverCamera18updateTargetMatrixERKN9JGeometry5TVec3IfEES4_.part.0)  /* 11fc24 */
    . = ALIGN(8192);
    *(.text._ZN2MR8blendMtxEPA4_fS1_fS1_)  /* 120000 */
    *(.text._ZNK12XanimePlayer11isTerminateEv)  /* 1200a8 */
    . += 8;
    *(.text._ZNK20ParticleDrawExecutor20drawAfterImageEffectEv)  /* 1200c8 */
    . += 20;
    *(.text._ZN2MR19getZonePlacementMtxEl)  /* 12012c */
    *(.text._ZN2MR12isWipeActiveEv)  /* 120150 */
    . += 76;
    *(.text._ZNK12EffectSystem18forceDeleteEmitterEP15ParticleEmitter)  /* 1201cc */
    *(.text._ZN11MarioAccess7endRushEPK11RushEndInfo)  /* 12021c */
    . += 32;
    *(.text._ZN12_GLOBAL__N_1L7rippledERKN9JGeometry5TVec2IfEERKNS_8IndirectEff.isra.0)  /* 120260 */
    *(.text._ZN15CollisionShadow17drawAndCaptureTexEP9J3DModelXRKN9JGeometry5TVec3IfEE)  /* 1202c4 */
    *(.text._ZN11PlantMember7exeHintEv)  /* 1207b4 */
    . += 28;
    *(.text._ZN17StarPieceDirector31getDeclareRemnantStarPieceCountEPK7NameObj)  /* 120820 */
    *(.text._ZNK19XanimeResourceTable14getSingleIndexEPKc)  /* 120864 */
    . += 4;
    *(.text._ZNK15StageSwitchCtrl11isOnSwitchBEv)  /* 1208e4 */
    *(.text._ZN2MR16isOnGroundPlayerEv)  /* 1208ec */
    . += 4;
    *(.text._ZNK15StageSwitchCtrl11isOnSwitchAEv)  /* 1208f8 */
    *(.text._ZN2MR16isPlayerSwimmingEv)  /* 120900 */
    *(.text._ZNK10WPadButton15testTriggerLeftEv)  /* 120904 */
    *(.text._ZNK10WPadButton16testTriggerRightEv)  /* 120910 */
    *(.text.readArg.constprop.0)  /* 120920 */
    . += 16;
    *(.text._ZN9RailRider10syncPosDirEv)  /* 120b28 */
    *(.text._ZN2MR38isGalaxyGhostCometAppearInCurrentStageEv)  /* 120c64 */
    . += 4;
    *(.text._ZNK17BloomEffectSimple4drawEv)  /* 120c74 */
    . += 28;
    *(.text._ZN22SaveDataHandleSequence18getCurrentUserFileEv)  /* 120e80 */
    . += 4;
    *(.text._ZN19StageSwitchFunction24isOnSwitchBySwitchIdInfoERK12SwitchIdInfo)  /* 120e8c */
    . += 12;
    *(.text._ZN2MR15isValidMovementEPK9LiveActor)  /* 120f60 */
    *(.text._read_r)  /* 120f78 */
    . += 28;
    *(.text._Z22rvlNativeMaterialStateP11J3DMaterialP14J3DShapePacketR12HostGfxStatePA3_A4_fRm)  /* 121028 */
    *(.text._ZN2MR23getMapPartsArgMoveSpeedEPfPK9LiveActor)  /* 1211bc */
    . += 4;
    *(.text._Z17rvlIsFarFromAreasPKcRKN9JGeometry5TVec3IfEEf)  /* 1211d0 */
    . += 8;
    *(.text._ZN12_GLOBAL__N_1L12vertexToClipERK16HostGfxTransformRK18HostGfxModelVertexPf)  /* 12130c */
    . += 8;
    *(.text.PSMTXScale)  /* 1213c0 */
    *(.text._Z16JMAMTXApplyScalePA4_KfPA4_ffff)  /* 1213f8 */
    *(.text.DCStoreRangeNoSync)  /* 121428 */
    *(.text.PSMTXConcat)  /* 12142c */
    *(.text._ZNK22NrvStarPointerGuidance18HostTypeNrvEndWait7executeEP5Spine)  /* 121514 */
    *(.text._ZN2MR27convertLayoutPosToScreenPosEPN9JGeometry5TVec2IfEERKS2_)  /* 121518 */
    *(.text._ZN16DisplayListMaker13offCurFlagBrkEPK10J3DAnmBase)  /* 1215ac */
    . += 4;
    *(.text._ZNK21LavaHomeSeesawRotator25isGoingToReachTargetAngleEv.part.0)  /* 1215c0 */
    . += 160;
    *(.text._ZN6JASDsp9syncFrameEmmm)  /* 121884 */
    *(.text._ZN9JASDriver12getSubFramesEv)  /* 121888 */
    *(.text._ZN2MR16getPurpleCoinNumEv)  /* 121898 */
    . += 16;
    *(.text._ZN5Mario15beforeJumping2DEv)  /* 1218c0 */
    *(.text._ZN4nw4r3lyt6detail17SetNativeMaterialEPKNS1_18NativeQuadMaterialE)  /* 1218e4 */
    . += 8;
    *(.text._ZN17CamTranslatorAnim8setParamEPK16CameraParamChunk)  /* 1218fc */
    . += 84;
    *(.text._ZN2MR14isFloorPolygonERKN9JGeometry5TVec3IfEES4_)  /* 121964 */
    . += 4;
    *(.text._ZN9AudSystem13switchToLuigiE10JAISoundIDP14JAISoundHandle)  /* 121a04 */
    . += 24;
    *(.text._ZNK4WPad13getKPadStatusEm)  /* 121aa0 */
    *(.text._ZNK4nw4r2ut6detail11ResFontBase11GetLineFeedEv)  /* 121aa8 */
    *(.text._ZNK18AudRhythmSeqParser16getModifiedTempoEv)  /* 121ab4 */
    . += 16;
    *(.text._ZN13ClippingJudge17calcViewingVolumeEPN9JGeometry12THexahedron3IfEEf)  /* 121aec */
    . += 24;
    *(.text._ZN2MR13canOpenGalaxyEPKc)  /* 121de0 */
    *(.text._ZN2MR10getBrkCtrlEPK9LiveActor)  /* 121de4 */
    . += 8;
    *(.text._ZN16ImageEffectState6updateEv)  /* 121df4 */
    *(.text._ZN2MR21isPlacementLocalStageEv)  /* 121f40 */
    . = ALIGN(8192);
    *(.text._ZN17MainLoopFramework14waitForRetraceEv)  /* 122000 */
    . += 4;
    *(.text._ZN14CameraParallel4calcEv)  /* 122028 */
    *(.text._ZN9LiveActor8movementEv)  /* 122060 */
    *(.text._ZN8JASTrack8startSeqEv)  /* 122180 */
    *(.text._ZN12J3DFrameCtrl9checkPassEf)  /* 1221ec */
    . += 28;
    *(.text._ZNK9NrvRabbit13RabbitNrvTalk7executeEP5Spine)  /* 122514 */
    . += 4;
    *(.text._ZNK5Mario10isDamagingEv)  /* 122520 */
    . += 4;
    *(.text._ZN9StarPiece11exeRailMoveEv)  /* 1225d4 */
    . += 64;
    *(.text._ZN22DynamicJointCtrlKeeper6updateEv)  /* 122704 */
    . += 4;
    *(.text._ZN12PhantomTorch7exeWaitEv)  /* 122740 */
    *(.text._ZN8JMapInfoD2Ev)  /* 12278c */
    . += 16;
    *(.text._ZN2MR36isStarPointerPointing2POnPressButtonEPK9LiveActorPKcbb)  /* 1227a0 */
    *(.text._ZN9LiveActor17makeActorAppearedEv)  /* 12284c */
    . += 84;
    *(.text.openTracksPublishLocked)  /* 122940 */
    . += 12;
    *(.text._ZN11WPadHVSwing11updateSwingEv)  /* 1229c4 */
    . += 12;
    *(.text._ZN22SphereSelectorFunction14isMsgSelectEndEm)  /* 122aac */
    . += 4;
    *(.text._ZN15CameraLocalUtil11setWatchPosEP6CameraRKN9JGeometry5TVec3IfEE)  /* 122ac0 */
    . += 36;
    *(.text._ZNK11MarioModule15isPlayerModeFooEv)  /* 122b04 */
    . += 4;
    *(.text._ZN10CameraInfo7tryShowEv)  /* 122b24 */
    . += 64;
    *(.text._ZN6JPA3DS6vertexEfffff)  /* 122c20 */
    . += 4;
    *(.text._Z17rvlDistortionPlanPK7ResTIMGffmmmmmR13RvlDistortion)  /* 12336c */
    . += 88;
    *(.text._ZN2MR10makeMtxTRSEPA4_ffffffffff)  /* 12390c */
    . += 72;
    *(.text._ZN13CameraManGame13calcSafeUpVecEPN9JGeometry5TVec3IfEERKS2_S5_)  /* 123b84 */
    . += 72;
    *(.text._ZNK13CameraManGame14isCollisionOffEv)  /* 123ee4 */
    . = ALIGN(8192);
    *(.text._ZN16ShadowController15updateDirectionEv.part.0)  /* 124000 */
    . += 12;
    *(.text._ZN5Mario13beeMarioOnAirEv)  /* 12410c */
    *(.text._ZNK16KCollisionServer6getPosEPK12KC_PrismDatai)  /* 124a18 */
    . += 260;
    *(.text._ZNK20PlanetGravityManager22calcTotalGravityVectorEPN9JGeometry5TVec3IfEEP11GravityInfoRKS2_mm)  /* 124c80 */
    *(.text._ZNK22NrvAnimScaleController26AnimScaleControllerNrvStop7executeEP5Spine)  /* 124e7c */
    . += 4;
    *(.text._ZNK17GameEventFlagIter7getFlagEv)  /* 124e84 */
    . += 4;
    *(.text._ZN10MarioActor23calcViewWallShadowModelEv)  /* 124ea8 */
    . += 572;
    *(.text.__wrap__ZN26CollisionCategorizedKeeper28checkStrikeBallWithThicknessERKN9JGeometry5TVec3IfEEffPK24CollisionPartsFilterBasePK18TriangleFilterBase)  /* 1254f4 */
    . += 312;
    *(.text._ZN8JAISeMgr10startSoundE10JAISoundIDP14JAISoundHandlePKN9JGeometry5TVec3IfEE)  /* 125880 */
    *(.text._ZNK15OceanRingDrawer4drawEv)  /* 1259c8 */
    *(.text._ZN26CollisionCategorizedKeeper26createAreaPolygonListArrayEP8TrianglemPN9JGeometry5TVec3IfEEm)  /* 125a00 */
    . += 76;
    *(.text._ZN2MR15isActorOnPlayerEPK9LiveActor)  /* 125c44 */
    . += 4;
    *(.text._ZN2MR17calcGravityOrZeroEP9LiveActorRKN9JGeometry5TVec3IfEE)  /* 125c4c */
    . += 72;
    *(.text._ZN10MarioActor16decideShadowModeEv)  /* 125d44 */
    . = ALIGN(8192);
    *(.text._ZN10MarioActor17calcAndSetBaseMtxEv.part.0)  /* 126000 */
    . += 2344;
    *(.text._ZNK14ActorLightCtrl11isSameLightEPKS_)  /* 127b68 */
    . += 4;
    *(.text._ZN2MR16calcCubeWorldBoxEPN9JGeometry8TDirBox3IfEEPK7AreaObj)  /* 127b90 */
    . += 4;
    *(.text._ZN17AudAnmSoundObject15updateAnimSoundEfRKN9JGeometry5TVec3IfEEP15JAISoundStarter)  /* 127ba4 */
    . = ALIGN(8192);
    *(.text.__wrap__ZN14JPABaseEmitter14createParticleEv)  /* 128000 */
    . += 32;
    *(.text._fread_r)  /* 128390 */
    . += 196;
    *(.text._ZN10DrawBuffer3addEPK9LiveActor)  /* 128788 */
    . += 24;
    *(.text._ZN2MR28calcMovingDirectionAlongRailEP9LiveActorPN9JGeometry5TVec3IfEERKS4_fbPb)  /* 128830 */
    . += 8;
    *(.text._ZN9AudBgmMgr8movementEv)  /* 1289f0 */
    . += 24;
    *(.text._ZN12XanimePlayer17changeTrackWeightEmf)  /* 128a74 */
    . += 4;
    *(.text._ZN2MR19getCurrentStageNameEv)  /* 128aa8 */
    *(.text._ZNK4nw4r2ut6detail11ResFontBase12GetCharWidthEt)  /* 128ac0 */
    . += 12;
    *(.text._ZN4Flag8movementEv)  /* 128ba4 */
    . += 112;
    *(.text._ZNK19SpinDriverShootPath12calcPositionEPN9JGeometry5TVec3IfEEf)  /* 128cc0 */
    . += 28;
    *(.text._ZN14LensFlareModel6updateEbb)  /* 128d90 */
    . += 12;
    *(.text._ZNK16CameraParamChunk12isLOfsErpOffEv)  /* 128e84 */
    . += 24;
    *(.text._ZN12_GLOBAL__N_1L10loadStagesEPKhR12HostGfxState)  /* 128eac */
    *(.text._ZN2MR18isMsgAutoRushBeginEm)  /* 128f60 */
    *(.text._ZN16CamTranslatorFix8setParamEPK16CameraParamChunk)  /* 128f70 */
    . += 56;
    *(.text._Z15JPADrawRotationP18JPAEmitterWorkDataP15JPABaseParticle)  /* 12902c */
    *(.text.hostGfxTakeGpuWait)  /* 129128 */
    . += 52;
    *(.text._ZN12_GLOBAL__N_1L25isStarPointerPointingCoreEPNS_21StarPointerTargetInfoEPK9LiveActorlPFbS1_RKN9JGeometry5TVec3IfEERKNS5_5TVec2IfEEffEPFblEbbb.constprop.0)  /* 129180 */
    . += 120;
    *(.text._ZN12XanimePlayer15changeAnimationEPKc)  /* 129354 */
    *(.text._ZNK11MarioModule13isSlipPolygonEPK8Triangle)  /* 1293b0 */
    *(.text._ZNK14TriggerChecker12getOnTriggerEv)  /* 12948c */
    . += 60;
    *(.text.C3D_TexInitWithParams)  /* 1294dc */
    . += 24;
    *(.text._ZNK10NrvTrapeze14TrapezeNrvStop7executeEP5Spine)  /* 129784 */
    *(.text._ZN2MR15isSystemTalkingEv)  /* 12978c */
    *(.text._ZN2MR23isBindedGroundSinkDeathEPK9LiveActor)  /* 1297b4 */
    *(.text._ZN2MR16isNearPlayerPoseEPK9LiveActorff)  /* 129824 */
    . += 68;
    *(.text._ZN4WPad6updateEv)  /* 129960 */
    *(.text._ZN12_GLOBAL__N_1L9submitFarERKNS_11NativeModelERK12HostGfxStateRA3_A4_KfPK14ActorLightInfo)  /* 1299e0 */
    . += 4;
    *(.text._ZN2MR6Effect21createParticleEmitterEP15ParticleEmitterP17JPAEmitterManagerRKN9JGeometry5TVec3IfEEthh)  /* 129a80 */
    . += 4;
    *(.text._ZN11BegomanBase17calcAndSetBaseMtxEv)  /* 129ae4 */
    . += 8;
    *(.text.__wrap__Z11JMAQuatLerpPK10QuaternionS1_fPS_)  /* 129b64 */
    . += 8;
    *(.text._Z10JPALoadTexP18JPAEmitterWorkData)  /* 129be8 */
    *(.text._ZN4nw4r3lyt6detail13MultipleAlphaENS_2ut5ColorEh)  /* 129c4c */
    . += 24;
    *(.text._ZN9FlipPanel16checkPlayerOnTopEv)  /* 129c94 */
    *(.text._ZN18DrawBufferExecuter6removeEP9LiveActor)  /* 129d9c */
    . += 40;
    *(.text._ZN26StarPointerOnOffController10updateModeEv.part.0)  /* 129e2c */
    . = ALIGN(8192);
    *(.text._ZN2MR10isCodeSandEPK8Triangle)  /* 12a000 */
    . += 96;
    *(.text._ZN10MarioActor18stopSpinTicoEffectEb)  /* 12a140 */
    . += 84;
    *(.text._ZN5Syati13calcHeadJointEPN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEERK19JointControllerInfo)  /* 12a1b8 */
    . += 4;
    *(.text._ZNK20GalaxyStatusAccessor14getScenarioNumEv)  /* 12a520 */
    *(.text._ZN2MR15getEaseOutValueEffff)  /* 12a528 */
    . += 12;
    *(.text._ZN8AudMeMgr12updateEachMeEv)  /* 12a5c8 */
    *(.text._ZN7MemPool12GetFreeSpaceEv)  /* 12a698 */
    . += 68;
    *(.text._ZNK16OceanSpherePoint10calcHeightEffff)  /* 12a70c */
    . += 20;
    *(.text._ZN11CoinCounter13updateCounterEv)  /* 12a808 */
    . += 4272;
    *(.text._ZN5Metbo10moveOrFallERKN2MR14ActorMoveParamEPKN9JGeometry5TVec3IfEE)  /* 12b9e8 */
    *(.text._ZN9JAISeqMgr4calcEv)  /* 12ba88 */
    *(.text._ZN12_GLOBAL__N_1L12refComponentElh)  /* 12bbc0 */
    . += 28;
    *(.text._ZN16SkeletalFishBaby9calcJointEPN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEERK19JointControllerInfo)  /* 12bc48 */
    *(.text._ZN12CameraShaker8movementEv)  /* 12bc8c */
    . += 4;
    *(.text._ZN16KarikariDirector8movementEv)  /* 12bce4 */
    . += 32;
    *(.text.hostFileSize)  /* 12bed8 */
    *(.text._ZN10DrawBuffer6removeEPK9LiveActor)  /* 12bee0 */
    . = ALIGN(8192);
    *(.text._ZN18JPAFieldConvection7prepareEP18JPAEmitterWorkDataP13JPAFieldBlock)  /* 12c000 */
    . += 24;
    *(.text._ZN5Mario16beeMarioOnGroundEv)  /* 12c0a4 */
    . += 4;
    *(.text._ZN22ShadowControllerHolder8movementEv)  /* 12c128 */
    . += 32;
    *(.text._ZNK10MarioActor10getRealPosEPKcPN9JGeometry5TVec3IfEE)  /* 12c180 */
    *(.text._ZNK5Mario23isNotReflectGlassGroundEv)  /* 12c1e0 */
    . += 68;
    *(.text._ZNK11CubeGravity15calcFaceGravityERKN9JGeometry5TVec3IfEElPS2_Pf)  /* 12c370 */
    . += 28;
    *(.text._ZNK9OceanBowl9isInWaterERKN9JGeometry5TVec3IfEE)  /* 12c504 */
    *(.text._ZN14SpkSpeakerCtrl16reconnectProcessEl)  /* 12c590 */
    . += 16;
    *(.text._ZN18SimpleClipPartsObj7controlEv)  /* 12c680 */
    *(.text._ZNK19DemoCastGroupHolder13findCastGroupEPKc)  /* 12c6c0 */
    *(.text._ZN12CameraFollow15constrainAngleYEPfRKN9JGeometry5TVec3IfEEf)  /* 12c720 */
    . += 80;
    *(.text._ZNK2MR10FunctorV0MIPK18PlantStalkDrawInitMS1_KFvvEEclEv)  /* 12c86c */
    . += 4;
    *(.text.strlen)  /* 12c890 */
    . += 20;
    *(.text._ZN14JUTDirectPrint17changeFrameBufferEPvtt)  /* 12c930 */
    . += 132;
    *(.text._ZN8JAISeMgr6newSe_Eim)  /* 12c9e4 */
    . += 36;
    *(.text._ZN2MR13copyPaneTransEPN9JGeometry5TVec2IfEEPK11LayoutActorPKc)  /* 12ca80 */
    *(.text._ZNK12XanimePlayer21getMainAnimationTransEmPN9JGeometry5TVec3IfEE)  /* 12cae0 */
    *(.text._ZN2MR22getPlayerMovementTimerEv)  /* 12cbcc */
    *(.text._ZN10CameraAnim7loadBinEPh)  /* 12cbe0 */
    . += 68;
    *(.text._ZN2MR16clampVecAngleDegEPN9JGeometry5TVec3IfEERKS2_f)  /* 12cd60 */
    *(.text._ZNK7NrvFish13FishNrvWander7executeEP5Spine)  /* 12ce80 */
    . += 76;
    *(.text._ZNK12NrvSandstorm21SandstormNrvNonActive7executeEP5Spine)  /* 12ced4 */
    . += 12;
    *(.text._ZN14SubmarineSteam10endClippedEv)  /* 12cee8 */
    . += 144;
    *(.text._ZN12TalkDirector7exePrepEv)  /* 12cfb0 */
    . += 4;
    *(.text._ZN2MR10startSoundEPK9LiveActor10JAISoundIDll)  /* 12d028 */
    . += 20;
    *(.text._ZN10MarioActor15updateForCameraEv)  /* 12d0e0 */
    . += 20;
    *(.text._ZNK10BezierRail15getRailPosCoordEi)  /* 12d288 */
    . += 8;
    *(.text._ZN13NerveExecutor8setNerveEPK5Nerve)  /* 12d2e0 */
    *(.text._ZN7WarpPod12attackSensorEP9HitSensorS1_)  /* 12d2e8 */
    *(.text._ZNK10DrawBuffer7drawOpaEv)  /* 12d370 */
    . += 68;
    *(.text._ZN12CreeperPoint10updateFreeEv)  /* 12d428 */
    . += 44;
    *(.text._ZN2MR13getJointIndexEPK9LiveActorPKc)  /* 12d540 */
    *(.text._ZN2MR17loadProjectionMtxEv)  /* 12d568 */
    *(.text.rvlGXObjectProfileOn)  /* 12d56c */
    . += 8;
    *(.text._ZN2MR37isOnGameEventFlagOffAstroDomeGuidanceEv)  /* 12d5e0 */
    . += 40;
    *(.text._ZNK18NrvMapPartsRotator14HostTypeRotate7executeEP5Spine)  /* 12d610 */
    . += 40;
    *(.text._ZN13HashSortTable6searchEPKcS1_Pm)  /* 12d640 */
    *(.text._ZN12MultiEmitter16playDrawParticleEl)  /* 12d6a8 */
    . += 56;
    *(.text._ZN2MR29nextStepTagProcessorRecursiveEP11LayoutActorPKc)  /* 12d760 */
    . += 20;
    *(.text._ZNK9NrvTakobo15HostTypeNrvMove7executeEP5Spine)  /* 12d7d8 */
    *(.text._ZN6TDDraw22setDirectProjectionMtxERA4_A4_Kf)  /* 12d7e0 */
    . += 12;
    *(.text._ZN2MR17getCameraWatchPosEv)  /* 12d82c */
    . += 8;
    *libgcc.a:_udivsi3.o(.text)  /* 12d848 */
    *(.text._Z20JPACalcChildScaleOutP18JPAEmitterWorkDataP15JPABaseParticle)  /* 12da54 */
    *(.text._ZN2MR17isRailReachedGoalEPK9LiveActor)  /* 12da80 */
    *(.text._ZNK8JMapInfo14searchItemInfoEPKc)  /* 12da88 */
    . += 8;
    *(.text._ZN2MR22setShadowDropDirectionEP9LiveActorPKcRKN9JGeometry5TVec3IfEE)  /* 12db00 */
    *(.text._ZN16TalkBalloonShort13updateBalloonEv)  /* 12db20 */
    . += 8;
    *(.text._ZN21ParticleEmitterHolder28findAvailableParticleEmitterEv)  /* 12dba0 */
    . += 12;
    *(.text.__wrap__ZNK10BezierRail22getNearestRailPosCoordERKN9JGeometry5TVec3IfEE)  /* 12dbfc */
    . += 16;
    *(.text._ZN19CameraHeightArrange10updateJumpEv)  /* 12ddd0 */
    . += 56;
    *(.text._ZN12DemoDirector8movementEv)  /* 12dee4 */
    . = ALIGN(8192);
    *(.text.__wrap__ZN16KCollisionServer24checkSphereWithThicknessEP4FxyzffmPP12KC_PrismDataPfPhf)  /* 12e000 */
    . += 16;
    *(.text._ZN15CollisionShadow13setUpdateFlagEv)  /* 12e054 */
    . += 12;
    *(.text._ZN22CameraParamChunkHolder8getChunkERK18CameraParamChunkID)  /* 12e088 */
    *(.text._ZNK5Mario18isCurrentFloorSinkEv)  /* 12e0a0 */
    . += 16;
    *(.text._ZN2MR10strcasecmpEPKcS1_)  /* 12e180 */
    *(.text._ZN9LiveActor12updateBinderEv)  /* 12e184 */
    . += 8;
    *(.text._ZN15TalkStateNormal12updateButtonEv)  /* 12e268 */
    . += 20;
    *(.text.__sfvwrite_r)  /* 12e410 */
    . += 320;
    *(.text.hostGfxJobVertexEpoch)  /* 12e9f4 */
    *(.text._ZN2MR15extractMtxTransEPA4_fPN9JGeometry5TVec3IfEE)  /* 12ea04 */
    . += 4;
    *(.text._ZN13CollisionArea8hitCheckERKN9JGeometry5TVec3IfEEfPS2_S5_)  /* 12ea24 */
    . += 96;
    *(.text._ZN20ImageEffectLocalUtil11blurTextureEP10JUTTexturellmff)  /* 12f190 */
    . += 20;
    *(.text.atanf)  /* 12f378 */
    *(.text._ZN12JASSeqParser12parseCommandEP8JASTrackht)  /* 12f584 */
    . += 200;
    *(.text._ZN13MarioAnimator6updateEv)  /* 12f7e0 */
    *(.text._ZN15LayoutGroupCtrl8calcAnimEv)  /* 12ff40 */
    . = ALIGN(8192);
    *(.text._ZNK11CameraTower15isEnableToResetEv)  /* 130000 */
    *(.text._ZN12_GLOBAL__N_1L6gatherEP16KCollisionServerRK4FxyzffPNS_6AroundE)  /* 130008 */
    . += 632;
    *(.text.AIInitDMA)  /* 1309a0 */
    . += 12;
    *(.text._ZN13MarioAnimator13setWalkWeightEPKf)  /* 1309c8 */
    . += 20;
    *(.text._ZN2MR33cleanEventCameraTarget_temporallyEv)  /* 130a38 */
    *(.text._ZNK8RailPart14getTotalLengthEv)  /* 130a68 */
    . += 8;
    *(.text._ZN2MR16getScreenResTIMGEv)  /* 130a88 */
    . += 4;
    *(.text.envelopeUpdate.constprop.0)  /* 130aa4 */
    . += 76;
    *(.text._ZNK13JAUSoundTable9getTypeIDE10JAISoundID)  /* 130da8 */
    . += 40;
    *(.text._ZN8JASTrack11updateTrackEf)  /* 130e50 */
    . += 124;
    *(.text._ZN13SwitchWatcher8movementEv)  /* 1310a0 */
    . += 52;
    *(.text._ZNK10MarioActor15drawSearchLightEv)  /* 131174 */
    . += 4;
    *(.text._ZN2MR20showJointAndChildrenEP8J3DModelPKc)  /* 131388 */
    *(.text._ZN5Mario14checkWallStickEv)  /* 131400 */
    . += 72;
    *(.text._ZNK21GalaxyNamePlateDrawer4drawEv)  /* 1315a0 */
    . += 336;
    *(.text._ZNK10NrvSurfRay20SurfRayNrvWaitPlayer7executeEP5Spine)  /* 131a50 */
    *(.text._ZN7Kinopio13faceToDefaultEf)  /* 131a58 */
    . += 28;
    *(.text._ZNK8WipeRing7isCloseEv)  /* 131bac */
    . += 8;
    *(.text._ZN2MR34isSubjectiveCameraOnForObjClippingEv)  /* 131bc0 */
    . += 4;
    *(.text._ZN17AudRhythmMeSystem10rhythmProcEv)  /* 131be0 */
    . += 68;
    *(.text._Z24rvlNativeSubdivideNeededRK16HostGfxTransform)  /* 131c64 */
    *(.text.__sflush_r)  /* 131cc0 */
    . += 40;
    *(.text.__wrap__ZN14CollisionParts25updateBoundingSphereRangeEN9JGeometry5TVec3IfEE)  /* 131f14 */
    . = ALIGN(8192);
    *(.text._ZN10MarioActor13updateLightDLERK6Color8S2_S2_f)  /* 132000 */
    . += 28;
    *(.text._ZN10WPadRumble24vibratePatternIfNotExistEPKvPKc)  /* 132150 */
    . += 64;
    *(.text.OSSleepThread)  /* 1321c4 */
    . += 20;
    *(.text._ZNK17VolumeModelDrawer4drawEv)  /* 1322d8 */
    . += 24;
    *(.text._ZN15GraviryFollower6updateEv)  /* 1324a4 */
    . += 24;
    *(.text._ZNK2MR10FunctorV0MIP20ParticleCalcExecutorMS1_FvvEEclEv)  /* 132540 */
    . += 16;
    *(.text._ZN15JPABaseParticle6calc_cEP18JPAEmitterWorkData)  /* 132570 */
    . += 4;
    *(.text._ZNK4nw4r2ut6detail11ResFontBase17GetGlyphFromIndexEPNS0_5GlyphEt)  /* 1327c0 */
    . += 8;
    *(.text._ZN8JASTrack4initEv)  /* 1328c8 */
    . += 68;
    *(.text._ZN10OnlyCamera12calcSafePoseEP9CameraMan)  /* 132be8 */
    *(.text._ZN15WaterAreaHolder8movementEv)  /* 133080 */
    . += 4;
    *(.text._ZNK5Mario17checkWallCodeNormEtPN9JGeometry5TVec3IfEEb)  /* 133160 */
    . += 4;
    *(.text._ZNK24TalkSupportPlayerWatcher29isEnableTalkPlayerStateNormalEv)  /* 133270 */
    *(.text._ZN11PackunPetit7controlEv)  /* 1332e4 */
    . += 4;
    *(.text._ZN2MR22tryUpdateHitSensorsAllEP9LiveActor)  /* 133304 */
    *(.text._ZN23CamTranslatorFixedPoint8setParamEPK16CameraParamChunk)  /* 133320 */
    . += 28;
    *(.text._ZNK10MarioActor16drawReflectModelEv.part.0)  /* 133350 */
    . += 12;
    *(.text.__ssputs_r)  /* 1335ec */
    . += 8;
    *(.text._ZNK12ModelManager10getBtkCtrlEv)  /* 133720 */
    *(.text._ZN2MR12isDemoActiveEv)  /* 13372c */
    *(.text._ZNK16NrvCollapsePlane20CollapsePlaneNrvWait7executeEP5Spine)  /* 13373c */
    . += 48;
    *(.text._ZN12_GLOBAL__N_1L14classifySphereERK16HostGfxTransformPA5_A4_KfmPS3_PmPfPKh)  /* 1337a0 */
    . += 12;
    *(.text._ZNK8Triangle6getPosEi)  /* 133a08 */
    . += 24;
    *(.text._ZNK15NrvShootingStar19HostTypeNrvShooting7executeEP5Spine)  /* 133a30 */
    *(.text._ZN19GameSystemObjHolder32captureIfAllowForScreenPreserverEv)  /* 133a38 */
    *(.text._ZN21StarPointerController20updateAdditionalInfoEv)  /* 133a40 */
    . += 28;
    *(.text._ZN2MR22isCorePadPointInScreenEl)  /* 133aec */
    *(.text._ZNK9NrvDossun17DossunNrvOnGround7executeEP5Spine)  /* 133b00 */
    . += 4;
    *(.text._ZN18CamTranslatorTower8setParamEPK16CameraParamChunk)  /* 133b0c */
    *(.text._ZNK20NrvFlipPanelObserver24FlipPanelObserverNrvWait7executeEP5Spine)  /* 133b84 */
    . += 24;
    *(.text._ZN7Kinopio8movementEv)  /* 133ba4 */
    . += 8;
    *(.text._ZNK10MarioActor14drawSpinEffectEv)  /* 133c08 */
    . = ALIGN(8192);
    *(.text._ZNK12TalkDirector15isSystemTalkingEv)  /* 134000 */
    . += 24;
    *(.text._ZN12DemoFunction28getDemoPartTotalStepFunctionEPKc)  /* 134080 */
    . += 4;
    *(.text._ZNK10MarioActor21selectNotHomingSensorEPK9HitSensor)  /* 1340fc */
    *(.text._ZN7CocoNut7exeWaitEv)  /* 134140 */
    . += 20;
    *(.text._ZN2MR17getPlayerTriggerAEv)  /* 1341c4 */
    . += 12;
    *(.text._ZNK30FloaterFloatingForceTypeNormal15updateHostTransEPN9JGeometry5TVec3IfEE)  /* 1341e8 */
    . += 52;
    *(.text.rbtree_find)  /* 134254 */
    . += 4;
    *(.text.nw4cPlayerSetMix)  /* 1342cc */
    *(.text.gxCmdQueueWait)  /* 134360 */
    . += 52;
    *(.text._ZN2MR14makeMtxUpFrontEPN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEERKNS0_5TVec3IfEESB_)  /* 134440 */
    . += 8;
    *(.text.nw4cPlayerStop)  /* 1344dc */
    . += 12;
    *(.text._ZN13AudSeStrategyD0Ev)  /* 134558 */
    . += 12;
    *(.text._ZNK9OceanRing20calcCurrentWidthRateEf)  /* 134590 */
    . += 40;
    *(.text.onVBlank0)  /* 134664 */
    . += 176;
    *(.text._ZN9StarPiece11changeScaleEf)  /* 134760 */
    *(.text._ZN12_GLOBAL__N_1L13makeFaceStateEPv8_GXColorS1_h)  /* 134814 */
    . += 44;
    *(.text._ZN20ElectricRailFunction11isTouchRailEPK9HitSensorPN9JGeometry5TVec3IfEES6_)  /* 134914 */
    *(.text._ZN12_GLOBAL__N_1L12prepareBatchEmm)  /* 134968 */
    . += 12;
    *(.text._ZN5Mario19createCorrectionMtxEPA4_fPN9JGeometry5TVec3IfEE)  /* 134a50 */
    . += 24;
    *(.text._ZN21StarPointerController21storeDataFromCallbackEPKfS1_)  /* 134ce0 */
    . += 24;
    *(.text._ZN2MR15turnQuatYDirRadEPN9JGeometry6TQuat4IfEERKS2_RKNS0_5TVec3IfEEf)  /* 134de0 */
    *(.text._ZNK11MessageData10getMessageEP15TalkMessageInfott)  /* 134e60 */
    . += 40;
    *(.text._ZN2MR15getSphereRadiusEPK7AreaObj)  /* 134f30 */
    . += 4;
    *(.text._ZN12PressureBase16calcJointCannonVEPN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEERK19JointControllerInfo)  /* 134f40 */
    . += 64;
    *(.text._ZN11ValveSwitch17calcAndSetBaseMtxEv)  /* 1351bc */
    *(.text._ZN12_GLOBAL__N_1L8viewTestERKNS_10PlaneCacheEPA4_KfS5_PA4_Khm)  /* 1351e0 */
    . += 104;
    *(.text._ZN2MR18turnVecToVecRadianEPN9JGeometry5TVec3IfEERKS2_S5_fS5_)  /* 135428 */
    . += 96;
    *(.text._ZN5Mario12checkOnimasuEPK9HitSensor)  /* 1358c0 */
    . += 36;
    *(.text._ZNK14GameDataHolder17isOnGameEventFlagEPKc)  /* 1359c0 */
    . += 12;
    *(.text._ZN2MR18setBrkFrameAndStopEPK9LiveActorf)  /* 1359d4 */
    . += 4;
    *(.text.loaderThread)  /* 135a10 */
    *(.text._ZN5JAISe11startTrack_ERK14JASSoundParams)  /* 135e14 */
    . += 64;
    *(.text._ZN15WPadInfoChecker6updateEv)  /* 135ef8 */
    . += 168;
    *(.text._ZN5Mario9slopeMoveEv)  /* 136014 */
    . += 100;
    *(.text._ZN12_GLOBAL__N_1L12viewPlanesInERNS_10PlaneCacheEPA4_Kf)  /* 137430 */
    *(.text._ZN16SoundEmitterCube8movementEv)  /* 13760c */
    *(.text._ZN14CollisionParts16checkStrikePointEP7HitInfoRKN9JGeometry5TVec3IfEE)  /* 1379f4 */
    *(.text._ZN2MR15drawSimpleModelEP12J3DModelData)  /* 137c40 */
    . += 60;
    *(.text._ZN12JPAFieldDrag4calcEP18JPAEmitterWorkDataP13JPAFieldBlockP15JPABaseParticle)  /* 137c80 */
    . += 20;
    *(.text._ZNK21AudSoundNameConverter10getSoundIDEPKcm)  /* 137d74 */
    . += 12;
    *(.text._ZN17MapPartsRailMover7exeMoveEv)  /* 137ec0 */
    . = ALIGN(8192);
    *(.text._ZN16ShadowController18projectOnLastPlaneERKN9JGeometry5TVec3IfEES4_)  /* 138000 */
    . += 8;
    *(.text._ZNK17WaterCameraFilter4drawEv)  /* 138164 */
    . += 20;
    *(.text._ZN17JASGenericMemPool5allocEm)  /* 1381a0 */
    *(.text.hostGfxSetBlack)  /* 1381e0 */
    . += 12;
    *(.text._ZN18WireGravityCreator10getGravityEv)  /* 138288 */
    *(.text._ZNK11NrvKabokuri15KabokuriNrvWalk7executeEP5Spine)  /* 138290 */
    . += 8;
    *(.text._ZN5Mario9checkStepEv)  /* 1382a0 */
    . += 88;
    *(.text._ZN2MR16rotateQuatMomentEPN9JGeometry6TQuat4IfEERKNS0_5TVec3IfEE)  /* 1386e8 */
    . += 68;
    *(.text._ZN4nw4r3lyt12_GLOBAL__N_1L13GetRBTexCoordEPNS_4math4VEC2ERKNS0_4SizeES7_h.isra.0)  /* 1388d8 */
    . += 60;
    *(.text.bankInfo)  /* 138a00 */
    . += 16;
    *(.text._ZN21JointControlDelegatorI8TamakoroE15calcJointMatrixEPN9JGeometry10TPosition3INS2_9TMatrix34INS2_10SMatrix34CIfEEEEEERK19JointControllerInfo)  /* 138a90 */
    . += 84;
    *(.text.tolower)  /* 138b44 */
    *(.text._ZN20GameSequenceFunction30isActiveSaveDataHandleSequenceEv)  /* 138b60 */
    . += 40;
    *(.text._ZNK11MarioModule9checkLvlAEv)  /* 138ba0 */
    . += 8;
    *(.text._ZN10MarioActor7controlEv)  /* 138bb8 */
    . += 32;
    *(.text._ZN8BasaBasa8exeChaseEv)  /* 138d08 */
    . += 76;
    *(.text.LightEvent_WaitTimeout)  /* 138f28 */
    . += 136;
    *(.text._ZN2MR16isEqualSubStringEPKcS1_)  /* 139088 */
    . += 8;
    *(.text._ZN2MR21setClippingTypeSphereEP9LiveActorf)  /* 1390a4 */
    . += 4;
    *(.text._ZN13GameDataConst14isPowerStarRedEPKcl)  /* 1390d8 */
    *(.text._ZN10MarioActor7exeWaitEv)  /* 1390e4 */
    . += 100;
    *(.text.OSGetTick)  /* 139194 */
    . += 4;
    *(.text._ZN2MR7getFovyEv)  /* 1391a4 */
    *(.text._ZNK14GameDataHolder13getPlayerLeftEv)  /* 1391d8 */
    . += 4;
    *(.text._ZN2MR11tmpMtxScaleEfff)  /* 1391e4 */
    . += 8;
    *(.text._ZN2MR20makeQuatRotateDegreeEPN9JGeometry6TQuat4IfEERKNS0_5TVec3IfEE)  /* 139204 */
    *(.text.PSMTXIdentity)  /* 1392e0 */
    . += 12;
    *(.text._ZN5Mario9checkBumpEv)  /* 139328 */
    . += 32;
    *(.text._ZN17MapPartsRailMover12exeStopAtEndEv.part.0)  /* 139480 */
    . += 12;
    *(.text._ZNK11MessageData13getBranchNodeEm)  /* 139500 */
    . += 4;
    *(.text._ZN18DiskGravityCreator10getGravityEv)  /* 139520 */
    *(.text._ZN2MR16isValidHitSensorEP9LiveActorPKc)  /* 139528 */
    . += 4;
    *(.text._ZN16HomeButtonLayout11exeDeactiveEv)  /* 139540 */
    . += 12;
    *(.text._ZN18CustomTagProcessor19exeSystemGroupColorEPN4nw4r2ut4RectEiPNS1_12PrintContextIwEE.part.0)  /* 1395c0 */
    . += 32;
    *(.text._ZN15LayoutGroupCtrl8movementEv)  /* 1396c0 */
    *(.text._ZN15JPAFieldGravity7prepareEP18JPAEmitterWorkDataP13JPAFieldBlock)  /* 139700 */
    . += 12;
    *(.text._ZN9AudSystem10startSoundE10JAISoundIDP14JAISoundHandlePKN9JGeometry5TVec3IfEE)  /* 1397a4 */
    . += 8;
    *(.text._ZNK11MarioModule11getFrontVecEv)  /* 1398d0 */
    . += 4;
    *(.text._ZN7TakoHei7controlEv)  /* 1398e4 */
    . += 8;
    *(.text._ZN10MarioActor16updateCameraInfoEv)  /* 139934 */
    . += 20;
    *(.text._Z18JPAGenTexCrdMtxAnmP18JPAEmitterWorkData)  /* 139ac8 */
    . += 20;
    *(.text._ZN2MR26getCurrentDemoPartNameMainEPKc)  /* 139ae4 */
    *(.text._Z22JPASetRMtxSTVecfromMtxPA4_KfPA4_fPN9JGeometry5TVec3IfEES7_)  /* 139ae8 */
    *(.text._ZN14JPABaseEmitter18processTerminationEv)  /* 139c50 */
    . += 24;
    *(.text._ZNK18NrvSuperSpinDriver22SuperSpinDriverNrvWait7executeEP5Spine)  /* 139cec */
    . += 16;
    *(.text._ZN16JASRegisterParam4initEv)  /* 139d04 */
    *(.text.osGetTime)  /* 139d28 */
    . += 24;
    *(.text._ZN2MR14isIntervalStepEPK9LiveActorl)  /* 139e2c */
    . += 28;
    *(.text._ZN6Dossun11exeOnGroundEv)  /* 139e70 */
    . += 32;
    *(.text._ZNK15NrvElectricRail19ElectricRailNrvWait7executeEP5Spine)  /* 139f44 */
    . = ALIGN(8192);
    *(.text._Z20JPACalcChildAlphaOutP18JPAEmitterWorkDataP15JPABaseParticle)  /* 13a000 */
    . += 8;
    *(.text._Z14JPADrawStripeXP18JPAEmitterWorkData)  /* 13a050 */
    . += 956;
    *(.text._ZN2MR15rotateVecDegreeEPN9JGeometry5TVec3IfEERKS2_f)  /* 13a914 */
    . += 8;
    *(.text._ZN12TreasureSpot7controlEv)  /* 13a928 */
    . += 16;
    *(.text._ZN2MR20calcReflectionVectorEPN9JGeometry5TVec3IfEERKS2_ff)  /* 13a978 */
    . += 20;
    *(.text._ZN4Fish17calcAndSetBaseMtxEv)  /* 13aa30 */
    . += 12;
    *(.text._Z24rvlNativeDrawSimpleModelP12J3DModelDataPA4_KfRK12HostGfxStatem)  /* 13aac0 */
    . += 4;
    *(.text._ZNK4Halo19isDistanceDisappearEv)  /* 13aae4 */
    . += 8;
    *(.text._ZN12CameraShaker27addSinglyVerticalTaskOffsetEPN9JGeometry5TVec2IfEE)  /* 13abf0 */
    . += 68;
    *(.text._ZNK14WipeHolderBase8isWipeInEv)  /* 13aca0 */
    *(.text._ZN2MR24executeOnWelcomeAndRetryEv)  /* 13acb0 */
    *(.text.recordCached)  /* 13acc0 */
    *(.text.C3Di_TexEnvBind)  /* 13ad7c */
    . += 16;
    *(.text._ZNK12ElectricRail11calcGravityEPN9JGeometry5TVec3IfEERKS2_)  /* 13adb0 */
    . += 28;
    *(.text._ZN5Mario14checkStartSwimEv)  /* 13ae48 */
    . += 8;
    *(.text.hostGfxHoldKicks)  /* 13afe4 */
    *(.text._ZNK4Pole10getBaseMtxEv)  /* 13b000 */
    . += 16;
    *(.text._ZN2MR20getCoinRotateYMatrixEv)  /* 13b028 */
    *(.text._ZNK22NrvMapPartsRailRotator12HostTypeWait7executeEP5Spine)  /* 13b040 */
    *(.text._ZN12_GLOBAL__N_1L26getFirstPolyOnLineCategoryEPN9JGeometry5TVec3IfEEP8TriangleRKS2_S7_PK18TriangleFilterBasePK24CollisionPartsFilterBasel)  /* 13b044 */
    . += 60;
    *(.text._ZN4nw4r2ut6detail12LinkListImpl5EraseENS2_8IteratorE)  /* 13b254 */
    *(.text._ZN14CollisionParts11resetAllMtxERKN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEE)  /* 13b28c */
    *(.text._ZN2MR28setDefaultViewportAndScissorEv)  /* 13b364 */
    *(.text._ZNK15CollisionShadow5draw3Ev)  /* 13b368 */
    *(.text._Z21rvlViewportProjectionPA4_fPA4_Kfffff)  /* 13b44c */
    *(.text._ZN24GameSystemDimmingWatcher6updateEv)  /* 13b528 */
    *(.text.hostInterruptRaise)  /* 13b588 */
    . += 20;
    *(.text._ZN14AudSoundObject27modifyLimitedSound_TakezawaE10JAISoundID)  /* 13b5cc */
    . += 16;
    *(.text._ZN9MarioSwim19checkUnderWaterFullERKN9JGeometry5TVec3IfEE)  /* 13b680 */
    . += 8;
    *(.text._ZN21LavaHomeSeesawRotator15updateRotateMtxEv)  /* 13b7c0 */
    . += 40;
    *(.text._ZNK15NrvSoundEmitter22SoundEmitterNrvStandBy7executeEP5Spine)  /* 13ba60 */
    . += 4;
    *(.text._ZN9PowerStar7controlEv)  /* 13baa0 */
    *(.text._ZN18CameraTargetHolder8movementEv)  /* 13bb6c */
    . += 12;
    *(.text._ZNK14GameDataHolder22getStockedStarPieceNumEv)  /* 13bb88 */
    *(.text._ZN2MR22getCollisionSensorTypeEPK14CollisionParts)  /* 13bb94 */
    *(.text._ZN22CameraViewInterpolator10calcBinderEPN9JGeometry5TVec3IfEERKS2_S5_)  /* 13bba0 */
    . += 12;
    *(.text._ZN25GameSystemSceneController13calcAnimSceneEv)  /* 13bd40 */
    *(.text._Z15DSPReleaseHalt2m)  /* 13bdac */
    *(.text._ZN18ElectricRailMoving22updatePointPosAndModelEv)  /* 13bde0 */
    *(.text._ZN2MR23isStageDisablePauseMenuEv)  /* 13be80 */
    *(.text._ZN2MR26calcDropShadowVectorOrZeroEPK7NameObjRKN9JGeometry5TVec3IfEEPS5_P11GravityInfom)  /* 13bec8 */
    . += 72;
    *(.text._ZN2MR10isNearZeroEff)  /* 13bf60 */
    . = ALIGN(8192);
    *(.text._ZN11MarioModule14isAnimationRunEPKcm)  /* 13c000 */
    . += 8;
    *(.text._ZNK8Triangle13getBaseInvMtxEv)  /* 13c050 */
    . += 16;
    *(.text._ZN13MarioAnimator6changeEPKc)  /* 13c06c */
    . += 4;
    *(.text._ZN10MarioActor25updateControllerSwingLeftEv)  /* 13c084 */
    . += 8;
    *(.text._ZN2MR10getCamZdirEv)  /* 13c180 */
    . += 28;
    *(.text._ZN2MR16getWaterAreaInfoEP9WaterInfoRKN9JGeometry5TVec3IfEES6_b)  /* 13c220 */
    *(.text._ZN17MechanicKoopaMini7exeWaitEv)  /* 13c878 */
    . += 12;
    *(.text._ZN2MR12setBaseTRMtxEP9LiveActorRKN9JGeometry10TPosition3INS2_9TMatrix34INS2_10SMatrix34CIfEEEEEE)  /* 13c940 */
    . += 12;
    *(.text._ZN11PackunPetit11tryDPDSwoonEv)  /* 13c968 */
    . += 88;
    *(.text._ZNK13MarioAnimator21isWalkOrWaitingMotionEv)  /* 13caa0 */
    *(.text._ZNK14NrvEarthenPipe18EarthenPipeNrvWait7executeEP5Spine)  /* 13cb48 */
    . += 16;
    *(.text._ZN2MR13getPlayerLeftEv)  /* 13cb60 */
    *(.text._ZNK13NrvPlayerLeft17PlayerLeftNrvHide7executeEP5Spine)  /* 13cb64 */
    *(.text._ZN2MR8startBrkEPK9LiveActorPKc)  /* 13cbac */
    *(.text._ZN2MR11setBrkFrameEPK9LiveActorf)  /* 13cbb4 */
    . += 72;
    *(.text._ZN2MR14isHiddenLayoutEPK11LayoutActor)  /* 13cc20 */
    *(.text._ZN10XanimeCore11updateFrameEv)  /* 13cc28 */
    . += 4;
    *(.text._ZN15CameraLocalUtil14makeWatchPointEPN9JGeometry5TVec3IfEEP6CameraP15CameraTargetObjf)  /* 13ccc0 */
    *(.text._ZN2MR19isPlayerSwingActionEv)  /* 13cd20 */
    *(.text._ZN9SnowFloor7controlEv)  /* 13cd24 */
    . += 12;
    *(.text._ZN2MR21getNearPolyOnLineSortERKN9JGeometry5TVec3IfEES4_S4_PK9HitSensor)  /* 13d04c */
    . += 124;
    *(.text.__wrap__ZN26CollisionCategorizedKeeper15checkStrikeLineERKN9JGeometry5TVec3IfEES4_lPK24CollisionPartsFilterBasePK18TriangleFilterBase)  /* 13d348 */
    . += 24;
    *(.text._ZN4Tico7controlEv)  /* 13d670 */
    . += 24;
    *(.text.nw4cHostWave)  /* 13d8b4 */
    . += 72;
    *(.text._ZN11JPAResource9calcFieldEP18JPAEmitterWorkDataP15JPABaseParticle)  /* 13d9a4 */
    . += 84;
    *(.text._ZNK10BezierRail13calcDirectionEPN9JGeometry5TVec3IfEEf)  /* 13da44 */
    . += 12;
    *(.text._ZN16SensorHitChecker8movementEv)  /* 13da94 */
    . = ALIGN(8192);
    *(.text._ZN19WaterPressureBullet7controlEv)  /* 13e000 */
    . += 4;
    *(.text._ZN7Kinopio7exeWaitEv)  /* 13e0c4 */
    *(.text._ZN2MR17calcGravityVectorEPK7NameObjRKN9JGeometry5TVec3IfEEPS5_P11GravityInfom)  /* 13e164 */
    . += 44;
    *(.text._ZN11JPAResource7calcKeyEP18JPAEmitterWorkData)  /* 13e1e0 */
    . += 4;
    *(.text._ZN20ImageEffectStateImpl16StateBloomNormal13setIntensity2Eh)  /* 13e308 */
    *(.text._ZN5Mario13powerRailMoveEv)  /* 13e310 */
    *(.text._ZN2MR14getMarioHolderEv)  /* 13e480 */
    *(.text._ZN2MR15isExistSceneObjEi)  /* 13e494 */
    *(.text.hostDebugShotFrameDue)  /* 13e4ec */
    . += 16;
    *(.text._ZNK9RailRider17getNextPointCoordEv)  /* 13e530 */
    . += 40;
    *(.text._ZN21JointControlDelegatorI7KinopioE15calcJointMatrixEPN9JGeometry10TPosition3INS2_9TMatrix34INS2_10SMatrix34CIfEEEEEERK19JointControllerInfo)  /* 13e5c0 */
    *(.text._ZN12XanimePlayer8clearAnmEt)  /* 13e620 */
    . += 28;
    *(.text._ZN18AudRhythmSeqParser5parseEP8JASTrack)  /* 13e65c */
    . += 16;
    *(.text._ZN21GameSceneLayoutHolder12setLifeCountEm)  /* 13e760 */
    *(.text._ZN10MarioActor8movementEv)  /* 13e768 */
    . += 220;
    *(.text._ZN9CameraMan10deactivateEP14CameraDirector)  /* 13f630 */
    . += 64;
    *(.text._ZN15StarPointerBlur7hideAllEv)  /* 13f694 */
    *(.text._ZN10PalmIsland8exeFloatEv)  /* 13f6cc */
    . += 144;
    *(.text._ZN10JASSeqCtrl8tickProcEP8JASTrack)  /* 13f8bc */
    . += 64;
    *(.text._ZNK17NrvLavaProminence15HostTypeNrvSign7executeEP5Spine)  /* 13f9dc */
    . += 68;
    *(.text.__wrap__ZN26CollisionCategorizedKeeper16removeFromGlobalEP14CollisionParts)  /* 13fa28 */
    . += 24;
    *(.text._Z22rvl3DSGetNativeTexturePKvttmS0_mthhh)  /* 13fa58 */
    . += 4;
    *(.text._ZN7AreaObj9onSwitchAEv)  /* 13fe20 */
    . += 24;
    *(.text._ZN10MarioActor17calcViewFootPrintEv)  /* 13fe40 */
    . = ALIGN(8192);
    *(.text._ZNK9RailRider20getCurrentPointCoordEv)  /* 140000 */
    *(.text._ZNK20ImageEffectStateImpl16StateBloomSimple9getEffectEv)  /* 14000c */
    *(.text._ZN2MR21getScreenAlphaTextureEl)  /* 140020 */
    *(.text._ZN12ModelManager6updateEv)  /* 140040 */
    *(.text._ZNK12ModelManager17getResourceHolderEv)  /* 1400c8 */
    . += 8;
    *(.text._ZN5Mario13updateOnWaterEv)  /* 1400e4 */
    . += 28;
    *(.text._ZN12_GLOBAL__N_1L12drawBatchForEm.part.0)  /* 140258 */
    *(.text._ZN18DrawBufferExecuter3addEP9LiveActor)  /* 1417c0 */
    . += 36;
    *(.text._ZN21JointControlDelegatorI19FirePressureRadiateE25calcJointMatrixAfterChildEPN9JGeometry10TPosition3INS2_9TMatrix34INS2_10SMatrix34CIfEEEEEERK19JointControllerInfo)  /* 141800 */
    . += 4;
    *(.text._ZNK10MarioActor14getCarrySensorEv)  /* 141864 */
    *(.text._ZNK13NrvKameckBeam18KameckBeamNrvShoot7executeEP5Spine)  /* 141878 */
    . += 8;
    *(.text._ZN2MR17isNearAngleRadianERKN9JGeometry5TVec3IfEES4_f)  /* 141888 */
    *(.text._ZN2MR16restrictVelocityEP9LiveActorf)  /* 141a28 */
    . += 12;
    *(.text._ZN2MR34setStarPointerCameraMtxAtGameSceneEv)  /* 141aa0 */
    *(.text._ZN13CameraContext14setShakeOffsetEff)  /* 141ab0 */
    . += 68;
    *(.text._ZNK10MarioActor10isPunchingEv)  /* 141b00 */
    . += 12;
    *(.text._ZNK11NrvHanachan20HanachanPartsNrvWalk7executeEP5Spine)  /* 141bf4 */
    . += 36;
    *(.text._ZN9BrightSun7controlEv)  /* 141c20 */
    *(.text._ZN2MR12faceToVectorEPN9JGeometry6TQuat4IfEENS0_5TVec3IfEEf)  /* 141dac */
    . += 64;
    *(.text._ZNK4nw4r3lyt4Pane9GetVtxPosEv)  /* 141ec0 */
    . = ALIGN(8192);
    *(.text._ZN5Mario13fixWallingDirEb)  /* 142000 */
    *(.text._ZN15FloaterFunction19isExistImpactOnRideEPKc)  /* 142160 */
    . += 12;
    *(.text._ZN8Meramera10updatePoseEv)  /* 142200 */
    . += 24;
    *(.text._ZN14CameraParallel5resetEv)  /* 142320 */
    . += 20;
    *(.text._ZN15CollisionShadow14doSortPolygonsEv)  /* 142384 */
    . += 136;
    *(.text.PSVECCrossProduct)  /* 142500 */
    *(.text._ZN14AudSoundObject20startLevelSoundParamE10JAISoundIDll)  /* 142540 */
    . += 8;
    *(.text._ZN12_GLOBAL__N_1L8oddFrameIsEEffPK18J3DAnmKeyTableBasePKT_.isra.0)  /* 1425ec */
    *(.text._ZN16MultiEventCamera18changeTargetPlayerEv)  /* 142730 */
    . += 24;
    *(.text._ZN2MR28requestCalcActorShadowAppearEP9LiveActor)  /* 142780 */
    *(.text._ZN2MR7getPaneEPK11LayoutActorPKc)  /* 1427e0 */
    . += 4;
    *(.text._ZN2MR19makeMtxFrontSidePosEPN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEERKNS0_5TVec3IfEESB_SB_)  /* 142828 */
    . += 4;
    *(.text._ZN2MR10isExistBtkEPK9LiveActorPKc)  /* 1428e0 */
    *(.text._ZN9AudSystem15getNumOfPlayingE10JAISoundID)  /* 142948 */
    . += 12;
    *(.text._ZNK8Kabokuri17isEnablePointBindEv)  /* 1429a4 */
    . += 8;
    *(.text._ZN10PartsModel17calcAndSetBaseMtxEv)  /* 142a0c */
    . += 76;
    *(.text._ZN7LodCtrl11isChosen3DSEv)  /* 142aa0 */
    *(.text._ZNK10NrvWoodBox14WoodBoxNrvWait7executeEP5Spine)  /* 142b1c */
    . += 4;
    *(.text._ZN12TalkDirector7requestEP15TalkMessageCtrlb.part.0)  /* 142b24 */
    . += 12;
    *(.text._ZN24CameraShakePatternSingly5startEv)  /* 142e68 */
    *(.text._ZN4Rock17calcAndSetBaseMtxEv)  /* 142e78 */
    . += 32;
    *(.text._ZN13KoopaFunction20getKoopaSwitchKeeperEP5Koopa)  /* 143074 */
    *(.text._ZN4nw4r3lyt6Window9DrawFrameERKNS_4math4VEC2ERKNS1_5FrameERKNS0_15WindowFrameSizeEh)  /* 143080 */
    . += 48;
    *(.text._ZN10RvlGXDelta5mergeERKS_)  /* 1432c0 */
    . += 52;
    *(.text._ZN8JASTrack5closeEv)  /* 143640 */
    . += 4;
    *(.text.__cxa_guard_acquire)  /* 143780 */
    *(.text._ZN12MultiEmitter31playCalcAndDeleteForeverEmitterEv)  /* 1438a4 */
    . += 12;
    *(.text._ZN10MarioActor15updateHitSensorEP9HitSensor)  /* 1438d4 */
    *(.text._ZN2MR14makeMtxRotateYEPA4_ff)  /* 143d58 */
    . += 32;
    *(.text._ZNK18CameraTargetPlayer16isFooFighterModeEv)  /* 143de8 */
    *(.text._ZNK10WPadButton14testButtonPlusEv)  /* 143dec */
    . += 40;
    *(.text._ZN19ClippingGroupHolder8movementEv)  /* 143e24 */
    . += 12;
    *(.text._ZN6JAISeq15JAISeqMgr_calc_Ev)  /* 143ea0 */
    *(.text._ZN18JAISoundParamsMove9moveFxMixEfm)  /* 143f50 */
    . = ALIGN(8192);
    *(.text.hold)  /* 144000 */
    . += 28;
    *(.text._ZN12_GLOBAL__N_1L14basePlaneTypeXEPA4_fff)  /* 144048 */
    *(.text.hostGfxKeepDepthForReads)  /* 1440b8 */
    . += 12;
    *(.text._ZN8BasaBasa17calcAndSetBaseMtxEv)  /* 144164 */
    *(.text._ZN8Kabokuri7controlEv)  /* 1442a4 */
    . += 32;
    *(.text._ZN2MR17getCameraDirectorEv)  /* 144328 */
    . += 16;
    *(.text._ZNK9RailRider20getPointArgS32NoInitEPKcPll)  /* 14434c */
    . += 60;
    *(.text._ZN6TDDraw14drawFillCircleERKN9JGeometry5TVec3IfEEfmmm)  /* 144404 */
    . += 44;
    *(.text._ZN12_GLOBAL__N_1L11applyValuesERKNS_9MatValuesE)  /* 144528 */
    . += 8;
    *(.text._ZNK18CamTranslatorTower9getCameraEv)  /* 144d10 */
    . += 8;
    *(.text._ZNK30FloaterFloatingForceTypeSpring18updateHostVelocityEPN9JGeometry5TVec3IfEE)  /* 144d20 */
    . += 16;
    *(.text._ZN2MR24adjustmentRailCoordSpeedEP9LiveActorff)  /* 144d84 */
    . += 16;
    *(.text._ZN12JPAFieldBase10calcAffectEP13JPAFieldBlockP15JPABaseParticle)  /* 144e08 */
    *(.text._ZNK21KeyCamAnmDataAccessor8getTwistEf)  /* 144f0c */
    . += 136;
    *(.text._ZN14ActorLightCtrl16updateLightBlendEv)  /* 144fcc */
    . += 8;
    *(.text._ZN15CoconutTreeLeaf6updateEff)  /* 14510c */
    . += 32;
    *(.text.nw4cPlayerStart)  /* 1455c0 */
    . += 96;
    *(.text._ZN17StarPointerLayout7controlEv)  /* 1459a4 */
    *(.text.nw4cEchoStop)  /* 145d38 */
    . += 4;
    *(.text._ZNK12AudSoundInfo10isUseFxMixE10JAISoundID)  /* 145d64 */
    . += 36;
    *(.text._ZN4nw4r3lyt12_GLOBAL__N_1L20GetHermiteCurveValueEfPKNS0_3res10HermiteKeyEm.part.0)  /* 145dd0 */
    . = ALIGN(8192);
    *(.text.nw4cTick)  /* 146000 */
    *(.text._ZN14SwingRopePoint8restrictERKN9JGeometry5TVec3IfEEfPS3_)  /* 148530 */
    . += 52;
    *(.text.rvlPollInterrupts)  /* 1486cc */
    . += 28;
    *(.text.nw4cFindSound)  /* 148700 */
    *(.text._ZN2MR22isBindedGroundRailMoveEPK9LiveActor)  /* 148798 */
    . += 28;
    *(.text._ZNK16ShadowController19getProjectionLengthEv)  /* 148824 */
    . += 84;
    *(.text._ZN5JAISe8getTrackEv)  /* 148980 */
    *(.text._ZNK15NrvElectricBall12HostTypeMove7executeEP5Spine)  /* 148988 */
    *(.text._ZN9AudSystem24isRegisteredLimitedSoundE10JAISoundID)  /* 14898c */
    *(.text._ZN9RailRider8setSpeedEf)  /* 1489b8 */
    . += 4;
    *(.text._ZNK14CameraManEvent9findChunkElPKc)  /* 1489c4 */
    . += 4;
    *(.text._ZN4Mogu7controlEv)  /* 148a14 */
    . += 4;
    *(.text._ZNK5Mario27checkCurrentFloorCodeSevereEm)  /* 148a20 */
    . += 20;
    *(.text._ZN5Spine8setNerveEPK5Nerve)  /* 148a50 */
    . += 16;
    *(.text._ZN11JumpEmitter12updateRotateEv)  /* 148aac */
    . += 8;
    *(.text._ZN23SceneWipeHolderFunction18getSceneWipeHolderEv)  /* 148d40 */
    . += 4;
    *(.text._ZNK23NrvRunawayRabbitCollect27RunawayRabbitCollectNrvWait7executeEP5Spine)  /* 148d58 */
    *(.text._ZN16StarPieceShooter7controlEv)  /* 148d60 */
    . += 44;
    *(.text._ZN15HitSensorKeeper16validateBySystemEv)  /* 148e3c */
    . += 12;
    *(.text._ZNK21NrvAirBubbleGenerator25AirBubbleGeneratorNrvWait7executeEP5Spine)  /* 148e84 */
    . += 20;
    *(.text._ZN14JPAFieldNewton4calcEP18JPAEmitterWorkDataP13JPAFieldBlockP15JPABaseParticle)  /* 148ed4 */
    *(.text._Bfree)  /* 148fa4 */
    *(.text._ZNK9DeathArea10isInVolumeERKN9JGeometry5TVec3IfEE)  /* 148fc0 */
    . += 16;
    *(.text._ZN10MarioActor17calcViewBlurModelEv)  /* 149008 */
    . += 24;
    *(.text._ZN2MR14isSensorBinderEPK9HitSensor)  /* 1491f4 */
    . += 4;
    *(.text._ZN6Kuribo17calcAndSetBaseMtxEv)  /* 149200 */
    . += 72;
    *(.text._ZL15basePlaneTypeXZPA4_fff)  /* 1492a4 */
    . += 16;
    *(.text._ZNK5Mario17isEnableSlopeMoveEv)  /* 149300 */
    *(.text._ZNK4WPad19getValidStatusCountEv)  /* 149384 */
    *(.text._ZN13AudRhythmWrap10rhythmProcEv)  /* 14938c */
    . += 4;
    *(.text._ZNK15NrvElectricBall12HostTypeWait7executeEP5Spine)  /* 1493a0 */
    *(.text.OSRestoreInterrupts)  /* 1493a4 */
    *(.text._ZN19NameObjListExecutor15executeCalcAnimEi)  /* 1493f4 */
    *(.text._Z20rvlInterruptsEnabledv)  /* 1493fc */
    *(.text._ZNK4Flag4drawEv)  /* 149510 */
    *(.text._ZN2MR13getAreaObjArgEPK7AreaObjl)  /* 14954c */
    . += 56;
    *(.text._ZN21CaptureScreenDirector14captureIfAllowEPKc)  /* 1495e8 */
    . += 132;
    *(.text._ZN2MR27isStarPointerPointing1Por2PEPK9LiveActorPKcbb)  /* 149788 */
    . += 12;
    *(.text._ZN13MarioAnimator12targetWeightEPfff)  /* 1498a4 */
    . += 4;
    *(.text._ZN12DemoFunction31isDemoSuspendOrLastPartLastStepEv)  /* 14994c */
    . += 8;
    *(.text.DSPAssertInt)  /* 1499c0 */
    *(.text._ZN8JASProbe5startElPKc)  /* 1499c4 */
    *(.text._ZN2MR17tryTalkNearPlayerEP15TalkMessageCtrl)  /* 149a20 */
    . += 8;
    *(.text._ZN20PlayerActionGuidance7controlEv)  /* 149a60 */
    . += 32;
    *(.text._ZN16DisplayListMaker12onCurFlagBrkEPK10J3DAnmBase)  /* 149bc4 */
    *(.text._ZNK14GameDataHolder36isOnGalaxyScenarioFlagAlreadyVisitedEPKcl)  /* 149be0 */
    *(.text._ZNK8JMapInfo11findElementIlEE12JMapInfoIterPKcT_i)  /* 149c2c */
    . += 268;
    *(.text._ZN9Sandstorm7controlEv)  /* 149dc8 */
    . += 52;
    *(.text._ZN26CollisionCategorizedKeeper26isSphereOverlappingWithBoxERKN9JGeometry5TVec3IfEES4_S4_f)  /* 149ea4 */
    . += 28;
    *(.text.hostGfxLinearFree)  /* 149f58 */
    . += 4;
    *(.text._ZNK14WipeHolderBase9isWipeOutEv)  /* 149f60 */
    . = ALIGN(8192);
    *(.text._ZNK11NrvKarikari21HostTypeNrvNoCalcWait7executeEP5Spine)  /* 14a000 */
    *(.text._ZN10MarioActor18updateRotationInfoEv)  /* 14a008 */
    *(.text._ZN5Mario17initActiveJumpVecEv)  /* 14a478 */
    *(.text._ZN12_GLOBAL__N_1L15decodeToScratchEPKhRmS2_mS1_mm)  /* 14a4e8 */
    . += 52;
    *(.text._ZN4Rock7controlEv)  /* 14a79c */
    . += 24;
    *(.text._ZN11MeterLayout7controlEv)  /* 14ab2c */
    . += 64;
    *(.text._ZN7Birikyu15tryStopPointingEv)  /* 14ac50 */
    . += 12;
    *(.text._ZNK9OceanRing9isInWaterERKN9JGeometry5TVec3IfEE)  /* 14acc8 */
    . += 32;
    *(.text._ZNK9RailRider14getTotalLengthEv)  /* 14ae40 */
    . += 8;
    *(.text._ZN7SeaGull13exeHoverRightEv)  /* 14ae50 */
    . += 44;
    *(.text._ZN9AstroDome7controlEv)  /* 14aee4 */
    *(.text._ZNK24PauseButtonCheckerInGame19isPermitToPlusPauseEv)  /* 14af2c */
    *(.text._ZNK12MultiEmitter7isValidEv)  /* 14af58 */
    . += 24;
    *(.text.hostAudioActive)  /* 14afbc */
    *(.text.BufInfo_Init)  /* 14afcc */
    . += 52;
    *(.text._ZN6Kameck17calcAndSetBaseMtxEv)  /* 14b024 */
    . += 32;
    *(.text._ZN10MarioActor15updateFairyStarEv)  /* 14b0a0 */
    . += 12;
    *(.text.hostGfxRetrace)  /* 14b1e4 */
    . += 28;
    *(.text._ZN5Gesso7exeWaitEv)  /* 14b2a0 */
    . += 28;
    *(.text._ZNK28GameDataSomeScenarioAccessor12hasPowerStarEv)  /* 14b424 */
    *(.text._ZN21GameEventFlagAccessorC2EPK13GameEventFlag)  /* 14b43c */
    *(.text._ZNK11NrvBallRail15BallRailNrvWait7executeEP5Spine)  /* 14b444 */
    . += 96;
    *(.text._Z21rvl3DSLastCaptureDonev)  /* 14b4e4 */
    . += 4;
    *(.text._ZNK19NrvDesertMovingLand15HostTypeWaitTop7executeEP5Spine)  /* 14b4f8 */
    . += 16;
    *(.text._ZNK19StarPointerDirector20getStarPointerLayoutEl)  /* 14b510 */
    *(.text._ZN11FireBarBall7controlEv)  /* 14b520 */
    . += 8;
    *(.text._ZN4nw4r3lyt4Pane13BindAnimationEPNS0_13AnimTransformEb)  /* 14b560 */
    . += 124;
    *(.text._ZN8JASTrack10setSeqDataEPvm)  /* 14b5f4 */
    . += 12;
    *(.text._ZN4Flag10updateFlagEv)  /* 14b6ac */
    . += 8;
    *(.text._ZN18GameSystemFunction23isDisplayStrapReminederEv)  /* 14beec */
    *(.text._ZN17StarPointerLayout8calcAnimEv)  /* 14bf30 */
    *(.text._ZN21ClippingActorInfoList3addEP17ClippingActorInfo)  /* 14bf5c */
    . = ALIGN(8192);
    *(.text.readArg)  /* 14c000 */
    . += 28;
    *(.text._ZN5Mario14fixWallingDistEv.part.0)  /* 14c2c4 */
    . += 20;
    *(.text._ZNK8WipeFade4drawEv)  /* 14c680 */
    . += 16;
    *(.text._ZN23TripodBossStepStartArea8movementEv)  /* 14c738 */
    . += 16;
    *(.text._ZN2MR16startEventCameraEPK15ActorCameraInfoPKcRK15CameraTargetArgl)  /* 14c77c */
    *(.text._ZNK10WPadButton16isChangeAnyStateEv)  /* 14c7b4 */
    *(.text._ZN2MR14copyPaneRotateEPN9JGeometry5TVec3IfEEPK11LayoutActorPKc)  /* 14c7cc */
    . += 24;
    *(.text._ZN19NameObjListExecutor18removeToDrawBufferEP9LiveActorii)  /* 14c838 */
    *(.text._ZN2MR9normalizeERKN9JGeometry5TVec3IfEEPS2_)  /* 14c840 */
    *(.text.OSGetCurrentThread)  /* 14c864 */
    *(.text._Z17rvlNativeSnapshotP8J3DModelt)  /* 14c874 */
    . += 16;
    *(.text._ZN13MarioAnimator14setBlendWeightEPKff)  /* 14cab0 */
    . += 36;
    *(.text._ZN11MarioAccess10isSwimmingEv)  /* 14cb60 */
    *(.text._ZNK19NrvStarPieceCounter23StarPieceCounterNrvHide7executeEP5Spine)  /* 14cb78 */
    . += 4;
    *(.text._ZNK14AstroEffectObj14isSyncClippingEv)  /* 14cb84 */
    . += 12;
    *(.text._ZN14JASAudioThread3runEv)  /* 14cb98 */
    *(.text._ZN5JAISe19prepare_getSeqData_Ev)  /* 14cca0 */
    . += 56;
    *(.text._ZNK18J3DAnmTransformKey7getKindEv)  /* 14cd40 */
    . += 4;
    *(.text._Z27J3DGetKeyFrameInterpolationIfEffP18J3DAnmKeyTableBasePT_)  /* 14cd4c */
    . += 16;
    *(.text._ZN11MapObjActor7exeMoveEv)  /* 14ce90 */
    . += 28;
    *(.text._ZN20DemoExecutorFunction20isRegisteredDemoCastEPK12DemoExecutorPK9LiveActor)  /* 14cf20 */
    . += 12;
    *(.text._ZN3rvl12formatStringIcEEjPT_jPKS1_St9__va_list)  /* 14cf80 */
    . += 40;
    *(.text._ZN13CameraContext10setViewMtxERKN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEEbbRKNS0_5TVec3IfEE)  /* 14d724 */
    *(.text._ZN15CameraLocalUtil6getPosEPK9CameraMan)  /* 14d770 */
    . += 4;
    *(.text._ZN2MR6acosExEf)  /* 14d780 */
    . += 4;
    *(.text._ZN13LightFunction20initLightRegisterAllEv)  /* 14d8c8 */
    *(.text._ZN10DemoRabbit18updateStopVelocityEv)  /* 14d8cc */
    *(.text._ZN10JASSeqCtrl12timerProcessEv)  /* 14d9b0 */
    . += 36;
    *(.text._ZN5Mario11postureCtrlEPA4_f)  /* 14da2c */
    . = ALIGN(8192);
    *(.text._ZN2MR17normalizeAngleAbsEf)  /* 14e000 */
    . += 12;
    *(.text._ZN9AudSystem9setMicMtxEPA4_fl)  /* 14e044 */
    . += 8;
    *(.text._ZN10MarioActor14updatePunchingEv)  /* 14e144 */
    *(.text._ZN12_GLOBAL__N_1L15basePlaneTypeXZEPA4_fff)  /* 14e2d4 */
    . += 4;
    *(.text._Z19rvlNativeDrawSubmitRK13RvlNativeDraw)  /* 14e324 */
    . += 16;
    *(.text._ZN2MR14vecBlendNormalERKN9JGeometry5TVec3IfEES4_PS2_f)  /* 14eca8 */
    . += 32;
    *(.text._ZNK20NrvAstroDomeBlueStar24AstroDomeBlueStarNrvWait7executeEP5Spine)  /* 14ee58 */
    *(.text._ZN6Takobo7exeMoveEv)  /* 14ee60 */
    *(.text._ZN9Butterfly17calcAndSetBaseMtxEv)  /* 14f0cc */
    . += 8;
    *(.text._ZN10MarioActor17updateSwingActionEv)  /* 14f1a0 */
    . += 88;
    *(.text._ZN12XanimePlayer18changeAnimationBckEPKc)  /* 14f7b0 */
    . += 24;
    *(.text._ZN2MR19isExistMirrorCameraEv)  /* 14f804 */
    *(.text._ZN11MapObjActor17calcAndSetBaseMtxEv)  /* 14f80c */
    *(.text._ZN14AudSoundObject22convertNameToLevelSEIDEPKc)  /* 14fda4 */
    . = ALIGN(8192);
    *(.text._ZN16StarPointerPeekZ16drawSyncCallbackEt)  /* 150000 */
    . += 16;
    *(.text._ZN2MR17testSubPadButtonCEl)  /* 15012c */
    . += 4;
    *(.text._Z13rvlTevCompileRK10RvlTevDescR13RvlTevProgram)  /* 150144 */
    . = ALIGN(8192);
    *(.text.C3D_CalcColorBufSize)  /* 152000 */
    *(.text.hostDebugFrameDrawn)  /* 15201c */
    . += 24;
    *(.text._ZNK12CameraHolder14getCameraInnerEl)  /* 1520e4 */
    *(.text._ZNK14CameraDirector14getDefaultFovyEv)  /* 1520f0 */
    *(.text._ZN15SaveDataHandler6updateEv)  /* 1520fc */
    *(.text._ZN5Mario25checkSpecialWaitAnimationEv)  /* 152120 */
    *(.text._ZN2MR19turnMtxToXDirDegreeEPN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEERKNS0_5TVec3IfEEf)  /* 15217c */
    . += 4;
    *(.text._ZN2MR14tryStartActionEPK9LiveActorPKc)  /* 152260 */
    . += 40;
    *(.text._ZN2MR13getBodySensorEP9LiveActor)  /* 1522f8 */
    . += 28;
    *(.text._ZN13CameraManGame19startStartPosCameraEb)  /* 152320 */
    . += 4;
    *(.text._ZNK23MessageEditorMessageTag9getParam8Ei)  /* 152340 */
    . += 20;
    *(.text._ZNK15CameraShakeTask9getOffsetEPN9JGeometry5TVec2IfEE)  /* 152364 */
    . += 96;
    *(.text.SCGetAspectRatio)  /* 152440 */
    *(.text._ZNK13NerveExecutor7isNerveEPK5Nerve)  /* 152448 */
    . += 8;
    *(.text._ZN19ScenarioSelectScene8calcAnimEv)  /* 15247c */
    *(.text._ZN11MapObjActor10endClippedEv)  /* 1524f0 */
    . += 16;
    *(.text._Z14rvl3DSEndFramev)  /* 152520 */
    *(.text._ZN7KoteBug7controlEv)  /* 153254 */
    . += 100;
    *(.text._ZN19PointGravityCreator10getGravityEv)  /* 153578 */
    *(.text._ZN7KoteBug13exeNoCalcWaitEv)  /* 153580 */
    . += 32;
    *(.text._Z10JPACalcPrmP18JPAEmitterWorkDataP15JPABaseParticle)  /* 153620 */
    . += 32;
    *(.text._ZN12_GLOBAL__N_1L8cutoffOfEPK8JASTrack)  /* 153660 */
    . += 64;
    *(.text.__wrap__ZNK21AudSoundNameConverter10getSoundIDEPKc)  /* 153740 */
    . += 4;
    *(.text._ZN19FollowCollisionArea8hitCheckERKN9JGeometry5TVec3IfEEfPS2_S5_)  /* 153780 */
    . += 56;
    *(.text._ZN6Butler17messageBranchFuncEm)  /* 153e40 */
    *(.text._ZNK15StageDataHolder21getCurrentStartZoneIdEv)  /* 153e84 */
    *(.text._ZN26MessageTagSkipTagProcessor7ProcessEtPN4nw4r2ut12PrintContextIwEE)  /* 153eb4 */
    . += 12;
    *(.text._ZN12TreasureSpot14switchEmitGlowEv)  /* 153eec */
    *(.text._ZNK9OceanRing4drawEv)  /* 153f54 */
    . = ALIGN(8192);
    *(.text._ZL13nearestInPartRK8RailPartRKN9JGeometry5TVec3IfEEPf)  /* 154000 */
    . += 8;
    *(.text._ZNK11MarioModule9checkTrgAEv)  /* 154084 */
    *(.text._ZNK13CameraManGame15isEnableToResetEv)  /* 154094 */
    *(.text._ZNK10MarioActor15isRequestJump2PEv)  /* 1540c4 */
    *(.text._ZL18dispatchInterruptsv.part.0)  /* 154140 */
    . += 84;
    *(.text._ZN12StringSpider7controlEv)  /* 1543d4 */
    . += 24;
    *(.text._ZN12_GLOBAL__N_1L12readIndirectERKN9JGeometry5TVec2IfEEPK7ResTIMG.isra.0)  /* 154588 */
    *(.text.BufInfo_Add)  /* 1548ac */
    . += 24;
    *(.text._ZNK12NrvSignBoard16SignBoardNrvWait7executeEP5Spine)  /* 154944 */
    *(.text._ZN2MR18tryStartTurnActionEP8NPCActor)  /* 154950 */
    . += 20;
    *(.text._ZN13KoopaFunction14getKoopaPlanetEP5Koopa)  /* 154a14 */
    *(.text._ZNK12AudSoundInfo17isLimitNumPlayingE10JAISoundID)  /* 154a20 */
    . += 56;
    *(.text._ZN15CollisionShadow7setModeEm)  /* 154ab0 */
    . += 44;
    *(.text._ZN12J3DFrameCtrl4initEs)  /* 154b64 */
    . += 8;
    *(.text._ZL11countForAgeRK11JPAResourcel.isra.0)  /* 154b98 */
    . += 16;
    *(.text._ZN12ModelManager15findMovingFlagsEv)  /* 154c40 */
    . += 4;
    *(.text._ZL17getAnotherGravityPK5Mario)  /* 154d48 */
    . += 24;
    *(.text._ZN2MR19isNearPlayerAnyTimeEPK9LiveActorf)  /* 154d90 */
    . += 16;
    *(.text._ZN22SaveDataHandleSequence6updateEv)  /* 154e04 */
    . += 64;
    *(.text._ZNK16ClipAreaShapeBox8isInAreaERKN9JGeometry5TVec3IfEE)  /* 154eec */
    . += 32;
    *(.text._ZN20DynamicJointCtrlNode22updateJointMtxCallBackEPN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEERK19JointControllerInfo)  /* 154fec */
    *(.text.hostVoiceSubframe)  /* 155100 */
    . += 12;
    *(.text._ZN12_GLOBAL__N_1L15keepOwnerColorsEPK8J3DModeltRKNS_9MatValuesE)  /* 155124 */
    . += 52;
    *(.text._ZN12StringSpider7exeWaitEv)  /* 1552bc */
    . += 8;
    *(.text._ZN7WoodBox16calcViewAndEntryEv)  /* 155370 */
    . += 32;
    *(.text._ZN15TalkMessageCtrl12isNearPlayerEPKS_)  /* 1553c0 */
    . += 8;
    *(.text._ZN12TalkFunction17requestTalkSystemEP15TalkMessageCtrlb)  /* 155464 */
    *(.text.GX_MemoryFill)  /* 1554e0 */
    . += 12;
    *(.text._ZN11ActorShadow21getShadowVolumeSphereEPK9LiveActorPKc)  /* 155560 */
    *(.text._ZN6JPA3DS5beginE12_GXPrimitive)  /* 155574 */
    *(.text._ZNK12_GLOBAL__N_133SaveDataHandleSequenceNoOperation7executeEP5Spine)  /* 1555a0 */
    . += 4;
    *(.text._ZNK12_GLOBAL__N_125StorySequenceExecutorIdle7executeEP5Spine)  /* 1555b8 */
    . += 4;
    *(.text._ZN2MR12setRailCoordEP9LiveActorf)  /* 1555c0 */
    *(.text._ZN17MainLoopFramework11beginRenderEv)  /* 1555c8 */
    . += 856;
    *(.text._ZN9BvaPlayer4calcEv)  /* 155a6c */
    *(.text.hostGfxCopyToTexture)  /* 155af4 */
    . += 20;
    *(.text._ZN11MapObjActor7controlEv)  /* 155b20 */
    *(.text._ZN16MultiEventCamera11startCameraEv)  /* 155cdc */
    . += 8;
    *(.text._ZN9SnowFloor12attackSensorEP9HitSensorS1_)  /* 155d48 */
    . += 20;
    *(.text._ZN15CameraLocalUtil17makeWatchPointImmEPN9JGeometry5TVec3IfEEP6CameraP15CameraTargetObj)  /* 155eec */
    . = ALIGN(8192);
    *(.text._ZN11JPAResource6calc_cEP18JPAEmitterWorkDataP15JPABaseParticle)  /* 156000 */
    *(.text._ZN5Mario10setHeadVecERKN9JGeometry5TVec3IfEE)  /* 15604c */
    . += 20;
    *(.text.PSMTXMultVecArraySR)  /* 156084 */
    . += 56;
    *(.text._ZN20MultiEmitterCallBack4initEP14JPABaseEmitter)  /* 156140 */
    . += 32;
    *(.text._ZN13CollisionCode11getWallCodeERK12JMapInfoIter)  /* 1561ec */
    *(.text._ZN11BegomanBase24tryAndSetStarPointerBindEPK5Nerve)  /* 1561fc */
    *(.text._ZL13isCeilingFreePK5Mario)  /* 156248 */
    . += 92;
    *(.text._ZN2MR30addVelocityKeepHeightUseShadowEP9LiveActorfffPKc)  /* 15645c */
    . += 4;
    *(.text._ZN4nw4r2ut14TextWriterBaseIwEC2Ev)  /* 156500 */
    . += 12;
    *(.text._ZN15FloaterFunction21isExistSpeedUpLandingEPKc)  /* 156554 */
    . += 4;
    *(.text._ZN16GameDataFunction18canOnGameEventFlagEPKc)  /* 156568 */
    . += 8;
    *(.text._ZN12_GLOBAL__N_1L14rememberCachedERKNS_10CacheEntryE)  /* 1565a8 */
    . += 24;
    *(.text._ZNK12_GLOBAL__N_117ScenarioTitleWait7executeEP5Spine)  /* 1566d0 */
    *(.text._ZN2MR19getCameraInvViewMtxEv)  /* 1566d4 */
    . += 4;
    *(.text._ZNK15NrvPhantomTorch12HostTypeWait7executeEP5Spine)  /* 156708 */
    . += 32;
    *(.text._ZN6Rabbit7controlEv)  /* 156730 */
    *(.text._ZN15BckCtrlFunction18reflectBckCtrlDataERK11BckCtrlDataP12XanimePlayer)  /* 1567d0 */
    . += 24;
    *(.text.pthread_cond_broadcast)  /* 1568d0 */
    *(.text._ZN4nw4r2ut14TextWriterBaseIwE9PrintImplEPKwi)  /* 1568e8 */
    *(.text._ZN13TurnJointCtrl6updateEv)  /* 156e70 */
    *(.text._ZN16OceanSpherePoint9updatePosEfff)  /* 156e78 */
    *(.text._ZN12_GLOBAL__N_1L11decodeImageEPKhmmmS1_mPmm)  /* 156eec */
    . += 48;
    *(.text._ZNK10MarioActor10getSideVecEPN9JGeometry5TVec3IfEE)  /* 1575e0 */
    . += 4;
    *(.text._ZN19ReplaceTagProcessor7ReplaceEPwPKw)  /* 157604 */
    . += 20;
    *(.text._ZN10JumpBeamer7controlEv)  /* 157744 */
    . += 28;
    *(.text._ZN10MarioActor17calcViewMainModelEv)  /* 1579a4 */
    . += 44;
    *(.text._ZNK18ElectricRailHolder4drawEv.part.0)  /* 157a48 */
    . += 4;
    *(.text._ZNK15TalkMessageInfo11isShortTalkEv)  /* 157b4c */
    *(.text._ZNK23CounterLayoutController14isPlayerMovingEv)  /* 157b60 */
    . += 32;
    *(.text._ZNK5Unizo10getBaseMtxEv)  /* 157c88 */
    . += 16;
    *(.text._ZN2MR14isInDarkMatterERKN9JGeometry5TVec3IfEE)  /* 157ca0 */
    *(.text._ZN22CameraViewInterpolator15updateCameraMtxEPA4_fRKN9JGeometry5TVec3IfEEPK15CameraTargetObjf)  /* 157ce4 */
    . = ALIGN(8192);
    *(.text.streamThread)  /* 158000 */
    . += 728;
    *(.text._ZN7SeaGull13exeHoverFrontEv)  /* 158eb0 */
    . += 148;
    *(.text.nw4cHostHold)  /* 159034 */
    . += 20;
    *(.text._ZN2MR12setBaseTRMtxEP9LiveActorPA4_f)  /* 1590c4 */
    . += 16;
    *(.text._ZN21OceanFloaterLandParts7controlEv)  /* 1590f0 */
    *(.text.__wrap__ZN5Mario14checkStartSwimEv)  /* 159100 */
    . += 88;
    *(.text._ZN8NPCActor14calcJointScaleEPN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEERK19JointControllerInfo)  /* 159440 */
    . += 4;
    *(.text._ZN20SyncBckEffectChecker12updateBeforeEv)  /* 159460 */
    *(.text._ZN2MR22isBckOneTimeAndStoppedEPK9LiveActor)  /* 1594d4 */
    *(.text._ZN20SyncBckEffectChecker11updateAfterEv)  /* 1594dc */
    *(.text._ZN2MR27blendQuatFromGroundAndFrontEPN9JGeometry6TQuat4IfEEPK9LiveActorRKNS0_5TVec3IfEEff)  /* 159500 */
    *(.text._ZN10MarioActor24checkAndTryTrampleAttackEP9HitSensorfb)  /* 1595a0 */
    . += 28;
    *(.text._ZNK9SnowFloor9drawLayerEl)  /* 159768 */
    . += 4;
    *(.text.memcmp)  /* 159be4 */
    . += 12;
    *(.text._ZN2MR31getDeclareRemnantStarPieceCountEPK7NameObj)  /* 159c80 */
    *(.text._ZN12TalkNodeCtrl24forwardCurrentBranchNodeEb)  /* 159ca0 */
    . += 36;
    *(.text._ZN7AudWrap9getSubBgmEv)  /* 159d20 */
    *(.text._ZN3Sky7controlEv)  /* 159d34 */
    *(.text._ZNK6NrvAir11HostTypeOut7executeEP5Spine)  /* 159d94 */
    . += 4;
    *(.text._ZN12CategoryList17entryDrawBuffer3DEv)  /* 159da0 */
    . += 60;
    *(.text._ZN8Meramera7tryWalkEv)  /* 159e34 */
    . += 16;
    *(.text._Z15rvl3DSIsEfbCopyPK10JUTTexture)  /* 159f24 */
    . = ALIGN(8192);
    *(.text._ZNK23NrvQuakeEffectGenerator12HostTypeWait7executeEP5Spine)  /* 15a000 */
    . += 44;
    *(.text.nw4cHostVoiceStop)  /* 15a060 */
    . += 24;
    *(.text._ZN17DummyDisplayModel17calcAndSetBaseMtxEv)  /* 15a104 */
    . += 24;
    *(.text._ZN20ImageEffectStateImpl16StateBloomSimple17setMaskFilterBlueEv)  /* 15a300 */
    . += 4;
    *(.text._ZNK23TriangleFilterDelegatorI5MarioE17isInvalidTriangleEPK8Triangle)  /* 15a320 */
    . += 68;
    *(.text._ZN2MR18isPlayerJumpRisingEv)  /* 15a384 */
    . += 144;
    *(.text._ZN13SceneFunction24executeDrawAfterIndirectEv)  /* 15a424 */
    *(.text._Z23rvl3DSCaptureJUTTextureP10JUTTexture)  /* 15a514 */
    *(.text._ZN9WPadStick6updateEv)  /* 15a54c */
    . += 4;
    *(.text._ZN8TicoRail10exeGoodByeEv)  /* 15a708 */
    . += 16;
    *(.text._ZN11JPAResource14calcWorkData_cEP18JPAEmitterWorkData)  /* 15a7c0 */
    *(.text._ZNK20MultiEmitterCallBack11isFollowSRTEPNS_7FlagSRTEb)  /* 15a988 */
    . = ALIGN(8192);
    *(.text._ZN2MR23calcPerpendicFootToLineEPN9JGeometry5TVec3IfEERKS2_S5_S5_)  /* 15c000 */
    . += 24;
    *(.text._ZNK12_GLOBAL__N_118BatteryInfoEnought7executeEP5Spine)  /* 15c0a4 */
    *(.text._ZN4nw4r3lyt8Material7AnimateEv)  /* 15c0ac */
    *(.text._ZN22ShadowControllerHolder16updateControllerEv)  /* 15c0f8 */
    . = ALIGN(8192);
    *(.text._ZN2MR26createAreaPolygonListArrayEP8TrianglemPN9JGeometry5TVec3IfEEm)  /* 15e000 */
    . += 44;
    *(.text._ZN18AudMeTrackCallback8callbackEll)  /* 15e06c */
    *(.text.follow.isra.0)  /* 15e080 */
    . += 120;
    *(.text._ZN9PowerStar17calcAndSetBaseMtxEv)  /* 15e14c */
    . += 32;
    *(.text._ZNK14SegmentGravity20calcOwnGravityVectorEPN9JGeometry5TVec3IfEEPfRKS2_)  /* 15e324 */
    *(.text._ZN2MR21setClippingTypeSphereEP9LiveActorfPKN9JGeometry5TVec3IfEE)  /* 15e524 */
    . += 44;
    *(.text._ZNK8RailPart7calcPosEPN9JGeometry5TVec3IfEEf)  /* 15e584 */
    *(.text._ZN2MR12deleteEffectEP9LiveActorPKc)  /* 15e5a8 */
    . += 4;
    *(.text.__wrap__ZN12EffectKeeper6updateEv)  /* 15e5b4 */
    . += 4;
    *(.text.hostDebugCpuClip)  /* 15ea80 */
    *(.text.hostDebugGpuKick)  /* 15ea90 */
    *(.text._ZN11SpringValue6updateEv)  /* 15eaa0 */
    . += 16;
    *(.text.C3D_FogColor)  /* 15eae0 */
    *(.text._ZN13FaceJointCtrl19setCallBackFunctionEv)  /* 15eb00 */
    . += 48;
    *(.text._ZNK15MapPartsRotator9isWorkingEv)  /* 15eb40 */
    . += 4;
    *(.text._ZN16GameDataFunction15getStarPieceNumEv)  /* 15eb84 */
    . += 4;
    *(.text._ZN14CollisionParts6setMtxERKN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEE)  /* 15eba0 */
    *(.text._ZN13ViewGroupCtrl6updateEv)  /* 15ebe0 */
    *(.text._ZN15OceanRingDrawer6updateEv)  /* 15ecf0 */
    . += 100;
    *(.text._ZN4nw4r3lyt8Material14SetupNativeTevEbh)  /* 15ee38 */
    . = ALIGN(8192);
    *(.text._ZN21JointControlDelegatorI20DynamicJointCtrlNodeE25calcJointMatrixAfterChildEPN9JGeometry10TPosition3INS2_9TMatrix34INS2_10SMatrix34CIfEEEEEERK19JointControllerInfo)  /* 160000 */
    *(.text.regionValue)  /* 160060 */
    . += 12;
    *(.text.PSMTXRotAxisRad)  /* 160100 */
    . += 4;
    *(.text._ZNK5Mario20isNoWalkFallOnDossunEv)  /* 1601fc */
    *(.text._ZN2MR9sortSmallElPfPl)  /* 1602a0 */
    . += 32;
    *(.text._ZN8Kabokuri22addVelocityToRailPointEf)  /* 160368 */
    . += 16;
    *(.text._ZN2MR14offDiffFlagBtpEPmPK16J3DAnmTexPatternPKc)  /* 1604b0 */
    . += 36;
    *(.text._ZNK12NrvJumpStand16JumpStandNrvWait7executeEP5Spine)  /* 160528 */
    . += 16;
    *(.text._ZN5Fluff12attackSensorEP9HitSensorS1_)  /* 160570 */
    *(.text._ZN17ClippingActorInfo15setTypeToSphereEfPKN9JGeometry5TVec3IfEE)  /* 160588 */
    . += 12;
    *(.text._ZN2MR17turnMtxToYDirRateEPN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEERKNS0_5TVec3IfEEf)  /* 1605ac */
    *(.text._ZNK9GameScene6draw2DEv)  /* 160680 */
    . += 40;
    *(.text._ZN30SceneNameObjMovementController8movementEv)  /* 16072c */
    . += 8;
    *(.text._ZN18AudRhythmSeqParser14checkNoteOnKeyEmRmS0_RxS0_)  /* 160774 */
    . += 4;
    *(.text._Z25rvlNativeCountEarlyCulledm)  /* 160840 */
    *(.text._ZN14TalkStateShort4talkEPK15TalkMessageCtrl)  /* 160884 */
    . += 84;
    *(.text._ZN12_GLOBAL__N_1L16writeGridIndicesEPtmm)  /* 1608e0 */
    . += 4;
    *(.text._ZN8JAISound15start_JAISound_E10JAISoundIDPKN9JGeometry5TVec3IfEEP11JAIAudience)  /* 160980 */
    . += 8;
    *(.text._ZN10MarioActor20updateTransForCameraEv)  /* 160a84 */
    . += 72;
    *(.text.nw4cHostUnlock)  /* 160c88 */
    *(.text.strncmp)  /* 160c94 */
    . += 88;
    *(.text._ZN16GlobalGravityObj12updateSwitchEv)  /* 160dc4 */
    . += 44;
    *(.text._ZNK12TalkNodeCtrl11getNextNodeEv)  /* 160e80 */
    *(.text._ZNK24CameraShakePatternSingly5isEndEv)  /* 160f24 */
    . += 80;
    *(.text._ZN19FirePressureRadiate15updateHitSensorEP9HitSensor)  /* 160f88 */
    *(.text._ZN5Mario8checkMapEv)  /* 161020 */
    . += 20;
    *(.text._ZN21JointControlDelegatorI5SyatiE15calcJointMatrixEPN9JGeometry10TPosition3INS2_9TMatrix34INS2_10SMatrix34CIfEEEEEERK19JointControllerInfo)  /* 161240 */
    *(.text._ZN5Mario21checkEnforceMoveInnerEv)  /* 1612a0 */
    . += 48;
    *(.text._ZNK9OceanRing13calcWaterInfoERKN9JGeometry5TVec3IfEES4_P9WaterInfo)  /* 16150c */
    *(.text._ZN21DrawBufferShapeDrawer3addEPK14J3DShapePacketPK14ActorLightCtrl)  /* 1617e0 */
    . += 48;
    *(.text._ZN10MarioActor16calcViewAndEntryEv)  /* 1618a8 */
    . += 72;
    *(.text._ZN2MR17getRailCoordSpeedEPK9LiveActor)  /* 161b60 */
    *(.text._ZNK12ScenarioData11getValueU32EPKclPm)  /* 161b6c */
    . += 20;
    *(.text._ZN28BaseMatrixFollowTargetHolder8movementEv)  /* 161bf0 */
    *(.text._ZN12ModelManager15isPoseUnchangedEv)  /* 161c80 */
    *(.text._ZN27J3DMtxCalcCalcTransformMaya13calcTransformERK16J3DTransformInfo)  /* 161da8 */
    *(.text._ZN17MainLoopFramework9endRenderEv)  /* 161f20 */
    . = ALIGN(8192);
    *(.text._ZN5Mario17setFrontVecKeepUpERKN9JGeometry5TVec3IfEE)  /* 162000 */
    . += 40;
    *(.text._ZN2MR28moveTransToOtherActorRailPosEP9LiveActorPKS0_)  /* 1621a0 */
    *(.text._ZN2MR17getMarioShadowVecEv)  /* 1621c0 */
    *(.text._ZN2MR6setNanERN9JGeometry5TVec3IfEE)  /* 1621cc */
    . += 4;
    *(.text._ZN14CollisionParts19calcCollidePositionEPN9JGeometry5TVec3IfEERK12KC_PrismDatah)  /* 1621e4 */
    . += 104;
    *(.text.prepareEfbCopy.part.0)  /* 162580 */
    . += 64;
    *(.text._ZN6TDDraw20setDirectVertexColorEm)  /* 1626f0 */
    *(.text._ZNK14AreaFormSphere7calcPosEPN9JGeometry5TVec3IfEE)  /* 162700 */
    . += 4;
    *(.text._ZN2MR10isBrkExistEPK9LiveActorPKc)  /* 1627a4 */
    . += 4;
    *(.text.__syscall_lock_acquire_recursive)  /* 1627e8 */
    *(.text._ZN2MR9hideJointEP8J3DJoint)  /* 1627ec */
    *(.text._ZN2MR8getJointEPK9LiveActort)  /* 162818 */
    . += 4;
    *(.text._ZN8Meramera17calcAndSetBaseMtxEv)  /* 162840 */
    . += 4;
    *(.text._ZNK10JUTNameTab8getIndexEPKc)  /* 1628a0 */
    . += 36;
    *(.text._ZNK9SwingRope8drawStopEv)  /* 162964 */
    . += 56;
    *(.text._ZN2MR19makeMtxWithoutScaleEPN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEERKS6_)  /* 162ae0 */
    *(.text._ZN2MR24removeFromClippingTargetEP9LiveActor)  /* 162bb4 */
    *(.text._ZN16ShadowController13setDropDirFixERKN9JGeometry5TVec3IfEE)  /* 162bd8 */
    *(.text._ZN10JASSeqCtrlC2Ev)  /* 162c00 */
    . += 36;
    *(.text._ZNK12_GLOBAL__N_119BatteryInfoNoneHide7executeEP5Spine)  /* 162c68 */
    . += 4;
    *(.text._ZN2MR14isPlayerFlyingEv)  /* 162c74 */
    *(.text._ZN13LayoutManager29calcAnimWithoutLocationAdjustERKN4nw4r3lyt8DrawInfoE)  /* 162c78 */
    *(.text.__udivmoddi4)  /* 162de8 */
    . += 304;
    *(.text._ZN2MR6Effect10isEffect2DEPK12MultiEmitter)  /* 163048 */
    . += 28;
    *(.text._ZN5Mario10doCubeWarpEv)  /* 163088 */
    . += 92;
    *(.text._ZN2MR20showJointAndChildrenEP8J3DJoint)  /* 163280 */
    *(.text._ZN6TDDraw23setDirectPixelWriteMaskEh)  /* 163730 */
    . += 44;
    *(.text._ZN4nw4r3lyt6detail19UnbindAnimationLinkEPNS_2ut8LinkListINS0_13AnimationLinkELl0EEEPNS0_13AnimTransformE)  /* 163770 */
    . += 8;
    *(.text._ZN8TicoRail17calcAndSetBaseMtxEv)  /* 163824 */
    . += 12;
    *(.text._ZNK10MarioActor14drawSphereMaskEv)  /* 163864 */
    *(.text._ZN10WPadHolder12updateInGameEv)  /* 163908 */
    *(.text._ZNK24GameDataAllGalaxyStorage23calcCurrentPowerStarNumEv)  /* 1639b4 */
    . += 20;
    *(.text._ZN10JSUPtrList7prependEP10JSUPtrLink)  /* 163a30 */
    . += 40;
    *(.text._ZNK15NrvShootingStar27HostTypeNrvWaitForNextShoot7executeEP5Spine)  /* 163b30 */
    *(.text._ZN2MR21updateModelAnimPlayerEP9LiveActor)  /* 163b38 */
    . += 12;
    *(.text._ZN2MR18isOffPlayerControlEv)  /* 163b6c */
    *(.text._ZN18GameSystemFunction23isOccurredSystemWarningEv)  /* 163b70 */
    *(.text._ZN17NWC24MessengerSub9SendState7exeWaitEv)  /* 163b84 */
    . += 4;
    *(.text._ZN5JAISe7mixOut_ERK14JASSoundParams)  /* 163c38 */
    . += 112;
    *(.text._ZNK17NrvSubmarineSteam13HostTypeSteam7executeEP5Spine)  /* 163d90 */
    *(.text._ZN2MR18isJudgedToNearClipERKN9JGeometry5TVec3IfEEf)  /* 163d98 */
    . += 52;
    *(.text.osConvertVirtToPhys)  /* 163e10 */
    . += 4;
    *(.text._ZNK16MapPartsFunction11isFirstStepEv)  /* 163e88 */
    *(.text._ZNK10WPadButton15testButtonRightEv)  /* 163e9c */
    *(.text._ZN18WaterPlantDrawInit14updateSwingPosEv)  /* 163eac */
    . = ALIGN(8192);
    *(.text._ZNK12_GLOBAL__N_116ScenarioTitleEnd7executeEP5Spine)  /* 164000 */
    *(.text._ZN5Mario11checkGroundEv)  /* 164008 */
    . += 384;
    *(.text._ZN22CameraViewInterpolator17reduceOscillationEv)  /* 165b08 */
    . = ALIGN(8192);
    *(.text._ZN5Mario16checkEnforceMoveEv)  /* 166000 */
    *(.text._ZN9MarioWait10checkStartEv.part.0)  /* 166020 */
    . += 8;
    *(.text._ZN10BallOpener7controlEv)  /* 16634c */
    *(.text._ZNK19InvisiblePolygonObj10getBaseMtxEv)  /* 166350 */
    *(.text._ZNK12NrvSpaceMine12HostTypeWait7executeEP5Spine)  /* 166358 */
    *(.text.nw4cPlayerTracks)  /* 166360 */
    *(.text._ZN12_GLOBAL__N_1L17setupClipAreaDrawEv)  /* 1663bc */
    *(.text.hostGfxTextureCreateNative)  /* 1663d0 */
    *(.text._ZN16ShadowController8validateEv)  /* 166508 */
    *(.text._ZN9SwingRope15updateHitSensorEP9HitSensor)  /* 166514 */
    . += 20;
    *(.text._ZNK7NrvMogu19HostTypeNrvHideWait7executeEP5Spine)  /* 1665f8 */
    . += 24;
    *(.text._ZN12_GLOBAL__N_1L19createNativeTextureEPKvmmmm)  /* 166618 */
    . += 84;
    *(.text._ZN14CameraManEvent5startElPKcRK15CameraTargetArgl)  /* 16674c */
    . += 36;
    *(.text._ZN14CollisionParts26createAreaPolygonListArrayEP8TrianglemPN9JGeometry5TVec3IfEEm)  /* 1667d0 */
    . += 12;
    *(.text._ZN10MarioActor18calcScreenBoxRangeEv)  /* 166944 */
    *(.text._ZN2MR19onCalcShadowOneTimeEP9LiveActorPKc)  /* 166d38 */
    . += 4;
    *(.text._ZN2MR12diffAngleAbsERKN9JGeometry5TVec3IfEES4_)  /* 166d84 */
    . += 28;
    *(.text._ZN15ClipAreaMovable12updateMatrixEv)  /* 166e40 */
    . += 48;
    *(.text._ZN5Mario16checkPressDamageEv)  /* 16701c */
    . += 32;
    *(.text._ZN2MR17isBindedWallOfMapEPK9LiveActor)  /* 1673cc */
    *(.text._ZN2MR8isBindedEPK9LiveActor)  /* 167404 */
    . += 8;
    *(.text.hostGfxPeekEfb)  /* 167458 */
    . += 40;
    *(.text.hostGfxClearFrame)  /* 167670 */
    . += 8;
    *(.text._ZN2MR26hasPowerStarInCurrentStageEl)  /* 16778c */
    . += 4;
    *(.text._ZN9LiveActor10endClippedEv)  /* 1677b8 */
    . += 172;
    *(.text._ZNK14TriggerChecker8getLevelEv)  /* 1678c0 */
    *(.text._ZNK10WPadButton15testTriggerHomeEv)  /* 1678c8 */
    *(.text._ZN20RunawayRabbitCollect7controlEv)  /* 1678d4 */
    *(.text._ZN9RailRider8setCoordEf)  /* 1678d8 */
    . += 4;
    *(.text._ZN2MR26calcSensorHorizonNormalizeEPN9JGeometry5TVec3IfEERKS2_PK9HitSensorS8_)  /* 167904 */
    . += 8;
    *(.text._ZN2MR18calcNearestRailPosEPN9JGeometry5TVec3IfEEPK9LiveActorRKS2_)  /* 167988 */
    . += 72;
    *(.text.PSQUATDotProduct)  /* 167a08 */
    . += 8;
    *(.text._ZN9AudSystem15getPlayCountMinE10JAISoundID)  /* 167a44 */
    *(.text._ZNK12NrvFlipPanel17FlipPanelNrvFront7executeEP5Spine)  /* 167aa0 */
    *(.text._ZN2MR22diffAngleAbsHorizontalERKN9JGeometry5TVec3IfEES4_S4_)  /* 167aa8 */
    *(.text._ZNK14NrvRunawayTico20RunawayTicoNrvGuide07executeEP5Spine)  /* 167ae0 */
    *(.text._Z20JPACalcClrIdxReverseP18JPAEmitterWorkDataP15JPABaseParticle)  /* 167ae8 */
    . += 8;
    *(.text._ZN2MR27setShadowVolumeSphereRadiusEP9LiveActorPKcf)  /* 167b40 */
    . += 44;
    *(.text._ZN11MeterLayout19requestPlayerMovingEv)  /* 167b8c */
    . += 8;
    *(.text._ZN5Mario8stopJumpEv)  /* 167bf4 */
    *(.text._ZN6BigFan7exeWaitEv)  /* 167cec */
    . += 52;
    *(.text._ZN2MR26calcMtxFromGravityAndZAxisEPN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEEPK9LiveActorRKNS0_5TVec3IfEESE_)  /* 167d8c */
    . += 8;
    *(.text._ZN5Mario16forceStopTornadoEv)  /* 167ed4 */
    . = ALIGN(8192);
    *(.text._ZN15SuperSpinDriver17calcAndSetBaseMtxEv)  /* 168000 */
    *(.text._ZN19CameraHeightArrange13getGlobalAxisEv)  /* 168160 */
    . += 76;
    *(.text._ZN10KameckBeam8exeShootEv)  /* 168240 */
    *(.text._ZNK10BezierRail21calcRailCtrlPointIterEP12JMapInfoIteri)  /* 168340 */
    . += 44;
    *(.text._ZNK7Trapeze4drawEv)  /* 16837c */
    *(.text._ZN9AudSystem20updateHomeButtonMenuEv)  /* 1685c8 */
    . += 88;
    *(.text.asinf)  /* 1686e8 */
    *(.text.hostGfxFrameId)  /* 168754 */
    . += 16;
    *(.text._ZNK11EarthenPipe10getBaseMtxEv)  /* 168798 */
    . += 36;
    *(.text._ZN11ScrewSwitch17calcAndSetBaseMtxEv)  /* 1687c4 */
    *(.text._ZN10XanimeCore19calcScaleBlendBasicERKN9JGeometry5TVec3IfEES4_)  /* 1687e8 */
    . += 16;
    *(.text._ZN9J3DModelX6drawInEP11J3DMaterialbPA4_fP8J3DModel)  /* 168900 */
    . += 116;
    *(.text._ZN8Kabokuri17calcAndSetBaseMtxEv)  /* 16931c */
    *(.text._ZNK10NrvUFOBase14UFOBaseNrvMove7executeEP5Spine)  /* 169378 */
    . += 4;
    *(.text._ZN5Mario17procRocketBoosterEv)  /* 169384 */
    . += 84;
    *(.text.forEachEntry)  /* 169448 */
    . += 48;
    *(.text._ZNK13ClippingJudge21isJudgedToClipFrustumERKN9JGeometry5TVec3IfEEfl)  /* 169578 */
    . += 24;
    *(.text._ZN12_GLOBAL__N_1L9newBoundsEbmRPNS_11GroupBoundsE.part.0.constprop.0)  /* 169654 */
    . += 700;
    *(.text._ZNK17MapPartsRailMover9isWorkingEv)  /* 169b04 */
    *(.text._ZNK17NrvStarPieceGroup16HostTypeNrvGroup7executeEP5Spine)  /* 169b34 */
    . += 12;
    *(.text._ZNK15NrvPicketSwitch19PicketSwitchNrvWait7executeEP5Spine)  /* 169b44 */
    . += 4;
    *(.text._ZN5Mario4pushERKN9JGeometry5TVec3IfEE)  /* 169b84 */
    *(.text._ZN4nw4r3lyt8Material14GetTevStageAryEv)  /* 169bc4 */
    *(.text._ZN2MR10isNearZeroERKN9JGeometry5TVec2IfEEf)  /* 169c40 */
    . += 24;
    *(.text._ZN12TalkNodeCtrl17resetTempFlowNodeEv)  /* 169ca8 */
    *(.text._ZN17WaterCameraFilter7controlEv)  /* 169cc0 */
    . += 24;
    *(.text._ZNK17GameEventFlagIter5isEndEv)  /* 169d74 */
    *(.text._ZN8GCapture7controlEv)  /* 169d88 */
    . += 44;
    *(.text._ZN21MirrorReflectionModel8movementEv)  /* 169ee0 */
    . = ALIGN(8192);
    *(.text._ZN12EffectKeeper13createEmitterEPKc)  /* 16a000 */
    *(.text._ZNK18CameraTargetPlayer16getGravityVectorEv)  /* 16a020 */
    *(.text.OSSendMessage)  /* 16a028 */
    *(.text.rvlInterruptLevel)  /* 16a0d0 */
    . += 32;
    *(.text._ZN4nw4r2ut14TextWriterBaseIwE16CalcLineRectImplEPNS0_4RectEPPKwi)  /* 16a100 */
    . += 12;
    *(.text._ZN2MR10isLessStepEPK11LayoutActorl)  /* 16a588 */
    . += 44;
    *(.text._ZN17AstroDomeBlueStar7exeWaitEv)  /* 16a5ec */
    . += 24;
    *build/3ds/obj/src/Game/Camera/CameraContext.o(.text._ZN9JGeometry9TMatrix34INS_10SMatrix34CIfEEE6invertERKS3_.isra.0)  /* 16a7a0 */
    . += 56;
    *(.text._fflush_r)  /* 16a924 */
    . += 68;
    *(.text._ZNK18AnmModelSwitchMove19isOnStartAnmTriggerEv)  /* 16aa2c */
    *(.text._ZN12XanimePlayer19runDefaultAnimationEv)  /* 16aa80 */
    . += 12;
    *(.text._ZN12EffectSystem19createSingleEmitterEP13SingleEmitterP24MultiEmitterCallBackBaseP28MultiEmitterParticleCallBack)  /* 16ab00 */
    . += 44;
    *(.text._ZN13SceneFunction27movementStopSceneControllerEv)  /* 16abc0 */
    . += 12;
    *(.text._ZNK14NrvCinemaFrame19CinemaFrameNrvFrame7executeEP5Spine)  /* 16abec */
    . += 28;
    *(.text._ZNK11MarioModule15isSlipFloorCodeEl)  /* 16ac20 */
    . += 48;
    *(.text._ZN8GCapture10tryCaptureEv)  /* 16ac70 */
    *(.text._ZNK24GameDataAllGalaxyStorage12makeAccessorEPKci)  /* 16ad64 */
    . += 16;
    *(.text._ZN2MR40isOnGameEventFlagTamakoroTutorialAtFirstEv)  /* 16adec */
    . += 16;
    *(.text._ZN14ActorJointCtrl19setCallBackFunctionEv)  /* 16ae08 */
    . += 28;
    *(.text._ZN5Metbo12exeNonActiveEv)  /* 16ae8c */
    . += 16;
    *(.text._Z19rvlNativeBatchFlushv)  /* 16af60 */
    . += 56;
    *(.text._ZNK11MarioModule12getFloorCodeEv)  /* 16b02c */
    *(.text._ZN10MarioActor13addRushSensorEP9HitSensorb)  /* 16b040 */
    . += 32;
    *(.text._ZN13TurnJointCtrl27updateJointMtxCallBackWaistEPN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEERK19JointControllerInfo)  /* 16b0b4 */
    . += 8;
    *(.text._ZN2MR18drawInitFor2DModelEv)  /* 16b0c4 */
    . += 140;
    *(.text._ZN9AudSystem9getMicPosEl)  /* 16b1e0 */
    . += 32;
    *(.text._ZN8BasaBasa12exeQuickTurnEv)  /* 16b218 */
    . += 16;
    *(.text._ZN2MR17setMarioShadowVecERKN9JGeometry5TVec3IfEE)  /* 16b2c0 */
    *(.text._ZN7CocoNut12attackSensorEP9HitSensorS1_)  /* 16b2e4 */
    . += 20;
    *(.text.linearMemAlign)  /* 16b400 */
    . += 120;
    *(.text._ZNK14NWC24Messenger4drawEv)  /* 16b5a4 */
    *(.text._Z22JPASetDirectProjectionPA4_A4_Kf)  /* 16b5ac */
    . += 20;
    *(.text._ZN14LavaHomeSeesaw17calcAndSetBaseMtxEv)  /* 16b5d0 */
    . += 180;
    *(.text._ZNK15JAUStdSoundInfo11getPriorityE10JAISoundID)  /* 16b7a8 */
    . += 16;
    *(.text._ZN10MarioActor10updateFaceEv)  /* 16b820 */
    *(.text._ZN2MR12isNoCalcAnimEPK9LiveActor)  /* 16b9b0 */
    . += 16;
    *(.text._ZN5Unizo17calcAndSetBaseMtxEv)  /* 16b9c8 */
    . += 68;
    *(.text._ZN16OceanWaveFloater7controlEv)  /* 16bc8c */
    . += 8;
    *(.text._ZNK9EyeBeamer4drawEv)  /* 16bd10 */
    . += 4;
    *(.text.setChangedRows)  /* 16bd24 */
    . += 32;
    *(.text.C3D_GetBufInfo)  /* 16bda0 */
    . += 48;
    *(.text._ZN8TicoRail7exeTalkEv)  /* 16bdf0 */
    *(.text._ZN19CameraHeightArrange21updateHeightAndOffsetEv)  /* 16bea4 */
    . = ALIGN(8192);
    *(.text._ZN22ProjmapEffectMtxSetter6updateEv)  /* 16c000 */
    . += 72;
    *(.text._ZN19AstroMapObjFunction22trySetAndShowNamePlateEP15GalaxyNamePlatePK8JMapInfoRKN9JGeometry5TVec3IfEEPKclb)  /* 16c0a8 */
    . += 328;
    *(.text._ZN2MR23calcGravityVectorOrZeroEPK9LiveActorPN9JGeometry5TVec3IfEEP11GravityInfom)  /* 16c470 */
    . += 8;
    *(.text._ZNK15NrvPenguinRacer19PenguinRacerNrvWait7executeEP5Spine)  /* 16c4c8 */
    *(.text._ZN17JPAEmitterManager4calcEh)  /* 16c524 */
    . += 8;
    *(.text._ZN17MechanicKoopaMini13exeWalkOnRailEv)  /* 16c5c8 */
    . += 108;
    *(.text._ZN15CameraLocalUtil18makeWatchOffsetImmEPN9JGeometry5TVec3IfEEP6CameraP15CameraTargetObj)  /* 16c7e0 */
    . += 4;
    *(.text._ZN12CreeperPoint15updateLocalAxisEv)  /* 16c8f8 */
    *(.text._ZN26CollisionCategorizedKeeper13getStrikeInfoEm)  /* 16c9ac */
    . += 40;
    *(.text.hostGfxArenaEpochOf)  /* 16c9e8 */
    . += 32;
    *(.text._ZNK16KCollisionServer12getPrismDataEm)  /* 16ca24 */
    *(.text._ZN2MR18getFloorCodeStringEPK8Triangle)  /* 16ca38 */
    . += 48;
    *(.text._ZNK33NrvFloaterFloatingForceTypeNormal21HostTypeMoveOffPlayer7executeEP5Spine)  /* 16ca8c */
    . += 44;
    *(.text._ZN12PenguinCoach7controlEv)  /* 16cac0 */
    . += 8;
    *(.text._ZNK14CameraDirector15isEnableToResetEv)  /* 16cb28 */
    *(.text._ZN4nw4r3lyt6detail21IsModulateVertexColorEPNS_2ut5ColorEh)  /* 16cb60 */
    *(.text._ZN4nw4r3lyt6detail8DrawQuadERKNS_4math4VEC2ERKNS0_4SizeEhPA4_S4_PKNS_2ut5ColorE)  /* 16cbac */
    *(.text._ZN10TripodBoss13clippingModelEv)  /* 16ce10 */
    . += 8;
    *(.text.OSLockMutex)  /* 16cef4 */
    *(.text._ZN2MR11isFirstStepEPK9LiveActor)  /* 16cfa0 */
    . += 4;
    *(.text._ZNK11ZoneLightID12isTargetAreaEPK9LightArea)  /* 16cfb8 */
    *(.text._ZN8NPCActor7controlEv)  /* 16cfe0 */
    . += 52;
    *(.text._ZNK12JASTrackPort11checkImportEm)  /* 16d108 */
    . += 16;
    *(.text._ZN15CameraLocalUtil7getRollEPK9CameraMan)  /* 16d128 */
    *(.text._ZNK15CameraTargetMtx11getLastMoveEv)  /* 16d134 */
    *(.text._ZN7NameObj18initAfterPlacementEv)  /* 16d13c */
    . += 4;
    *(.text._ZN2MR24isMoviePlayingOnSequenceEv)  /* 16d144 */
    *(.text._ZNK6NrvAir10HostTypeIn7executeEP5Spine)  /* 16d1b8 */
    *(.text._ZNK19GalaxyMapController4drawEv)  /* 16d1c0 */
    *(.text._ZN2MR25moveTransToCurrentRailPosEP9LiveActor)  /* 16d2e0 */
    . += 8;
    *(.text._ZN5Mario11check2DModeEv)  /* 16d308 */
    . += 148;
    *(.text._ZN9LotusLeaf17convergeToInitPosEv)  /* 16d4e0 */
    *(.text._ZNK12GravityLight10getBaseMtxEv)  /* 16d574 */
    . += 32;
    *(.text._Z19JPADrawRotDirectionP18JPAEmitterWorkDataP15JPABaseParticle)  /* 16d59c */
    . += 4;
    *(.text.__wrap__ZN14CollisionParts9updateMtxEv)  /* 16d780 */
    . += 232;
    *(.text._ZN14CollisionParts14projectToPlaneEPN9JGeometry5TVec3IfEERKS2_S5_S5_)  /* 16d964 */
    . += 32;
    *(.text._ZNK15J3DAnmTevRegKey14getTevColorRegEtP11_GXColorS10)  /* 16d9e0 */
    . += 56;
    *(.text._ZN11CubeGravity9updateMtxERKN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEE)  /* 16dc78 */
    *(.text._ZN15CameraTargetMtx8movementEv)  /* 16de20 */
    *(.text._ZNK12CameraHolder10getIndexOfEP6Camera)  /* 16df10 */
    . = ALIGN(8192);
    *(.text._ZN5Mario14calcFrontFloorEv)  /* 16e000 */
    . += 948;
    *(.text._ZNK21DrawBufferShapeDrawer18findLightSortIndexEPK14ActorLightCtrlPb)  /* 16ea88 */
    . += 28;
    *(.text.__wrap__ZN2MR32executeRequirementDisconnectDrawEv)  /* 16eb48 */
    . += 52;
    *(.text._ZN7AudWrap11getSceneMgrEv)  /* 16ebc0 */
    *(.text._ZN2MR18getPlayerHitRadiusEv)  /* 16ebd4 */
    *(.text._ZN15CameraLocalUtil15setGlobalOffsetEP9CameraManRKN9JGeometry5TVec3IfEE)  /* 16ec00 */
    . += 4;
    *(.text._ZNK18NrvSuperSpinDriver27SuperSpinDriverNrvNonActive7executeEP5Spine)  /* 16ec24 */
    *(.text._ZN8NPCActor13turnToDefaultEf)  /* 16ec2c */
    *(.text.__malloc_lock)  /* 16ee98 */
    . += 104;
    *(.text._ZNK12XanimePlayer11isTerminateEPKc)  /* 16ef0c */
    . += 112;
    *(.text.voiceAlloc)  /* 16efb0 */
    . += 8;
    *(.text._ZN6TDDraw10setViewMtxEPA4_f)  /* 16f314 */
    . += 4;
    *(.text._ZN2MR17makeMtxFrontUpPosEPN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEERKNS0_5TVec3IfEESB_SB_)  /* 16f324 */
    *(.text._ZN11MapObjActor12startClippedEv)  /* 16f360 */
    . += 16;
    *(.text.hostGfxVideoFree)  /* 16f388 */
    . += 44;
    *(.text._ZN2MR11isInAreaObjEPKcRKN9JGeometry5TVec3IfEE)  /* 16f3e8 */
    . += 12;
    *(.text._ZN2MR15getPlayerLevelZEv)  /* 16f424 */
    . += 4;
    *(.text._ZNK19ClipAreaShapeSphere8isInAreaERKN9JGeometry5TVec3IfEE)  /* 16f440 */
    . += 44;
    *(.text._ZNK4Rock13isBreakByWallEv)  /* 16f4a0 */
    . += 16;
    *(.text._ZN2MR11isValidDrawEPK9LiveActor)  /* 16f52c */
    . += 12;
    *(.text._ZN2MR18isRegisteredEffectEPK9LiveActorPKc)  /* 16f560 */
    . += 8;
    *(.text._ZNK5Mario12isEnableRushEv)  /* 16f584 */
    . += 12;
    *(.text._ZN2MR18getSensorWithIndexEP9LiveActori)  /* 16f60c */
    *(.text._ZNK10MarioActor11getLastMoveEv)  /* 16f620 */
    *(.text._ZN15CameraLocalUtil11getWatchPosEPK6Camera)  /* 16f628 */
    . += 4;
    *(.text._ZNK18CameraTargetPlayer15isCameraStateOnEm)  /* 16f638 */
    *(.text._ZN2MR21getPlayerShadowRotateEv)  /* 16f640 */
    . += 20;
    *libgcc.a:_arm_addsubsf3.o(.text)  /* 16f668 */
    *(.text._ZNK12_GLOBAL__N_131PlayerActionGuidanceWaitFocusIn7executeEP5Spine)  /* 16f8b8 */
    . += 120;
    *(.text._ZN7FireBar14fixFireBarBallEv)  /* 16f98c */
    . += 52;
    *(.text._ZNK23CamTranslatorFixedPoint9getCameraEv)  /* 16fb18 */
    *(.text._ZNK12_GLOBAL__N_121LensFlareModelNrvShow7executeEP5Spine)  /* 16fb20 */
    . += 8;
    *(.text._ZNK11LayoutActor8setNerveEPK5Nerve)  /* 16fb54 */
    . += 44;
    *(.text.hostGfxSetProfile)  /* 16fb88 */
    . += 76;
    *(.text._ZN2MR12zeroVelocityEP9LiveActor)  /* 16fbec */
    . += 4;
    *(.text._ZN2MR10showScreenEP11LayoutActor)  /* 16fc04 */
    . += 8;
    *(.text._ZN13HipDropSwitch7controlEv)  /* 16fc20 */
    . += 16;
    *(.text._ZN11MeterLayout7exeWaitEv)  /* 16fc48 */
    . += 36;
    *(.text._ZN13MarioAnimator17stopWaitAnimationEv)  /* 16fce0 */
    . += 24;
    *(.text._ZN8HoneyBee17calcAndSetBaseMtxEv)  /* 16fd78 */
    . += 40;
    *(.text._ZN4nw4r3lyt4Pane4DrawERKNS0_8DrawInfoE)  /* 16fda8 */
    . += 24;
    *(.text._ZN11JumpGuarder7exeHideEv)  /* 16fe40 */
    . += 56;
    *(.text._ZNK15ScenarioStarter14trySkipTriggerEv)  /* 16ff20 */
    . = ALIGN(8192);
    *(.text._ZNK9JGeometry10TRotation3INS_9TMatrix34INS_10SMatrix34CIfEEEEE7getQuatERNS_6TQuat4IfEE)  /* 170000 */
    *(.text._ZNK11CubeGravity15calcEdgeGravityERKN9JGeometry5TVec3IfEElPS2_Pf.part.0)  /* 1701f8 */
    . += 136;
    *(.text._ZN12XanimePlayer15changeAnimationEPK15XanimeGroupInfo)  /* 170564 */
    . += 8;
    *(.text._ZN13JAISoundChild4calcEv)  /* 1706a0 */
    . += 20;
    *(.text._ZN17FlipPanelObserver7exeWaitEv)  /* 1707c0 */
    *(.text._ZN10RvlGXDelta11setMatColorEmhhhh)  /* 170864 */
    . += 4;
    *(.text._ZN2MR13makeMtxRotateEPA4_fsss)  /* 170900 */
    . += 4;
    *(.text._ZNK11MarioModule16isStatusActiveIDEm)  /* 1709c4 */
    *(.text._ZNK5Mario13checkWallCodeEPKcb)  /* 1709d0 */
    . += 112;
    *(.text._ZNK5Mario13getGravityVecEv.part.0)  /* 170b00 */
    . += 28;
    *(.text._ZN21JointControlDelegatorI11BegomanBaseE15calcJointMatrixEPN9JGeometry10TPosition3INS2_9TMatrix34INS2_10SMatrix34CIfEEEEEERK19JointControllerInfo)  /* 170d60 */
    *(.text._ZNK10NrvBirikyu12HostTypeMove7executeEP5Spine)  /* 170dc0 */
    *(.text._ZNK21ClippingActorInfoList10findOrNoneEPK9LiveActor)  /* 170dc8 */
    *(.text._ZN14CameraDirector15controlCameraSEEv.part.0)  /* 170e00 */
    . += 236;
    *(.text._ZN12TornadoMario4hideEv)  /* 17120c */
    . += 8;
    *(.text._ZNK11SpaceCocoon17isKinopioAttachedEv)  /* 171254 */
    . += 100;
    *(.text._ZN16SkeletalFishBaby8calcAnimEv)  /* 171330 */
    *(.text._ZN17ClipAreaDropLaser7exeMoveEv)  /* 171334 */
    . += 16;
    *(.text._ZN15CollisionShadow16clearAlphaBufferEv)  /* 1714e0 */
    *(.text._ZN8BasaBasa15controlVelocityEv)  /* 171540 */
    *(.text._ZNK12NrvPowerStar16PowerStarNrvWait7executeEP5Spine)  /* 1717b4 */
    . += 4;
    *(.text.memcpy)  /* 1717c0 */
    . += 16;
    *(.text._ZN14FlexibleSphere7controlEv)  /* 171884 */
    *(.text._ZN13J2DOrthoGraph8setOrthoERKN9JGeometry5TBox2IfEEff)  /* 171bc0 */
    *(.text._ZN2MR12normalizeAbsEfff)  /* 171be8 */
    . += 16;
    *(.text._ZN2MR30addVelocityKeepHeightUseShadowEP9LiveActorffffPKc)  /* 171d10 */
    . += 40;
    *(.text._ZN7MemPool13CoalesceRightEP8MemBlock)  /* 171df0 */
    . += 16;
    *(.text._ZNK11MessageData16findMessageIndexEPKc)  /* 171e88 */
    *(.text._ZN15J3DMtxCalcNoAnmI28J3DMtxCalcCalcTransformBasic25J3DMtxCalcJ3DSysInitBasicE4calcEv)  /* 171f28 */
    . += 8;
    *(.text._ZN18RosettaPictureBook7controlEv)  /* 171f44 */
    . = ALIGN(8192);
    *(.text._ZN2MR30getCurrentAstroOverlookAreaObjEv)  /* 172000 */
    . += 4;
    *(.text._ZNK10MarioActor13isRequestRushEv)  /* 172030 */
    . += 16;
    *(.text._ZNK16CameraFixedThere26isCorrectingErpPositionOffEv)  /* 172104 */
    *(.text._ZN11J3DMaterial14calcCurrentMtxEv)  /* 17210c */
    . += 8;
    *(.text._ZNK10NrvCocoNut14CocoNutNrvWait7executeEP5Spine)  /* 172524 */
    *(.text._ZN2MR13isTalkTalkingEPK15TalkMessageCtrl)  /* 17252c */
    . += 180;
    *(.text.rvlDSPWaitMixed)  /* 1725f4 */
    . += 4;
    *(.text._ZN14BenefitItemObj27calcAndSetBaseMtxInMovementEv)  /* 172680 */
    . += 52;
    *(.text._ZN2MR8vecBlendERKN9JGeometry5TVec3IfEES4_PS2_f)  /* 1728c8 */
    *(.text.__wrap__ZNK19XanimeResourceTable13findResMotionEPKc)  /* 172914 */
    *(.text._ZN2MR4signEf)  /* 172a94 */
    *(.text._ZNK15ScreenPreserver4drawEv)  /* 172ac8 */
    *(.text._ZN19StarPointerDirector4drawEv)  /* 172ad8 */
    *(.text._ZNK12CameraFollow15isEnableToResetEv)  /* 172b20 */
    *(.text.__fpclassifyf)  /* 172b28 */
    . += 60;
    *(.text.pitchTableStep)  /* 172bc0 */
    . += 20;
    *(.text.effectiveStage)  /* 172ce4 */
    . += 264;
    *libctru.a:vram.o(.text._ZL21addrMapNodeComparatorPK11rbtree_nodeS1_)  /* 172f1c */
    *(.text._ZN11MarioAccess10stopFpViewEv)  /* 172f40 */
    . += 8;
    *(.text.__sseek)  /* 172f94 */
    *(.text._ZNK24CameraShakePatternSingly9getOffsetEPN9JGeometry5TVec2IfEE)  /* 172fd4 */
    . += 28;
    *(.text._ZN2MR6Effect20getLinkSingleEmitterEPK14JPABaseEmitter)  /* 173004 */
    . += 4;
    *(.text._Z23JPALoadCalcTexCrdMtxAnmP18JPAEmitterWorkDataP15JPABaseParticle)  /* 173010 */
    *(.text._ZN6TDDraw15setDirectTexGenEmmPA4_Kfb)  /* 17314c */
    . += 4;
    *(.text._ZN14ActorLightCtrl6updateEb)  /* 1731a0 */
    . += 20;
    *(.text.VIFlush)  /* 1731e8 */
    . += 28;
    *(.text._Z26rvl3DSInvalidateJUTTexturePK10JUTTexture)  /* 173220 */
    . += 44;
    *(.text._ZN2MR15getJ3DModelDataEPK9LiveActor)  /* 173320 */
    *(.text._ZN13MarioAnimator16switchMirrorModeEv)  /* 173330 */
    . += 36;
    *(.text._ZN14CameraManEvent3endElPKcl)  /* 173458 */
    . += 8;
    *(.text._ZNK23NrvKoopaBattleMapPlanet27KoopaBattleMapPlanetNrvWait7executeEP5Spine)  /* 17351c */
    . += 24;
    *(.text.hostGfxDraw)  /* 173560 */
    . += 4;
    *(.text._ZN5Unizo15udpateInfluenceEv)  /* 173648 */
    . += 28;
    *(.text._Z19rvlNativeClipNeededRK13RvlNativeDrawRK16HostGfxTransform)  /* 173944 */
    . += 8;
    *(.text._ZN10JumpBeamer7exeHideEv)  /* 173b6c */
    *(.text._ZN2MR9calcUpVecEPN9JGeometry5TVec3IfEEPK9LiveActor)  /* 173c44 */
    *(.text._ZN15SuperSpinDriver7exeWaitEv)  /* 173c78 */
    . = ALIGN(8192);
    *(.text._ZN5Mario17checkLockOnHomingEv)  /* 174000 */
    . += 16;
    *(.text._ZN18CustomTagProcessor7ProcessEtPN4nw4r2ut12PrintContextIwEE)  /* 1740a4 */
    . += 20;
    *(.text._ZN13MarioAnimator6changeEPKc.part.0)  /* 174228 */
    *(.text._ZNK15ParallelGravity20calcOwnGravityVectorEPN9JGeometry5TVec3IfEEPfRKS2_)  /* 174320 */
    *(.text._Z18JPACalcKeyAnmValueftPKf)  /* 174408 */
    . += 40;
    *(.text._ZN12_GLOBAL__N_1L11drawPolygonERKN9JGeometry5TVec3IfEES4_S4_S4_ffffmmff.constprop.0)  /* 1744f0 */
    . += 16;
    *(.text._ZNK33NrvGameSystemResetAndPowerProcess37GameSystemResetAndPowerProcessPolling7executeEP5Spine)  /* 1745ec */
    . += 56;
    *(.text._ZN2MR29getStarPointerLastPointedPortEPK9LiveActor)  /* 174690 */
    . += 12;
    *(.text._ZN4nw4r3lyt7TextBox9SetStringEPKwtt)  /* 1746a8 */
    . += 24;
    *(.text._ZN12TalkFunction13endTalkSystemEP15TalkMessageCtrl)  /* 174760 */
    *(.text._ZNK12JPABaseShape5setGXEP18JPAEmitterWorkData)  /* 174780 */
    . += 44;
    *(.text._ZNK10WarpPodMgr4drawEv)  /* 1748e0 */
    . += 12;
    *(.text._ZNK4WPad10getBatteryEv)  /* 174948 */
    *(.text._ZNK12_GLOBAL__N_125StopSceneStateControlNone7executeEP5Spine)  /* 174950 */
    *(.text._ZN14NWC24Messenger8movementEv)  /* 174954 */
    . += 8;
    *(.text._ZN2MR15setBinderRadiusEP9LiveActorf)  /* 174964 */
    *(.text._ZN8PunchBox17calcAndSetBaseMtxEv)  /* 174970 */
    . += 24;
    *(.text._ZN10MarioActor20attackOrPushPolygonsEv)  /* 1749d8 */
    *(.text._ZN17LensFlareDirector14checkBrightObjEb.part.0)  /* 174be4 */
    . += 24;
    *(.text._ZN11MarioAccess13isInWaterModeEv)  /* 174d0c */
    . += 28;
    *(.text._ZN9GameScene8calcAnimEv)  /* 174d60 */
    . += 156;
    *(.text._ZNK17NrvSphereRailDash21SphereRailDashNrvWait7executeEP5Spine)  /* 174f04 */
    *(.text._ZN11AstroMapObj7exeWaitEv)  /* 174f18 */
    . += 8;
    *(.text._ZN12MultiEmitter17setGlobalRotationERKN9JGeometry5TVec3IsEEl)  /* 175100 */
    *(.text.OSGetResetButtonState)  /* 1751a0 */
    . += 8;
    *(.text._ZNK18CameraTargetPlayer11isWaterModeEv)  /* 1751b0 */
    *(.text._ZN15CameraLocalUtil14getLocalOffsetEPK9CameraMan)  /* 1751b4 */
    *(.text._ZN20LavaProminenceTriple7controlEv)  /* 1751c0 */
    . += 88;
    *(.text.gxCmdQueueDoCommands.part.0)  /* 175340 */
    . += 28;
    *(.text._ZN5Mario13initJumpParamEv)  /* 1753c0 */
    *(.text.__wrap__ZNK20PlanetGravityManager22calcTotalGravityVectorEPN9JGeometry5TVec3IfEEP11GravityInfoRKS2_mm)  /* 175554 */
    . += 8;
    *(.text._ZN2MR19emitEffectWithScaleEP9LiveActorPKcfl)  /* 175ca0 */
    *(.text._ZN13CameraManGame11setSafePoseEv)  /* 175ce4 */
    . = ALIGN(8192);
    *(.text._ZN5Mario20updateBrakeAnimationEv)  /* 176000 */
    . += 20;
    *(.text._ZL14drawFlagSharedRK4Flag)  /* 1761b8 */
    . += 52;
    *(.text._ZNK14WipeHolderBase7isCloseEv)  /* 176750 */
    . += 72;
    *(.text._ZN10XanimeCore8doFreezeEv)  /* 1767a8 */
    . += 4;
    *(.text._ZN12_GLOBAL__N_1L8listNearEP26CollisionCategorizedKeeperRKN9JGeometry5TVec3IfEEPNS_9NearPartsE)  /* 1767c0 */
    . += 68;
    *(.text._ZN11OceanSphere12updatePointsEv)  /* 176940 */
    . += 72;
    *(.text._ZN12_GLOBAL__N_1L13loadConstantsERKNS_9MatValuesEPKhR12HostGfxState)  /* 176dc4 */
    *(.text.__wrap__ZNK10DrawBuffer7drawOpaEv)  /* 176eb4 */
    . += 20;
    *(.text._ZNK11NrvPunchBox15PunchBoxNrvWait7executeEP5Spine)  /* 176fc4 */
    . += 44;
    *(.text._ZL12leaveInOrderR7LeavingM20NameObjExecuteHolderbM18NameObjExecuteInfoFvvEPFvvE.constprop.0)  /* 177060 */
    *(.text._ZN2MR14isCorePadSwingEl)  /* 177128 */
    . += 4;
    *(.text._ZNK16FallOutFieldDraw4drawEv)  /* 177140 */
    . += 48;
    *(.text._ZN21JointControlDelegatorI14PunchingKinokoE15calcJointMatrixEPN9JGeometry10TPosition3INS2_9TMatrix34INS2_10SMatrix34CIfEEEEEERK19JointControllerInfo)  /* 177544 */
    *(.text._ZN2MR19isRedEventPowerStarEPKcl)  /* 1775a4 */
    *(.text._ZN12ElectricBall7controlEv)  /* 1775d8 */
    *(.text._ZN2MR27getCoinInWaterRotateYMatrixEv)  /* 177828 */
    . += 4;
    *(.text._ZN20J3DModelXVisibleDrawC2Ev)  /* 177844 */
    *(.text._ZN9J3DModelX11setDrawViewEm)  /* 17785c */
    *(.text._ZN15AudRhythmHolder18copyInfoFromParserEv)  /* 177880 */
    . += 88;
    *(.text._ZN15ScenarioStarter12turnBindHeadERKN9JGeometry5TVec3IfEEf)  /* 177ce0 */
    . = ALIGN(8192);
    *(.text._ZN7TakoHei17calcAndSetBaseMtxEv)  /* 178000 */
    . += 4;
    *(.text._ZNK16HomeButtonLayout8isActiveEv)  /* 178060 */
    *(.text._ZN5Mario11doFrontStepEv)  /* 1780a8 */
    *(.text._ZN7KoteBug17calcAndSetBaseMtxEv)  /* 178274 */
    . += 60;
    *(.text.C3D_SetViewport)  /* 178428 */
    . += 56;
    *(.text._ZNK13MarioAnimator21isDefaultAnimationRunEPKc)  /* 1784f8 */
    *(.text._ZN25CamTranslatorWonderPlanet8setParamEPK16CameraParamChunk)  /* 178524 */
    . += 4;
    *(.text._ZN2MR21testCorePadButtonPlusEl)  /* 17854c */
    . += 40;
    *(.text._ZN6Kanina14updateMovementEv)  /* 178588 */
    . += 64;
    *(.text._ZNK15ActorAnimKeeper12findAnimInfoEPKc)  /* 1786d4 */
    . += 4;
    *(.text._ZN2MR18isGroundCodeDamageEPK8Triangle)  /* 178740 */
    *(.text._ZNK16KCollisionServer9getNormalEm)  /* 178788 */
    . += 8;
    *(.text._ZN2MR29getFirstPolyNormalOnLineToMapEPN9JGeometry5TVec3IfEERKS2_S5_S3_PK9HitSensor)  /* 1787a4 */
    . += 4;
    *(.text._ZN12_GLOBAL__N_1L14drawLineDirectERKN9JGeometry5TVec3IfEES4_mf)  /* 178840 */
    . += 48;
    *(.text._ZNK20SyncBckEffectChecker8isCreateEPK17SyncBckEffectInfob)  /* 178a44 */
    . += 12;
    *(.text._ZN12EffectKeeper21playEmitterOffClippedEv)  /* 178b28 */
    *(.text._ZN19StarPointerDirector21setGameSceneCameraMtxEv)  /* 178b54 */
    *(.text._ZN2MR14setShakeOffsetEff)  /* 178c1c */
    *(.text._ZN15CameraLocalUtil13getWatchUpVecEPK6Camera)  /* 178c64 */
    *(.text._ZN15CameraLocalUtil7getFovyEPK6Camera)  /* 178c6c */
    *(.text._ZN15CameraLocalUtil25testCameraPadTriggerResetEv)  /* 178c78 */
    *(.text._ZNK8ResTable11getFileInfoEm)  /* 178c9c */
    *(.text._ZN10PartsModel16calcViewAndEntryEv)  /* 178cac */
    . += 12;
    *(.text._ZNK16WPadReadDataInfo19getValidStatusCountEv)  /* 178cc8 */
    *(.text._ZNK11WPadPointer18getEnablePastCountEv)  /* 178cd0 */
    *(.text._ZN2MR27isStarPointerModeHomeButtonEv)  /* 178cd8 */
    . += 20;
    *build/3ds/obj/src/Game/Camera/CameraTower.o(.text._ZN9JGeometry9TMatrix34INS_10SMatrix34CIfEEE6invertERKS3_.isra.0)  /* 178d18 */
    . += 20;
    *(.text._Z19JPACalcClrIdxNormalP18JPAEmitterWorkDataP15JPABaseParticle)  /* 178e78 */
    . += 60;
    *(.text._Z17rvlDrawKeptStripsPKvRK12RvlStripDraw)  /* 178edc */
    . += 32;
    *(.text.vramSpaceFree)  /* 178fe0 */
    . += 8;
    *(.text._ZN8Tamakoro17calcAndSetBaseMtxEv)  /* 179010 */
    . += 4;
    *(.text._Z10JMAVECLerpPK3VecS1_PS_f)  /* 17903c */
    . += 88;
    *(.text._ZN10MarioActor20checkPriorRushTargetEv)  /* 1790d4 */
    . += 80;
    *(.text._ZN21GameSceneLayoutHolder8movementEv)  /* 1791b0 */
    *(.text._ZN21JointControlDelegatorI11BegomanBabyE25calcJointMatrixAfterChildEPN9JGeometry10TPosition3INS2_9TMatrix34INS2_10SMatrix34CIfEEEEEERK19JointControllerInfo)  /* 1791e0 */
    . += 12;
    *(.text._ZN10WaterPoint9updatePosEfffff)  /* 17924c */
    . += 80;
    *(.text._ZN5Gesso14clipAndInitPosEv)  /* 1793cc */
    *(.text._ZNK20ParticleDrawExecutor18drawForBloomEffectEv)  /* 179470 */
    *(.text._ZN9OceanRing18updatePointsInLineEllll)  /* 1794c0 */
    . += 1304;
    *(.text._ZN11TalkBalloon13updateBalloonEv.part.0)  /* 179aac */
    . += 44;
    *(.text._ZN24PlaneInBoxGravityCreator10getGravityEv)  /* 179d14 */
    *(.text._ZN4Fish7controlEv)  /* 179d1c */
    *(.text._ZN11MarioAccess9isOnPressEv)  /* 179f40 */
    . += 212;
    *(.text._ZN19ScenarioSelectScene6updateEv)  /* 17a030 */
    . += 24;
    *(.text._ZN19CamKarikariEffector6updateEP9CameraMan)  /* 17a0e0 */
    . += 92;
    *(.text._ZN2MR21startGalaxyCometEventEv)  /* 17a824 */
    . += 16;
    *(.text.hostNw4cArchive)  /* 17a838 */
    . += 100;
    *(.text._ZNK9FootPrint4drawEv)  /* 17a8e4 */
    . += 56;
    *(.text._ZN2MR15getEffectSystemEv)  /* 17aaa0 */
    *(.text._ZN14AudSoundObject27modifyLimitedSound_KawamuraE10JAISoundID)  /* 17aab4 */
    *(.text._ZNK7CocoNut17isValidReceiveMsgEPK9HitSensor)  /* 17ace8 */
    . += 36;
    *(.text._ZNK21KeyCamAnmDataAccessor11getWatchPosEPN9JGeometry5TVec3IfEEf)  /* 17ad80 */
    . += 52;
    *(.text._ZN9SnowFloor15updateCheckListEv.part.0)  /* 17aec0 */
    . += 12;
    *(.text._ZN3Air5exeInEv)  /* 17b014 */
    *(.text._ZNK10WPadButton11testButtonZEv)  /* 17b0e8 */
    *(.text._ZN2MR12diffAngleAbsEff)  /* 17b0f8 */
    . += 16;
    *(.text.strcasecmp)  /* 17b160 */
    . += 4;
    *(.text._ZNK18NrvMorphItemObjNeo22MorphItemObjNeoNrvWait7executeEP5Spine)  /* 17b1cc */
    . += 64;
    *(.text._ZN2MR14offDiffFlagBrkEPmPK15J3DAnmTevRegKeyPKc)  /* 17b214 */
    . += 284;
    *(.text._ZN17LensFlareDirector16setDrawSyncTokenEv)  /* 17b33c */
    . += 32;
    *(.text._ZN15RandomEffectObj7controlEv)  /* 17b424 */
    . += 88;
    *(.text._ZN8JUTVideo14preRetraceProcEm)  /* 17b564 */
    . = ALIGN(8192);
    *(.text._Z20JPACalcAlphaFlickAnmP18JPAEmitterWorkDataP15JPABaseParticle)  /* 17c000 */
    . += 4;
    *(.text._ZN8Hanachan7exeWalkEv)  /* 17c0f8 */
    . += 20;
    *(.text._ZN16StarPieceCounter7exeHideEv)  /* 17c180 */
    . += 64;
    *(.text.PSMTXTrans)  /* 17c250 */
    *(.text._ZNK13NrvPalmIsland18PalmIslandNrvFloat7executeEP5Spine)  /* 17c28c */
    . += 8;
    *(.text._ZN2MR23calcNerveEaseInOutValueEPK9LiveActorlff)  /* 17c29c */
    *(.text._ZN16DisplayListMaker12onCurFlagBtpEPK10J3DAnmBase)  /* 17c328 */
    *(.text.sendKeptState.constprop.0)  /* 17c344 */
    . += 24;
    *(.text._ZNK14NrvAnmModelObj12HostTypeWait7executeEP5Spine)  /* 17c5f4 */
    . += 28;
    *(.text.C3Di_UpdateContext)  /* 17c6b4 */
    . += 8;
    *(.text._ZN15ClipAreaMovable7controlEv)  /* 17cba4 */
    . += 4;
    *(.text.nw4cPlayerSetTrackMix)  /* 17cbe0 */
    *(.text.hostGfxTakeSubmitStats)  /* 17cc88 */
    . += 16;
    *(.text._ZN11WPadHVSwing17updateCentrifugalEv)  /* 17cd24 */
    . += 4;
    *(.text._ZN2MR15getWPadMaxCountEv)  /* 17ce78 */
    *(.text._ZN13CollisionZone30calcMinMaxAndRadiusIfMoveOuterEP14CollisionParts)  /* 17ce80 */
    . += 64;
    *(.text._ZN2MR27isRegisteredDemoActionNerveEPK9LiveActor)  /* 17cf60 */
    *(.text._ZNK21NrvElectricRailMoving25ElectricRailMovingNrvWait7executeEP5Spine)  /* 17cf64 */
    *(.text.lflush)  /* 17cfa4 */
    . += 48;
    *(.text._ZN2MR28setTalkDirectorDrawSyncTokenEv)  /* 17d00c */
    . += 100;
    *(.text._ZN10MarioActor11tryJumpRushEv)  /* 17d0c4 */
    . += 28;
    *(.text._ZNK10MarioActor14drawSilhouetteEv)  /* 17d2ec */
    . += 912;
    *(.text.hostGfxIndexAllocTransient)  /* 17d994 */
    . += 52;
    *(.text._ZN16JAUSoundAnimator20updateSoundLifeTime_Eff)  /* 17dae0 */
    . += 4;
    *(.text._Z14DSP_CreateMap2m)  /* 17dcc0 */
    . += 36;
    *(.text._ZN2MR17isPlayerGCapturedEv)  /* 17dd28 */
    *(.text._ZN2MR13isEffectValidEPK9LiveActorPKc)  /* 17dd60 */
    . += 4;
    *(.text._ZN22CameraParamChunkHolder9findChunkERK18CameraParamChunkID)  /* 17dd80 */
    . += 12;
    *(.text._Z19JPACalcClrIdxRepeatP18JPAEmitterWorkDataP15JPABaseParticle)  /* 17de60 */
    . += 68;
    *(.text._ZN2MR14isSensorMapObjEPK9HitSensor)  /* 17dee0 */
    *(.text._ZN15SimpleEffectObj12startClippedEv)  /* 17def8 */
    . = ALIGN(8192);
    *(.text.hostGfxArenaHolds)  /* 17e000 */
    . += 4;
    *(.text._ZN2MR23getFirstPolyOnLineBFastERKN9JGeometry5TVec3IfEES4_PS2_P8Triangle)  /* 17e060 */
    *(.text.hostDebugShotDue)  /* 17e3c0 */
    . += 32;
    *(.text.fwrite)  /* 17e444 */
    . += 36;
    *(.text._ZNK30GameSystemResetAndPowerProcess8isActiveEv)  /* 17e4a0 */
    . += 8;
    *(.text._ZN18ShadowVolumeSphere9setRadiusEf)  /* 17e4c4 */
    . += 24;
    *(.text.WPADControlMotor)  /* 17e4e4 */
    *libgcc.a:_aeabi_ldivmod.o(.text)  /* 17e4e8 */
    . += 48;
    *(.text._ZN13RotateMoveObj7exeStopEv)  /* 17e5ec */
    *(.text._ZNK9SwingRope4drawEv)  /* 17e630 */
    . += 52;
    *(.text._ZN16AudSeStrategyMgr11newStrategyE10JAISoundID)  /* 17e6e0 */
    . += 32;
    *(.text._ZN19GameSystemObjHolder17updateAudioSystemEv)  /* 17e728 */
    *(.text._ZN16SpinDriverCamera3endEv)  /* 17e738 */
    . += 20;
    *(.text._ZNK9RailRider14calcPosAtCoordEPN9JGeometry5TVec3IfEEf)  /* 17e780 */
    . += 4;
    *(.text._ZN2MR18isGreaterEqualStepEPK9LiveActorl)  /* 17e78c */
    . += 32;
    *(.text._ZN17AudAnmSoundObject10playsSoundEPK22JAUSoundAnimationSoundRKN9JGeometry5TVec3IfEEf)  /* 17e7d4 */
    . += 12;
    *(.text.vprintf)  /* 17e86c */
    . += 8;
    *(.text._ZN14JAUSoundObject15startLevelSoundE10JAISoundID)  /* 17e8a0 */
    . += 8;
    *(.text._ZN11LavaFloater8exeFloatEv)  /* 17e9bc */
    . += 4;
    *(.text._ZN2MR12calcJ3DModelEP9LiveActor)  /* 17ea24 */
    . += 28;
    *(.text._ZNK11MarioModule20isAnimationTerminateEPKc)  /* 17ea84 */
    *(.text._ZN16JAISeCategoryMgr16JAISeMgr_mixOut_ERK18JAISoundParamsMove16JAISoundActivity)  /* 17eaa0 */
    . += 4;
    *(.text._ZN2MR17getPlayerTriggerCEv)  /* 17eba8 */
    . += 36;
    *(.text._ZN9StarPiece7controlEv)  /* 17ebe4 */
    . += 4;
    *(.text._ZN11RailMoveObj7exeWaitEv)  /* 17ed80 */
    . += 28;
    *(.text._ZN12MaterialCtrl6updateEv)  /* 17ee90 */
    . += 80;
    *(.text._ZN4nw4r3lyt6Layout4DrawERKNS0_8DrawInfoE)  /* 17f124 */
    . += 4;
    *(.text._ZN4nw4r2ut14TextWriterBaseIwE12AdjustCursorEPfS3_PKwi)  /* 17f170 */
    *(.text.findPackSlot)  /* 17f39c */
    *(.text._ZN2MR31calcDistanceHorizonToCurrentPosEPK9LiveActor)  /* 17f48c */
    . += 4;
    *(.text._ZN2MR11isSensorNpcEPK9HitSensor)  /* 17f508 */
    . += 8;
    *(.text._ZN21J3DTexGenBlockPatched4calcEPA4_Kf)  /* 17f524 */
    . += 36;
    *(.text._ZN20GalaxyCometScheduler6updateEv)  /* 17f728 */
    . += 4;
    *(.text._ZNK17NrvPunchingKinoko21PunchingKinokoNrvWait7executeEP5Spine)  /* 17f78c */
    . += 12;
    *(.text._ZN2MR8getTakenEPK9LiveActor)  /* 17f7a0 */
    *(.text._ZNK21NrvSimpleBreakableObj12HostTypeWait7executeEP5Spine)  /* 17f7b0 */
    *(.text.hostGfxNextFrameDrawn)  /* 17f7b4 */
    . += 28;
    *(.text._ZN10WPadHolder6updateEv)  /* 17f7e0 */
    . += 8;
    *(.text.__ieee754_asinf)  /* 17f844 */
    . += 8;
    *(.text._ZN6TDDraw15drawTextureTapsERKN9JGeometry5TVec2IfEEP10JUTTextureS4_PA2_Kfmh)  /* 17fa88 */
    . += 4;
    *(.text._ZNK12CameraFollow12checkDescentEPN9JGeometry5TVec3IfEE)  /* 17fce0 */
    . += 4;
    *(.text.C3Di_AttrInfoBind)  /* 17fe4c */
    . += 72;
    *(.text._ZL8rotTypeYffRA3_A4_f)  /* 17ff14 */
    . += 376;
    *(.text._ZN5Mario7tryJumpEv)  /* 1800cc */
    . = ALIGN(8192);
    *(.text._ZN7KoteBug9calcJointEPN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEERK19JointControllerInfo)  /* 182000 */
    . += 8;
    *(.text._ZN10WPadRumble12updateRumbleEv)  /* 1821a4 */
    . += 16;
    *(.text._ZN2MR11loadViewMtxEv)  /* 182340 */
    . += 32;
    *(.text._ZN12_GLOBAL__N_1L20drawOceanSphereGlintElPv8_GXColorS1_S1_h)  /* 1823a8 */
    . += 16;
    *(.text._ZNK15DrawBufferGroup7drawOpaEv)  /* 182544 */
    . += 76;
    *(.text._ZN15CutBushModelObj17calcAndSetBaseMtxEv)  /* 1825f0 */
    *(.text._ZNK15NrvSoundEmitter24SoundEmitterNrvPlaySound7executeEP5Spine)  /* 182624 */
    *(.text._ZN13AnmPlayerBase6updateEv)  /* 18262c */
    . += 8;
    *(.text._ZNK12AstroDomeSky4drawEv)  /* 182648 */
    *(.text._ZN2MR20isStartAnimCameraEndEv)  /* 182650 */
    *(.text._ZN11JPAResource4drawEP18JPAEmitterWorkDataP14JPABaseEmitter)  /* 182660 */
    . += 60;
    *(.text._ZN12XanimePlayer20changeInterpoleFrameEl)  /* 182760 */
    . += 4;
    *(.text._ZN6Rabbit10updateJumpEv)  /* 182814 */
    *(.text._ZN11MarioAccess13isSwingActionEv)  /* 182940 */
    . += 20;
    *(.text._ZN10DemoRabbit7exeWaitEv)  /* 1829a4 */
    . += 16;
    *(.text._ZN2MR15getPlayerStickYEv)  /* 182a34 */
    . += 4;
    *(.text._ZN9StarPiece12isOnRailMoveEv)  /* 182a64 */
    . += 44;
    *(.text._ZN9Collision19getStrikeInfoNumMapEv)  /* 182ac0 */
    . += 8;
    *(.text._ZN14CameraManEvent12setVPanParamEv)  /* 182ae0 */
    . += 32;
    *(.text._ZN2MR13calcCubeAxisZEPK7AreaObjPN9JGeometry5TVec3IfEE)  /* 182bd0 */
    . += 4;
    *(.text.fmodf)  /* 182c20 */
    . += 920;
    *(.text._ZNK18AudRhythmSeqParser8getTempoEv)  /* 18302c */
    . += 4;
    *(.text._ZN17MainLoopFramework20calcCombinationRatioEv)  /* 183058 */
    . += 4;
    *(.text._ZN13PowerStarList8calcAnimEv)  /* 1830c8 */
    . += 76;
    *(.text._ZNK20PowerStarEventKeeper10findStarIDEPKc)  /* 18313c */
    *(.text._ZNK7Trapeze8drawRopeERKN9JGeometry5TVec3IfEES4_S4_S4_ff)  /* 1831e0 */
    . += 12;
    *(.text.__wrap__ZN16KCollisionServer11checkSphereEP4FxyzffmPP12KC_PrismDataPfPh)  /* 1836a0 */
    . += 48;
    *(.text._ZN2MR15normalizeOrZeroEPN9JGeometry5TVec2IfEE)  /* 183714 */
    *(.text._ZN10PartsModel8movementEv)  /* 1837c0 */
    . += 24;
    *(.text._ZNK8JMapInfo12getValueFastEiiPm)  /* 1838a8 */
    . += 32;
    *(.text._ZN19FirePressureRadiate15calcJointCannonEPN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEERK19JointControllerInfo)  /* 18394c */
    *(.text._ZN8J3DModel13calcBBoardMtxEv)  /* 183b28 */
    . += 8;
    *(.text._ZN16StarPieceCounter18updateCounterValueEv)  /* 183b48 */
    . += 8;
    *(.text._ZN17MapPartsRailMover12tryPassPointEv)  /* 183c88 */
    . += 4;
    *(.text._ZN15TalkMessageCtrl11rootNodePreEb)  /* 183d10 */
    . += 8;
    *(.text._ZN2MR14vecKillElementERKN9JGeometry5TVec3IfEES4_PS2_)  /* 183e84 */
    . = ALIGN(8192);
    *(.text._ZN15CameraLocalUtil14setLocalOffsetEP9CameraManRKN9JGeometry5TVec3IfEE)  /* 184000 */
    *(.text._ZN12EffectSystem13createEmitterEthh)  /* 184020 */
    . += 32;
    *(.text._ZN2MR17isPlayingSubBgmIDEm)  /* 1840c8 */
    . += 4;
    *(.text._ZNK11CubeGravity20calcOwnGravityVectorEPN9JGeometry5TVec3IfEEPfRKS2_)  /* 1841c0 */
    . += 36;
    *(.text._ZN10WPadRumble26setRumblePatternIfNotExistEPKvRK13RumblePatternb)  /* 1842e4 */
    . += 28;
    *(.text.shaderProgramConfigure)  /* 184480 */
    *(.text._ZL9mixWorkerPv)  /* 184d50 */
    . += 56;
    *(.text._ZN12_GLOBAL__N_1L11valueSourceEPK8J3DModel)  /* 184e40 */
    . += 68;
    *(.text._ZN4nw4r2ut10CharWriterC2Ev)  /* 185020 */
    . += 24;
    *(.text._ZN2MR19isFirstPersonCameraEv)  /* 1850c0 */
    *(.text._ZNK10NrvKinopio13KinopioNrvFar7executeEP5Spine)  /* 1850d0 */
    *(.text._ZNK12NrvLotusLeaf12HostTypeWait7executeEP5Spine)  /* 1850d8 */
    *(.text._ZNK16WPadAcceleration19getPastAccelerationEPN9JGeometry5TVec3IfEEl)  /* 1850e0 */
    *(.text.__malloc_unlock)  /* 185138 */
    *(.text._ZN5Mario12updateTimersEv)  /* 185144 */
    . += 36;
    *(.text._ZN2MR14getPlayerUpVecEPN9JGeometry5TVec3IfEE)  /* 1851c0 */
    *(.text._ZNK10WPadButton14testButtonLeftEv)  /* 1851e0 */
    . += 8;
    *(.text._ZN11MarioModule15changeAnimationEPKcS1_)  /* 1851f4 */
    . += 32;
    *(.text._ZN4nw4r2ut6detail12LinkListImpl6InsertENS2_8IteratorEPNS0_12LinkListNodeE)  /* 185270 */
    . += 12;
    *(.text._ZN12_GLOBAL__N_1L16applyDeltaStagesERK10RvlGXDeltaR12HostGfxStateR13RvlNativeDrawPh.constprop.0)  /* 1852a4 */
    . += 284;
    *(.text._ZN10SpinDriver7exeWaitEv)  /* 1857b0 */
    . += 40;
    *(.text._ZN6Teresa15setTransparencyEf)  /* 185920 */
    . += 8;
    *(.text._ZN2MR21isExistClipAreaHolderEv)  /* 1859a4 */
    . += 20;
    *(.text._ZN19StarPointerGuidance7controlEv)  /* 1859c0 */
    . += 4;
    *(.text._ZN2MR21startSoundObjectLevelEP14AudSoundObjectPKcl)  /* 185a04 */
    . += 132;
    *(.text._ZNK20NrvBeamGoRoundPlanet24BeamGoRoundPlanetNrvWait7executeEP5Spine)  /* 185ac0 */
    *(.text._ZNK9NrvKuribo18KuriboNrvNonActive7executeEP5Spine)  /* 185b00 */
    *(.text._ZN2MR13tmpMtxRotYRadEf)  /* 185b08 */
    . += 20;
    *(.text._ZN2MR16isGlobalTimerEndEv)  /* 185ba0 */
    *(.text._ZN2MR19isNoEntryDrawBufferEPK9LiveActor)  /* 185bb8 */
    . += 20;
    *(.text._ZN12PlayerSeArea8movementEv)  /* 185bd4 */
    *(.text._ZN15SuperSpinDriver7controlEv)  /* 185c28 */
    *(.text._ZN9FootPrint8movementEv)  /* 185cc4 */
    . += 12;
    *(.text._ZNK21GameEventFlagAccessor9getStarIdEv)  /* 185db0 */
    . += 28;
    *(.text.follow.constprop.0)  /* 185dd8 */
    . = ALIGN(8192);
    *(.text.nw4cHostVoicePlaying)  /* 186000 */
    . += 68;
    *(.text._ZN2MR18copyJointAnimationEP9LiveActorPKS0_)  /* 1860e8 */
    . += 84;
    *(.text._ZN5Mario15updateWalkSpeedEv)  /* 186190 */
    *(.text._ZNK20ParticleDrawExecutor14drawFor2DModelEv)  /* 186734 */
    *(.text._ZN2MR12isBindedRoofEPK9LiveActor)  /* 186784 */
    *(.text._Z29rvl3DSCaptureJUTTextureRegionP10JUTTextureffff)  /* 1867a8 */
    . += 48;
    *(.text._ZN18GameEventFlagTable8getIndexEPK13GameEventFlag)  /* 1867f4 */
    . += 8;
    *(.text._ZNK10MarioActor17isEnableMoveMarioEv)  /* 186824 */
    *(.text._ZNK11MarioModule11isStickFullEv)  /* 18686c */
    . += 36;
    *(.text._ZN6TDDraw24setDirectStagesFromStateERK12HostGfxState)  /* 1868b8 */
    . += 40;
    *(.text._ZN4nw4r3lyt8Material15UnbindAnimationEPNS0_13AnimTransformE)  /* 186978 */
    *(.text._ZN26MessageTagSkipTagProcessor8CalcRectEPN4nw4r2ut4RectEtPNS1_12PrintContextIwEE)  /* 186980 */
    *(.text._ZN17JPAEmitterManager21createSimpleEmitterIDERKN9JGeometry5TVec3IfEEthhP18JPAEmitterCallBackP19JPAParticleCallBack)  /* 1869ac */
    . += 84;
    *(.text.__wrap__ZN4WPad6updateEv)  /* 186ac4 */
    . += 136;
    *(.text._ZNK18CameraTargetPlayer11getPositionEv)  /* 186bb4 */
    . += 4;
    *(.text._ZN11RailMoveObj15receiveOtherMsgEmP9HitSensorS1_)  /* 186bc0 */
    *(.text._ZN2MR20calcDistanceToPlayerERKN9JGeometry5TVec3IfEE)  /* 186c1c */
    *(.text._ZN13SceneFunction27executeCalcViewAndEntryListEv)  /* 186c40 */
    *(.text._ZN30FloaterFloatingForceTypeNormal11soundMoveSEEv)  /* 186ca4 */
    . += 8;
    *(.text._ZN8NPCActor12turnToPlayerEfff)  /* 186d40 */
    . += 36;
    *(.text._ZN9JAISeqMgr6mixOutEv)  /* 186e88 */
    . += 12;
    *(.text._ZN2MR16isPlayerDamagingEv)  /* 186ec8 */
    . += 12;
    *(.text._ZN10MarioActor19calcViewSearchLightEv)  /* 186ee4 */
    . += 52;
    *(.text._ZN14LayoutPaneCtrl20recalcChildGlobalMtxEPN4nw4r3lyt4PaneE)  /* 187010 */
    . += 48;
    *(.text._ZN10MarioActor16updateSwingTimerEv)  /* 1870b0 */
    *(.text._ZNK10MarioActor12getJointCtrlEPKc)  /* 1871c8 */
    . += 404;
    *(.text._ZN6TDDraw8fix2DposEPN9JGeometry5TVec3IfEE)  /* 187388 */
    *(.text._ZNK5Mario13isThroughWallEPK8Triangle)  /* 1873e0 */
    *(.text._ZNK10NrvSnowMan14SnowManNrvWait7executeEP5Spine)  /* 187438 */
    . += 4;
    *(.text._ZNK15BigBubbleHolder4drawEv)  /* 187440 */
    . += 8;
    *(.text._ZN9JASDriver17updateDacCallbackEv)  /* 187488 */
    *(.text._ZL15requestSubframem)  /* 187494 */
    . += 40;
    *(.text._ZN6JPA3DS9takeSidesEv)  /* 187800 */
    . += 12;
    *(.text._ZNK14CameraManEvent8isActiveEv)  /* 187958 */
    . += 32;
    *libctru.a:linear.o(.text._ZL21addrMapNodeComparatorPK11rbtree_nodeS1_)  /* 1879b4 */
    *(.text._ZN16OceanHomeMapCtrl8movementEv)  /* 1879d8 */
    . += 20;
    *(.text._ZNK16NrvRunawayRabbit24RunawayRabbitNrvNoActive7executeEP5Spine)  /* 187ac0 */
    *(.text._ZN2MR6isNameEPK7NameObjPKc)  /* 187ac4 */
    . += 8;
    *(.text._ZN12_GLOBAL__N_1L11countLightsEmPK19RvlNativePointLight)  /* 187ae4 */
    . += 4;
    *(.text._ZN19NameObjListExecutor13addToMovementEP7NameObji)  /* 187b24 */
    . += 4;
    *(.text._ZN10MarioActor13getStickValueEPfS0_)  /* 187b30 */
    . += 16;
    *(.text._ZN15JPAFieldGravity4calcEP18JPAEmitterWorkDataP13JPAFieldBlockP15JPABaseParticle)  /* 187b90 */
    . += 12;
    *(.text._ZN10MarioActor12attackSensorEP9HitSensorS1_)  /* 187ba8 */
    . += 52;
    *(.text._ZNK20GameEventFlagChecker5canOnEPKc)  /* 187d78 */
    . = ALIGN(8192);
    *(.text._ZN6TDDraw21drawParticleTrianglesEP13HostGfxVertexPKN9JGeometry5TVec2IfEES6_mPKtmP10JUTTextureSA_mPK12HostGfxStagemh)  /* 188000 */
    . += 36;
    *(.text._ZN5Mario19checkKarikariDamageEv)  /* 1881a4 */
    . += 60;
    *(.text._ZN2MR19fillSilhouetteColorEv)  /* 188344 */
    *(.text._ZN5Mario8startBasEPKcbff)  /* 1883bc */
    . += 116;
    *(.text.__wrap__ZNK21AudSoundNameConverter10getSoundIDEPKcm)  /* 1884e4 */
    . += 8;
    *(.text._ZN11PlantMember7tryPushERKN9JGeometry5TVec3IfEEfl)  /* 1885d0 */
    . += 20;
    *(.text._ZNK13MatrixControl14getValueOrNoneEPKchPh)  /* 188770 */
    . += 4;
    *(.text.null_write)  /* 1887cc */
    . += 12;
    *(.text._ZNK20GalaxyStatusAccessor14isValidCoin100El)  /* 1887e0 */
    *(.text._ZN12_GLOBAL__N_1L12decodeVertexERKNS_8N3DShapeEPKhmR18HostGfxModelVertex)  /* 188850 */
    *(.text._ZNK15JAUStdSoundInfo11getCategoryE10JAISoundID)  /* 1891b0 */
    . += 8;
    *(.text._ZNK19ScenarioSelectScene4drawEv)  /* 1891c0 */
    *(.text._ZN7SeaGull17calcAndSetBaseMtxEv)  /* 1892e8 */
    *(.text._ZN14SegmentGravity9updateMtxERKN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEE)  /* 189360 */
    *(.text._ZN12_GLOBAL__N_1L18calcScreenPositionEPN9JGeometry5TVec2IfEERKNS0_5TVec3IfEERKNS0_10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEERKNS0_12TProjection3INS0_9TMatrix44INS0_10SMatrix44CIfEEEEEE)  /* 189490 */
    . += 40;
    *(.text._ZN26THPSimplePlayerStaticAudio13audioCallbackEl)  /* 189638 */
    . += 28;
    *(.text._ZN2MR13isPlayerSquatEv)  /* 189724 */
    *(.text._ZNK14NameObjAdaptor4drawEv)  /* 189728 */
    . += 24;
    *(.text._ZNK8JMapInfo17findElementBinaryEPKcS1_)  /* 189770 */
    *(.text._ZN10MarioActor23calcViewSilhouetteModelEv)  /* 1898a4 */
    . += 176;
    *(.text._ZN11ActorShadow19getShadowControllerEPK9LiveActorm)  /* 189b18 */
    *(.text._ZN8JUTVideo17waitRetraceIfNeedEv)  /* 189b20 */
    *(.text._ZNK14TriggerChecker13getOffTriggerEv)  /* 189b24 */
    *(.text.DCStoreRange)  /* 189b3c */
    . += 532;
    *(.text._ZN12JASTrackPort4initEv)  /* 189d54 */
    . += 48;
    *(.text._ZNK11MarioModule14isAnimationRunEPKc)  /* 189da8 */
    . += 280;
    *(.text._ZNK16NrvTsukidashikun21TsukidashikunNrvRelax7executeEP5Spine)  /* 189f4c */
    . = ALIGN(8192);
    *(.text._ZN10MarioActor14updateThrowingEv)  /* 18a000 */
    . += 44;
    *(.text._lseek_r)  /* 18a240 */
    *(.text._ZN5Mario12checkAllWallERKN9JGeometry5TVec3IfEEf)  /* 18a2d4 */
    . += 3476;
    *(.text._ZNK10WPadButton12testTriggerAEv)  /* 18c1a0 */
    *(.text._ZNK10WPadButton12testTriggerZEv)  /* 18c1b0 */
    . += 64;
    *(.text._ZN5Mario14callExtraTasksEm)  /* 18c200 */
    . += 20;
    *(.text._ZN12_GLOBAL__N_1L6lookUpEm)  /* 18c2e4 */
    . += 4;
    *(.text._ZN13CameraManGame28tryShiftToSwimOrWaterSurfaceEv)  /* 18c360 */
    . += 4;
    *(.text._ZN2MR16isSensorPressObjEPK9HitSensor)  /* 18c3f4 */
    *(.text._ZN14JPABaseEmitter4initEP17JPAEmitterManagerP11JPAResource)  /* 18c408 */
    . += 248;
    *(.text._ZN11PackunPetit12exeNonActiveEv)  /* 18c738 */
    . += 4;
    *(.text._ZN10MarioMeter19requestPlayerMovingEv)  /* 18c7a0 */
    . += 4;
    *(.text.__wrap__ZN2MR11StageEffect11getMovingSeEPKc)  /* 18c7c0 */
    . += 4;
    *(.text._ZN2MR29getCurrentRailPointArg1NoInitEPK9LiveActorPf)  /* 18c7e4 */
    . += 32;
    *(.text._ZN18CameraTargetHolder3setEPK10MarioActor)  /* 18c844 */
    *(.text._ZN5Mario20fixFrontVecByGravityEv)  /* 18c858 */
    *(.text._ZN14JPABaseEmitter11createChildEP15JPABaseParticle)  /* 18ca60 */
    . += 12;
    *(.text._ZN10MarioActor22updateBeeWingAnimationEv)  /* 18cb20 */
    . += 16;
    *(.text._ZN9StarPiece11tryGotJudgeEv)  /* 18cd40 */
    . = ALIGN(8192);
    *(.text._ZN2MR28calcVelocityRailMoveOnGroundEPN9JGeometry5TVec3IfEEPK9LiveActor)  /* 18e000 */
    . += 48;
    *(.text._ZN2MR17getPlayerTriggerBEv)  /* 18e104 */
    *(.text._ZN10MarioActor21updateControllerSwingEv)  /* 18e11c */
    . += 32;
    *(.text._ZN4nw4r3lyt12_GLOBAL__N_1L13GetRTTexCoordEPNS_4math4VEC2ERKNS0_4SizeES7_h.isra.0)  /* 18e24c */
    . += 32;
    *(.text._ZN9ItemBlock8calcAnimEv)  /* 18e360 */
    . += 8;
    *(.text.region.isra.0)  /* 18e3a4 */
    . += 240;
    *(.text._ZN12_GLOBAL__N_1L15makeTextureRoomEv)  /* 18e5ec */
    . += 4;
    *(.text.__libc_lock_release)  /* 18e660 */
    . += 112;
    *(.text._ZN8JASTrack15assignExtBufferEmP14JASSoundParams)  /* 18e6ec */
    *(.text._ZNK12_GLOBAL__N_132SaveDataBannerCreatorNoOperation7executeEP5Spine)  /* 18e6fc */
    . += 4;
    *(.text._ZN27MarioShadowProjmapMtxSetter6updateEv)  /* 18e704 */
    . += 24;
    *(.text._ZNK20GalaxyStatusAccessor25getAppearPowerStarObjNameEl)  /* 18e904 */
    . += 56;
    *(.text._ZN2MR8reinitGXEv)  /* 18e9a0 */
    . += 4;
    *(.text._ZN12CategoryList7drawXluEN2MR14DrawBufferTypeE)  /* 18e9a8 */
    *(.text.linearSpaceFree)  /* 18ea00 */
    . += 4;
    *(.text.__wrap__ZN21ParticleEmitterHolder28findAvailableParticleEmitterEv)  /* 18ea10 */
    . += 24;
    *(.text._ZN6TDDraw17setDirectCullModeEh)  /* 18ea74 */
    . += 4;
    *(.text._ZN15ScenarioStarter11exeRailMoveEv)  /* 18ea88 */
    . += 4;
    *(.text._ZN2MR10isNearZeroERKN9JGeometry5TVec3IfEEf)  /* 18ef40 */
    *(.text._ZN12CategoryList7executeEN2MR12CalcAnimTypeE)  /* 18efac */
    . += 2404;
    *(.text._ZN11BegomanBase17calcJointLocator1EPN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEERK19JointControllerInfo)  /* 18f968 */
    . += 28;
    *(.text._ZN11MarioAccess19getGroundingPolygonEm)  /* 18fb20 */
    . += 4;
    *(.text._ZN12MultiEmitter20createOneTimeEmitterEv)  /* 18fbc4 */
    *(.text._ZNK12ModelManager17getPlayingBckNameEv)  /* 18fc20 */
    *(.text._ZN9HitSensor18invalidateBySystemEv)  /* 18fc30 */
    . += 76;
    *(.text._ZN13EventFunction19getStageStateKeeperEv)  /* 18fce0 */
    . += 40;
    *(.text._ZNK5Mario16getAirGravityVecEv)  /* 18fd20 */
    . += 64;
    *(.text.hostDebugTrace)  /* 18fd80 */
    . += 8;
    *(.text._ZN25MirrorReflectionMtxSetter6updateEv)  /* 18fdd8 */
    . += 8;
    *(.text._ZN10RvlGXDelta11setAmbColorEmhhhh)  /* 18fe24 */
    . += 24;
    *(.text._ZN2MR23calcNerveEaseInOutValueEPK9LiveActorllff)  /* 18fed4 */
    . = ALIGN(8192);
    *(.text._ZN5Mario18checkVerticalPressEb.part.0)  /* 190000 */
    . += 272;
    *(.text._ZN15ActorAnimKeeper5startEPKc)  /* 1905e8 */
    . += 500;
    *(.text._ZN9BlackHole17calcAndSetBaseMtxEv)  /* 190a60 */
    *(.text._ZN2MR10getCamYdirEv)  /* 190b88 */
    . += 8;
    *(.text._ZN2MR10isExistBrkEPK9LiveActorPKc)  /* 190be8 */
    . += 48;
    *(.text._ZN2MR17attenuateVelocityEP9LiveActorf)  /* 190c80 */
    *(.text._ZNK7AreaObj14isValidSwitchAEv)  /* 190ca8 */
    *(.text._ZNK15StageSwitchCtrl14isValidSwitchAEv)  /* 190cb0 */
    *(.text.RecursiveLock_Unlock)  /* 190cc0 */
    *(.text._ZN12DemoFunction24isDemoPartActiveFunctionEPKc)  /* 190d14 */
    . += 4;
    *(.text._ZN20MultiEmitterCallBack17setSRTFromHostSRTEP14JPABaseEmitterRKNS_7FlagSRTEb)  /* 190d7c */
    . += 16;
    *(.text.__wrap__ZN5Mario12checkAllWallERKN9JGeometry5TVec3IfEEf)  /* 190fd0 */
    . += 16;
    *(.text._ZN6TDDraw10invProjectEPN9JGeometry5TVec3IfEERKS2_PA4_fPKfS9_b)  /* 191490 */
    . += 44;
    *(.text._ZN17StarPointerLayout11setPositionEv)  /* 191648 */
    . += 4;
    *(.text._ZN22AudBgmVolumeController6updateEv)  /* 19168c */
    . += 52;
    *(.text._ZN2MR30ProhibitSchedulerAndInterruptsC2Eb)  /* 191724 */
    *(.text._ZN12ModelManager8startBtpEPKc)  /* 191740 */
    . += 4;
    *(.text._ZN2MR10onCalcAnimEP9LiveActor)  /* 1917a0 */
    *(.text._ZN2MR14isValidSwitchAEPK9LiveActor)  /* 1917ac */
    *(.text._ZN2MR20resetAllCollisionMtxEP9LiveActor)  /* 1917bc */
    *(.text._ZN13MarioAnimator13closeCallbackEv)  /* 1918ac */
    *(.text._ZN2MR23isPlayerBindedBigBubbleEv)  /* 191934 */
    . += 40;
    *(.text._ZN5JAISeC2EP8JAISeMgrP19JAISoundStrategyMgrIS_Em)  /* 191984 */
    . += 36;
    *(.text._ZN16DesertMovingLand7controlEv)  /* 191a44 */
    *(.text._ZNK24NrvLavaHomeSeesawRotator12HostTypeStay7executeEP5Spine)  /* 191ad0 */
    . += 36;
    *(.text._ZN8JASTrack12setTempoRateEf)  /* 191b84 */
    . += 8;
    *(.text._ZN12TornadoMario7controlEv)  /* 191c28 */
    . += 12;
    *(.text._ZN2MR23testCorePadTriggerRightEl)  /* 191cc0 */
    . += 4;
    *(.text._ZNK8WipeRing9isWipeOutEv)  /* 191cd8 */
    *(.text._ZNK19NrvTalkBalloonShort23TalkBalloonShortNrvTalk7executeEP5Spine)  /* 191ce4 */
    *(.text.__wrap__ZN13SingleEmitter4linkEP15ParticleEmitter)  /* 191cec */
    . += 20;
    *(.text._ZN12ClipAreaDrop7controlEv)  /* 191d18 */
    *(.text._Z27J3DGetKeyFrameInterpolationIsEffP18J3DAnmKeyTableBasePT_)  /* 191da0 */
    . = ALIGN(8192);
    *(.text._ZN2MR14vecBlendSphereERKN9JGeometry5TVec3IfEES4_PS2_f)  /* 192000 */
    . += 44;
    *(.text._ZN11JPAResource7setCTevEP18JPAEmitterWorkData)  /* 1922d4 */
    . += 52;
    *(.text.__wrap__ZNK16KCollisionServer10checkArrowERKN9JGeometry5TVec3IfEES4_PfPhPmPP12KC_PrismDatam)  /* 1923d8 */
    . += 12;
    *(.text._ZN18CameraWonderPlanet4calcEv)  /* 192c74 */
    . += 168;
    *(.text._ZN11JPAResource5drawCEP18JPAEmitterWorkData)  /* 193328 */
    . += 104;
    *(.text.__wrap__Z25J3DPSCalcInverseTransposePA4_fPA3_f)  /* 193654 */
    *(.text._ZN11MarioAccess16isOnWaterSurfaceEv)  /* 193740 */
    . += 148;
    *(.text._ZN15TalkMessageCtrl9startTalkEv)  /* 193830 */
    *(.text._ZNK12_GLOBAL__N_127GameScenePauseControlNormal7executeEP5Spine)  /* 193840 */
    *(.text._ZNK15StageDataHolder25findPlacedStageDataHolderERK12JMapInfoIter)  /* 193884 */
    . += 12;
    *(.text._ZN16ClippingDirector8movementEv)  /* 193920 */
    *(.text._ZN2MR21resetTextureCacheSizeEv)  /* 19395c */
    . += 24;
    *(.text._ZN2MR25setTextBoxFormatRecursiveEP11LayoutActorPKcPKwz)  /* 193978 */
    . += 16;
    *(.text._ZN16AudSeStrategyMgr14deleteStrategyEP16JAISoundStrategyI5JAISeE)  /* 1939e8 */
    *(.text._ZN19ImageEffectDirector20setBloomNormalParamsEP15ImageEffectArea)  /* 193a28 */
    . += 36;
    *(.text._ZNK13MarioAnimator21isLandingAnimationRunEv)  /* 193ac0 */
    . += 1092;
    *(.text._ZN5Mario24writeBackPhyisicalVectorEv)  /* 19402c */
    . += 104;
    *(.text._ZN16CameraFixedPoint4calcEv)  /* 194b48 */
    . = ALIGN(8192);
    *(.text._vfprintf_r)  /* 196000 */
    *(.text._ZN5Mario19decideWalkAnimationEv)  /* 199554 */
    . = ALIGN(8192);
    *(.text._svfprintf_r)  /* 19a000 */
    . += 4;
    *(.text._ZNK12CameraFollow25getMagnitudeOfMovingRoundEv)  /* 19d460 */
    . += 8;
    *(.text._ZN25GameSystemSceneController9drawSceneEv)  /* 19d56c */
    . += 8;
    *(.text._ZN16AudSystemWrapper8movementEv)  /* 19d5e0 */
    *(.text._Z22rvlNativeClipTakeStatsRmS_S_S_S_Ry)  /* 19d5f8 */
    . += 28;
    *(.text._ZN10MarioActor18updateRasterScrollEv)  /* 19d920 */
    *(.text._ZN2MR15tryStartAllAnimEPK9LiveActorPKc)  /* 19d990 */
    . += 40;
    *(.text._ZN22CameraViewInterpolator20translateByRepulsionEv)  /* 19db20 */
    . += 16;
    *(.text._ZNK8RailPart15getNearestParamERKN9JGeometry5TVec3IfEEf)  /* 19dbc0 */
    . += 80;
    *(.text._ZNK4Rock17isInClippingRangeEv)  /* 19dca0 */
    . += 20;
    *(.text._ZNK9RailRider13isReachedGoalEv)  /* 19dd20 */
    . += 4;
    *(.text._ZN8Karikari13exeNoCalcWaitEv)  /* 19ddbc */
    . += 108;
    *(.text._ZN12_GLOBAL__N_1L12unitMatricesERKNS_9MatValuesE)  /* 19dea4 */
    . = ALIGN(8192);
    *(.text._ZN2MR24isBindedGroundDamageFireEPK9LiveActor)  /* 19e000 */
    . += 12;
    *(.text._ZN12JASSeqParser9cmdParamEEP8JASTrackPm)  /* 19e07c */
    . += 84;
    *(.text._Z15rvlNativePacketP14J3DShapePacketPK14ActorLightInfo)  /* 19e120 */
    . += 4;
    *(.text._ZN12_GLOBAL__N_1L12findSnapshotEPK8J3DModelt)  /* 19e12c */
    . += 24;
    *(.text._ZN11SensorGroup6removeEP9HitSensor)  /* 19e1e8 */
    . += 168;
    *(.text._ZN2MR14fillScreenAreaERKN9JGeometry5TVec2IsEES4_)  /* 19e2e8 */
    . += 8;
    *(.text._ZN14BeeFlowerHover7controlEv)  /* 19e514 */
    . += 12;
    *(.text._ZN13SysInfoWindow8movementEv)  /* 19e788 */
    . += 4;
    *(.text._ZN26CollisionCategorizedKeeper16removeFromGlobalEP14CollisionParts)  /* 19e7cc */
    . += 32;
    *(.text._ZN12_GLOBAL__N_1L9groupViewERKNS_11NativeModelEmmPA3_A4_Kf)  /* 19e860 */
    . += 4;
    *(.text.__getreent)  /* 19e9e4 */
    . += 48;
    *(.text._ZN2MR19getInterpolateValueEfff)  /* 19ea40 */
    . += 16;
    *(.text._ZN14NameObjAdaptor8calcAnimEv)  /* 19ea60 */
    . += 16;
    *(.text._ZNK11MarioModule9getStickPEv)  /* 19eaa0 */
    *(.text._ZNK5Mario15checkSliderModeEv)  /* 19eab0 */
    . += 16;
    *(.text._Z23JPADrawEmitterCallBackBP18JPAEmitterWorkData)  /* 19eae8 */
    *(.text._ZN6TDDraw12_GLOBAL__N_1L17setMaterialStagesER12HostGfxState)  /* 19eb14 */
    . += 40;
    *(.text._ZN15ActiveActorList15removeDeadActorEv)  /* 19eb84 */
    . += 28;
    *(.text._ZN12DemoExecutor8movementEv)  /* 19ec0c */
    *(.text._ZN12CameraShaker9setOffsetEv)  /* 19ecc0 */
    . += 8;
    *(.text._ZN12_GLOBAL__N_1L14getTextBoxPaneEP11LayoutActorPKc)  /* 19ed64 */
    . += 8;
    *(.text._ZN10SmallStone7controlEv)  /* 19ee04 */
    *(.text._ZN2MR11isWipeBlankEv)  /* 19ee40 */
    *(.text._ZN14DemoWipeKeeper11executeTypeEPK12DemoWipeInfo)  /* 19ee58 */
    *(.text._ZN2MR10blendAngleEfff)  /* 19eecc */
    . += 20;
    *(.text._ZN13LensFlareLine11controlAnimEv)  /* 19efe0 */
    . += 24;
    *(.text._ZN8J3DModel8viewCalcEv)  /* 19f060 */
    . += 16;
    *(.text._ZNK12_GLOBAL__N_121LensFlareModelNrvHide7executeEP5Spine)  /* 19f208 */
    . += 12;
    *(.text._ZN21JointControlDelegatorI8NPCActorE25calcJointMatrixAfterChildEPN9JGeometry10TPosition3INS2_9TMatrix34INS2_10SMatrix34CIfEEEEEERK19JointControllerInfo)  /* 19f240 */
    *(.text._ZNK7AreaObj11isOnSwitchAEv)  /* 19f2a0 */
    . += 4;
    *(.text._ZN5Mario21updateMorphResetTimerEv)  /* 19f2ac */
    . += 4;
    *(.text._ZN17MapPartsRailMover29setStateStopAtEndBeforeRotateEv)  /* 19f2e0 */
    . += 28;
    *(.text._ZN20ImageEffectStateImpl16StateBloomSimple12setThresholdEh)  /* 19f380 */
    . += 4;
    *(.text._ZN11MarioModule13stopAnimationEPKcS1_)  /* 19f3a0 */
    . += 40;
    *(.text._ZNK26WalkerStateBindStarPointer17tryStartPointBindEv)  /* 19f42c */
    . += 8;
    *(.text._ZN7WarpPod8movementEv)  /* 19f44c */
    *(.text._ZN9JAISeqMgr12freeDeadSeq_Ev)  /* 19f5e0 */
    . += 16;
    *(.text._ZN12MultiEmitter14setGlobalScaleERKN9JGeometry5TVec3IfEEl)  /* 19f66c */
    . += 12;
    *(.text._ZNK16SystemWipeHolder4drawEv)  /* 19f740 */
    . += 12;
    *(.text.C3D_StencilTest)  /* 19f7c4 */
    *(.text._ZN18JPAFieldConvection4calcEP18JPAEmitterWorkDataP13JPAFieldBlockP15JPABaseParticle)  /* 19f804 */
    . += 4;
    *(.text._ZN19NameObjCategoryList3addEP7NameObji)  /* 19f998 */
    *(.text._ZN14TerritoryMover15isReachedTargetEPK9LiveActorf)  /* 19f9c0 */
    . += 4;
    *(.text._ZN5Mario8stopWalkEv)  /* 19fa58 */
    . += 24;
    *(.text._ZNK25KameckBeamCollisionFilter14isInvalidPartsEPK14CollisionParts)  /* 19fb3c */
    . += 20;
    *(.text._ZNK13NrvMarioActor17MarioActorNrvWait7executeEP5Spine)  /* 19fbb0 */
    . += 12;
    *(.text._ZN2MR10isLoopRailEPK9LiveActor)  /* 19fbc4 */
    *(.text._ZN8ModelObj17calcAndSetBaseMtxEv)  /* 19fbcc */
    . += 20;
    *(.text._ZNK17ClippingActorInfo14isJudgedToClipEv)  /* 19fc14 */
    . += 88;
    *(.text._ZN10RumbleData10getPatternEPKc)  /* 19fcb8 */
    *(.text._ZNK11MarioModule15isPlayerModeBeeEv)  /* 19fd00 */
    . += 4;
    *(.text._ZNK22NrvFirePressureRadiate27FirePressureRadiateNrvRelax7executeEP5Spine)  /* 19fd20 */
    . += 4;
    *(.text._ZNK18ScenarioDataParser12makeAccessorEPKc)  /* 19fd2c */
    *(.text._ZN16GlobalGravityObj8movementEv)  /* 19fd9c */
    *(.text._ZNK13BrightObjBase9getCenterEv)  /* 19fda0 */
    . += 16;
    *(.text._ZNK4nw4r2ut14TextWriterBaseIwE15CalcStringWidthEPKwi)  /* 19fdc0 */
    . += 16;
    *(.text._ZN11FireBarBall12startClippedEv)  /* 19fe3c */
    . += 8;
    *(.text._ZN17PurpleCoinCounter13updateCounterEv)  /* 19fe6c */
    . = ALIGN(8192);
    *(.text._ZNK10MarioActor12getModelDataEv)  /* 1a0000 */
    . += 12;
    *(.text._ZNK9NrvKuribo15KuriboNrvWander7executeEP5Spine)  /* 1a0024 */
    . += 8;
    *(.text._ZN13J3DTexMtxInfo12setEffectMtxEPA4_f)  /* 1a00a8 */
    *(.text._ZN11MarioAccess10isOnGroundEm)  /* 1a0100 */
    . += 4;
    *(.text._ZNK13PlanetGravity27calcGravityFromMassPositionEPN9JGeometry5TVec3IfEEPfRKS2_S6_)  /* 1a0160 */
    . += 68;
    *(.text._Z8__cntlzwm)  /* 1a0264 */
    *(.text._ZN18CameraTargetHolder3setEP15CameraTargetObj)  /* 1a026c */
    *(.text._ZN9J3DTexMtx10calcTexMtxEPA4_Kf)  /* 1a0274 */
    . += 80;
    *(.text.hostGfxTextureCreate)  /* 1a056c */
    . += 44;
    *(.text._ZN12JAIStreamMgr4calcEv)  /* 1a0700 */
    . += 44;
    *(.text._ZN8BasaBasa7controlEv)  /* 1a0864 */
    . += 8;
    *(.text._ZNK15StarPointerBlur4drawEv)  /* 1a08c8 */
    . += 48;
    *(.text._ZN9StarPiece12startClippedEv)  /* 1a0914 */
    . += 16;
    *(.text._ZN12XanimePlayer21changeAnimationSimpleEP15J3DAnmTransform)  /* 1a0980 */
    . += 72;
    *(.text._ZNK11MarioModule10getCamDirYEv)  /* 1a0ae8 */
    . += 4;
    *(.text._ZN5Mario11setFrontVecERKN9JGeometry5TVec3IfEE)  /* 1a0af8 */
    . += 104;
    *(.text._ZNK12NrvUFOKinoko12HostTypeWait7executeEP5Spine)  /* 1a0cb8 */
    *(.text._ZN8JASTrack8setParamEmfm)  /* 1a0cbc */
    *(.text._ZN2MR10getCamXdirEv)  /* 1a0ce0 */
    . += 76;
    *(.text._ZN3Sky8calcAnimEv)  /* 1a0d84 */
    . += 20;
    *(.text._ZNK14DemoTimeKeeper29isExistSuspendFlagCurrentPartEv)  /* 1a0dd4 */
    *(.text._ZN11MarioModule9playSoundEPKcl)  /* 1a0de0 */
    . += 12;
    *(.text._ZNK24NrvBlueStarCupsulePlanet28BlueStarCupsulePlanetNrvWait7executeEP5Spine)  /* 1a0df8 */
    *(.text._ZN16GameDataFunction12hasPowerStarEPKcl)  /* 1a0e00 */
    . += 4;
    *(.text._ZN16DemoActionKeeper6updateEv)  /* 1a0e44 */
    . += 40;
    *(.text._ZNK20AstroChangeStageCube10isInVolumeERKN9JGeometry5TVec3IfEE)  /* 1a0ee0 */
    . += 24;
    *(.text._ZN13ScenarioTitle3endEv)  /* 1a0fb4 */
    *(.text._ZN2MR6isDeadEPK9LiveActor)  /* 1a0fc0 */
    *(.text._ZNK14SceneObjHolder6getObjEi)  /* 1a0fc8 */
    *(.text._Z7__fabsff)  /* 1a0fd0 */
    *(.text._ZN2MR13isHiddenModelEPK9LiveActor)  /* 1a0fd8 */
    *(.text._ZNK12ModelManager10getBckCtrlEv)  /* 1a0fe0 */
    *(.text._ZN17AudAnmSoundObject6updateEf)  /* 1a0fec */
    *(.text._ZN5Mario10inputStickEv)  /* 1a1000 */
    . += 176;
    *(.text._Z25rvlNativeProjectionScaleYv)  /* 1a1450 */
    . += 32;
    *(.text._ZNK21GameEventFlagAccessor7getNameEv)  /* 1a14a0 */
    *(.text.C3D_FrameBufClear)  /* 1a14ac */
    . += 20;
    *(.text._ZN9JASDriver9updateDSPEv)  /* 1a1588 */
    . += 112;
    *(.text._ZN2MR21getCurrentStartZoneIdEv)  /* 1a16ec */
    *(.text._ZN2MR17forceDeleteEffectEP9LiveActorPKc)  /* 1a16fc */
    *(.text._ZN14AudSoundObject20startLevelSoundParamEPKcll)  /* 1a1704 */
    . += 56;
    *(.text._ZN2MR37executeRequirementDisconnectDrawDelayEv)  /* 1a1780 */
    . += 8;
    *(.text._ZN10MarioActor10updateHandEv)  /* 1a1808 */
    *(.text._ZN17SideSpikeMoveStep7controlEv)  /* 1a19d0 */
    . += 52;
    *(.text._ZNK5Mario11getWallNormEv)  /* 1a1a20 */
    *(.text._ZN10JASPortCmd14execAllCommandEv)  /* 1a1aa8 */
    . += 16;
    *(.text._ZN10XanimeCore21calcScaleBlendSpecialEv)  /* 1a1b0c */
    . += 32;
    *(.text._ZN2MR8turnQuatEPN9JGeometry6TQuat4IfEERKS2_RKNS0_5TVec3IfEES9_f)  /* 1a1bc0 */
    . = ALIGN(8192);
    *(.text._ZN15AudRhythmHolder8movementEv)  /* 1a2000 */
    *(.text._ZNK14CubeCameraArea10isInVolumeERKN9JGeometry5TVec3IfEE)  /* 1a2020 */
    . += 4;
    *(.text._ZNK10MarioActor15getGravityRatioEv)  /* 1a2048 */
    . += 12;
    *(.text._ZN5Mario13retainMoveDirEffPN9JGeometry5TVec3IfEE)  /* 1a205c */
    . += 8;
    *(.text._ZNK10MarioActor20getNearestJumpTargetEv)  /* 1a2380 */
    . += 44;
    *(.text._ZN8Meramera12tryPointBindEv)  /* 1a2524 */
    *(.text._ZN12_GLOBAL__N_1L10validImageEmmmm)  /* 1a26a8 */
    . += 20;
    *(.text.__wrap__ZNK10AreaObjMgr7find_inERKN9JGeometry5TVec3IfEE)  /* 1a2740 */
    . += 12;
    *(.text._ZN2MR14validateShadowEP9LiveActorPKc)  /* 1a2c74 */
    . += 16;
    *(.text._ZN23MessageEditorMessageTagC2EPKN4nw4r2ut12PrintContextIwEE)  /* 1a2ccc */
    . += 8;
    *(.text._ZNK15TalkMessageInfo10isNullTalkEv)  /* 1a2ce0 */
    *(.text._ZN2MR13calcNerveRateEPK9LiveActorll)  /* 1a2cf4 */
    . += 44;
    *(.text._ZN15CameraLocalUtil11recalcUpVecEPN9JGeometry5TVec3IfEERKS2_)  /* 1a2d80 */
    . += 44;
    *(.text._ZN2MR19isExistEffectKeeperEPK9LiveActor)  /* 1a2dec */
    . += 4;
    *(.text._ZN2MR3modEff)  /* 1a2e00 */
    . += 4;
    *(.text._ZNK8RailPart12calcVelocityEPN9JGeometry5TVec3IfEEf)  /* 1a2e08 */
    . += 4;
    *(.text._ZN2MR22followRailPoseOnGroundEP8NPCActorPK9LiveActorf)  /* 1a2e3c */
    . += 24;
    *(.text._ZN16AudSystemWrapper12updateRhythmEv)  /* 1a2f84 */
    *(.text._ZN21StopSceneDelayRequest8movementEv)  /* 1a2f94 */
    . += 76;
    *(.text._ZN2MR18tryRumblePadMiddleEPKvl)  /* 1a3000 */
    . += 64;
    *(.text._ZN2MR27setStarPointerDrawSyncTokenEv)  /* 1a3068 */
    . += 4;
    *(.text._ZN16StarPointerPeekZ16setDrawSyncTokenEv)  /* 1a30b4 */
    . += 20;
    *(.text._ZN5Mario10clearSlopeEv)  /* 1a3180 */
    *(.text._ZN2MR17setRailCoordSpeedEP9LiveActorf)  /* 1a31f4 */
    . += 60;
    *(.text._ZNK11WireGravity20calcOwnGravityVectorEPN9JGeometry5TVec3IfEEPfRKS2_)  /* 1a3254 */
    . += 152;
    *(.text.OSUnlockMutex)  /* 1a3444 */
    . += 32;
    *(.text._ZN20MultiEmitterCallBack10setHostSRTEPKN9JGeometry5TVec3IfEES4_S4_)  /* 1a350c */
    . += 4;
    *(.text._ZNK12NrvBlackHole16BlackHoleNrvWait7executeEP5Spine)  /* 1a3524 */
    *(.text._ZN9BlackHole7exeWaitEv)  /* 1a352c */
    *(.text._ZN7FireBar15updateHitSensorEP9HitSensor)  /* 1a35f4 */
    . += 48;
    *(.text._ZN2MR20startAnimAtFirstStepEP11LayoutActorPKcm)  /* 1a3818 */
    . += 8;
    *(.text._Z17rvlNativeSetDeltaPK10RvlGXDelta)  /* 1a3880 */
    *(.text._ZN2MR17requestPointLightEPK9LiveActorN9JGeometry5TVec3IfEE6Color8fl)  /* 1a38a4 */
    . += 244;
    *(.text._ZN16JAUSoundAnimator17modifySoundParamsEP14JASSoundParamsPK22JAUSoundAnimationSoundf)  /* 1a3a00 */
    . += 36;
    *(.text._ZN15CameraLocalUtil14setFrontOffsetEP6Cameraf)  /* 1a3ac4 */
    *(.text._ZN15CameraLocalUtil7setRollEP6Cameraf)  /* 1a3ad0 */
    . += 36;
    *(.text.strcpy)  /* 1a3b00 */
    . += 16;
    *(.text._ZN9Collision20checkStrikeLineToMapERKN9JGeometry5TVec3IfEES4_lPK24CollisionPartsFilterBasePK18TriangleFilterBase)  /* 1a3c00 */
    . += 24;
    *(.text._ZN16DemoPlayerKeeper6updateEv)  /* 1a3c60 */
    . += 16;
    *(.text._ZN14LensFlareModel7controlEv)  /* 1a3ce4 */
    *(.text._ZN16AudCameraWatcher16playAtmosphereSEEv)  /* 1a3cf0 */
    . += 20;
    *(.text._ZN2MR11isOnSwitchBEPK9LiveActor)  /* 1a3d60 */
    *(.text._ZN8JASTrack9writePortEmt)  /* 1a3d68 */
    . += 104;
    *(.text._ZN14J3DPEBlockFull6getFogEv)  /* 1a3e08 */
    *(.text.newOp)  /* 1a3e10 */
    . = ALIGN(8192);
    *(.text._ZN21LavaHomeSeesawRotator18updateRestoreForceEv)  /* 1a4000 */
    . += 4;
    *(.text._ZNK15J3DAnmTevRegKey14getTevKonstRegEtP8_GXColor)  /* 1a40e8 */
    . += 80;
    *(.text._ZN13HanachanParts14receiveMsgPushEP9HitSensorS1_)  /* 1a43f4 */
    . += 336;
    *(.text._ZN5Mario8setTransERKN9JGeometry5TVec3IfEEPKc)  /* 1a46c0 */
    . += 24;
    *(.text._ZN6JPA3DS9beginDrawEv)  /* 1a47ac */
    *(.text._ZN18CustomTagProcessor15exePictureGroupEPN4nw4r2ut4RectERK23MessageEditorMessageTagPNS1_12PrintContextIwEE)  /* 1a4828 */
    . += 52;
    *(.text._ZNK9RailRider6isLoopEv)  /* 1a4984 */
    . += 12;
    *(.text._ZN13SceneFunction30executeDrawBufferListNormalOpaEv)  /* 1a499c */
    *(.text._ZN6TDDraw18setDirectAlphaTestEhh)  /* 1a4a20 */
    *(.text._ZN4nw4r2ut10CharWriter7SetupGXEv)  /* 1a4a3c */
    . += 36;
    *(.text._ZN6TDDraw20particleVertexToClipERKN9JGeometry5TVec3IfEER13HostGfxVertexm)  /* 1a4a84 */
    *(.text._ZN2MR5isNanERKN9JGeometry5TVec3IfEE)  /* 1a4ba0 */
    . += 28;
    *(.text._ZN11WPadHVSwing6updateEv)  /* 1a4c04 */
    . += 40;
    *(.text._ZN15JAISoundHandles16getHandleSoundIDE10JAISoundID)  /* 1a4ca0 */
    . += 12;
    *(.text.LightLock_Unlock)  /* 1a4d00 */
    . += 4;
    *(.text._ZNK13ClippingJudge19isJudgedToClipActorERKN9JGeometry5TVec3IfEEflPh)  /* 1a4d44 */
    . += 92;
    *(.text._ZN14CameraDirector8endEventElPKcbl)  /* 1a4e78 */
    . += 24;
    *(.text._ZN2MR16getClippingJudgeEv)  /* 1a5040 */
    *(.text._ZNK5Nerve12executeOnEndEP5Spine)  /* 1a5050 */
    *(.text._ZN2MR9getAspectEv)  /* 1a5054 */
    . += 32;
    *(.text._ZN5Mario16updateGroundInfoEv)  /* 1a50a4 */
    . += 24;
    *(.text._ZNK13PlanetGravity17isInRangeDistanceEf)  /* 1a53cc */
    . += 96;
    *(.text._ZNK19NrvTamakoroTutorial16HostTypeNrvFirst7executeEP5Spine)  /* 1a5460 */
    *(.text._ZN14PunchingKinoko7exeWaitEv)  /* 1a5468 */
    . += 48;
    *(.text._ZN4nw4r3lyt4Pane12CalculateMtxERKNS0_8DrawInfoE)  /* 1a5660 */
    *(.text._ZN17MainLoopFramework5endGXEv)  /* 1a58b0 */
    . += 24;
    *(.text._ZN17JASGenericMemPool4freeEPvm)  /* 1a59a8 */
    . += 8;
    *(.text._ZN11ModelHolder9updateMtxEPA4_f)  /* 1a59d4 */
    . += 8;
    *(.text._ZN9PlanetMap7controlEv)  /* 1a5a24 */
    *(.text._ZN15CameraShakeTask8movementEv)  /* 1a5a2c */
    . += 8;
    *(.text._ZNK11OceanSphere9isInWaterERKN9JGeometry5TVec3IfEE)  /* 1a5a90 */
    . += 48;
    *(.text._ZN2MR9isSameMtxEPA4_fS1_)  /* 1a5b04 */
    . += 4;
    *(.text._ZN12MultiEmitter20createForeverEmitterEv)  /* 1a5b40 */
    . += 4;
    *(.text._ZN4nw4r2ut10CharWriter5PrintEt)  /* 1a5ba0 */
    . += 24;
    *(.text._ZN2MR17isPlayerInAreaObjEPKc)  /* 1a5c5c */
    . += 24;
    *(.text._ZNK15NrvShootingStar22HostTypeNrvPreShooting7executeEP5Spine)  /* 1a5c90 */
    . += 8;
    *(.text._ZN12_GLOBAL__N_1L11findIndexedEPKvS1_S1_mmm)  /* 1a5ca0 */
    . += 248;
    *(.text._ZN8PunchBox7controlEv)  /* 1a5e88 */
    . += 8;
    *(.text._ZN2MR24connectToDrawTemporarilyEP7NameObj)  /* 1a5ec8 */
    . = ALIGN(8192);
    *(.text._ZN10MarioActor10doPressingEv)  /* 1a6000 */
    . += 216;
    *(.text._ZN5Mario14checkHeadPointEv)  /* 1a62d8 */
    *(.text._ZN14StarPieceGroup7controlEv)  /* 1a6ac0 */
    . += 20;
    *(.text._ZN6JPA3DS15callDisplayListEPKh)  /* 1a6b28 */
    . += 560;
    *(.text._ZNK10MarioActor21getHighPriorityTargetEv.part.0)  /* 1a70a4 */
    . += 40;
    *(.text._ZN21GameSceneLayoutHolder25requestForceAppearHPMeterEv)  /* 1a7174 */
    . += 4;
    *(.text._ZN10MarioActor13isUnderTargetEP9HitSensor)  /* 1a7180 */
    . += 12;
    *(.text._ZN11SpaceCocoon8calcAnimEv)  /* 1a723c */
    *(.text._ZN6Kuribo12exeNonActiveEv)  /* 1a7284 */
    . += 12;
    *(.text._ZN2MR15getPlayerStickXEv)  /* 1a7304 */
    *(.text._ZN5Mario11calcMoveDirEffPN9JGeometry5TVec3IfEEb)  /* 1a7330 */
    . += 20;
    *(.text._ZN3Air6exeOutEv)  /* 1a772c */
    . += 56;
    *(.text._ZN10MarioActor16cylinderHitCheckEPK9HitSensorPN9JGeometry5TVec3IfEE)  /* 1a7868 */
    *(.text._ZN12EffectKeeper15updateFloorCodeEv)  /* 1a7c20 */
    . += 44;
    *(.text._ZN15ClipFieldSwitch7controlEv)  /* 1a7cc4 */
    . += 52;
    *(.text._Z17JPAGetYZRotateMtxssPA4_f)  /* 1a7da0 */
    . += 20;
    *(.text._ZN15CameraTargetMtx18invalidateLastMoveEv)  /* 1a7e34 */
    . += 4;
    *(.text._ZNK4nw4r3lyt13AnimTransform10IsLoopDataEv)  /* 1a7e44 */
    . += 8;
    *(.text._ZNK14BezierRailPart8getParamEf)  /* 1a7e60 */
    . += 208;
    *(.text._ZNK16GalaxySelectInfo4drawEv)  /* 1a8010 */
    . += 12;
    *(.text._ZN12_GLOBAL__N_1L11uploadGroupERNS_11NativeModelEmmRPNS_6UploadEm)  /* 1a804c */
    . = ALIGN(8192);
    *(.text._ZN12TornadoMario9hideForceEv)  /* 1aa000 */
    . += 16;
    *(.text._ZN11GravityInfo4initEv)  /* 1aa04c */
    . += 8;
    *(.text._ZN11MarioModule10checkSquatEb)  /* 1aa078 */
    *(.text._ZN2MR12getLightCtrlEPK9LiveActor)  /* 1aa12c */
    *(.text._ZNK10MarioActor12drawIndirectEv)  /* 1aa134 */
    . += 4;
    *(.text._ZNK19NrvGravityLightRoad23GravityLightRoadNrvWait7executeEP5Spine)  /* 1aa200 */
    . += 16;
    *(.text._ZN23SkeletalFishRailControl6updateEv)  /* 1aa23c */
    . += 36;
    *(.text._ZN13SceneFunction18executeDrawListXluEv)  /* 1aa430 */
    *(.text._ZN4nw4r3lyt12_GLOBAL__N_1L13GetLBTexCoordEPNS_4math4VEC2ERKNS0_4SizeES7_h.isra.0)  /* 1aa480 */
    . += 56;
    *(.text._ZN6TDDraw16loadDirectPosMtxEPA4_Kfm)  /* 1aa5b0 */
    . += 12;
    *(.text._Z29rvlNativeDrawSimpleModelSlotsP12J3DModelDataPA4_KfPKS3_RK12HostGfxStatem)  /* 1aa5d0 */
    *(.text._ZN10MarioActor18trySetLockOnTargetEP9HitSensor)  /* 1aa960 */
    . += 4;
    *(.text.C3Di_BufInfoBind)  /* 1aaaa0 */
    *(.text._ZNK8Tamakoro18isGroundMomentBallEv)  /* 1aaae8 */
    . += 40;
    *(.text._ZNK21GameEventFlagAccessor13getGalaxyNameEv)  /* 1aab60 */
    . += 4;
    *(.text.loadEntry)  /* 1aab70 */
    . += 8;
    *(.text._ZN2MR25requestForceAppearHPMeterEv)  /* 1aad10 */
    . += 36;
    *(.text._ZNK20NrvMapPartsRailMover30HostTypeStopAtPointAfterRotate7executeEP5Spine)  /* 1aad44 */
    *(.text._ZNK20NrvMechanicKoopaMini15HostTypeNrvWait7executeEP5Spine)  /* 1aad4c */
    *(.text._ZN9AirBubble7exeMoveEv)  /* 1aad54 */
    . += 4;
    *(.text.drawElements)  /* 1aaef8 */
    . += 12;
    *(.text._ZN9GameScene24notifyEndScenarioStarterEv)  /* 1aaf98 */
    *(.text._ZN16OceanWaveFloater17calcAndSetBaseMtxEv)  /* 1aafa4 */
    . += 260;
    *(.text._ZN5Mario14isActiveTaskIDEm)  /* 1ab1e0 */
    . += 64;
    *(.text._Z16JPADrawBillboardP18JPAEmitterWorkDataP15JPABaseParticle)  /* 1ab284 */
    . += 84;
    *(.text._ZNK11SpaceCocoon9drawPlaneEffff6Color8S0_ff)  /* 1ab398 */
    . += 28;
    *(.text._ZN12CameraFollow12calcIdealPosEv)  /* 1ab500 */
    . += 76;
    *(.text._ZNK6Teresa18canSearchLightDeadEv)  /* 1ab870 */
    . += 88;
    *(.text._ZN2MR16updateActorStateEP9LiveActorP23ActorStateBaseInterface)  /* 1ab980 */
    . += 8;
    *(.text._ZN2MR18setEffectBaseScaleEP9LiveActorPKcf)  /* 1aba40 */
    *(.text._ZN12MultiEmitter13deleteEmitterEv)  /* 1aba64 */
    . += 52;
    *(.text._ZN2MR15getWaterAreaObjEP9WaterInfoRKN9JGeometry5TVec3IfEE)  /* 1abaec */
    . += 4;
    *(.text._ZN2MR9isInWaterERKN9JGeometry5TVec3IfEE)  /* 1abb38 */
    . += 20;
    *(.text._ZNK17NrvStarPieceGroup15HostTypeNrvFlow7executeEP5Spine)  /* 1abb74 */
    . += 8;
    *(.text._ZN12AstroDomeSky17calcAndSetBaseMtxEv)  /* 1abb84 */
    . += 4;
    *(.text._ZN10MarioActor11initForJumpEv)  /* 1abc2c */
    *(.text._ZN2MR15getRandomVectorEPN9JGeometry5TVec3IfEEf)  /* 1abc3c */
    . += 16;
    *(.text._ZN16HeatHazeDirector8movementEv)  /* 1abcfc */
    . += 76;
    *(.text._ZN9ItemBlock7controlEv)  /* 1abde0 */
    *(.text._ZN15CameraLocalUtil8setUpVecEP9CameraManRKN9JGeometry5TVec3IfEE)  /* 1abe60 */
    . += 4;
    *(.text.__wrap_GPUCMD_Add)  /* 1abe84 */
    . = ALIGN(8192);
    *(.text._ZN2MR23isStarPointerPointing1PEPK9LiveActorPKcbb)  /* 1ac000 */
    . += 32;
    *(.text._ZN9JGeometry9TMatrix34INS_10SMatrix34CIfEEE6concatERKS2_S5_)  /* 1ac0c8 */
    . += 92;
    *(.text._ZN18AirBubbleGenerator7controlEv)  /* 1ac25c */
    . += 4;
    *(.text._ZNK13HanachanParts16getCommonGravityEv)  /* 1ac264 */
    . += 36;
    *(.text.__syscall_getreent)  /* 1ac320 */
    . += 48;
    *(.text._ZN8JAISound30increasePrepareCount_JAISound_Ev)  /* 1ac380 */
    *(.text._ZN2MR38isGalaxyBlackCometAppearInCurrentStageEv)  /* 1ac3ac */
    . += 12;
    *(.text._ZN14PunchingKinoko7controlEv)  /* 1ac3c4 */
    . += 28;
    *(.text.LightSemaphore_Release)  /* 1ac440 */
    *(.text._ZNK10MarioActor15drawScreenBlendEv)  /* 1ac4a4 */
    . += 24;
    *(.text._ZN2MR27turnDirectionToPlayerDegreeEPK9LiveActorPN9JGeometry5TVec3IfEEf)  /* 1ac728 */
    . += 12;
    *(.text.atan2f)  /* 1ac7d4 */
    *(.text._ZNK8NrvKaron18HostTypeNrvFixWait7executeEP5Spine)  /* 1ac7d8 */
    . += 20;
    *(.text._ZN10GameSystem6updateEv)  /* 1ac7f4 */
    . += 12;
    *(.text._ZN14JASAudioThread11DSPCallbackEPv)  /* 1ac920 */
    *(.text._ZN24J3DMtxCalcJ3DSysInitMaya4initERK3VecRA3_A4_Kf)  /* 1ac97c */
    . += 84;
    *(.text._ZN13MarioAnimator17isMirrorAnimationEv.part.0)  /* 1aca24 */
    . += 28;
    *(.text._ZN2MR11getJointMtxEPK9LiveActorPKc)  /* 1acc10 */
    . += 40;
    *(.text._ZNK8JMapInfo12getValueFastEiiPPKc)  /* 1acc80 */
    . += 32;
    *(.text.hostPerfDetail)  /* 1accf0 */
    . += 24;
    *(.text._ZNK8WipeRing8isWipeInEv)  /* 1acd38 */
    . += 32;
    *(.text._ZNK6Kuribo17isEnablePointBindEv)  /* 1acd64 */
    . += 44;
    *(.text._ZN6Butler7controlEv)  /* 1acdf0 */
    . += 232;
    *(.text._ZNK10MarioActor13isRequestJumpEv)  /* 1ad008 */
    *(.text._ZN2MR28disconnectToSceneTemporarilyEP7NameObj)  /* 1ad044 */
    . += 20;
    *(.text._ZNK11NrvBasaBasa20BasaBasaNrvQuickTurn7executeEP5Spine)  /* 1ad0cc */
    . += 16;
    *(.text._ZN2MR11calcRotateYEff)  /* 1ad0e4 */
    . += 68;
    *(.text._ZN13ScenarioTitle6exeEndEv)  /* 1ad178 */
    *(.text._ZN12_GLOBAL__N_1L10drawPointsERKN9JGeometry5TVec3IfEES4_S4_fffff6Color8S5_fff)  /* 1ad1cc */
    . += 64;
    *(.text.fabsf)  /* 1ad300 */
    . += 24;
    *(.text._ZN12CameraShaker13shakeVerticalENS_20ESinglyVerticalPowerE)  /* 1ad328 */
    . += 16;
    *(.text._Z21JPACalcScaleAnmNormalP18JPAEmitterWorkDataP15JPABaseParticle)  /* 1ad364 */
    *(.text._ZN11JPAResource6calc_pEP18JPAEmitterWorkDataP15JPABaseParticle)  /* 1ad370 */
    . += 44;
    *(.text._ZN13HashSortTable6searchEPKcPm)  /* 1ad3e8 */
    . += 48;
    *(.text._ZN8Kabokuri7exeWalkEv)  /* 1ad44c */
    *(.text.C3D_GetDrawingTime)  /* 1ad4ec */
    . += 20;
    *(.text.vramMemAlignAt)  /* 1ad518 */
    . += 16;
    *(.text._ZN6JPA3DS8setModesEmm)  /* 1ad770 */
    . += 12;
    *(.text._ZN5Unizo7exeWaitEv)  /* 1ad80c */
    . += 36;
    *(.text._ZNK14BezierRailPart15getNearestParamERKN9JGeometry5TVec3IfEEf)  /* 1ad904 */
    . += 44;
    *(.text._ZN2MR9makeMtxTREPA4_fffffff)  /* 1ada20 */
    *(.text._ZNK10MarioActor17selectRebindTimerEPK9HitSensor)  /* 1adc28 */
    *(.text._ZN6Kuribo7tryDeadEv)  /* 1adc3c */
    . += 24;
    *(.text._ZN2MR15startLevelSoundEPK9LiveActor10JAISoundIDlll)  /* 1add18 */
    *(.text._ZNK25GameDataTemporaryInGalaxy15getStarPieceNumEv)  /* 1ade00 */
    . += 8;
    *(.text._ZN10TripodBoss7controlEv)  /* 1ade24 */
    *(.text.__cxa_guard_release)  /* 1adee8 */
    . = ALIGN(8192);
    *(.text._ZN5Mario18checkGroundOnSlopeEv)  /* 1ae000 */
    . += 156;
    *(.text._ZN2MR25setTextBoxNumberRecursiveEP11LayoutActorPKcl)  /* 1ae76c */
    . += 12;
    *(.text._ZN2MR24calcRailDirectionAtCoordEPN9JGeometry5TVec3IfEEPK9LiveActorf)  /* 1ae788 */
    . += 16;
    *(.text._ZNK9OceanRing8getPointEii)  /* 1ae7a8 */
    . += 28;
    *(.text._ZN21ActorPadAndCameraCtrl18updatePadAndCameraEPK25ActorPadAndCameraCtrlInfo)  /* 1ae7d8 */
    . += 12;
    *(.text._ZN12GravityLight7controlEv)  /* 1ae8a0 */
    . += 28;
    *(.text._ZN5Mario21fixFrontVecFromUpSideEv)  /* 1aea64 */
    *(.text._ZN14AudSoundObject16setMapCodeToPortEP14JAISoundHandle10JAISoundID)  /* 1aeb00 */
    . += 32;
    *(.text._ZN2MR18setAudioEffectTypeEll)  /* 1aec30 */
    *(.text._ZN15ParticleEmitter4initEt)  /* 1aec60 */
    *(.text._ZN2MR22isMessageEditorNextTagEPKw)  /* 1aec7c */
    . += 8;
    *(.text._ZNK10WPadButton13testTriggerUpEv)  /* 1aeca0 */
    *(.text._ZNK20GameDataPlayerStatus13getPlayerLeftEv)  /* 1aecb0 */
    *(.text._ZN16MultiEventCamera6updateEv)  /* 1aecc0 */
    . += 28;
    *(.text._ZNK13NrvDeadLeaves17DeadLeavesNrvWait7executeEP5Spine)  /* 1aed50 */
    . += 28;
    *(.text._ZN2MR42isPowerStarGreenInCurrentStageWithDeclarerEPKcl)  /* 1aed70 */
    . += 4;
    *(.text._ZN21BlueStarCupsulePlanet10endClippedEv)  /* 1aed78 */
    . += 40;
    *(.text._ZN19GameSystemObjHolder19drawBeforeEndRenderEv)  /* 1aedc0 */
    . += 180;
    *(.text._ZNK16NrvPenguinMaster20PenguinMasterNrvWait7executeEP5Spine)  /* 1aee84 */
    *(.text._ZNK12ScenarioData14getScenarioNumEv)  /* 1aeea8 */
    . += 60;
    *(.text._ZN11JPAResource14calcWorkData_dEP18JPAEmitterWorkData)  /* 1aef64 */
    *(.text._Z23JPADrawParticleCallBackP18JPAEmitterWorkDataP15JPABaseParticle)  /* 1aeff8 */
    . += 108;
    *(.text._ZN10MarioActor8update2DEv)  /* 1af0a4 */
    . += 8;
    *(.text._ZN10JSUPtrLinkC2EPv)  /* 1af180 */
    . += 8;
    *(.text._ZN5Mario15cancelSquatModeEv)  /* 1af19c */
    *(.text._ZN2MR9normalizeEfff)  /* 1af1ac */
    . += 28;
    *(.text._ZNK10MarioActor19isFixJumpRushSensorEPK9HitSensor)  /* 1af240 */
    . += 44;
    *(.text._ZN9EyeBeamer7controlEv)  /* 1af2a4 */
    *(.text._ZN5Mario13calcShadowDirERKN9JGeometry5TVec3IfEEPS2_)  /* 1af2e0 */
    *(.text.hostFileRead)  /* 1af428 */
    *(.text._ZN18AudRhythmSeqParser11execNoteOffEP8JASTrackm)  /* 1af6d0 */
    . += 32;
    *(.text._ZN25GameSystemSceneController11updateSceneEv)  /* 1af7c0 */
    . += 72;
    *(.text._ZN6Rabbit7exeTalkEv)  /* 1af8a4 */
    *(.text._ZNK6Teresa6isShayEv)  /* 1af954 */
    . += 112;
    *(.text._ZN20ScenarioDataFunction21getScenarioDataParserEv)  /* 1afa68 */
    *(.text._ZN15CameraLocalUtil15getGlobalOffsetEPK6Camera)  /* 1afa80 */
    . += 4;
    *(.text._ZN14CameraManEvent13setExtraParamEv)  /* 1afa90 */
    . += 4;
    *(.text._ZN7CocoNut17calcAndSetBaseMtxEv)  /* 1afb60 */
    . += 24;
    *(.text._ZN18AudGenericAudible_ILi4E24JAUDopplerAudibleChannel23JAUDopplerAudibleAbsPosE14getOuterParamsEi)  /* 1afccc */
    . += 12;
    *(.text.DSPReadMailFromDSP)  /* 1afce4 */
    . += 28;
    *(.text._ZN13BrightObjBase7endReadEv)  /* 1afd20 */
    . += 4;
    *(.text._ZN2MR13onDiffFlagBtpEPmPK16J3DAnmTexPatternPKc)  /* 1afd44 */
    *(.text._ZN9ChipGroup8movementEv)  /* 1afd98 */
    . += 4;
    *(.text._ZN2MR15startLevelSoundEPK9LiveActorPKclll)  /* 1afe60 */
    . += 4;
    *(.text._ZN15StageSwitchCtrl9onSwitchAEv)  /* 1aff34 */
    . = ALIGN(8192);
    *(.text._ZN5Mario13setGroundNormERKN9JGeometry5TVec3IfEE)  /* 1b0000 */
    . += 4;
    *(.text._ZN4nw4r2ut10CharWriter10PrintGlyphEfffRKNS0_5GlyphE)  /* 1b00b0 */
    *(.text._ZN8JUTVideo15postRetraceProcEm)  /* 1b05a0 */
    *(.text._ZNK15BigBubbleDrawer9setUpDrawEv)  /* 1b05e4 */
    . += 16;
    *(.text._ZN2MR20getMirrorModelTexMtxEv)  /* 1b0790 */
    . += 64;
    *(.text._ZN13CameraContext7setFovyEf)  /* 1b07e0 */
    . += 4;
    *(.text.tanf)  /* 1b07ec */
    *(.text._ZN14CameraDirector14calcSubjectiveEv)  /* 1b085c */
    *(.text._Z17JPARegistAlphaEnvP18JPAEmitterWorkDataP15JPABaseParticle)  /* 1b0fec */
    . += 8;
    *(.text._ZN12_GLOBAL__N_1L10dirTypePosEPK18JPAEmitterWorkDataPK15JPABaseParticlePN9JGeometry5TVec3IfEE)  /* 1b10e0 */
    *(.text._ZNK7HitInfo19isCollisionAtCornerEv)  /* 1b10fc */
    *(.text._ZN6JPA3DS3endEv)  /* 1b1114 */
    . += 16;
    *(.text._ZN10MarioMeter12setLifeCountEl)  /* 1b1144 */
    . += 20;
    *(.text._ZN8Meramera7exeWaitEv)  /* 1b1174 */
    . += 76;
    *(.text._ZN4nw4r2ut14TextWriterBaseIwE18CalcStringRectImplEPNS0_4RectEPKwi)  /* 1b134c */
    . += 36;
    *(.text._ZN13CollisionCode12getFloorCodeERK12JMapInfoIter)  /* 1b1440 */
    *(.text._ZN9FloorCode7getCodeEPK8Triangle)  /* 1b1450 */
    . += 4;
    *(.text.recordArena)  /* 1b1484 */
    *(.text._ZN5Koopa7controlEv)  /* 1b17d8 */
    . += 12;
    *(.text._Z15nw4cGamePrepare10JAISoundIDP10JAISeqData)  /* 1b1808 */
    . += 40;
    *(.text._ZN5Mario13updatePostureEPA4_f)  /* 1b18a4 */
    . += 36;
    *(.text._ZN6Binder23obtainMomentFixReactionEP7HitInfomPN9JGeometry5TVec3IfEEm)  /* 1b1934 */
    . += 12;
    *(.text._Z19rvlNativePointLightv)  /* 1b1ae4 */
    . += 8;
    *(.text._ZN14GCaptureTarget10endClippedEv)  /* 1b1b04 */
    *(.text._ZN10MarioActor16stopCommonEffectEPKc)  /* 1b1b24 */
    . += 144;
    *(.text._ZN2MR38isStarPointerPointing2POnTriggerButtonEPK9LiveActorPKcbb)  /* 1b1c20 */
    . += 20;
    *(.text.nw4cHostVoiceUpdate)  /* 1b1cc4 */
    *(.text._ZN16CameraFixedThere10calcEyeDirEPN9JGeometry5TVec3IfEE)  /* 1b1e1c */
    . += 40;
    *(.text._ZNK10NrvPenguin14PenguinNrvWait7executeEP5Spine)  /* 1b1ec0 */
    . += 24;
    *(.text._ZNK7NrvTico11TicoNrvWait7executeEP5Spine)  /* 1b1ee0 */
    . = ALIGN(8192);
    *(.text._ZN2MR19getKarikariClingNumEv)  /* 1b2000 */
    . += 28;
    *(.text._ZN12JKRSolidHeap7do_freeEPv)  /* 1b2044 */
    *(.text.hostVLog)  /* 1b2048 */
    . += 16;
    *(.text._ZNK10WPadButton12testButtonUpEv)  /* 1b225c */
    . += 24;
    *(.text.gxCmdQueueAdd)  /* 1b2284 */
    . += 60;
    *(.text._ZNK15CollisionShadow4drawEv)  /* 1b23c8 */
    *(.text.__wrap__ZNK16AreaObjContainer10getAreaObjEPKcRKN9JGeometry5TVec3IfEE)  /* 1b2420 */
    *(.text._ZN12JAIStreamMgr15freeDeadStream_Ev)  /* 1b25d0 */
    . += 104;
    *(.text.powf)  /* 1b26c8 */
    *(.text.memchr)  /* 1b2abc */
    . += 8;
    *(.text._ZN18LavaJamboSunPlanet7exeWaitEv)  /* 1b2bac */
    . += 4;
    *(.text._ZNK12NrvSwingRope16SwingRopeNrvStop7executeEP5Spine)  /* 1b2c18 */
    . += 24;
    *(.text._ZN9BrightSun15controlSunModelEv)  /* 1b2c94 */
    . += 576;
    *(.text.memmove)  /* 1b31f4 */
    . += 140;
    *(.text._ZN8BallRail7controlEv)  /* 1b3428 */
    *(.text._ZNK16DiskTorusGravity20calcOwnGravityVectorEPN9JGeometry5TVec3IfEEPfRKS2_)  /* 1b342c */
    . += 52;
    *(.text._ZN2MR12isBtpPlayingEPK9LiveActorPKc)  /* 1b3694 */
    . += 4;
    *(.text.hostDebugJ3dSkip)  /* 1b36a0 */
    *(.text._ZN2MR14isValidSwitchBEPK9LiveActor)  /* 1b36b0 */
    *(.text.hostLogFlush)  /* 1b36c0 */
    . += 8;
    *(.text._ZN7AudUtil11linerMinMaxElllff)  /* 1b3764 */
    . += 4;
    *(.text._Z17JPARegistPrmAlphaP18JPAEmitterWorkDataP15JPABaseParticle)  /* 1b37ac */
    . += 8;
    *(.text._ZN12StringSpider17calcAndSetBaseMtxEv)  /* 1b3840 */
    *(.text._ZN6JASLfo10incCounterEf)  /* 1b3a40 */
    . += 56;
    *(.text._ZNK10MarioActor12selectActionEPKc)  /* 1b3ac4 */
    . += 4;
    *(.text.__wrap__ZN5Mario22recordRelativePositionEv)  /* 1b3ad4 */
    . += 32;
    *(.text._ZN11TalkBalloon11skipMessageEv)  /* 1b3b28 */
    *(.text._ZN15TalkStateHolder6updateEv)  /* 1b3b2c */
    . += 4;
    *(.text._ZNK15NrvTalkDirector19TalkDirectorNrvWait7executeEP5Spine)  /* 1b3b38 */
    . += 40;
    *(.text._ZNK7NrvHalo14HostTypeAppear7executeEP5Spine)  /* 1b3b64 */
    *(.text._Z16rvl3DSGlyphBatchb)  /* 1b3ba0 */
    . += 56;
    *(.text._ZN6Binder13findBindedPosEPN9JGeometry5TVec3IfEES3_PbP7HitInfombb)  /* 1b3cd4 */
    *(.text._ZN2MR15turnQuatXDirRadEPN9JGeometry6TQuat4IfEERKS2_RKNS0_5TVec3IfEEf)  /* 1b3e58 */
    *(.text.gpuStarter)  /* 1b3ed8 */
    . = ALIGN(8192);
    *(.text._ZN17PurpleCoinCounter7controlEv)  /* 1b4000 */
    . += 8;
    *(.text._ZN5Mario8execTaskEv)  /* 1b4028 */
    . += 8;
    *(.text._ZN18BigBubbleGenerator7controlEv)  /* 1b4088 */
    . += 16;
    *(.text._ZN5Mario12resetTornadoEv)  /* 1b40ec */
    . += 8;
    *(.text._ZN19FirePressureRadiate17calcAndSetBaseMtxEv)  /* 1b4134 */
    *(.text.__get_handle)  /* 1b4158 */
    . += 20;
    *(.text._ZNK20SyncBckEffectChecker9checkPassEf)  /* 1b41c4 */
    *(.text._ZN13HashSortTable6searchEmPm)  /* 1b4294 */
    . += 716;
    *(.text._fwrite_r)  /* 1b45ec */
    . += 28;
    *(.text._ZN8AudFader6updateEv)  /* 1b470c */
    *(.text._ZNK10MarioActor16getGravityVectorEv)  /* 1b4760 */
    . += 4;
    *(.text._ZN10MarioActor8calcAnimEv)  /* 1b476c */
    *(.text._ZNK14AreaFormSphere10isInVolumeERKN9JGeometry5TVec3IfEE)  /* 1b50e0 */
    *(.text._ZNK15StageSwitchCtrl14isValidSwitchBEv)  /* 1b51ac */
    . += 16;
    *(.text._ZN19NameObjListExecutor15addToDrawBufferEP9LiveActorii)  /* 1b51cc */
    *(.text._ZN15MapPartsRotator14updateVelocityEv)  /* 1b51d4 */
    . += 40;
    *(.text._ZN11LayoutActor8movementEv)  /* 1b5304 */
    *(.text._ZNK8Triangle13getFaceNormalEv)  /* 1b5384 */
    *(.text._ZNK23TriangleFilterDelegatorI10MarioActorE17isInvalidTriangleEPK8Triangle)  /* 1b538c */
    *(.text.voiceOutput)  /* 1b53ac */
    . += 68;
    *(.text._ZN14CameraDirector23removeEndEventAtLandingElPKc)  /* 1b5524 */
    . += 20;
    *(.text._ZN2MR21isValidCollisionPartsEP9LiveActor)  /* 1b5640 */
    *(.text.onQueueFinish)  /* 1b564c */
    . += 64;
    *(.text._ZN2MR10startSoundEPK9LiveActorPKcll)  /* 1b5780 */
    . += 20;
    *(.text.floorf)  /* 1b5860 */
    . += 44;
    *(.text._ZN9SnowFloor14calcLocalPointERKN9JGeometry5TVec3IfEEPS2_)  /* 1b594c */
    . += 16;
    *(.text._ZN10MarioActor18calcAnimInMovementEv)  /* 1b5a60 */
    . = ALIGN(8192);
    *(.text._ZNK14CameraManEvent18isInterpolationOffEv)  /* 1b6000 */
    . += 20;
    *(.text._ZN10MarioActor11controlMainEv)  /* 1b60a0 */
    *(.text._ZN5Mario17tryForcePowerJumpERKN9JGeometry5TVec3IfEEb)  /* 1b622c */
    . += 56;
    *(.text.hostGfxArenaAllocKept)  /* 1b6320 */
    *(.text._ZN12ModelManager8startBrkEPKc)  /* 1b67a4 */
    . += 12;
    *(.text._ZN2MR10isBtkExistEPK9LiveActorPKc)  /* 1b680c */
    *(.text._ZN11MarioModule13stopAnimationEPKcm)  /* 1b684c */
    *(.text._ZN8JAISoundC2Ev)  /* 1b68c0 */
    . += 4;
    *(.text._ZN19AudLimitedSoundInfo6updateEv)  /* 1b68f4 */
    . += 20;
    *(.text._ZN15MapObjConnector7connectEv)  /* 1b6934 */
    . += 84;
    *(.text._ZN5Mario12createMtxDirEPA4_fRKN9JGeometry5TVec3IfEES6_S6_)  /* 1b6b30 */
    . += 104;
    *(.text._ZN24TalkSupportPlayerWatcher6updateEv)  /* 1b6dc0 */
    *(.text.__wrap__ZN2MR18isRegisteredEffectEPK9LiveActorPKc)  /* 1b6e0c */
    . += 32;
    *(.text._ZN13PenguinSkater7exeWaitEv)  /* 1b6f10 */
    *(.text._ZN9StarPiece17calcAndSetBaseMtxEv)  /* 1b700c */
    . += 36;
    *(.text._ZN12CategoryList7executeEN2MR12MovementTypeE)  /* 1b73c0 */
    *(.text._ZN19NameObjListExecutor15executeMovementEi)  /* 1b7418 */
    . += 68;
    *(.text.DVDGetDriveStatus)  /* 1b7464 */
    *(.text._ZNK20NrvStarPointerLayout23HostTypeNrvNotConnected7executeEP5Spine)  /* 1b746c */
    *(.text._ZN9AudBgmMgr18releaseStoppingBgmEl)  /* 1b7474 */
    . += 24;
    *(.text._ZN21AnimationRandomPlayer7exePlayEv)  /* 1b7550 */
    . += 24;
    *(.text._ZN12PenguinRacer7controlEv)  /* 1b75ec */
    . += 56;
    *(.text._ZN4nw4r2ut10CharWriter11SetFontSizeEff)  /* 1b76e4 */
    *(.text._ZN19NameObjListExecutor16removeToCalcAnimEP7NameObji)  /* 1b7750 */
    . += 8;
    *(.text._ZN12JASTrackPort11writeImportEmt)  /* 1b7760 */
    . += 8;
    *(.text._ZNK10NrvSeaGull19SeaGullNrvHoverLeft7executeEP5Spine)  /* 1b7784 */
    *(.text._ZNK20NrvKoopaSequencerVs330KoopaSequencerVs3NrvWaitPlayer7executeEP5Spine)  /* 1b778c */
    *(.text._Z26rvlNativeSetTexMtxOverridePA4_Kf)  /* 1b7794 */
    *(.text._ZNK5Unizo17isEnablePointBindEv)  /* 1b77a4 */
    . += 44;
    *(.text._ZN2MR19isPlayingStageBgmIDEm)  /* 1b7860 */
    . += 16;
    *(.text.C3D_FrameSplit)  /* 1b7964 */
    . += 20;
    *(.text.scalbnf)  /* 1b79d0 */
    . += 8;
    *(.text._ZN12TalkFunction11isShortTalkEPK15TalkMessageCtrl)  /* 1b7b04 */
    *(.text._ZN13CollisionCode18getFloorCodeStringERK8Triangle)  /* 1b7b10 */
    . += 28;
    *(.text._ZN2MR35isInitializeStatePlacementSomethingEv)  /* 1b7bb0 */
    *(.text._ZNK20NrvStarPointerLayout26HostTypeNrvHideImmediately7executeEP5Spine)  /* 1b7c00 */
    *(.text._Z21rvl3DSGlyphBatchFlushv)  /* 1b7c08 */
    . += 12;
    *(.text._ZN21CamTranslatorParallel8setParamEPK16CameraParamChunk)  /* 1b7cf0 */
    . += 4;
    *(.text._ZNK9BigBubble11isBindMarioEv)  /* 1b7d4c */
    . += 4;
    *(.text._ZN14BenefitItemObj17calcAndSetBaseMtxEv)  /* 1b7d60 */
    *(.text._ZNK25CamTranslatorWonderPlanet9getCameraEv)  /* 1b7d64 */
    *(.text._ZN15CameraLocalUtil15makeWatchOffsetEPN9JGeometry5TVec3IfEEP6CameraP15CameraTargetObjf)  /* 1b7d6c */
    . = ALIGN(8192);
    *(.text._ZN5Mario6updateEv)  /* 1b8000 */
    *(.text._ZN15ScreenPreserver14captureIfAllowEv)  /* 1b8850 */
    . += 4;
    *(.text._ZN9J3DModelX10directDrawEP8J3DModel)  /* 1b8860 */
    . += 4;
    *(.text._ZN10KameckBeam8calcAnimEv)  /* 1b8948 */
    . += 28;
    *(.text.C3D_SetScissor)  /* 1b8980 */
    . += 20;
    *(.text._ZThn72_N17AudAnmSoundObject17modifySoundParamsEP14JASSoundParamsPK22JAUSoundAnimationSoundf)  /* 1b89e0 */
    . += 8;
    *(.text._ZNK2MR10FunctorV0MIPK20ParticleDrawExecutorMS1_KFvvEEclEv)  /* 1b8a00 */
    . += 20;
    *(.text._ZN4nw4r3lyt6Window12GetFrameSizeEhPKNS1_5FrameE)  /* 1b8a34 */
    . += 16;
    *(.text._localeconv_r)  /* 1b8b00 */
    *(.text._ZN2MR28isStarPointerInScreenAnyPortEPl)  /* 1b8b24 */
    . += 4;
    *(.text._ZN2MR23getLinerValueFromMinMaxEfffff)  /* 1b8b80 */
    . += 8;
    *(.text._ZN10PlantGroup12attackSensorEP9HitSensorS1_)  /* 1b8bc4 */
    . += 20;
    *(.text.hostGfxWaitForJob)  /* 1b8ce8 */
    . += 12;
    *(.text._ZN11AudEffector9setCutoffEl)  /* 1b8d04 */
    . += 48;
    *(.text._ZN9NoteGroup8movementEv)  /* 1b8d44 */
    . += 92;
    *(.text._ZNK20ImageEffectStateImpl17StateDepthOfField9getEffectEv)  /* 1b8de8 */
    . += 16;
    *(.text._ZN7Rosetta7controlEv)  /* 1b8e0c */
    *(.text._ZN13J2DOrthoGraph7setPortEv)  /* 1b8f54 */
    . += 104;
    *(.text._ZN8JASTrack7stopSeqEv)  /* 1b9000 */
    *(.text._ZN5Mario13setGravityVecERKN9JGeometry5TVec3IfEE)  /* 1b9020 */
    . += 24;
    *(.text._ZNK15LightDataHolder13findAreaLightEPKc)  /* 1b91b8 */
    *(.text.PSVECNormalize)  /* 1b9220 */
    *(.text._ZNK14CameraDirector18isSubjectiveCameraEv)  /* 1b926c */
    *(.text._ZN2MR15normalizeOrZeroEPN9JGeometry5TVec3IfEE)  /* 1b9274 */
    *(.text._ZN18GameEventFlagTable8findFlagEPKc)  /* 1b9308 */
    . += 4;
    *(.text._ZN13AudSeStrategy3mixEP5JAISeP14JASSoundParams)  /* 1b9320 */
    *(.text._ZNK22GameSystemErrorWatcher9isWarningEv)  /* 1b9324 */
    *(.text._ZN11LayoutActor8calcAnimEv)  /* 1b9340 */
    . += 28;
    *(.text._ZN14CameraManEvent16notifyDeactivateEv)  /* 1b937c */
    *(.text._ZN13TurnJointCtrl26updateJointMtxCallBackFaceEPN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEERK19JointControllerInfo)  /* 1b9388 */
    *(.text._ZNK21BlueStarCupsulePlanet11isPointableEv)  /* 1b9390 */
    . += 16;
    *(.text._ZN10SpinDriver7controlEv)  /* 1b9484 */
    . += 12;
    *(.text._ZN2MR16getPlayerBaseMtxEv)  /* 1b9560 */
    *(.text._ZN2MR30isStarPointerModeBlueStarReadyEv)  /* 1b9564 */
    *(.text._ZN12TalkFunction16onTalkStateEntryEP15TalkMessageCtrl)  /* 1b9590 */
    *(.text._ZN8JASTrack7noteOffEmt)  /* 1b959c */
    . += 12;
    *(.text._ZNK14BezierRailPart12calcVelocityEPN9JGeometry5TVec3IfEEf)  /* 1b9640 */
    *(.text._ZNK10BezierRail18getIncludedSectionEPPK8RailPartPffi)  /* 1b96b8 */
    *(.text._ZN5Mario17setNotSafetyTimerEv)  /* 1b9818 */
    . += 4;
    *(.text._ZN10GameSystem21updateSceneControllerEv)  /* 1b9840 */
    *(.text._ZN20RunawayRabbitCollect7exeWaitEv)  /* 1b9940 */
    . += 20;
    *(.text._ZN17NWC24MessengerSub9SendState11updateNerveEv)  /* 1b99e0 */
    *(.text._ZNK16JAISeCategoryMgr22JAISeMgr_acceptsNewSe_Em)  /* 1b9a20 */
    *(.text._ZN2MR18makeMtxUpNoSupportEPN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEERKNS0_5TVec3IfEE)  /* 1b9ae0 */
    *(.text._ZN14CameraDirector15updateCameraManEv)  /* 1b9ba4 */
    . += 60;
    *(.text._ZN13LensFlareGlow11controlAnimEv)  /* 1b9c64 */
    *(.text._ZN22SphereSelectorFunction16isMsgSelectStartEm)  /* 1b9ccc */
    . += 8;
    *(.text._ZNK8JMapInfo12getValueFastEiiPl)  /* 1b9ce4 */
    . += 24;
    *(.text._ZN19StarPointerDirector6updateEv)  /* 1b9dac */
    . += 72;
    *(.text.osGetTimeRef)  /* 1b9f28 */
    . = ALIGN(8192);
    *(.text._ZN11BegomanBaby17calcAndSetBaseMtxEv)  /* 1ba000 */
    . += 8;
    *(.text._ZN14TerritoryMover19decideNextTargetPosEPK9LiveActor)  /* 1ba02c */
    . += 28;
    *(.text.__wrap__ZN26CollisionCategorizedKeeper16checkStrikePointERKN9JGeometry5TVec3IfEEP7HitInfo)  /* 1ba0e4 */
    . += 512;
    *(.text._ZN16OceanWaveFloater13controlEffectEv)  /* 1ba4a8 */
    . += 92;
    *(.text._ZN14CollisionParts25updateBoundingSphereRangeEN9JGeometry5TVec3IfEE)  /* 1ba644 */
    . += 24;
    *(.text._ZN2MR20reverseRailDirectionEP9LiveActor)  /* 1ba694 */
    . += 676;
    *(.text._ZNK16KCollisionServer14getEdgeNormal3EPK12KC_PrismData)  /* 1ba940 */
    *(.text._ZNK12ModelManager12isBtpPlayingEPKc)  /* 1ba958 */
    . += 4;
    *(.text._ZNK14PunchingKinoko19isEnableEnemyAttackEv)  /* 1ba964 */
    . += 60;
    *(.text._ZN17AudSoundObjHolder6updateEv)  /* 1baa00 */
    *(.text._ZN14CameraDirector8movementEv)  /* 1baa38 */
    . += 72;
    *(.text._ZNK11NrvHoneyBee22HoneyBeeNrvDropLecture7executeEP5Spine)  /* 1bac58 */
    *(.text._ZN10KuriboMini9exeWanderEv)  /* 1bac60 */
    . += 48;
    *(.text._ZNK14NrvRailMoveObj12HostTypeWait7executeEP5Spine)  /* 1bacf4 */
    *(.text._ZN2MR19startStartPosCameraEb)  /* 1bacfc */
    . += 4;
    *(.text._ZN16JPADynamicsBlock6createEP18JPAEmitterWorkData)  /* 1bad20 */
    . += 16;
    *(.text._ZN14LavaProminence7exeSignEv)  /* 1baf64 */
    *(.text._ZN2MR19makeMtxTransRotateYEPA4_fffff)  /* 1bb00c */
    . += 32;
    *(.text._ZN2MR14isLightGravityERK11GravityInfo)  /* 1bb09c */
    . += 20;
    *(.text._ZN5Metbo17calcAndSetBaseMtxEv)  /* 1bb0c8 */
    . += 8;
    *(.text._ZN4nw4r3lyt6detail15SetVertexFormatEbh)  /* 1bb168 */
    *(.text._ZNK14GameDataHolder18canOnGameEventFlagEPKc)  /* 1bb16c */
    *(.text._ZNK13LayoutManager4drawEv)  /* 1bb174 */
    *(.text._ZN18SwitchSynchronizer8movementEv)  /* 1bb1bc */
    . += 56;
    *(.text._ZN2MR30isPowerStarGreenInCurrentStageEl)  /* 1bb2a0 */
    *(.text._ZNK9OceanRing13calcStreamVecERKN9JGeometry5TVec3IfEEfPS2_)  /* 1bb2c0 */
    . += 4;
    *(.text.f32tof31)  /* 1bb3a0 */
    . += 44;
    *(.text.snprintf)  /* 1bb404 */
    . += 8;
    *(.text._ZN8Hanachan17moveBodyAlongHeadEv)  /* 1bb4ac */
    . += 4;
    *(.text._ZN19StarPointerFunction19getNextPastPointNumEl)  /* 1bb684 */
    *libctru.a:linear.o(.text._ZL21addrMapNodeDestructorP11rbtree_node)  /* 1bb6b0 */
    *(.text._ZN15StarPointerBlur8movementEv)  /* 1bb6b4 */
    . += 20;
    *(.text.__wrap__ZN13MarioAnimator4calcEv)  /* 1bba00 */
    . = ALIGN(8192);
    *(.text._ZN5Mario8procJumpEb)  /* 1bc000 */
    . += 8;
    *(.text._ZN16SpinDriverCamera6updateERKN9JGeometry5TVec3IfEES4_)  /* 1bce04 */
    . += 256;
    *(.text.rbtree_remove)  /* 1bcf64 */
    . += 16;
    *(.text._ZN12_GLOBAL__N_1L19drawPrimitiveDirectEPKN9JGeometry5TVec3IfEEPKmmi.part.0)  /* 1bd284 */
    . += 56;
    *(.text.gxCmdQueueClear)  /* 1bd49c */
    . += 32;
    *(.text._ZN14J2DGrafContext7setPortEv)  /* 1bd524 */
    . += 84;
    *(.text._ZN8JASTrack6noteOnEmmm)  /* 1bd598 */
    *(.text._ZN17AudEffectDirector13setEffectTypeEll)  /* 1bd628 */
    . += 4;
    *(.text._ZNK18ElectricRailMoving12calcPointPosEPN9JGeometry5TVec3IfEEf)  /* 1bd644 */
    . += 20;
    *(.text._ZN19NameObjListExecutor13addToCalcAnimEP7NameObji)  /* 1bd6f0 */
    *(.text._ZNK29EffectObj10x10x10SyncClipping14isSyncClippingEv)  /* 1bd6f8 */
    . += 4;
    *(.text._ZN20GameSequenceDirector6updateEv)  /* 1bd704 */
    . += 36;
    *(.text._ZN2MR27calcVelocityMoveToDirectionEPN9JGeometry5TVec3IfEEPK9LiveActorRKS2_f)  /* 1bd764 */
    . += 52;
    *(.text._fwalk_sglue)  /* 1bd86c */
    . += 8;
    *(.text._ZNK19XanimeResourceTable12getGroupInfoEPKc)  /* 1bd8e4 */
    . += 32;
    *(.text.checkHeadphones)  /* 1bd9e4 */
    . += 28;
    *(.text._ZNK10MarioActor12isJumpRisingEv)  /* 1bdaa0 */
    . += 12;
    *(.text._ZL11boxDistanceRK8RailPartRKN9JGeometry5TVec3IfEE)  /* 1bdac4 */
    . += 4;
    *(.text._ZN15CameraLocalUtil11slerpCameraEPN9JGeometry6TQuat4IfEERKS2_S5_fb)  /* 1bdbd0 */
    . += 72;
    *(.text.C3D_GetTexEnv)  /* 1bdf4c */
    . = ALIGN(8192);
    *(.text._ZL11pollStreamsPv)  /* 1be000 */
    . += 12;
    *(.text._ZN20ImageEffectStateImpl16StateBloomSimple12setIntensityEf)  /* 1be068 */
    . += 52;
    *(.text._ZN2MR26getNextRailPointArg1NoInitEPK9LiveActorPf)  /* 1be0c4 */
    . += 4;
    *(.text._ZN5Mario12pushedByWindEv)  /* 1be108 */
    . += 8;
    *(.text._ZN15MorphItemObjNeo7exeWaitEv)  /* 1be488 */
    . += 4;
    *(.text._ZN2MR12isSensorRushEPK9HitSensor)  /* 1be758 */
    . += 16;
    *(.text._ZN2MR18calcScreenPositionEPN9JGeometry5TVec3IfEERKS2_)  /* 1be780 */
    . += 60;
    *(.text._ZN9AudSystem9frameWorkEv)  /* 1be840 */
    . += 236;
    *(.text._ZN6Teresa20updateNormalVelocityEv)  /* 1bea08 */
    . += 108;
    *(.text._ZN14CameraManEvent14cleanChunkFIFOEP16CameraParamChunk)  /* 1beaf0 */
    . += 60;
    *(.text._ZNK20J3DAnmVisibilityFull13getVisibilityEtPh)  /* 1bebcc */
    . += 12;
    *(.text._ZN13J2DOrthoGraphC2Effffff)  /* 1bec40 */
    . += 20;
    *(.text._ZNK16CometEventKeeper12isStartEventEPKc)  /* 1becd4 */
    . += 4;
    *(.text._ZN9HitSensor12addHitSensorEPS_)  /* 1bece8 */
    *(.text.hostDebugFarClip)  /* 1bed0c */
    *(.text._ZN14CameraParallel13calcIdealPoseEv)  /* 1bed1c */
    . += 56;
    *(.text.OSReceiveMessage)  /* 1bef40 */
    . += 280;
    *(.text._ZNK12EffectSystem24forceDeleteSingleEmitterEP13SingleEmitter)  /* 1bf108 */
    . += 4;
    *(.text.OSDisableScheduler)  /* 1bf148 */
    *(.text.OSYieldThread)  /* 1bf170 */
    . += 40;
    *(.text._ZN27JAUSeqDataMgr_SeqCollection10getSeqDataE10JAISoundIDP10JAISeqData)  /* 1bf1f0 */
    *(.text._ZNK13NerveExecutor12getNerveStepEv)  /* 1bf214 */
    *(.text._ZN2MR14makeAxisUpSideEPN9JGeometry5TVec3IfEES3_RKS2_S5_)  /* 1bf220 */
    *(.text._ZN2MR19moveAndTurnToTargetEP9LiveActorPN9JGeometry5TVec3IfEERKS4_ffff)  /* 1bf260 */
    *(.text._ZN2MR29getCurrentRailPointArg1NoInitEPK9LiveActorPl)  /* 1bf2ac */
    . += 4;
    *(.text._ZNK8Triangle10getBaseMtxEv)  /* 1bf2c4 */
    *(.text._ZNK10MarioActor13isRequestSpinEv)  /* 1bf2d0 */
    *(.text._ZN5Mario12isActiveTaskEMS_FbmE)  /* 1bf368 */
    . += 136;
    *(.text.GX_TextureCopy)  /* 1bf460 */
    . += 44;
    *(.text._ZNK7Creeper4drawEv)  /* 1bf504 */
    . += 60;
    *(.text._ZN2MR28reboundVelocityFromCollisionEP9LiveActorfff.part.0)  /* 1bf7fc */
    . += 24;
    *(.text._ZN9CameraFix8setParamERKN9JGeometry5TVec3IfEES4_S4_)  /* 1bf934 */
    . += 8;
    *(.text.runCached)  /* 1bf988 */
    . += 8;
    *(.text._ZN15MarioFireDamage13decAfterTimerEv)  /* 1bfae8 */
    . += 60;
    *(.text._ZN13GameDataConst18isPowerStarSpecialEPKclS1_)  /* 1bfb68 */
    . += 4;
    *(.text._ZN2MR22tryStartMoveTalkActionEP8NPCActor)  /* 1bfc2c */
    . += 144;
    *(.text._ZN12XanimePlayer11changeSpeedEf)  /* 1bfe34 */
    *(.text._ZN14CubeCameraArea18setCurrentCategoryEl)  /* 1bfe40 */
    . += 24;
    *(.text.__lo0bits)  /* 1bfe70 */
    . = ALIGN(8192);
    *(.text._ZN4nw4r3lyt7TextBox8DrawSelfERKNS0_8DrawInfoE)  /* 1c0000 */
    . += 52;
    *(.text._ZNK11MarioModule11getAnimatorEv)  /* 1c01b4 */
    *(.text._ZN5Mario12sendStateMsgEm)  /* 1c01c0 */
    *(.text._ZN4nw4r3lyt6Window11DrawContentERKNS_4math4VEC2ERKNS0_15WindowFrameSizeEh)  /* 1c0284 */
    . += 20;
    *(.text.gxCmdQueueRun)  /* 1c0384 */
    . += 8;
    *(.text._ZNK10MarioActor10isKeepJumpEv)  /* 1c040c */
    *(.text._ZN15ScenarioStarter20exeShowWelcomeLayoutEv)  /* 1c0440 */
    . += 16;
    *(.text._ZN2MR22getLayoutMessageDirectEPKc)  /* 1c0514 */
    *(.text._ZNK20NrvMapPartsRailMover28HostTypeStopAtEndAfterRotate7executeEP5Spine)  /* 1c0540 */
    *(.text.vblankThread)  /* 1c0564 */
    . += 32;
    *(.text._ZN14LavaProminence7exeWaitEv)  /* 1c0610 */
    . += 36;
    *(.text._ZN16DisplayListMaker4diffEv)  /* 1c06e4 */
    . += 108;
    *(.text._ZN12_GLOBAL__N_1L9drawBatchERNS_5BatchE)  /* 1c0850 */
    . += 28;
    *(.text._ZN2MR20getCurrentScenarioNoEv)  /* 1c0d84 */
    . += 4;
    *(.text._ZN16CameraRotChecker6updateEv)  /* 1c0d9c */
    . += 144;
    *(.text._ZN2MR15setCollisionMtxEP9LiveActorP14CollisionParts.part.0)  /* 1c1164 */
    . += 4;
    *(.text._ZN11BegomanBaby7controlEv)  /* 1c123c */
    *(.text.VISetBlack)  /* 1c154c */
    . += 144;
    *(.text.gxCmdQueueInterrupt)  /* 1c15e8 */
    . += 28;
    *(.text._ZN19FirePressureRadiate8exeRelaxEv)  /* 1c16e8 */
    . += 8;
    *(.text._ZNK17SyncBckEffectInfo15isRegisteredBckEPKc)  /* 1c1744 */
    *(.text._ZN2MR35tryTalkNearPlayerAndStartTalkActionEP8NPCActor)  /* 1c17a0 */
    . += 8;
    *(.text._ZNK4nw4r3lyt7TextBox12MakeDrawFlagEv)  /* 1c17c0 */
    . += 16;
    *(.text._Z14JPARegistAlphaP18JPAEmitterWorkDataP15JPABaseParticle)  /* 1c1848 */
    . += 108;
    *(.text._ZN2MR22moveAndTurnToDirectionEP9LiveActorPN9JGeometry5TVec3IfEERKS4_ffff)  /* 1c1940 */
    *(.text._ZN12TalkDirector4testEP15TalkMessageCtrlbb)  /* 1c1aa4 */
    . += 64;
    *(.text._ZNK11CameraCover4drawEv)  /* 1c1c08 */
    . += 4;
    *(.text._ZN19GameSystemObjHolder15drawStarPointerEv)  /* 1c1c10 */
    *(.text._ZN15SuperSpinDriver12exeEmptyWaitEv)  /* 1c1c18 */
    *(.text._ZN8Karikari7controlEv)  /* 1c1cb4 */
    . += 16;
    *(.text._ZN12J3DMtxBuffer13calcBBoardMtxEv)  /* 1c1d64 */
    . = ALIGN(8192);
    *(.text._ZN21StarPointerController8movementEPKfS1_)  /* 1c2000 */
    *(.text._ZN13SceneFunction23executeDrawList2DNormalEv)  /* 1c2020 */
    . += 16;
    *(.text._ZN2MR18testSubPadTriggerCEl)  /* 1c20a8 */
    . += 36;
    *(.text.hostGetTickFrequency)  /* 1c20e0 */
    *(.text.OSGetTime)  /* 1c20f0 */
    . += 12;
    *(.text._ZN5Mario17checkWallJumpCodeEv)  /* 1c21d0 */
    *(.text._ZN7Creeper7controlEv)  /* 1c23a0 */
    . += 16;
    *(.text._ZThn140_NK9BrightSun12getNowCenterEPN9JGeometry5TVec2IfEE)  /* 1c24a4 */
    . += 4;
    *(.text._ZN4nw4r3lyt6detail14GetTextureSizeEPNS0_8MaterialEh)  /* 1c24e0 */
    *(.text._ZN2MR15rotateMtxMomentEPN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEERKNS0_5TVec3IfEE)  /* 1c2530 */
    . += 32;
    *(.text._ZN15TrickRabbitSnow7controlEv)  /* 1c255c */
    . += 68;
    *(.text._ZN8JASTrack8tickProcEv)  /* 1c2604 */
    . += 84;
    *(.text._ZNK16WPadAcceleration15getAccelerationEPN9JGeometry5TVec3IfEE)  /* 1c27a0 */
    . += 16;
    *(.text.LightSemaphore_Acquire)  /* 1c2804 */
    . += 12;
    *(.text._ZN4nw4r3lyt18AnimTransformBasic7AnimateEmPNS0_4PaneE)  /* 1c28a4 */
    . += 52;
    *(.text._ZN2MR20getEventCameraFramesEPK15ActorCameraInfoPKc)  /* 1c2b1c */
    *(.text._ZN15BigBubbleHolder8movementEv)  /* 1c2b4c */
    . += 12;
    *(.text._ZNK12LayoutHolder20isAnimationHashEqualEmm)  /* 1c2b98 */
    *(.text._ZN2MR24makeGalaxyStatusAccessorEPKc)  /* 1c2bc0 */
    . += 12;
    *(.text._ZN9JumpStand7controlEv)  /* 1c2bec */
    . += 4;
    *(.text._ZN12_GLOBAL__N_1L10plainShapeEPK14J3DShapePacketRKNS_8N3DShapeEb.isra.0)  /* 1c2c30 */
    . += 40;
    *(.text._ZN9NoteFairy7controlEv)  /* 1c2cc8 */
    . += 24;
    *(.text._ZN2MR8blendVecEP3VecRKS0_S3_f)  /* 1c2d40 */
    . += 16;
    *(.text._ZNK12NrvCaretaker16CaretakerNrvTalk7executeEP5Spine)  /* 1c2d90 */
    *(.text._ZN16ShadowController16updateProjectionEv.part.0)  /* 1c2db4 */
    . += 148;
    *(.text._ZN13CollisionCode17getWallCodeStringERK8Triangle)  /* 1c3044 */
    *(.text._ZN12StringSpider8calcAnimEv)  /* 1c30c8 */
    *(.text._ZN2MR23getFirstPolyOnLineToMapEPN9JGeometry5TVec3IfEEP8TriangleRKS2_S7_PK24CollisionPartsFilterBasePK18TriangleFilterBase)  /* 1c30f4 */
    . += 56;
    *(.text._ZNK13MatrixControl6getBitEPKch)  /* 1c3158 */
    . += 32;
    *(.text._ZN13LightFunction19blendActorLightInfoEP14ActorLightInfoRKS0_S3_f)  /* 1c31c0 */
    . += 36;
    *(.text._ZN12_GLOBAL__N_1L18drawShadowPolygonsERK15CollisionShadowbb)  /* 1c3284 */
    . += 16;
    *(.text._ZN6TDDraw14drawKeptStripsEPKv)  /* 1c34c0 */
    *(.text._ZNK10MarioActor13drawModelBlurEv.part.0)  /* 1c3598 */
    . += 40;
    *(.text._ZN14CameraDirector3popEv)  /* 1c376c */
    . += 12;
    *(.text._ZN8HoneyBee7controlEv)  /* 1c37e4 */
    . += 100;
    *(.text._ZNK5Mario8drawTaskEv)  /* 1c39e0 */
    . += 4;
    *(.text._ZN2MR17getAreaObjManagerEPKc)  /* 1c3a20 */
    *(.text._ZN9AudSystem15updatePauseMenuEv)  /* 1c3a40 */
    . += 132;
    *(.text._ZN17AudEffectDirector8movementEv)  /* 1c3b80 */
    . += 116;
    *(.text._Z6__fabsd)  /* 1c3c64 */
    . += 20;
    *(.text._ZN20ImageEffectStateImpl16StateBloomNormal20setIntensity1DefaultEv)  /* 1c3c80 */
    *(.text._ZNK18NrvMapPartsRotator17HostTypeStopAtEnd7executeEP5Spine)  /* 1c3ca0 */
    . += 8;
    *(.text._ZNK15NrvTalkDirector19TalkDirectorNrvTalk7executeEP5Spine)  /* 1c3cd0 */
    . += 8;
    *(.text._ZN2MR13getCameraCubeEv)  /* 1c3ce0 */
    *(.text._ZN14JAISoundParams9mixOutAllERK14JASSoundParamsPS0_f)  /* 1c3ce4 */
    . += 16;
    *(.text._Z21rvlNativeSnapshotKeptPK8J3DModelt)  /* 1c3d70 */
    . += 80;
    *(.text._ZN18RosettaPictureBook7exeWaitEv)  /* 1c3ecc */
    . = ALIGN(8192);
    *(.text._Z24rvlNativeSubdivideSubmitRK13RvlNativeDrawPK12HostGfxStateRK16HostGfxTransformm)  /* 1c4000 */
    . = ALIGN(8192);
    *(.text._ZNK9WaterInfo9isInWaterEv)  /* 1c6000 */
    . += 12;
    *(.text._Z14nw4cSoundForId10JAISoundID)  /* 1c6048 */
    *(.text._ZN5Mario16isIgnoreTriangleEPK8Triangle)  /* 1c6124 */
    . += 20;
    *(.text._ZNK14NrvScrewSwitch18ScrewSwitchNrvWait7executeEP5Spine)  /* 1c618c */
    . += 4;
    *(.text._ZN19WaterPressureBullet17calcAndSetBaseMtxEv)  /* 1c61cc */
    *(.text._ZN14PunchingKinoko15ballMtxCallBackEPN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEERK19JointControllerInfo)  /* 1c6200 */
    . += 4;
    *(.text._ZNK12AreaFormCube15calcWorldRotateEPN9JGeometry5TVec3IfEE)  /* 1c6420 */
    . += 36;
    *(.text._ZN12MultiEmitter20setGlobalTranslationERKN9JGeometry5TVec3IfEEl)  /* 1c666c */
    . += 12;
    *(.text._ZN16TamakoroTutorial8exeFirstEv)  /* 1c6720 */
    . += 16;
    *(.text._ZN13MarioAnimator13updateWalkBasEPKcf)  /* 1c6884 */
    . += 88;
    *(.text.hostGpuDrawElements)  /* 1c6a60 */
    . += 8;
    *(.text._ZN2MR10isLessStepEPK9LiveActorl)  /* 1c6b2c */
    . += 44;
    *(.text._ZN11BegomanBase7controlEv)  /* 1c6b80 */
    *(.text._ZN8Meramera7controlEv)  /* 1c6cf0 */
    . += 4;
    *(.text._ZN5JAISe24JAISeCategoryMgr_mixOut_EbRK14JASSoundParams16JAISoundActivity)  /* 1c6d84 */
    . += 196;
    *(.text._ZN2MR22isPlayerElementModeBeeEv)  /* 1c7040 */
    *(.text._ZN4nw4r3lyt12_GLOBAL__N_1L14CalcTextureMtxEPNS_4math5MTX34ERKNS0_6TexSRTE)  /* 1c7060 */
    . += 16;
    *(.text._ZNK5Mario15isNonFixHeadVecEv)  /* 1c7140 */
    . += 196;
    *(.text._ZN9J3DModelX11viewCalcRefEmP8J3DModel)  /* 1c72c0 */
    . += 24;
    *(.text.C3D_FrameEnd)  /* 1c7354 */
    . += 632;
    *(.text._ZNK14NrvRaceManager18RaceManagerNrvWait7executeEP5Spine)  /* 1c779c */
    *(.text._ZN2MR28calcNormalizedScreenPositionEPN9JGeometry5TVec3IfEERKS2_)  /* 1c77a0 */
    *(.text._ZN26StarPointerOnOffController6updateEv)  /* 1c7864 */
    *(.text._ZNK4WPad15getAccelerationEPN9JGeometry5TVec3IfEEm)  /* 1c78ac */
    *(.text._ZNK25GameSystemSceneController19isReadyToStartSceneEv)  /* 1c78bc */
    . += 12;
    *(.text._ZNK15NrvStringSpider15HostTypeNrvWait7executeEP5Spine)  /* 1c7904 */
    *(.text._ZN20J3DModelXVisibleDrawD2Ev)  /* 1c790c */
    *(.text._ZN20ParticleCalcExecutor21movementIgnorePause3DEv)  /* 1c7924 */
    . += 72;
    *(.text._write_r)  /* 1c79cc */
    . += 4;
    *(.text._ZN6TDDraw15tileConversion8EPhmm)  /* 1c7a64 */
    . += 16;
    *(.text._ZN25AudSystemVolumeController19setSeVolumeSetLevelEl)  /* 1c7b00 */
    . += 20;
    *(.text._ZN2MR14orderRotateMtxEsRKN9JGeometry5TVec3IfEEPA4_f)  /* 1c7b88 */
    . += 28;
    *(.text._ZN2MR15normalizeOrZeroERKN9JGeometry5TVec3IfEEPS2_)  /* 1c7c60 */
    . += 16;
    *(.text._ZN6TDDraw22drawTextureTapsAtDepthERKN9JGeometry5TVec2IfEEP10JUTTextureS4_PA2_Kfmhf)  /* 1c7d0c */
    . = ALIGN(8192);
    *(.text._ZN8JMapInfoC2Ev)  /* 1c8000 */
    . += 28;
    *(.text._ZN12CameraFollow13arrangeHeightEv)  /* 1c8034 */
    *(.text._ZN2MR28isStarPointerModeErrorWindowEv)  /* 1c8134 */
    . += 24;
    *(.text._ZNK12_GLOBAL__N_119MogucchiHillNrvMove7executeEP5Spine)  /* 1c8178 */
    *(.text._ZNK15JAUStdSoundInfo12getSoundTypeE10JAISoundID)  /* 1c8180 */
    . += 16;
    *(.text._ZNK5Mario22isUseSimpleGroundCheckEv)  /* 1c81a0 */
    . += 8;
    *(.text.C3D_DrawElements)  /* 1c834c */
    . += 56;
    *(.text._ZN7Penguin7exeWaitEv)  /* 1c85a0 */
    . += 48;
    *(.text.hostGfxFrameDropped)  /* 1c86e0 */
    . += 20;
    *(.text._ZNK14NrvRockCreator22RockCreatorNrvDeactive7executeEP5Spine)  /* 1c872c */
    *(.text._ZN6Kanina7controlEv)  /* 1c8730 */
    *(.text._ZN14JPABaseEmitter14createParticleEv)  /* 1c87c0 */
    . += 4;
    *(.text.C3D_CalcDepthBufSize)  /* 1c88a0 */
    *(.text._ZN13LightFunction16getAreaLightInfoERK11ZoneLightID)  /* 1c88bc */
    . += 68;
    *(.text._ZNK10BezierRail12normalizePosEfi)  /* 1c8940 */
    *(.text._ZNK14CollisionParts18calcForceMovePowerEPN9JGeometry5TVec3IfEERKS2_)  /* 1c8a10 */
    . += 12;
    *(.text._ZN2MR16getWallCodeIndexEPK8Triangle)  /* 1c8b40 */
    . += 36;
    *(.text._ZN16CameraFixedPoint8setParamERKN9JGeometry5TVec3IfEEm)  /* 1c8ba0 */
    *(.text._ZN9HitSensor14receiveMessageEmPS_)  /* 1c8bc0 */
    . += 4;
    *(.text._ZL8movingOfPKc)  /* 1c8be4 */
    . += 32;
    *(.text._ZN2MR15makeQuatUpFrontEPN9JGeometry6TQuat4IfEERKNS0_5TVec3IfEES7_)  /* 1c8d28 */
    . += 4;
    *(.text._ZN10JASSeqCtrl9checkIntrEv.part.0)  /* 1c8f00 */
    *(.text._ZN8Tamakoro15ringMtxCallBackEPN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEERK19JointControllerInfo)  /* 1c8f74 */
    . += 16;
    *(.text.trackReset)  /* 1c9008 */
    . += 32;
    *(.text.takeNativeBudget)  /* 1c90c0 */
    *(.text._ZN21JointControlDelegatorI7KoteBugE25calcJointMatrixAfterChildEPN9JGeometry10TPosition3INS2_9TMatrix34INS2_10SMatrix34CIfEEEEEERK19JointControllerInfo)  /* 1c91c8 */
    . += 12;
    *(.text._ZN13MarioAnimator13entryCallbackEPKc)  /* 1c9234 */
    . += 12;
    *(.text._ZN15DrawBufferGroup8deactiveEP9LiveActorl)  /* 1c92cc */
    *(.text._ZN2MR17calcGravityOrZeroEP9LiveActor)  /* 1c9360 */
    *(.text._ZN10MarioActor8tryThrowEv)  /* 1c9368 */
    . += 908;
    *(.text._ZN14BeeFlowerHover17calcAndSetBaseMtxEv)  /* 1c9820 */
    . += 28;
    *(.text.nw4cHostVoiceAvailable)  /* 1c9a68 */
    . += 16;
    *(.text._ZN11CameraTower21arrangeHorizontalPoseEv)  /* 1c9aa0 */
    *(.text.__wrap__ZNK15ActorAnimKeeper9isPlayingEPKc)  /* 1c9dac */
    . = ALIGN(8192);
    *(.text._ZN2MR17getResourceHolderEPK9LiveActor)  /* 1ca000 */
    . += 4;
    *(.text._ZN2MR10getBckCtrlEPK9LiveActor)  /* 1ca014 */
    . += 4;
    *(.text._ZN5Mario15updateFloorCodeEv)  /* 1ca020 */
    . += 20;
    *(.text._ZN5Mario17checkSidePressPreEv.part.0)  /* 1ca138 */
    . += 412;
    *(.text._ZN18NameObjExecuteInfo32executeRequirementDisconnectDrawEv)  /* 1ca5a4 */
    . += 8;
    *(.text._ZN12ModelManager15calcAnimSkippedEv)  /* 1ca5bc */
    . += 56;
    *(.text._ZN14CameraDirector19startStartPosCameraEb)  /* 1ca618 */
    . += 52;
    *(.text._ZN12DemoFunction10isDemoCastEPK12DemoExecutorPK9LiveActor)  /* 1ca660 */
    *(.text._ZN11RestartCube25updatePlayerRestartIdInfoEv)  /* 1ca664 */
    . += 4;
    *(.text._ZN11JPAResource4calcEP18JPAEmitterWorkDataP14JPABaseEmitter)  /* 1ca6c0 */
    *(.text.VIGetRetraceCount)  /* 1caad0 */
    . += 32;
    *(.text._ZNK18ScenePlayingResult15getStarPieceNumEv)  /* 1cab00 */
    . += 4;
    *(.text._ZN2MR15getStarPieceNumEv)  /* 1cab08 */
    *(.text._ZN12FlashingCtrl8movementEv)  /* 1cab34 */
    *(.text._ZN14J2DGrafContextC2Effff)  /* 1cac0c */
    . += 40;
    *(.text._ZN14JPAFieldVortex4calcEP18JPAEmitterWorkDataP13JPAFieldBlockP15JPABaseParticle)  /* 1cacac */
    . += 28;
    *(.text._ZN7SnowMan17calcAndSetBaseMtxEv)  /* 1cadb8 */
    . += 8;
    *(.text._ZNK16DepthOfFieldBlur4drawEv)  /* 1cae18 */
    . += 4;
    *(.text.C3D_AlphaBlend)  /* 1cb060 */
    . += 44;
    *(.text._ZNK25NrvBegomanAttackPermitter15HostTypeNrvWait7executeEP5Spine)  /* 1cb0dc */
    . += 20;
    *(.text._ZN9WaterInfo5clearEv)  /* 1cb120 */
    . += 4508;
    *(.text._ZN6Kanina13tryFindPlayerEv)  /* 1cc324 */
    *(.text._ZN12_GLOBAL__N_1L13createTextureEmmmmm)  /* 1cc3a8 */
    . += 4;
    *(.text.hostAudioQueue)  /* 1cc444 */
    . += 332;
    *(.text._ZNK10MarioActor8getUpVecEPN9JGeometry5TVec3IfEE)  /* 1ccb44 */
    . += 4;
    *(.text._ZNK17SyncBckEffectInfo9isBckLoopEPKc)  /* 1ccb64 */
    *(.text._ZN2MR11addVelocityEP9LiveActorRKN9JGeometry5TVec3IfEE)  /* 1ccbe8 */
    . += 36;
    *(.text._ZN10PlantGroup7controlEv)  /* 1ccc40 */
    *(.text._ZN12MultiEmitter12setBaseScaleEf)  /* 1ccd48 */
    *(.text._ZN17StarPieceDirector8movementEv)  /* 1ccd50 */
    . += 4;
    *(.text._ZN2MR26getNextRailPointArg0NoInitEPK9LiveActorPf)  /* 1ccdc0 */
    . += 64;
    *(.text._ZN15CameraLocalUtil6setPosEP6CameraRKN9JGeometry5TVec3IfEE)  /* 1cce40 */
    . += 32;
    *(.text._ZN12DemoFunction19isPauseTimeKeepDemoEPKc)  /* 1cce80 */
    . += 8;
    *(.text._ZN16WPadAcceleration14updateIsStableEv)  /* 1cceb0 */
    . += 96;
    *(.text._ZNK4nw4r2ut14TextWriterBaseIwE13GetLineHeightEv)  /* 1ccfc0 */
    . += 44;
    *(.text._ZN5Mario17tryPushToVelocityEv)  /* 1cd04c */
    . += 68;
    *(.text._ZN2MR34calcVelocityAreaOrRailMoveOnGroundEPN9JGeometry5TVec3IfEEPK9LiveActor)  /* 1cd3c4 */
    . += 8;
    *(.text._ZN6TDDraw18endDirectPrimitiveEv)  /* 1cd43c */
    . += 92;
    *(.text._ZNK10MarioActor20getNearestRushTargetEb.part.0)  /* 1cda7c */
    . = ALIGN(8192);
    *(.text._ZN2MR25makeAxisAndCosignVecToVecEPN9JGeometry5TVec3IfEEPfRKS2_S6_)  /* 1ce000 */
    . += 40;
    *(.text._ZN2MR16getPaneAnimFrameEPK11LayoutActorPKcm)  /* 1ce1e4 */
    . += 16;
    *(.text._ZNK11NrvBasaBasa25BasaBasaNrvQuickTurnStart7executeEP5Spine)  /* 1ce224 */
    . += 8;
    *(.text._ZN21JointControlDelegatorI16SkeletalFishBabyE25calcJointMatrixAfterChildEPN9JGeometry10TPosition3INS2_9TMatrix34INS2_10SMatrix34CIfEEEEEERK19JointControllerInfo)  /* 1ce2a4 */
    . += 192;
    *(.text._ZNK17NWC24MessengerSub12_GLOBAL__N_116SendStateNrvWait7executeEP5Spine)  /* 1ce3c4 */
    *(.text._ZNK12_GLOBAL__N_126GameSequenceProgressNormal7executeEP5Spine)  /* 1ce3cc */
    *(.text._ZN9AudBgmMgr32volDownStageBgmWhenSubBgmPlayingEv)  /* 1ce3d4 */
    . += 20;
    *(.text._ZN12ShootingStar7controlEv)  /* 1ce4a0 */
    *(.text._ZN2MR18makeAxisCrossPlaneEPN9JGeometry5TVec3IfEES3_RKS2_)  /* 1ce4e8 */
    . += 28;
    *(.text._ZN2MR15setSensorOffsetEP9LiveActorPKcRKN9JGeometry5TVec3IfEE)  /* 1ce5c0 */
    . += 16;
    *(.text._ZNK14NrvRailMoveObj12HostTypeDone7executeEP5Spine)  /* 1ce608 */
    . += 32;
    *(.text._ZNK14NrvRockCreator20RockCreatorNrvActive7executeEP5Spine)  /* 1ce630 */
    . += 60;
    *(.text._ZN2MR10isBvaExistEPK9LiveActorPKc)  /* 1ce6ec */
    *(.text._ZN12ShootingStar14exePreShootingEv)  /* 1ce72c */
    *(.text._ZN2MR26addVelocityMoveToDirectionEP9LiveActorRKN9JGeometry5TVec3IfEEf)  /* 1ce824 */
    . += 12;
    *(.text._ZN15JointController27calcJointMatrixAndSetSystemEP8J3DJoint)  /* 1ce884 */
    . += 64;
    *(.text._ZN9J3DModelX9viewCalc2Ev)  /* 1ce958 */
    . += 4;
    *(.text._ZN12_GLOBAL__N_1L8refValueERKNS_9MatValuesEPKhPl)  /* 1cea04 */
    . += 24;
    *(.text._ZN7FogCtrl6updateEv)  /* 1ceb64 */
    . += 32;
    *(.text._ZN2MR10copyMemoryEPvPKvm)  /* 1cec28 */
    . += 28;
    *(.text._ZN12_GLOBAL__N_1L4quadEPKNS_6VertexE)  /* 1ced60 */
    . += 12;
    *(.text._Z12JPARegistEnvP18JPAEmitterWorkData)  /* 1cef34 */
    . += 148;
    *(.text._ZN5Mario17setFrontVecKeepUpERKN9JGeometry5TVec3IfEEf)  /* 1cf034 */
    *(.text._ZN2MR25getPlayerGroundingPolygonEv)  /* 1cf124 */
    *(.text._ZN7JGadget13TNodeLinkList6InsertENS0_8iteratorEPNS_13TLinkListNodeE)  /* 1cf12c */
    . += 8;
    *(.text._ZN30SkeletalFishBossBattleDirector8movementEv)  /* 1cf15c */
    *(.text._ZN12TalkDirector8movementEv)  /* 1cf160 */
    . += 20;
    *(.text._ZN9SnowFloor7doEraseERKN9JGeometry5TVec3IfEEff)  /* 1cf194 */
    . += 256;
    *(.text._ZN23SkeletalFishRailControl6getPosEPN9JGeometry5TVec3IfEEf)  /* 1cf368 */
    *(.text._ZN2MR16validateClippingEP9LiveActor)  /* 1cf428 */
    *(.text._ZN9OceanRing12updatePointsEv)  /* 1cf458 */
    . += 76;
    *(.text.linearFree)  /* 1cf744 */
    *(.text._ZN14AudSoundObject10startSoundE10JAISoundID)  /* 1cf7a0 */
    . += 56;
    *(.text._ZN2MR15loadLightPlayerEv)  /* 1cf8e4 */
    . += 12;
    *(.text._ZN25AudSystemVolumeController6updateEv)  /* 1cf908 */
    . += 4;
    *(.text._ZNK11NrvHanachan23HanachanNrvHanachanWalk7executeEP5Spine)  /* 1cf934 */
    *(.text.pthread_mutex_unlock)  /* 1cf93c */
    . += 4;
    *(.text._ZNK20GameEventFlagStorage4isOnEPK13GameEventFlag)  /* 1cf9a0 */
    . += 16;
    *(.text._ZN17WaveFloatingForce6updateEv)  /* 1cf9d0 */
    . += 20;
    *(.text.rbtree_insert)  /* 1cfa4c */
    *(.text._ZNK21WalkerStateFindPlayer15isInSightPlayerEv)  /* 1cfa54 */
    *(.text._ZN10XanimeCore29calcScaleBlendMayaNoTransformERKN9JGeometry5TVec3IfEES4_)  /* 1cfa60 */
    . += 8;
    *(.text._ZN2MR19calcCameraDistanceZERKN9JGeometry5TVec3IfEE)  /* 1cfc20 */
    . += 8;
    *(.text._ZNK24PauseButtonCheckerInGame20isPermitToMinusPauseEv)  /* 1cfc8c */
    . += 20;
    *(.text._ZN10PlayerLeft7controlEv)  /* 1cfccc */
    *(.text._ZN10CameraInfo7tryHideEv)  /* 1cfcf8 */
    . += 108;
    *(.text._ZNK17NrvLavaProminence15HostTypeNrvWait7executeEP5Spine)  /* 1cfe70 */
    . += 8;
    *(.text._ZN18TreasureBoxCracked12attackSensorEP9HitSensorS1_)  /* 1cfe80 */
    . = ALIGN(8192);
    *(.text._ZN13LayoutManager8movementEv)  /* 1d0000 */
    . += 20;
    *(.text.fflush)  /* 1d0094 */
    . += 8;
    *(.text._ZN2MR14convergeRadianEfff)  /* 1d00e0 */
    . += 4;
    *(.text._ZNK13PlanetGravity15isInRangeSquareEf)  /* 1d016c */
    . += 28;
    *(.text._ZN2MR17getPlayerLastMoveEv)  /* 1d01c0 */
    *(.text._ZN18CameraParamChunkIDC2Ev)  /* 1d01c4 */
    . += 40;
    *(.text._ZN12_GLOBAL__N_1L8fitImageEPmRmS1_S1_S1_m.constprop.0)  /* 1d0208 */
    . += 36;
    *(.text._ZN9SpaceMine7exeWaitEv)  /* 1d0530 */
    . += 12;
    *(.text._ZNK12EffectKeeper21isTypeAttributeEffectEPKc)  /* 1d0710 */
    *(.text._ZN13MarioAnimator7setTiltEv)  /* 1d079c */
    . += 32;
    *(.text._ZN10KuriboMini7controlEv)  /* 1d0a44 */
    *(.text._ZNK9HitSensor6isTypeEm)  /* 1d0a84 */
    . += 8;
    *(.text._ZNK10MarioActor11getFrontVecEPN9JGeometry5TVec3IfEE)  /* 1d0aa0 */
    . += 4;
    *(.text._ZNK12ModelManager10getBrkCtrlEv)  /* 1d0ac4 */
    *(.text._ZN2MR12isBckStoppedEPK9LiveActor)  /* 1d0ad0 */
    . += 8;
    *(.text._ZNK7AreaObj11isOnSwitchBEv)  /* 1d0ae0 */
    *(.text._ZNK7NrvCoin10CoinNrvFix7executeEP5Spine)  /* 1d0ae8 */
    . += 28;
    *(.text._ZNK22NrvScenarioSelectScene30ScenarioSelectSceneNrvDeactive7executeEP5Spine)  /* 1d0b40 */
    . += 36;
    *(.text._ZNK12TalkNodeCtrl20getCurrentNodeBranchEv)  /* 1d0ba0 */
    . += 4;
    *(.text._ZNK28GameDataSomeScenarioAccessor16isAlreadyVisitedEv)  /* 1d0bc0 */
    . += 8;
    *(.text._ZN12_GLOBAL__N_1L9findModelEPK12J3DModelData)  /* 1d0be0 */
    . += 4;
    *(.text._ZNK16DepthOfFieldArea14getBlurMinDistEv)  /* 1d0d54 */
    . += 4;
    *(.text._ZN26CollisionCategorizedKeeper8movementEv)  /* 1d0d60 */
    . += 12;
    *(.text._ZN14LightPointCtrl6updateEv)  /* 1d0e38 */
    . += 4;
    *(.text._ZN15FluffWindEffect11exeBrowWindEv)  /* 1d0ea4 */
    . += 64;
    *(.text._ZN21BlueStarCupsulePlanet15emitNerveEffectEv)  /* 1d0f68 */
    *(.text._ZN20ImageEffectLocalUtil11drawTextureEP10JUTTexturellhNS_12ETexDrawTypeE)  /* 1d1064 */
    *(.text._ZN7UFOBase7controlEv)  /* 1d11f8 */
    . += 8;
    *(.text._ZN15TrickRabbitSnow17calcAndSetBaseMtxEv)  /* 1d1380 */
    *(.text._ZN6TDDraw11closeDirectEv)  /* 1d1388 */
    . += 184;
    *(.text._ZN10CameraAnim8setParamEPhf)  /* 1d1544 */
    . += 4;
    *(.text._ZNK18NrvSuperSpinDriver27SuperSpinDriverNrvEmptyWait7executeEP5Spine)  /* 1d1578 */
    *(.text.renderWorker)  /* 1d1580 */
    . += 36;
    *(.text._ZN8J3DModel11calcBumpMtxEv)  /* 1d1700 */
    . += 16;
    *(.text.hostFileStats)  /* 1d1868 */
    . += 24;
    *(.text.PSMTXQuat)  /* 1d18e0 */
    *(.text._ZNK10MarioActor22selectWaterInOutEffectEPKc)  /* 1d19ac */
    *(.text._ZN2MR20diffRadianAroundAxisEPfRKN9JGeometry5TVec3IfEES5_S5_)  /* 1d19b8 */
    . += 60;
    *(.text._ZN12J3DMtxBuffer11calcDrawMtxEmRK3VecRA3_A4_Kf)  /* 1d1bec */
    . += 12;
    *(.text._ZN15ScenarioStarter19isStartBgmOnWelcomeEv)  /* 1d1e10 */
    *(.text._ZN6Rabbit17calcAndSetBaseMtxEv)  /* 1d1ec4 */
    . = ALIGN(8192);
    *(.text._ZN16StarPieceCounter7controlEv)  /* 1d2000 */
    *(.text._ZN9FishGroup7controlEv)  /* 1d2020 */
    . += 4;
    *(.text._ZN11MarioEffect12doCubeEffectEv)  /* 1d2050 */
    . += 60;
    *(.text._ZN2MR15isConnectedWPadEl)  /* 1d21e0 */
    *(.text._ZN6Binder5clearEv)  /* 1d21f0 */
    . += 20;
    *(.text._ZN5Syati7exeWaitEv)  /* 1d2234 */
    . += 16;
    *(.text._ZNK10MarioActor10drawShadowEv)  /* 1d22e4 */
    *(.text._ZN7SurfRay7controlEv)  /* 1d2538 */
    . += 4;
    *(.text._ZN5Unizo13isBreakGroundEv)  /* 1d25bc */
    *(.text._ZNK22SaveDataHandleSequence4drawEv)  /* 1d2620 */
    . += 8;
    *(.text._ZNK17StarPointerLayout14drawDecorationEv)  /* 1d2674 */
    . += 20;
    *(.text._ZN14GCaptureTarget7controlEv)  /* 1d26f0 */
    . += 32;
    *(.text._ZN8NPCActor12attackSensorEP9HitSensorS1_)  /* 1d2760 */
    . += 4;
    *(.text._ZN12XanimePlayer16runNextAnimationEv.part.0)  /* 1d27b0 */
    . += 84;
    *(.text._ZNK17CameraTargetActor11getFrontVecEv)  /* 1d2944 */
    . += 8;
    *(.text._ZNK10MarioActor17getTransForCameraEv)  /* 1d2954 */
    . += 40;
    *(.text._ZN2MR29calcMovingDirectionAlongRailHEP9LiveActorPN9JGeometry5TVec3IfEERKS4_fPb)  /* 1d2984 */
    . += 12;
    *(.text._ZN11MeterLayout18requestForceAppearEv)  /* 1d29ac */
    . += 8;
    *(.text._ZN6Binder4bindERKN9JGeometry5TVec3IfEE)  /* 1d29e0 */
    *(.text._ZNK16WPadAcceleration10isBalancedEv)  /* 1d2e20 */
    . += 8;
    *(.text._ZN23CamTranslatorCharmedFix8setParamEPK16CameraParamChunk)  /* 1d2e48 */
    . += 32;
    *(.text._ZN2MR21getCurrentRailPointNoEPK9LiveActor)  /* 1d2f24 */
    *(.text._calloc_r)  /* 1d2f30 */
    *(.text._ZN2MR22testFpViewStartTriggerEv)  /* 1d3008 */
    *(.text._ZNK14NrvCollectTico18CollectTicoNrvWait7executeEP5Spine)  /* 1d3020 */
    *(.text._ZN11CollectTico7exeWaitEv)  /* 1d3028 */
    . += 44;
    *(.text._ZNK17StarPointerLayout4drawEv)  /* 1d30c0 */
    *(.text._ZN13TurnJointCtrl19setCallBackFunctionEv)  /* 1d3138 */
    . += 24;
    *(.text._ZNK19CamTranslatorFollow9getCameraEv)  /* 1d31e4 */
    *(.text._ZN9EyeBeamer8calcAnimEv)  /* 1d31ec */
    . += 68;
    *(.text._ZN5Mario29updateAndClearStrideParameterEv)  /* 1d32c0 */
    . += 40;
    *(.text._ZN7SeaGull7controlEv)  /* 1d3400 */
    *(.text._ZN2MR18copyJointAnimationEP8J3DModelS1_)  /* 1d35e0 */
    . += 16;
    *(.text._ZN12ModelManager8calcAnimEv)  /* 1d3688 */
    *(.text._ZN18NameObjExecuteInfo13connectToDrawEv)  /* 1d36d0 */
    . += 4;
    *(.text._ZN2MR22setPlayerRestartIdInfoERK10JMapIdInfo)  /* 1d3748 */
    . += 8;
    *(.text._ZN19WalkerStateFunction15isInSightPlayerEPK9LiveActorRKN9JGeometry5TVec3IfEEPK16WalkerStateParam)  /* 1d376c */
    . += 56;
    *(.text._ZN12MultiEmitter20stopEmitterOnClippedEv)  /* 1d37b4 */
    . += 88;
    *(.text._ZN6TDDraw20setupDirectImmediateEP10JUTTexturemmmmmmhbmbm)  /* 1d38e0 */
    *(.text._ZN11MarioAccess10getBaseMtxEv)  /* 1d3a70 */
    . += 112;
    *(.text._ZNK15StageSwitchCtrl16isOnSwitchAppearEv)  /* 1d3b24 */
    . += 8;
    *(.text._ZN13FaceJointCtrl6updateEv)  /* 1d3b34 */
    . += 4;
    *(.text._ZNK22NrvFirePressureRadiate29FirePressureRadiateNrvRadiate7executeEP5Spine)  /* 1d3b4c */
    . += 12;
    *(.text._ZN2MR30getLensFlareDrawSyncTokenIndexEv)  /* 1d3b60 */
    . += 40;
    *(.text._ZN15StageDataHolder28getStageDataHolderFromZoneIdEi)  /* 1d3ba0 */
    *(.text._ZN11DiskGravity9updateMtxERKN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEE)  /* 1d3be4 */
    . += 4;
    *(.text._ZN2MR25getJ3DShapePacketUserDataEPK14J3DShapePacket)  /* 1d3d60 */
    *(.text._ZNK13CameraContext10getViewMtxEv)  /* 1d3d68 */
    *(.text._ZN2MR16getCameraViewMtxEv)  /* 1d3d70 */
    *(.text._ZN8NPCActor12turnToPlayerEf)  /* 1d3da0 */
    *(.text.submitOp)  /* 1d3e80 */
    . = ALIGN(8192);
    *(.text._ZNK10NrvSeaGull20SeaGullNrvHoverRight7executeEP5Spine)  /* 1d4000 */
    *(.text._ZNK12AudSoundInfo8isUseLpfE10JAISoundID)  /* 1d4008 */
    *(.text._ZN7AudWrap12getSoundInfoEv)  /* 1d4050 */
    . += 8;
    *(.text._ZNK10MarioActor20selectWaterInOutRushEPK9HitSensor)  /* 1d4068 */
    . += 44;
    *(.text._ZN2MR9onSwitchBEP9LiveActor)  /* 1d40a8 */
    *(.text._ZN5Mario23forceSetHeadVecKeepSideERKN9JGeometry5TVec3IfEE)  /* 1d40b0 */
    . += 4;
    *(.text._ZN12EffectKeeper5clearEv)  /* 1d414c */
    *(.text._ZN11ActorShadow19getShadowControllerEPK9LiveActorPKc)  /* 1d4178 */
    *(.text._ZN2MR10diffRadianEff)  /* 1d4180 */
    . += 16;
    *(.text._ZN2MR17shakeCameraStrongEv)  /* 1d4224 */
    . += 4;
    *(.text._ZN11MarioAccess14getPlayerActorEv)  /* 1d4240 */
    *(.text._ZNK11MarioHolder13getMarioActorEv)  /* 1d4250 */
    *(.text._ZN2MR13isGreaterStepEPK11LayoutActorl)  /* 1d4258 */
    *(.text._ZNK2MR10FunctorV0MIPK10MarioActorMS1_KFvvEEclEv)  /* 1d4280 */
    . += 4;
    *(.text.hostGfxTextureDestroy)  /* 1d42a4 */
    . += 76;
    *(.text._ZN11ValveSwitch7exeWaitEv)  /* 1d43a4 */
    *(.text.C3Di_FrameBufBind)  /* 1d440c */
    . += 44;
    *(.text._ZN21DrawBufferShapeDrawer6removeEPK14J3DShapePacket)  /* 1d45a4 */
    . += 36;
    *(.text._ZN14LayoutPaneCtrl5startEPKcm)  /* 1d467c */
    *(.text._ZN25KoopaBattleMapDamagePlate17calcAndSetBaseMtxEv)  /* 1d4738 */
    *(.text._ZN2MR29isStageStatePowerStarAppearedEv)  /* 1d4740 */
    . += 28;
    *(.text._ZN10KameckBeam7controlEv)  /* 1d476c */
    . += 48;
    *(.text.ceilf)  /* 1d47a0 */
    . += 68;
    *(.text._ZN2MR22tryTalkNearPlayerAtEndEP15TalkMessageCtrl)  /* 1d48a4 */
    . += 8;
    *(.text._ZNK12_GLOBAL__N_129GameSystemErrorWatcherNoError7executeEP5Spine)  /* 1d4904 */
    . += 68;
    *(.text._ZN12XanimePlayer20changeTrackAnimationEhm)  /* 1d49e8 */
    *(.text._ZN10MarioActor11updateBlinkEv)  /* 1d4a48 */
    . += 44;
    *(.text._ZN11TimerSwitch7controlEv)  /* 1d4c64 */
    . += 96;
    *(.text._ZNK20NrvMechanicKoopaMini21HostTypeNrvWalkOnRail7executeEP5Spine)  /* 1d4d40 */
    . += 8;
    *(.text._ZNK22NrvWaterPressureBullet25WaterPressureBulletNrvFly7executeEP5Spine)  /* 1d4d50 */
    . += 64;
    *(.text._ZN30FloaterFloatingForceTypeNormal14updateVelocityEb)  /* 1d4d98 */
    *(.text._ZN2MR22setupDrawForNW4RLayoutEfb)  /* 1d4ff8 */
    . += 16;
    *(.text._ZN8Karikari17calcAndSetBaseMtxEv)  /* 1d50a0 */
    . += 68;
    *(.text._ZNK9OceanRing14calcNearestPosERKN9JGeometry5TVec3IfEEPS2_S5_S5_)  /* 1d5144 */
    . += 4;
    *(.text._ZN8JASTrack5TList9cbSeqMainEPv)  /* 1d53d0 */
    *(.text._ZNK10MarioActor16isRequestHipDropEv)  /* 1d53e0 */
    . += 20;
    *(.text._ZN2MR9startAnimEP11LayoutActorPKcm)  /* 1d5430 */
    . += 8;
    *(.text._ZN8JASTrack18setChannelMgrCountEm)  /* 1d5484 */
    . += 212;
    *(.text._ZN5Syati19updateNumRingPassedEv)  /* 1d5698 */
    . += 20;
    *(.text._ZN2MR6isStepEPK9LiveActorl)  /* 1d57a0 */
    *(.text._ZNK19NrvStarPieceShooter15HostTypeNrvWait7executeEP5Spine)  /* 1d57c8 */
    *(.text._ZN2MR8startBasEPK9LiveActorPKcbff)  /* 1d57f0 */
    . += 4;
    *(.text._ZN17StarPointerLayout10rotateTestEv)  /* 1d58c0 */
    . += 40;
    *(.text.__wrap__ZNK19XanimeResourceTable12getGroupInfoEPKc)  /* 1d59e0 */
    . += 48;
    *(.text._ZN2MR9isTalkEndEPK15TalkMessageCtrl)  /* 1d5adc */
    *(.text._ZN9Collision20checkStrikeBallToMapERKN9JGeometry5TVec3IfEEfPK24CollisionPartsFilterBasePK18TriangleFilterBase)  /* 1d5ae0 */
    . += 60;
    *(.text._ZNK12CameraHolder10getIndexOfEPKc)  /* 1d5b60 */
    . += 24;
    *(.text._ZN9Butterfly7controlEv)  /* 1d5bc4 */
    *(.text._ZN12SoundEmitter7controlEv)  /* 1d5c48 */
    . += 32;
    *(.text._Z18JPAGetXYZRotateMtxsssPA4_f)  /* 1d5ca0 */
    . += 4;
    *(.text._ZN17MapPartsRailMover15tryRestartAtEndEv)  /* 1d5d60 */
    *(.text._ZN2MR39isAlreadyVisitedCurrentStageAndScenarioEv)  /* 1d5e00 */
    . += 172;
    *(.text._ZN2MR18validateHitSensorsEP9LiveActor)  /* 1d5ecc */
    . += 4;
    *(.text._ZNK8NPCActor12isPointingSeEv)  /* 1d5ee0 */
    . += 24;
    *(.text._ZN8J3DModel10calcAnmMtxEv)  /* 1d5f20 */
    . = ALIGN(8192);
    *(.text._ZN11JPAResource5drawPEP18JPAEmitterWorkData)  /* 1d6000 */
    . += 264;
    *(.text._ZN7MemPool10DeallocateERK8MemChunk)  /* 1d6408 */
    *(.text.ldexpf)  /* 1d6520 */
    . += 20;
    *(.text.frameCallback)  /* 1d65c0 */
    . += 8;
    *(.text._ZN7UFOBase7exeMoveEv)  /* 1d660c */
    *(.text._ZN9AudSystem25isAlreadyPlayingSoundNearE10JAISoundIDPKN9JGeometry5TVec3IfEEf)  /* 1d6680 */
    . += 32;
    *(.text._ZN14CollisionParts15checkStrikeLineEP7HitInfomRKN9JGeometry5TVec3IfEES6_PK18TriangleFilterBase)  /* 1d6780 */
    . += 4;
    *(.text._ZN15CameraLocalUtil9getTargetEPK6Camera)  /* 1d6a40 */
    *(.text._ZN14CameraDirector9getTargetEv)  /* 1d6a4c */
    *(.text._ZN18CameraTargetHolder3getEv)  /* 1d6a54 */
    . += 8;
    *(.text.__sprint_r)  /* 1d6a64 */
    . += 4;
    *(.text._ZN2MR22isPlayerOnWaterSurfaceEv)  /* 1d6a98 */
    . += 4;
    *(.text._ZN15ClipAreaMovable20movementMoveFunctionEv)  /* 1d6aa0 */
    . += 20;
    *(.text._ZN15HitSensorKeeper18invalidateBySystemEv)  /* 1d6b20 */
    . += 76;
    *(.text._ZN7Kinopio17calcAndSetBaseMtxEv)  /* 1d6ba8 */
    . += 240;
    *(.text._ZN14ActorLightCtrl5resetEv)  /* 1d6f98 */
    . += 40;
    *(.text._ZNK14NrvBegomanBaby21HostTypeNrvNoCalcWait7executeEP5Spine)  /* 1d70ac */
    . += 8;
    *(.text._ZN2MR18scaleMtxToLocalMtxEPA4_fS1_RKN9JGeometry5TVec3IfEE)  /* 1d70d0 */
    *(.text._ZN26ViewProjmapEffectMtxSetter6updateEv)  /* 1d70e0 */
    . += 4;
    *(.text._ZN14JPABaseEmitter21processTillStartFrameEv)  /* 1d7188 */
    *(.text.__aeabi_read_tp)  /* 1d71c8 */
    *(.text.hostDebugGxSkip)  /* 1d71d4 */
    *(.text._ZN6TDDraw14directTexCoordEff)  /* 1d71e4 */
    . += 48;
    *(.text._ZN17JPAEmitterManager18forceDeleteEmitterEP14JPABaseEmitter)  /* 1d7244 */
    . += 24;
    *(.text._ZN13SpotMarkLight7controlEv)  /* 1d72b4 */
    . += 20;
    *(.text._ZN9MarioWall8isCancelEv)  /* 1d7360 */
    . += 28;
    *(.text._ZN2MR19isExistMapCollisionERKN9JGeometry5TVec3IfEES4_)  /* 1d7424 */
    . += 24;
    *(.text.C3D_FrameDrawOn)  /* 1d7484 */
    . += 24;
    *(.text._ZN11MarioAccess8isInRushEv)  /* 1d74e4 */
    . += 12;
    *(.text._ZN9StarPiece11exeFloatingEv)  /* 1d7520 */
    *(.text._ZN17MapPartsRailMover12restartAtEndEv)  /* 1d7670 */
    . += 4;
    *(.text._ZN16DynamicJointCtrl6updateEv)  /* 1d774c */
    . += 12;
    *(.text._ZN15J3DMtxCalcNoAnmI27J3DMtxCalcCalcTransformMaya24J3DMtxCalcJ3DSysInitMayaE4calcEv)  /* 1d77e0 */
    *(.text._ZN21JointControlDelegatorI14PunchingKinokoE25calcJointMatrixAfterChildEPN9JGeometry10TPosition3INS2_9TMatrix34INS2_10SMatrix34CIfEEEEEERK19JointControllerInfo)  /* 1d77f4 */
    . += 48;
    *(.text._ZN13MarioAnimator9setHomingEv)  /* 1d7884 */
    . += 96;
    *(.text._ZNK14CameraManEvent14isCollisionOffEv)  /* 1d7cec */
    . += 52;
    *(.text._ZNK20NrvClipAreaDropLaser24ClipAreaDropLaserNrvMove7executeEP5Spine)  /* 1d7dac */
    *(.text.hostGfxArenaUse)  /* 1d7db4 */
    . += 20;
    *(.text._ZN12CameraFollow4calcEv)  /* 1d7e40 */
    *(.text._ZN20CoconutTreeLeafGroup7controlEv)  /* 1d7ec0 */
    . = ALIGN(8192);
    *(.text._ZNK22SaveDataHandleSequence8isActiveEv)  /* 1d8000 */
    . += 16;
    *(.text._ZN16GameDataFunction17isOnGameEventFlagEPKc)  /* 1d802c */
    *(.text._ZN13LightFunction18loadActorLightInfoEPK14ActorLightInfo)  /* 1d8064 */
    . += 4;
    *(.text._Z20rvlNativeBatchPacketP14J3DShapePacketPK14ActorLightInfob)  /* 1d806c */
    . += 4;
    *(.text._ZN12PenguinCoach7exePrepEv)  /* 1d8adc */
    *(.text._ZN16DrawBufferHolder6activeEP9LiveActorll)  /* 1d8be8 */
    . += 4;
    *(.text._ZNK16CameraParamChunk11getVPanAxisEPN9JGeometry5TVec3IfEE)  /* 1d8c40 */
    *(.text._ZNK7WarpPod12drawCylinderEm)  /* 1d8ca4 */
    *(.text.C3D_GetAttrInfo)  /* 1d9460 */
    . += 72;
    *(.text._ZN14SwingRopePoint9updatePosEf)  /* 1d94c8 */
    . += 16;
    *(.text._ZNK15WPadInfoChecker10getBatteryEv)  /* 1d9524 */
    *(.text._ZN11BatteryInfo11exeNoneHideEv)  /* 1d952c */
    . += 12;
    *(.text.__syscall_lock_release)  /* 1d9580 */
    *(.text._ZNK12ModelManager15getJ3DModelDataEv)  /* 1d9584 */
    . += 68;
    *(.text._ZN10MarioActor16playCommonEffectEPKc)  /* 1d95e0 */
    . += 12;
    *(.text._ZN9LiveActor10calcAnmMtxEv.part.0)  /* 1d9b00 */
    . += 8;
    *(.text._ZNK15NrvClipAreaDrop19ClipAreaDropNrvWait7executeEP5Spine)  /* 1d9c48 */
    *(.text._ZN8JASTrack5TList7seqMainEv)  /* 1d9c50 */
    . += 28;
    *(.text._ZN22BegomanAttackPermitter7controlEv)  /* 1d9dd0 */
    . += 16;
    *(.text._ZNK15HitSensorKeeper13getSensorInfoEPKc)  /* 1d9dec */
    *(.text._ZN16DemoCameraKeeper6updateEv)  /* 1d9e80 */
    . += 24;
    *(.text._ZN11JPAKeyBlock4calcEf)  /* 1d9ee8 */
    . = ALIGN(8192);
    *(.text._ZN13HipDropSwitch17calcAndSetBaseMtxEv)  /* 1da000 */
    *(.text._ZNK20ShadowControllerList13getControllerEm)  /* 1da024 */
    *(.text._ZNK26NrvIronCannonLauncherPoint30IronCannonLauncherPointNrvWait7executeEP5Spine)  /* 1da030 */
    . += 8;
    *(.text._ZN2MR19isNullOrEmptyStringEPKc)  /* 1da040 */
    . += 4;
    *(.text._ZN5Mario13decideInertiaEf)  /* 1da05c */
    . += 20;
    *(.text._ZN2MR14isFloorPolygonEf)  /* 1da2c0 */
    . += 68;
    *(.text.hostGfxDrawAgain)  /* 1da344 */
    . += 8;
    *(.text._ZN4nw4r3lyt6Window8DrawSelfERKNS0_8DrawInfoE)  /* 1da3a0 */
    . += 28;
    *(.text._ZN2MR14isSensorPlayerEPK9HitSensor)  /* 1da524 */
    *(.text._ZN11PlantMember11animControlEP10PlantGroup)  /* 1da52c */
    . += 8;
    *(.text._ZNK11NrvTicoRail18TicoRailNrvGoodBye7executeEP5Spine)  /* 1da5b8 */
    . += 4;
    *(.text.onVBlank1)  /* 1da5c4 */
    . += 4;
    *(.text._ZN10MarioActor11calcHeadPosEv)  /* 1da614 */
    . += 20;
    *(.text._ZN18JAISoundParamsMove10moveVolumeEfm)  /* 1da68c */
    *(.text._ZNK20KoopaBattleMapPlanet10getBaseMtxEv)  /* 1da6bc */
    *(.text._ZN18CameraParamChunkID13createEventIDElPKc)  /* 1da6c4 */
    . += 4;
    *(.text._ZN12ShootingStar19exeWaitForNextShootEv)  /* 1da764 */
    . += 104;
    *(.text._ZNK16KCollisionServer11searchBlockEPlRKmS2_S2_)  /* 1da8a0 */
    . += 8;
    *(.text._ZN13KoopaFunction24getKoopaViewSwitchKeeperEP5Koopa)  /* 1da970 */
    . += 16;
    *(.text._ZNK20ImageEffectStateImpl16StateBloomNormal9getEffectEv)  /* 1da98c */
    . += 4;
    *(.text._ZNK19XanimeResourceTable13findResMotionEPKc)  /* 1da9a4 */
    *(.text._ZN18AudGenericAudible_ILi4E24JAUDopplerAudibleChannel23JAUDopplerAudibleAbsPosE4calcEv)  /* 1daa20 */
    . += 8;
    *(.text._ZN2MR38isGalaxyQuickCometAppearInCurrentStageEv)  /* 1daa68 */
    *(.text._ZNK7BckCtrl4findEPKc)  /* 1daa74 */
    . += 48;
    *(.text._ZN9CameraMan8activateEP14CameraDirector)  /* 1dab5c */
    *(.text._ZNK12TalkDirector15isNormalTalkingEv)  /* 1dab80 */
    *(.text._ZN2MR21setMapSondCodeGravityEPK9LiveActorl)  /* 1daba4 */
    *(.text._ZN2MR15isNormalTalkingEv)  /* 1dabb4 */
    . += 8;
    *(.text._ZNK16KCollisionServer8outCheckEPKN9JGeometry5TVec3IfEES4_PNS_3V3uES6_)  /* 1dabe4 */
    . += 180;
    *(.text._ZNK13CameraManGame18isZeroFrameMoveOffEv)  /* 1dadd4 */
    . += 28;
    *(.text._ZN8JASTrack4muteEb)  /* 1dae20 */
    . += 4;
    *(.text._ZN2MR13onDiffFlagBrkEPmPK15J3DAnmTevRegKeyPKc)  /* 1dae48 */
    *(.text._ZN2MR10setBrkRateEPK9LiveActorf)  /* 1dae54 */
    . += 40;
    *build/3ds/obj/src/Game/Camera/CameraFollow.o(.text._ZN9JGeometry9TMatrix34INS_10SMatrix34CIfEEE6invertERKS3_.isra.0)  /* 1daea0 */
    . += 248;
    *(.text._ZNK19StarPointerDirector24getStarPointerControllerEl)  /* 1db0e4 */
    *(.text._ZNK19NrvHomeButtonLayout24HomeButtonLayoutDeactive7executeEP5Spine)  /* 1db0f8 */
    *(.text.LightEvent_Wait)  /* 1db100 */
    *(.text._ZN17MainLoopFramework8clearEfbE8_GXColor)  /* 1db1ac */
    . += 80;
    *(.text._ZNK12NrvJetTurtle16JetTurtleNrvWait7executeEP5Spine)  /* 1db20c */
    . += 32;
    *(.text._ZN2MR15startMoveActionEP8NPCActor.part.0)  /* 1db234 */
    . += 16;
    *(.text._ZN13BreakableCage7exeWaitEv)  /* 1db2a8 */
    . += 16;
    *(.text._ZNK15MapPartsRotator8isMovingEv)  /* 1db358 */
    . += 8;
    *(.text._ZNK20GalaxyStatusAccessor12hasPowerStarEl)  /* 1db36c */
    . += 8;
    *(.text._ZNK11CubeGravity17calcCornerGravityERKN9JGeometry5TVec3IfEElPS2_Pf)  /* 1db3a4 */
    . += 96;
    *(.text._ZN12_GLOBAL__N_1L11waitForTickEmt)  /* 1db5e8 */
    . += 36;
    *(.text._ZNK10WPadButton14testButtonDownEv)  /* 1db770 */
    *(.text._ZNK17NrvBenefitItemObj15HostTypeNrvWait7executeEP5Spine)  /* 1db780 */
    . += 32;
    *(.text._ZN5Unizo7controlEv)  /* 1db7a8 */
    . += 4;
    *(.text._ZN2MR17calcPointRadius2DERKN9JGeometry5TVec3IfEEf)  /* 1db8e8 */
    . += 8;
    *(.text._Z14JMAEulerToQuatsssP10Quaternion)  /* 1dba00 */
    *(.text._ZN6JPA3DS10loadTexMtxEPA4_Kf)  /* 1dbaa8 */
    *(.text._ZN15CameraLocalUtil30testCameraPadTriggerRoundRightEv)  /* 1dbab4 */
    *(.text._ZNK16NrvRotateMoveObj12HostTypeStop7executeEP5Spine)  /* 1dbae0 */
    *(.text._ZNK15CameraTargetMtx8getUpVecEv)  /* 1dbae8 */
    . += 8;
    *(.text._ZN14CameraDirector24calcViewMtxFromPoseParamEPN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEEPK15CameraPoseParam)  /* 1dbaf8 */
    . += 72;
    *(.text._ZN2MR21makeMtxUpNoSupportPosEPN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEERKNS0_5TVec3IfEESB_)  /* 1dbdf0 */
    *(.text._ZN2MR16sendArbitraryMsgEmP9HitSensorS1_)  /* 1dbe60 */
    . += 8;
    *(.text._ZN2MR27testPadButtonAnyWithoutHomeEl)  /* 1dbe78 */
    . = ALIGN(8192);
    *(.text._ZNK10NrvCreeper14CreeperNrvFree7executeEP5Spine)  /* 1dc000 */
    *(.text._ZNK10MarioActor17drawIndirectModelEv)  /* 1dc004 */
    . += 108;
    *(.text.__syscall_lock_release_recursive)  /* 1dc224 */
    *(.text._malloc_r)  /* 1dc228 */
    . += 104;
    *(.text._ZN10DrawBuffer14resetLightSortEPK14ActorLightCtrl)  /* 1dcabc */
    . += 52;
    *(.text._ZN2MR23isPlayerTeresaDisappearEv)  /* 1dcb40 */
    *(.text._ZN2MR17getEaseInOutValueEffff)  /* 1dcb44 */
    . += 12;
    *(.text.C3D_UpdateUniforms)  /* 1dcbc0 */
    . += 28;
    *(.text._ZN12CameraFollow20checkValidityOfRoundERKN9JGeometry5TVec3IfEES4_)  /* 1dce50 */
    . += 32;
    *(.text._ZN15HitSensorKeeper5clearEv)  /* 1dd1a4 */
    . += 20;
    *(.text.nw4cBankNote)  /* 1dd1f0 */
    . += 36;
    *(.text._ZN19StarPointerGuidance17request1PGuidanceEPKcb)  /* 1dd4e4 */
    . += 40;
    *(.text._ZNK8JMapInfo11findElementIPKcEE12JMapInfoIterS2_T_i)  /* 1dd5a8 */
    . += 16;
    *(.text._ZN7SeaGull11updateHoverEv)  /* 1dd650 */
    . += 12;
    *(.text._ZN2MR17getFloorCodeIndexERK12JMapInfoIter)  /* 1dda44 */
    *(.text._ZNK15ParallelGravity12isInBoxRangeERKN9JGeometry5TVec3IfEEPf)  /* 1dda68 */
    *(.text._ZN14BenefitItemObj7exeWaitEv)  /* 1ddbf0 */
    . += 4;
    *(.text.__syscall_lock_acquire)  /* 1ddca0 */
    *(.text._ZN2MR14setEffectColorEP9LiveActorPKchhhhhh)  /* 1ddca4 */
    . += 12;
    *(.text._ZN2MR25calcPlayerFaceStareVectorEPN9JGeometry5TVec3IfEEPA4_fS5_)  /* 1ddd24 */
    *(.text._ZN12ModelManager4calcEv)  /* 1dde70 */
    . += 12;
    *(.text._ZN2MR28moveCoordAndCheckPassPointNoEP9LiveActorf)  /* 1ddef0 */
    . = ALIGN(8192);
    *(.text._ZN10MarioActor17updateSearchLightEv)  /* 1de000 */
    . += 12;
    *(.text._ZN2MR18calcMomentRollBallEPN9JGeometry5TVec3IfEERKS2_S5_f)  /* 1de0c0 */
    . += 20;
    *(.text.flushWrittenData)  /* 1de1cc */
    *(.text._ZN2MR18setBtkFrameAndStopEPK9LiveActorf)  /* 1de508 */
    . += 40;
    *(.text.f32tof24)  /* 1de568 */
    . += 72;
    *(.text._ZN14CameraDirector17endEventAtLandingElPKcl)  /* 1de5e4 */
    *(.text._ZN20SkeletalFishBossHead8calcAnimEv)  /* 1de664 */
    . += 52;
    *(.text._ZN5Gesso7controlEv)  /* 1de6e8 */
    . += 4;
    *(.text._ZN11SensorGroup3addEP9HitSensor)  /* 1de8e8 */
    . += 128;
    *(.text._ZN12ModelManager8calcViewEv)  /* 1de984 */
    . += 12;
    *(.text._ZNK10MarioActor15drawSpinInhibitEv)  /* 1de9ac */
    *(.text._ZNK11NrvBasaBasa16BasaBasaNrvChase7executeEP5Spine)  /* 1de9b0 */
    . += 104;
    *(.text._ZN5JAISe17JAISeMgr_startID_E10JAISoundIDPKN9JGeometry5TVec3IfEEP11JAIAudience)  /* 1dea20 */
    . += 12;
    *(.text._ZN2MR25connectToSceneTemporarilyEP7NameObj)  /* 1dea84 */
    . += 44;
    *(.text._ZN12AudAudience_ILi4E17AudDopplerAudibleILi4EE23AudDopplerAudienceState31AudAudience_withSetting_dopplerE13deleteAudibleEP10JAIAudible)  /* 1deb28 */
    . += 8;
    *(.text._ZN2MR17showModelIfHiddenEP9LiveActor)  /* 1deb44 */
    . += 88;
    *(.text._ZN2MR26isConnectToDrawTemporarilyEPK7NameObj)  /* 1dec10 */
    . += 4;
    *(.text._ZN11MirrorActor8calcAnimEv)  /* 1dec60 */
    . += 8;
    *(.text._ZN2MR23getCurrentStartCameraIdEv)  /* 1dec8c */
    . += 8;
    *(.text._ZN15BeamGoRoundBeam15updateHitSensorEP9HitSensor)  /* 1deca4 */
    . += 16;
    *(.text._ZNK13BrightObjBase15getBrightCenterEv)  /* 1ded2c */
    . += 4;
    *(.text._ZNK12NrvButterfly12HostTypeWait7executeEP5Spine)  /* 1ded40 */
    . += 4;
    *(.text._ZNK15StageSwitchCtrl19isValidSwitchAppearEv)  /* 1ded4c */
    . += 20;
    *(.text._ZNK18CameraTargetPlayer16isOnWaterSurfaceEv)  /* 1ded70 */
    *(.text._ZN17AudDopplerAudibleILi4EED0Ev)  /* 1ded74 */
    . += 4;
    *(.text._ZNK18CameraTargetHolder8isMovingEv)  /* 1dedac */
    . += 16;
    *(.text._ZNK11NrvHoneyBee15HoneyBeeNrvWait7executeEP5Spine)  /* 1dedf0 */
    *(.text._ZN20ShadowControllerList11requestCalcEv)  /* 1dee20 */
    *(.text._ZN15TalkMessageCtrl11requestTalkEv)  /* 1dee8c */
    *(.text._ZNK12XanimePlayer17getCurrentBckNameEv)  /* 1dee94 */
    . += 112;
    *(.text._ZN2MR20invalidateHitSensorsEP9LiveActor)  /* 1def0c */
    . += 8;
    *(.text._ZN14PunchingKinoko17calcAndSetBaseMtxEv)  /* 1def24 */
    *(.text._ZN9J3DTexMtx4calcEPA4_Kf)  /* 1def80 */
    *(.text._ZN11J3DMaterial4calcEPA4_Kf)  /* 1def84 */
    *(.text._ZN8NPCActor17calcAndSetBaseMtxEv)  /* 1deff0 */
    . += 428;
    *(.text._ZNK15CollisionShadow13drawVolumeBoxERKN9JGeometry5TVec3IfEES4_)  /* 1df300 */
    . += 20;
    *(.text._ZN9LiveActor8calcAnimEv)  /* 1df540 */
    *(.text._ZN8ChipBase7controlEv)  /* 1df5a0 */
    *(.text._ZN2MR7offBindEP9LiveActor)  /* 1df604 */
    . += 16;
    *(.text._ZN2MR22isPressedRoofAndGroundEPK9LiveActor)  /* 1df620 */
    . += 20;
    *(.text._Z7loadPrjPK18JPAEmitterWorkDataPA4_Kf)  /* 1df71c */
    . += 76;
    *(.text._ZN11JPAFieldAir4calcEP18JPAEmitterWorkDataP13JPAFieldBlockP15JPABaseParticle)  /* 1df78c */
    . += 4;
    *(.text._ZN12_GLOBAL__N_1L10calcRotateEP9LiveActorRKN9JGeometry5TVec3IfEEf)  /* 1df800 */
    . += 28;
    *(.text._ZN12_GLOBAL__N_1L18updateMovingPointsEP18ElectricRailMoving)  /* 1dfae4 */
    *(.text._ZN13ClippingJudge8movementEv)  /* 1dfda4 */
    *(.text._ZN22GameSystemErrorWatcher8movementEv)  /* 1dfee0 */
    . = ALIGN(8192);
    *(.text._ZN18NameObjExecuteInfo16disconnectToDrawEv)  /* 1e0000 */
    . += 12;
    *(.text._Z12JPAGetDirMtxRKN9JGeometry5TVec3IfEEPA4_f)  /* 1e0080 */
    . += 16;
    *(.text._ZN15TalkStateNormal4prepEPK15TalkMessageCtrl)  /* 1e019c */
    *(.text._ZN5Mario14checkSidePressEv)  /* 1e02c4 */
    . += 16;
    *(.text._ZN4nw4r3lyt8Material7SetupGXEbh)  /* 1e0fc0 */
    . += 12;
    *(.text._ZN2MR17getPlayerTriggerZEv)  /* 1e1164 */
    . += 20;
    *(.text._ZN2MR20isSensorPlayerOrRideEPK9HitSensor)  /* 1e1190 */
    *(.text._ZNK14NrvCrystalCage18CrystalCageNrvWait7executeEP5Spine)  /* 1e11c0 */
    *(.text._ZN2MR11addTransMtxEPA4_fRKN9JGeometry5TVec3IfEE)  /* 1e11c8 */
    . += 104;
    *(.text._ZNK12NrvAirBubble16AirBubbleNrvMove7executeEP5Spine)  /* 1e1264 */
    . += 20;
    *(.text._ZN16KCollisionServer3V3u12setUsingCastERKN9JGeometry5TVec3IfEE)  /* 1e1280 */
    . += 4;
    *(.text._ZN20ImageEffectLocalUtil16setupDrawTextureEv)  /* 1e12ac */
    . += 56;
    *(.text.efbSources)  /* 1e1388 */
    . += 8;
    *(.text._ZN2MR24calcVelocityMoveToTargetEPN9JGeometry5TVec3IfEEPK9LiveActorRKS2_f)  /* 1e13e4 */
    . += 84;
    *(.text._ZNK9BigBubble6isDrawEv)  /* 1e1484 */
    *(.text._ZNK15StageDataHolder23getCurrentStartCameraIdEv)  /* 1e14c8 */
    . += 12;
    *(.text._ZN11RushEndInfoC2EP9LiveActormRKN9JGeometry5TVec3IfEEbm)  /* 1e1534 */
    *(.text._ZN6TDDraw15setDirectStagesEPK12HostGfxStagemP10JUTTextureS4_S4_)  /* 1e1580 */
    . += 12;
    *(.text.hostDebugCheckStall)  /* 1e1620 */
    . += 152;
    *(.text.__ieee754_fmodf)  /* 1e1750 */
    . += 16;
    *(.text._ZN2MR14isFallNextMoveERKN9JGeometry5TVec3IfEES4_S4_fffPK18TriangleFilterBase)  /* 1e1974 */
    . += 16;
    *(.text._ZN15AudBgmConductor21movementPinchEventBgmEv)  /* 1e1aec */
    *(.text._ZNK12TalkNodeCtrl21getCurrentNodeMessageEv)  /* 1e1c00 */
    . += 116;
    *(.text._ZN33FunctionAsyncExecutorOnMainThread6updateEv)  /* 1e1c90 */
    . += 20;
    *(.text._ZN2MR11isOnSwitchAEPK9LiveActor)  /* 1e1d20 */
    . += 4;
    *(.text._ZN2MR14isBindedGroundEPK9LiveActor)  /* 1e1d2c */
    . += 20;
    *(.text._ZNK18NrvScenarioStarter23ScenarioStarterRailMove7executeEP5Spine)  /* 1e1d64 */
    *(.text._ZNK7NrvRock11RockNrvMove7executeEP5Spine)  /* 1e1d6c */
    *(.text._ZNK14BezierRailPart7calcPosEPN9JGeometry5TVec3IfEEf)  /* 1e1d74 */
    *(.text._ZN2MR34isPlayerPointedBy2POnTriggerButtonEv)  /* 1e1e04 */
    . += 32;
    *(.text._ZNK22NrvLavaHomeVolcanoFlow12HostTypeWait7executeEP5Spine)  /* 1e1e44 */
    *(.text._ZN20ImageEffectStateImpl17StateDepthOfField12setIntensityEf)  /* 1e1e4c */
    . += 16;
    *(.text._ZN16DrawBufferHolder8deactiveEP9LiveActorll)  /* 1e1e84 */
    . = ALIGN(8192);
    *(.text._ZN2MR19isInShadeFromTheSunERKN9JGeometry5TVec3IfEEf)  /* 1e2000 */
    *(.text._ZN10OnlyCamera8calcPoseEP9CameraMan)  /* 1e20ac */
    *(.text._ZN15CameraLocalUtil8getUpVecEPK9CameraMan)  /* 1e2110 */
    . += 4;
    *(.text._ZN19NameObjListExecutor17entryDrawBuffer2DEv)  /* 1e2120 */
    . += 8;
    *(.text._ZN5Mario14moveSlopeSlideEv)  /* 1e2134 */
    *(.text._ZN8JASTrack6setIIREPKs)  /* 1e2460 */
    . += 4;
    *(.text._ZN10JSUPtrList6appendEP10JSUPtrLink)  /* 1e2494 */
    *(.text._ZNK20GameSequenceDirector4drawEv)  /* 1e2570 */
    . += 4;
    *(.text.runNextOp)  /* 1e25a0 */
    . += 44;
    *(.text._ZNK33NrvFloaterFloatingForceTypeSpring12HostTypeWait7executeEP5Spine)  /* 1e3ed0 */
    . += 40;
    *(.text._ZNK4nw4r3lyt13AnimTransform12GetFrameSizeEv)  /* 1e3f00 */
    . += 4;
    *(.text._ZNK21CamTranslatorParallel9getCameraEv)  /* 1e3f10 */
    . = ALIGN(8192);
    *(.text.__wrap__ZN5Mario14calcDistToCeilEb)  /* 1e4000 */
    . += 108;
    *(.text._ZNK12ElectricBall10getBaseMtxEv)  /* 1e40d4 */
    . += 4;
    *(.text._ZN2MR15clearHitSensorsEP9LiveActor)  /* 1e40e0 */
    *(.text._ZN2MR33isStageStateScenarioOpeningCameraEv)  /* 1e40f0 */
    *(.text._ZNK9GameScene27isExecScenarioOpeningCameraEv)  /* 1e40f4 */
    . += 36;
    *(.text._ZNK9LiveActor12getNerveStepEv)  /* 1e4124 */
    *(.text._ZN9SignBoard7controlEv)  /* 1e4130 */
    *(.text.__wrap__ZN9LiveActor8movementEv)  /* 1e4134 */
    . += 124;
    *(.text._ZNK8NrvUnizo12UnizoNrvWait7executeEP5Spine)  /* 1e4408 */
    . += 28;
    *(.text._ZN13LightCylinder17calcAndSetBaseMtxEv)  /* 1e442c */
    . += 4;
    *(.text._ZN12_GLOBAL__N_1L13drawFrameRectEffffmPvPKf.constprop.0)  /* 1e4444 */
    . += 40;
    *(.text._ZN14AudSoundObject15setCutoffToPortEP14JAISoundHandle10JAISoundID)  /* 1e45e8 */
    *(.text._ZN17SideSpikeMoveStep7exeWaitEv)  /* 1e4600 */
    . += 24;
    *(.text.OSWakeupThread)  /* 1e4700 */
    *(.text._ZN13AnmPlayerBase5startEPKc)  /* 1e4808 */
    . += 20;
    *(.text.__wrap__ZN26CollisionCategorizedKeeper26createAreaPolygonListArrayEP8TrianglemPN9JGeometry5TVec3IfEEm)  /* 1e48a0 */
    . += 16;
    *(.text._ZN2MR13resetPositionEP9LiveActorRKN9JGeometry5TVec3IfEE)  /* 1e4ae4 */
    . += 4;
    *(.text._ZN2MR10blendColorEP8_GXColorRKS0_S3_f)  /* 1e4b04 */
    . += 8;
    *(.text._ZNK15TalkMessageCtrl13inMessageAreaEv)  /* 1e4bc0 */
    *(.text._ZN11LavaFloater7controlEv)  /* 1e4c38 */
    *(.text._ZN15AudioEffectArea8movementEv)  /* 1e4ca0 */
    . += 68;
    *(.text._ZN17WaterAreaFunction28isCameraInWaterForCameraUtilEv)  /* 1e4d80 */
    *(.text._ZN10CameraInfo8movementEv)  /* 1e4da8 */
    *(.text._ZN2MR19getZonePlacementMtxERK12JMapInfoIter)  /* 1e4db8 */
    . += 12;
    *(.text._ZNK19SpinDriverShootPath13calcDirectionEPN9JGeometry5TVec3IfEEff)  /* 1e4de8 */
    . += 12;
    *(.text.hostStreamHoldsChannel)  /* 1e4ea4 */
    . += 48;
    *(.text._ZNK28NrvSubmarineVolcanoBigColumn32SubmarineVolcanoBigColumnNrvWait7executeEP5Spine)  /* 1e4eec */
    . += 4;
    *(.text._ZNK16NrvPenguinSkater20PenguinSkaterNrvWait7executeEP5Spine)  /* 1e4f04 */
    . += 4;
    *(.text._ZN17WaterAreaFunction18getCameraWaterInfoEv)  /* 1e4f10 */
    . += 184;
    *(.text._ZNK14NrvCandlestand12HostTypeBurn7executeEP5Spine)  /* 1e4ff0 */
    . += 4;
    *(.text._ZN5Mario16checkWallJumpHitEv)  /* 1e5024 */
    . += 8;
    *(.text.setSweep)  /* 1e532c */
    *(.text._ZN19WaterPressureBullet6exeFlyEv)  /* 1e53b8 */
    *(.text._ZN2MR19isBindedGroundBrakeEPK9LiveActor)  /* 1e560c */
    . += 12;
    *(.text._Z11DsyncFrame2mmm)  /* 1e5688 */
    . += 36;
    *(.text._ZNK13NrvBallOpener17BallOpenerNrvWait7executeEP5Spine)  /* 1e572c */
    *(.text._ZN12ModelManager8startBckEPKcS1_)  /* 1e5778 */
    *(.text._ZN4Rock19startRollLevelSoundEb)  /* 1e57e4 */
    . += 20;
    *(.text._ZNK8NrvGesso12GessoNrvWait7executeEP5Spine)  /* 1e58e8 */
    *(.text._ZN18CameraParamChunkID13createStartIDElt)  /* 1e58f0 */
    . += 28;
    *(.text._ZNK16KCollisionServer13getFaceNormalEPK12KC_PrismData)  /* 1e59a8 */
    *(.text._ZNK7NrvCoin16CoinNrvNonActive7executeEP5Spine)  /* 1e59c0 */
    . += 8;
    *(.text._ZN2MR10isExistBtpEPK9LiveActorPKc)  /* 1e5a04 */
    . += 92;
    *(.text._ZN12MultiEmitter17setGlobalEnvColorEhhhl)  /* 1e5ac8 */
    *(.text._ZN20MultiEmitterCallBack18resetFollowCurrentEv)  /* 1e5b8c */
    . += 12;
    *(.text._ZNK16CameraParamChunk13isAntiBlurOffEv)  /* 1e5ba8 */
    *(.text._ZNK15CameraTargetMtx11getPositionEv)  /* 1e5bb8 */
    . += 4;
    *(.text._ZN18CameraTargetPlayer8movementEv)  /* 1e5bc4 */
    . += 40;
    *(.text._ZNK20NrvStarPointerLayout21HostTypeNrvInvalidate7executeEP5Spine)  /* 1e5da8 */
    *(.text._ZNK12ScenarioData12getValueBoolEPKclPb)  /* 1e5db0 */
    . += 12;
    *(.text._ZN22GameSystemErrorWatcher21updateWiiRemoteStatusEv.part.0)  /* 1e5e50 */
    . = ALIGN(8192);
    *(.text._ZN15CameraLocalUtil29testCameraPadTriggerRoundLeftEv)  /* 1e6000 */
    *(.text._ZNK10WPadButton12testTriggerCEv)  /* 1e602c */
    . += 4;
    *(.text.C3D_StencilOp)  /* 1e6040 */
    . += 24;
    *(.text._ZN6TDDraw13drawLineWidthERKN9JGeometry5TVec3IfEES4_mh)  /* 1e607c */
    . += 40;
    *(.text._ZNK15CameraTargetMtx16getGravityVectorEv)  /* 1e60bc */
    . += 8;
    *(.text._ZN2MR14getBckFrameMaxEPK9LiveActorPKc)  /* 1e60cc */
    . += 8;
    *(.text._ZNK7NrvRock13RockNrvAppear7executeEP5Spine)  /* 1e60fc */
    *(.text._ZN10MarioActor6doRushEv.part.0)  /* 1e6104 */
    . += 40;
    *(.text._ZNK12ElectricRail4drawEv)  /* 1e641c */
    . += 8;
    *(.text._ZNK14AutoEffectInfo7getNameEv)  /* 1e6528 */
    . += 72;
    *(.text._ZNK11ConeGravity20calcOwnGravityVectorEPN9JGeometry5TVec3IfEEPfRKS2_)  /* 1e6584 */
    *(.text._ZN11CameraTower4calcEv)  /* 1e6c04 */
    . += 48;
    *(.text._ZN2MR15isOperatingWPadEl)  /* 1e7040 */
    . += 16;
    *(.text._ZNK20ParticleDrawExecutor17drawAfterIndirectEv)  /* 1e7090 */
    *(.text._ZNK30GameSystemResetAndPowerProcess4drawEv)  /* 1e70e0 */
    . += 40;
    *(.text._ZN6TDDraw21drawDirectSimpleModelEP12J3DModelData)  /* 1e71d0 */
    . += 24;
    *(.text._ZN20MultiEmitterCallBack21setScaleFromHostScaleEP14JPABaseEmitterRKN9JGeometry5TVec3IfEEbb)  /* 1e7344 */
    . += 28;
    *(.text._ZN2MR20addVelocityToGravityEP9LiveActorf)  /* 1e73ec */
    *(.text._ZN2MR6isDeadEPK11LayoutActor)  /* 1e7420 */
    *(.text.OSDisableInterrupts)  /* 1e7428 */
    *(.text.hostVoiceFrame)  /* 1e7440 */
    . += 32;
    *(.text._ZNK13MarioAnimator8getFrameEv)  /* 1e7a28 */
    . += 12;
    *(.text._ZN13MarioAnimator4calcEv)  /* 1e7a60 */
    . += 36;
    *(.text.__wrap__ZN8Triangle8fillDataEP14CollisionPartsmP9HitSensor)  /* 1e7c84 */
    . += 16;
    *(.text._ZN2MR14updateMaterialEP9LiveActor)  /* 1e7dcc */
    . += 8;
    *(.text._ZN6Camera10setZoneMtxEl)  /* 1e7de0 */
    . += 68;
    *(.text._ZN15CameraLocalUtil7setRollEP9CameraManf)  /* 1e7f20 */
    . = ALIGN(8192);
    *(.text._ZN2MR27disconnectToDrawTemporarilyEP7NameObj)  /* 1e8000 */
    . += 20;
    *(.text._ZN15CameraLocalUtil8getUpVecEPK6Camera)  /* 1e8088 */
    *(.text._ZN15CameraLocalUtil7getRollEPK6Camera)  /* 1e8094 */
    *(.text._ZN5Mario14createAngleMtxEPA4_fb)  /* 1e80a0 */
    *(.text._ZN9JetTurtle7exeWaitEv)  /* 1e8488 */
    *(.text._ZN4FxyzaSERKS_)  /* 1e8764 */
    . += 8;
    *(.text._ZNK14J3DAnmColorKey8getColorEtP8_GXColor)  /* 1e8788 */
    . += 60;
    *(.text._ZNK5Mario18checkWallFloorCodeEt)  /* 1e8a80 */
    . += 28;
    *(.text._ZN12WPadFunction13getWPadRumbleEl)  /* 1e8b08 */
    . += 8;
    *(.text._Z19rvlNativeViewToClipPm)  /* 1e8b20 */
    *(.text._ZNK6Binder8getPlaneEi)  /* 1e8b40 */
    *(.text._ZNK16NrvRotateMoveObj12HostTypeMove7executeEP5Spine)  /* 1e8b54 */
    . += 8;
    *(.text._ZN2MR18tryStartTalkActionEP8NPCActor)  /* 1e8b64 */
    . += 4;
    *(.text._ZN12TalkNodeCtrl13updateMessageEv)  /* 1e8bfc */
    . += 28;
    *(.text.__wrap__ZN2MR14updateMaterialEP9LiveActor)  /* 1e8d20 */
    . += 12;
    *(.text.OSEnableScheduler)  /* 1e8d64 */
    *(.text._ZN11J3DMaterial4diffEm)  /* 1e8d8c */
    . += 20;
    *(.text._ZN6JPA3DS9takeStatsERmS0_S0_)  /* 1e8da4 */
    *(.text._ZN12_GLOBAL__N_1L9takeAwakeEPK11SensorGroupPNS_10AwakeGroupEPPNS_5AwakeE)  /* 1e8dec */
    . += 4;
    *(.text._ZN12XanimePlayer19updateAfterMovementEv)  /* 1e8ea4 */
    *(.text.rvlGXCategoryMark)  /* 1e8fb0 */
    . += 12;
    *(.text._ZN9TalkPeekZ16drawSyncCallbackEt)  /* 1e9020 */
    *(.text._ZNK18NrvMapPartsRotator12HostTypeWait7executeEP5Spine)  /* 1e91c8 */
    *(.text._ZN21SkeletalFishJointCalc9calcJointEPN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEEPKS6_P23SkeletalFishRailControlRK19JointControllerInfo)  /* 1e91cc */
    *(.text._ZNK12ScenarioData14getValueStringEPKclPS1_)  /* 1e9260 */
    . += 48;
    *(.text.__wrap__ZN16KCollisionServer10checkPointEP4FxyzfPf)  /* 1e9320 */
    *(.text._ZN2MR25tryChangeTalkActionRandomEP8NPCActorPKcS3_S3_)  /* 1e94cc */
    *(.text._ZNK10MarioActor12drawDarkMaskEv)  /* 1e9564 */
    . += 68;
    *(.text._ZNK5Mario4drawEv)  /* 1e98e0 */
    . += 56;
    *(.text._ZNK5Mario19getDamageAfterTimerEv)  /* 1e9b20 */
    . += 140;
    *(.text._ZNK20SyncBckEffectChecker8isDeleteEPK17SyncBckEffectInfo)  /* 1e9c08 */
    . += 16;
    *(.text._ZN8JAISeMgr4calcEv)  /* 1e9d00 */
    . = ALIGN(8192);
    *(.text._ZN10MarioActor15calcFogLightingEv)  /* 1ea000 */
    . += 52;
    *(.text.efbReadSource)  /* 1ea2a8 */
    . += 16;
    *(.text._ZN12_GLOBAL__N_1L16applyDirectStateER12HostGfxState)  /* 1ea3a0 */
    . += 28;
    *(.text._ZN4nw4r2ut10CharWriter17UpdateVertexColorEv)  /* 1ea4bc */
    . += 12;
    *(.text._Z14callDirectDrawv)  /* 1ea580 */
    *(.text.osTickCounterRead)  /* 1ea5d0 */
    . += 280;
    *(.text._ZN12EffectKeeper21updateAttributeEffectEv.part.0)  /* 1ea720 */
    . += 8;
    *(.text._ZN16DisplayListMaker6updateEv)  /* 1ea7e8 */
    . += 4;
    *(.text._ZN2MR20getLightAmbientColorEPK9LiveActor)  /* 1ea820 */
    *(.text._ZN20ParticleCalcExecutor21movementIgnorePause2DEv)  /* 1ea834 */
    . += 24;
    *(.text._ZNK15NrvPenguinCoach19PenguinCoachNrvWait7executeEP5Spine)  /* 1ea890 */
    *(.text._ZN18ElectricRailHolder8calcAnimEv)  /* 1ea8c0 */
    . += 8;
    *(.text._ZN25GameDataTemporaryInGalaxy22setPlayerRestartIdInfoERK10JMapIdInfo)  /* 1ea904 */
    . += 4;
    *(.text._ZN12CameraFollow8setParamEfffffb)  /* 1ea920 */
    . += 8;
    *(.text._ZNK11OceanSphere22getPlanePointLeftUpperEii)  /* 1ea944 */
    *(.text._ZN11LayoutActor6appearEv)  /* 1eaa20 */
    *(.text._ZNK10MarioActor19isRequestSpinJump2PEv)  /* 1eaa64 */
    . += 16;
    *(.text._ZN2MR22testCorePadTriggerLeftEl)  /* 1eab6c */
    . += 4;
    *(.text.VIGetDimmingCount)  /* 1eab84 */
    *(.text._ZN2MR11getRootPaneEPK11LayoutActor)  /* 1eab8c */
    . += 8;
    *(.text._ZN12TalkFunction18onTalkStateTalkingEP15TalkMessageCtrl)  /* 1eaba8 */
    *(.text._ZN2MR16addTransMtxLocalEPA4_fRKN9JGeometry5TVec3IfEE)  /* 1eabb4 */
    . += 52;
    *(.text._ZNK16ShadowController11isProjectedEv)  /* 1eac70 */
    . += 4;
    *(.text._ZN12CameraFollow17constrainDistanceEPN9JGeometry5TVec3IfEERKS2_)  /* 1eac84 */
    *(.text._ZN9Butterfly7tryHiveEv)  /* 1eae0c */
    . += 60;
    *(.text._ZNK14LayoutPaneCtrl13isAnimStoppedEm)  /* 1eaf40 */
    *(.text._ZN2MR18getPlayerCenterPosEv)  /* 1eaf80 */
    *(.text._ZNK10WPadButton12testTriggerBEv)  /* 1eaf90 */
    . += 68;
    *(.text.rvlPollAudioInterrupts)  /* 1eafe4 */
    . += 60;
    *(.text._ZN2MR12polarToCrossERKN9JGeometry5TVec3IfEEPS2_fff)  /* 1eb088 */
    . += 4;
    *(.text._ZNK9SnowFloor4drawEv)  /* 1eb1dc */
    . += 12;
    *(.text._Z23J3DGetTextureMtxMayaOldRK17J3DTextureSRTInfoPA4_f)  /* 1eb22c */
    . += 24;
    *(.text._ZNK11DrawAdaptor4drawEv)  /* 1eb300 */
    *(.text._ZN2MR12isBckPlayingEP12XanimePlayerPKc)  /* 1eb328 */
    . += 8;
    *(.text._ZN2MR16clearAlphaBufferEhRKN9JGeometry5TVec2IfEES4_)  /* 1eb380 */
    . += 1004;
    *(.text.releaseTrackVoices)  /* 1eb960 */
    . += 120;
    *(.text._ZN2MR12isNearPlayerERKN9JGeometry5TVec3IfEEf)  /* 1ebb64 */
    *(.text._ZN9AstroDome15receiveOtherMsgEmP9HitSensorS1_)  /* 1ebbd4 */
    . += 12;
    *(.text._ZN14LightPointCtrl16updatePointLightEv)  /* 1ebc90 */
    *(.text._ZN2MR10isPadSwingEl)  /* 1ebdd0 */
    *(.text._ZN2MR27convertScreenPosToLayoutPosEPN9JGeometry5TVec2IfEERKS2_)  /* 1ebe00 */
    . += 28;
    *(.text._ZN16CameraFixedThere4calcEv)  /* 1ebeac */
    . += 4;
    *(.text._ZN13BatteryLayout7controlEv)  /* 1ebf60 */
    . = ALIGN(8192);
    *(.text._ZN14LayoutPaneCtrl8calcAnimEv)  /* 1ec000 */
    . += 12;
    *(.text._ZN11LayoutActor4killEv)  /* 1ec04c */
    *(.text._ZN11MeterLayout8setCountEl)  /* 1ec08c */
    *(.text._ZN10MarioActor10playEffectEPKc)  /* 1ec0f4 */
    . += 8;
    *(.text._ZNK10WPadButton15testTriggerDownEv)  /* 1ec164 */
    . += 4;
    *(.text._ZN2MR19isPlayerInWaterModeEv)  /* 1ec178 */
    *(.text._ZN16GameDataFunction13getPlayerLeftEv)  /* 1ec17c */
    *(.text.DSPSendMailToDSP)  /* 1ec1a4 */
    . += 20;
    *(.text._ZN13HitSensorInfo8doObjColEv)  /* 1ec468 */
    *(.text._ZN13SingleEmitter13deleteEmitterEv)  /* 1ec4d0 */
    . += 12;
    *(.text._ZN11MarioModule10playEffectEPKc)  /* 1ec4f8 */
    *(.text._ZN14TriggerChecker6updateEb)  /* 1ec500 */
    *(.text._ZN2MR17isDeviceFreeStyleEPK10KPADStatus)  /* 1ec510 */
    . += 4;
    *(.text._ZN9Sandstorm15updateHitSensorEP9HitSensor)  /* 1ec544 */
    . += 40;
    *(.text._ZN12XanimePlayer20updateInterpoleRatioEv)  /* 1ec5e0 */
    *(.text._ZNK21NrvLavaJamboSunPlanet12HostTypeWait7executeEP5Spine)  /* 1ec660 */
    *(.text._Z13DsyncFrame2chmmm)  /* 1ec668 */
    . += 24;
    *(.text.__ssprint_r)  /* 1ec6d8 */
    . += 36;
    *(.text._ZL13isOnFirstTimePK11MarioModulePKc.isra.0)  /* 1ec7a0 */
    . += 8;
    *(.text._ZN2MR10getCoinNumEv)  /* 1ec848 */
    *(.text._ZN21ClippingActorInfoList6removeEP9LiveActor)  /* 1ec860 */
    . += 60;
    *(.text._ZN2MR12getRailCoordEPK9LiveActor)  /* 1ec910 */
    . += 4;
    *(.text._ZN12_GLOBAL__N_1L9sendPointERKN9JGeometry5TVec3IfEES4_S4_ffmff)  /* 1ec920 */
    *(.text._ZNK12NrvStarPiece19HostTypeNrvFloating7executeEP5Spine)  /* 1ec9a0 */
    *(.text._ZN2MR10getAreaObjEPKcRKN9JGeometry5TVec3IfEE)  /* 1ec9a8 */
    *(.text._ZNK11MarioModule13getPlayerModeEv)  /* 1ec9d0 */
    . += 20;
    *(.text._ZN12JointRumbler6updateEv)  /* 1ec9f4 */
    . += 20;
    *(.text._ZN19NameObjListExecutor12removeToDrawEP7NameObji)  /* 1ecac0 */
    *(.text._ZNK11MarioModule17calcPolygonAngleDEPK8Triangle)  /* 1ecac8 */
    *(.text._ZN12DemoFunction23getDemoPartStepFunctionEPKc)  /* 1ecb28 */
    *(.text._ZNK22NrvAnimStampController14HostNrvAnimEnd7executeEP5Spine)  /* 1ecb9c */
    . += 20;
    *(.text._ZN11AnmModelObj7controlEv)  /* 1ecbb4 */
    . += 28;
    *(.text._ZN24CamTranslatorObjParallel8setParamEPK16CameraParamChunk)  /* 1ecbd4 */
    . += 24;
    *(.text._ZN16SmallStoneMember14movementByHostEP10SmallStone)  /* 1ecc10 */
    . += 24;
    *(.text._ZN2MR29executeRequirementConnectDrawEv)  /* 1ecc80 */
    . += 4;
    *(.text._ZNK16MapPartsFunction6isStepEl)  /* 1ecd04 */
    . += 300;
    *(.text._ZNK17NrvBeeFlowerHover21BeeFlowerHoverNrvWait7executeEP5Spine)  /* 1ece48 */
    *(.text._ZN15StageSwitchCtrl9onSwitchBEv)  /* 1ece78 */
    *(.text._ZN20ImageEffectLocalUtil7captureEP10JUTTexturell9_GXTexFmtbh)  /* 1ece80 */
    . += 32;
    *(.text._ZNK15CameraTargetMtx11getFrontVecEv)  /* 1ed00c */
    . += 4;
    *(.text.__ieee754_sqrtf)  /* 1ed018 */
    *(.text._ZN20ImageEffectStateImpl16StateBloomNormal17setBloomIntensityEh)  /* 1ed020 */
    *(.text._ZN9EyeBeamer17calcAndSetBaseMtxEv)  /* 1ed028 */
    *(.text._ZN5Mario19updateCameraPolygonEv)  /* 1ed02c */
    . += 32;
    *(.text._ZN11ScrewSwitch7controlEv)  /* 1ed52c */
    *(.text._ZNK7NrvFish15FishNrvApproach7executeEP5Spine)  /* 1ed534 */
    . += 8;
    *(.text.__libc_lock_release_recursive)  /* 1ed544 */
    *(.text._ZN2MR6Effect20setLinkSingleEmitterEP15ParticleEmitterP13SingleEmitter)  /* 1ed560 */
    . += 20;
    *(.text._ZN12JUTAssertion12flushMessageEv)  /* 1ed580 */
    . += 180;
    *(.text._ZN8J3DModel4calcEv)  /* 1ed6e0 */
    . += 24;
    *(.text.runArena)  /* 1ed820 */
    . += 96;
    *(.text._Z14JPAVolumePointP18JPAEmitterWorkData)  /* 1ed96c */
    . += 16;
    *(.text._ZNK17MapPartsRailMover6isDoneEv)  /* 1eda38 */
    *(.text._ZN9AudBgmMgr24startNextBgmWhenStoppingEl)  /* 1eda60 */
    . += 8;
    *(.text._ZN2MR33executeRequirementConnectMovementEv)  /* 1edb20 */
    . += 28;
    *(.text._ZNK17WaveFloatingForce15getCurrentValueEv)  /* 1edbbc */
    . += 32;
    *(.text._ZNK12NrvStarPiece15HostTypeNrvFall7executeEP5Spine)  /* 1edc58 */
    *(.text._ZNK14LayoutPaneCtrl12getFrameCtrlEm)  /* 1edc60 */
    *(.text._ZN2MR39isStarPointerPointingPaneForMeterLayoutEPK11LayoutActorPKclbS4_)  /* 1edc70 */
    . += 48;
    *(.text._ZN2MR22hideModelAndOnCalcAnimEP9LiveActor)  /* 1ede2c */
    . += 4;
    *(.text._ZNK6Kuribo12isEnableDeadEv)  /* 1edec0 */
    . = ALIGN(8192);
    *(.text._ZN10MarioActor16updateGravityVecEbb)  /* 1ee000 */
    . += 116;
    *(.text._ZN12_GLOBAL__N_1L5placeEP14J3DShapePacketRKNS_11NativeModelE)  /* 1eeb20 */
    . += 8;
    *(.text._ZNK11NrvGCapture15GCaptureNrvWait7executeEP5Spine)  /* 1eec8c */
    . += 28;
    *(.text._ZNK9BlackHole11isInCubeBoxERKN9JGeometry5TVec3IfEE)  /* 1eed00 */
    . += 536;
    *(.text._Z16rvlIsConstantBrkPK15J3DAnmTevRegKey)  /* 1eeff8 */
    . += 4;
    *(.text._ZN12XanimePlayer19setDefaultAnimationEPKc)  /* 1ef140 */
    . += 136;
    *(.text._ZN11JumpGuarder7controlEv)  /* 1ef218 */
    *(.text._ZN2MR13isGreaterStepEPK9LiveActorl)  /* 1ef480 */
    *(.text._ZN14CollisionParts15checkStrikeBallEP7HitInfomRKN9JGeometry5TVec3IfEEfbPK18TriangleFilterBase)  /* 1ef4a8 */
    *(.text.hostInterruptWait)  /* 1ef8a0 */
    . += 40;
    *(.text._ZNK9RailRider14calcNearestPosERKN9JGeometry5TVec3IfEE)  /* 1ef9a0 */
    *(.text._ZNK17MapPartsRailMover13calcMoveSpeedEPf)  /* 1ef9a8 */
    . += 4;
    *(.text._ZN2MR35isExistInAttributeGroupSearchTurtleEPK9LiveActor)  /* 1efa54 */
    . += 44;
    *(.text._ZNK12NrvGameScene24GameSceneScenarioStarter7executeEP5Spine)  /* 1efaa4 */
    *(.text._ZNK12PointGravity20calcOwnGravityVectorEPN9JGeometry5TVec3IfEEPfRKS2_)  /* 1efab4 */
    . += 4;
    *(.text._ZN7SnowMan7controlEv)  /* 1efbac */
    . += 4;
    *(.text._ZN2MR10isBckExistEPK9LiveActorPKc)  /* 1efc24 */
    *(.text._ZN2MR13calcSpherePosEPN9JGeometry5TVec3IfEEPK7AreaObj)  /* 1efc64 */
    *(.text._ZN19StageSwitchFunction23offSwitchBySwitchIdInfoERK12SwitchIdInfo)  /* 1efc74 */
    . += 40;
    *(.text._ZNK12NrvLavaSteam16HostTypeSteamEnd7executeEP5Spine)  /* 1efd64 */
    . += 16;
    *(.text._ZN19NameObjListExecutor7drawXluEi)  /* 1efda8 */
    *(.text._Z19rvlNativeFarPrepareP8J3DModel)  /* 1efdb0 */
    . = ALIGN(8192);
    *(.text._ZN5Mario8mainMoveEv)  /* 1f0000 */
    . = ALIGN(8192);
    *(.text._ZN12CameraHolder13getTranslatorEl)  /* 1f2000 */
    . += 4;
    *(.text._ZN2MR47setLayoutScalePosAtPaneScaleTransIfExecCalcAnimEP11LayoutActorPKS0_PKc)  /* 1f2010 */
    *(.text._ZN2MR18scaleMtxToLocalMtxEPA4_fS1_S1_RKN9JGeometry5TVec3IfEE)  /* 1f2038 */
    *(.text._ZN6TDDraw11setupDirectEmmh)  /* 1f2280 */
    *(.text._ZN2MR19isPlayerHipDropLandEv)  /* 1f251c */
    . += 4;
    *(.text._ZNK20NrvSnowCapsulePlanet29SnowCapsulePlanetNrvCloseWait7executeEP5Spine)  /* 1f2524 */
    *(.text._ZN2MR9loadLightEl)  /* 1f2528 */
    . += 20;
    *(.text._ZN13CameraManGame14notifyActivateEv)  /* 1f25dc */
    *(.text._ZN2MR13resetPositionEP9LiveActor)  /* 1f25e8 */
    *(.text._ZN10MarioActor11touchSensorEP9HitSensor)  /* 1f2648 */
    . += 28;
    *(.text._ZN15DrawSyncManager14pushBreakPointEv)  /* 1f2720 */
    *(.text.PSMTXMultVec)  /* 1f2724 */
    *(.text._ZN9RailRider16moveToNearestPosERKN9JGeometry5TVec3IfEE)  /* 1f27a0 */
    . += 8;
    *(.text._ZN2MR22isCubeBgmChangeInvalidEv)  /* 1f27c8 */
    . += 72;
    *(.text._ZN10AudMicWrap9setMicMtxEPA4_fl)  /* 1f2820 */
    *(.text._ZNK6NrvSky12HostTypeWait7executeEP5Spine)  /* 1f2848 */
    *(.text._ZN2MR12calcFrontVecEPN9JGeometry5TVec3IfEEPK9LiveActor)  /* 1f2884 */
    . += 8;
    *(.text._ZNK16TalkMessageFuncMIP6ButlerMS0_FbmEEclEm)  /* 1f28c0 */
    *(.text._ZNK15TalkMessageInfo11isEventTalkEv)  /* 1f28e0 */
    . += 16;
    *(.text._ZNK15JAUStdSoundInfo12getAudibleSwE10JAISoundID)  /* 1f2904 */
    *(.text._ZN20ImageEffectStateImpl16StateBloomSimple16setMaskFilterAllEv)  /* 1f2974 */
    . += 80;
    *(.text._ZNK16KCollisionServer14getEdgeNormal2EPK12KC_PrismData)  /* 1f29e0 */
    . += 12;
    *(.text._ZN17ClipAreaDropLaser7controlEv)  /* 1f2a04 */
    . += 24;
    *(.text._ZN2MR12isBindedWallEPK9LiveActor)  /* 1f2a20 */
    *(.text._ZN26CollisionCategorizedKeeper11addToGlobalEP14CollisionParts)  /* 1f2a44 */
    *(.text._Z24J3DGetTranslateRotateMtxRK16J3DTransformInfoPA4_f)  /* 1f2aa4 */
    . += 28;
    *(.text._ZN10MarioActor10stopEffectEPKc)  /* 1f2b80 */
    . += 56;
    *(.text._ZN14NameObjAdaptor8movementEv)  /* 1f2c48 */
    *(.text._ZN17ClippingActorInfo13judgeClippingEv)  /* 1f2c78 */
    . += 8;
    *(.text.hostLoadingOwnsTop)  /* 1f2d20 */
    *(.text.hostVBlankTick)  /* 1f2d30 */
    . += 32;
    *(.text._ZN14LayoutPaneCtrl8movementEv)  /* 1f2d60 */
    *(.text.C3D_CullFace)  /* 1f2da0 */
    . += 4;
    *(.text._ZN21JointControlDelegatorI7KinopioE25calcJointMatrixAfterChildEPN9JGeometry10TPosition3INS2_9TMatrix34INS2_10SMatrix34CIfEEEEEERK19JointControllerInfo)  /* 1f2dc0 */
    . += 28;
    *(.text._ZN10CameraAnim4calcEv)  /* 1f2e3c */
    . += 48;
    *(.text._ZN25J3DMtxCalcJ3DSysInitBasic4initERK3VecRA3_A4_Kf)  /* 1f3320 */
    . += 32;
    *(.text._ZNK5Mario12isInvincibleEv)  /* 1f33a4 */
    . += 4;
    *(.text._ZNK9OceanBowl4drawEv)  /* 1f33e8 */
    . += 20;
    *(.text._ZNK28NrvTrickRabbitFreeRunCollect29TrickRabbitSnowCollectNrvWait7executeEP5Spine)  /* 1f3428 */
    . += 52;
    *(.text.GX_ProcessCommandList)  /* 1f34a0 */
    . += 8;
    *(.text._ZN16WPadLeaveWatcher6updateEv)  /* 1f3524 */
    *(.text._ZN19StarPointerFunction15getPastPointNumEl)  /* 1f35a8 */
    . += 12;
    *(.text.__wrap__ZNK10JUTNameTab8getIndexEPKc)  /* 1f35e0 */
    . += 52;
    *(.text._ZN2MR13setMtxAxisXYZEPA4_fRKN9JGeometry5TVec3IfEES6_S6_)  /* 1f36c4 */
    *(.text._ZN2MR40isPowerStarRedInCurrentStageWithDeclarerEPKcl)  /* 1f3710 */
    . += 4;
    *(.text._ZNK6Kanina12isStateBlinkEv)  /* 1f3718 */
    *(.text._ZN16JAUSoundAnimator14startAnimationEPK17JAUSoundAnimationbff)  /* 1f3808 */
    . += 12;
    *(.text._ZN14LightPointCtrl14loadPointLightEv)  /* 1f38e4 */
    . += 28;
    *(.text._ZN14CameraDirector17getEventParameterElPKc)  /* 1f3908 */
    . += 532;
    *(.text._ZN2MR20testCorePadTriggerUpEl)  /* 1f3b68 */
    . += 8;
    *(.text._ZN2MR6Effect25isExistSyncBckDeleteFrameEPK17SyncBckEffectInfo)  /* 1f3b84 */
    . += 4;
    *(.text._ZN19StarPointerFunction17getNumStarPointerEv)  /* 1f3ba0 */
    *(.text._ZN2MR20isStageAstroLocationEv)  /* 1f3ba8 */
    . += 72;
    *(.text._ZN6BigFan7controlEv)  /* 1f3c58 */
    . += 8;
    *(.text._ZNK15HitSensorKeeper16getNthSensorInfoEi)  /* 1f3c64 */
    *(.text._ZN12TalkDirector13updateMessageEv)  /* 1f3c70 */
    . += 36;
    *(.text._ZN2MR15isValidCalcAnimEPK9LiveActor)  /* 1f3d8c */
    . += 12;
    *(.text._ZNK8Triangle7isValidEv)  /* 1f3dc0 */
    *(.text._ZN2MR23changeEventCameraTargetEPK15ActorCameraInfoPKcRK15CameraTargetArg)  /* 1f3dd0 */
    *(.text._ZN11MarioAccess11getJointMtxEPKc)  /* 1f3dd8 */
    . += 8;
    *(.text._ZNK20GameEventFlagChecker10isOnGalaxyEPKc)  /* 1f3e04 */
    . += 20;
    *(.text._ZN2MR10offSwitchAEP9LiveActor)  /* 1f3ea8 */
    . += 16;
    *(.text._ZN2MR22testCorePadButtonMinusEl)  /* 1f3ec0 */
    *(.text._ZNK10MarioActor12getShadowPosEv)  /* 1f3ed4 */
    . += 8;
    *(.text._ZN14CameraDirector16setInterpolationEm)  /* 1f3ee8 */
    . += 32;
    *(.text._ZN4nw4r2ut14CharStrmReader17ReadNextCharUTF16Ev)  /* 1f3f60 */
    . = ALIGN(8192);
    *(.text._ZN12XanimePlayer7calcAnmEt)  /* 1f4000 */
    . += 24;
    *(.text._ZN9GameScene6updateEv)  /* 1f40c8 */
    . += 12;
    *(.text._ZN5Mario16isEnableBackHangEv.part.0)  /* 1f4134 */
    . += 28;
    *(.text._ZN11OceanSphere7controlEv)  /* 1f44c0 */
    . += 144;
    *(.text._ZNK12NrvEyeBeamer16EyeBeamerNrvWait7executeEP5Spine)  /* 1f4698 */
    . += 48;
    *(.text._ZN6JPA3DS11setIndirectEPKfa)  /* 1f46cc */
    . += 120;
    *(.text.__wrap__ZN26CollisionCategorizedKeeper11addToGlobalEP14CollisionParts)  /* 1f47e0 */
    . += 8;
    *(.text._Z26rvl3DSGetNativeTIMGCapturePK7ResTIMGPf)  /* 1f4800 */
    . += 4;
    *(.text._ZN7Kinopio8exeMountEv)  /* 1f4980 */
    . += 28;
    *(.text._ZNK11CubeGravity15calcGravityAreaERKN9JGeometry5TVec3IfEE)  /* 1f4aa4 */
    *(.text._ZNK12XanimePlayer9checkPassEf)  /* 1f4c00 */
    *(.text._ZN2MR15updateLightCtrlEP9LiveActor)  /* 1f4c6c */
    . += 4;
    *(.text._ZN15TalkMessageCtrl7endTalkEv)  /* 1f4c7c */
    . += 8;
    *(.text._ZN16DemoTalkAnimCtrl10updateDemoEv)  /* 1f4c88 */
    *(.text._Z13JPACalcScaleYP18JPAEmitterWorkDataP15JPABaseParticle)  /* 1f4e68 */
    . += 16;
    *(.text._ZNK5Mario16getCurrentStatusEv)  /* 1f4ee4 */
    . += 20;
    *(.text._ZN11JPAFieldAir7prepareEP18JPAEmitterWorkDataP13JPAFieldBlock)  /* 1f4f08 */
    . += 1384;
    *(.text._ZN14PunchingKinoko14receiveMsgPushEP9HitSensorS1_)  /* 1f5508 */
    *(.text._ZN19StopSceneController8movementEv)  /* 1f55e8 */
    *(.text._ZN16SystemWipeHolder8movementEv)  /* 1f55fc */
    *(.text._ZN12_GLOBAL__N_1L15findOwnerColorsEPK8J3DModelt)  /* 1f56b4 */
    . += 2068;
    *(.text._ZN20GameSequenceProgress4drawEv)  /* 1f5f68 */
    . = ALIGN(8192);
    *(.text._ZNK9FootPrint7isValidEm)  /* 1f6000 */
    . += 8;
    *(.text._ZN5Mario12updateOnSandEv)  /* 1f6034 */
    . += 8;
    *(.text._ZNK11BloomEffect20getIntensity1DefaultEv)  /* 1f6318 */
    *(.text._ZNK9GameScene10drawMirrorEv)  /* 1f6320 */
    . += 4;
    *(.text._ZN2MR13makeMtxRotateEPA4_ffff)  /* 1f63d4 */
    . += 16;
    *(.text._ZN11SpaceCocoon8tryTouchEv.part.0)  /* 1f6420 */
    . += 156;
    *(.text._ZNK15StageSwitchCtrl22isOnAnyOneSwitchAfterBEi)  /* 1f6618 */
    . += 56;
    *(.text._ZN16JAUSoundAnimator10ageSounds_Ev)  /* 1f6744 */
    . += 56;
    *(.text._ZN5Mario15decideWalkSpeedEv)  /* 1f6820 */
    *(.text._ZN2MR9showJointEP8J3DJoint)  /* 1f6a04 */
    *(.text._ZNK5Mario17isBlendWaitGroundEv)  /* 1f6a30 */
    . += 12;
    *(.text._ZN10PartsModel13makeActorDeadEv)  /* 1f6a64 */
    . += 8;
    *(.text._ZN2MR16makeRTFromMtxPtrEPN9JGeometry5TVec3IfEES3_PA4_fb)  /* 1f6a90 */
    . += 4;
    *(.text._ZNK7NrvPole11PoleNrvFree7executeEP5Spine)  /* 1f6c74 */
    *(.text._ZN12_GLOBAL__N_1L12getHandleMtxEPN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEE.part.0)  /* 1f6c98 */
    . += 208;
    *(.text._ZNK21KeyCamAnmDataAccessor5get3fEfmm)  /* 1f6e04 */
    *(.text._ZNK11NrvNPCActor15NPCActorNrvWait7executeEP5Spine)  /* 1f6ec8 */
    *(.text._ZNK12NrvLavaSteam23HostTypeWaitForSwitchOn7executeEP5Spine)  /* 1f6f18 */
    *(.text._ZNK21KeyCamAnmDataAccessor7getFovyEf)  /* 1f6f1c */
    . += 24;
    *(.text._ZN15SimpleEffectObj10endClippedEv)  /* 1f6f6c */
    . += 152;
    *(.text._ZN2MR16turnQuatYDirRateEPN9JGeometry6TQuat4IfEERKS2_RKNS0_5TVec3IfEEf)  /* 1f7060 */
    . += 32;
    *(.text._ZN20MultiEmitterCallBack9followSRTEP14JPABaseEmitterb)  /* 1f71e8 */
    . += 16;
    *(.text._ZN11MapObjActor19tryDeleteWaitEffectEv)  /* 1f7280 */
    *(.text._ZN11ZoneLightID5clearEv)  /* 1f7324 */
    *(.text._ZNK11ZoneLightID11isOutOfAreaEv)  /* 1f7334 */
    *(.text._ZN2MR12isBckPlayingEPK9LiveActorPKc)  /* 1f7340 */
    *(.text._Z14JMAVECScaleAddPK3VecS1_PS_f)  /* 1f734c */
    *(.text._ZN4nw4r3lyt4Pane15SetColorElementEmh)  /* 1f7380 */
    *(.text._ZN15LayoutAnmPlayer12reflectFrameEv)  /* 1f73ac */
    *(.text._ZN15CameraLocalUtil6getPosEPK6Camera)  /* 1f73c0 */
    *(.text._ZN12DemoFunction15getDemoDirectorEv)  /* 1f73cc */
    *(.text._ZNK8Triangle13getAttributesEv)  /* 1f73e0 */
    . += 12;
    *(.text._ZN13J3DTevBlock1611getTevOrderEm)  /* 1f742c */
    *(.text._ZNK13J3DTevBlock1614getTevStageNumEv)  /* 1f7438 */
    *(.text._ZN2MR14isPlayerHiddenEv)  /* 1f7440 */
    *(.text.C_MTXOrtho)  /* 1f7460 */
    *(.text._ZN8JUtility6TColoraSERKS0_)  /* 1f74e8 */
    . += 4;
    *(.text._ZN13BrightCamInfo5writeEtRKN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEERKNS0_12TProjection3INS0_9TMatrix44INS0_10SMatrix44CIfEEEEEERKNS0_5TVec3IfEESK_)  /* 1f7500 */
    . += 128;
    *(.text._ZN2MR11getJ3DModelEPK9LiveActor)  /* 1f7640 */
    *(.text.rvlGXCategoryEnd)  /* 1f7650 */
    . += 4;
    *(.text._ZN10KuriboMini10tryDeadMapEv)  /* 1f7700 */
    . += 40;
    *(.text._ZN8Tamakoro21startRotateLevelSoundEv)  /* 1f77a0 */
    . += 24;
    *(.text._ZN13J3DTevBlock168setTexNoEmt)  /* 1f7844 */
    . += 16;
    *(.text._ZN10AudMicWrap9getMicPosEv)  /* 1f7860 */
    . += 28;
    *(.text._ZN15MapObjActorUtil15isRotatorMovingEPK11MapObjActor)  /* 1f7890 */
    *(.text._ZNK17JAUSoundAnimation16getEndSoundIndexEf)  /* 1f78a0 */
    . += 40;
    *(.text._ZN2MR21getMaxAbsElementIndexERKN9JGeometry5TVec3IfEE)  /* 1f7960 */
    . += 12;
    *(.text._ZN2MR14isFallNextMoveEPK9LiveActorfffPK18TriangleFilterBase)  /* 1f79cc */
    *(.text._ZN2MR9moveCoordEP9LiveActorf)  /* 1f79e0 */
    . += 16;
    *(.text._ZNK8RailPart8getParamEf)  /* 1f7a20 */
    . += 4;
    *(.text._ZNK25GameSystemSceneController22isSceneInitializeStateE20SceneInitializeState)  /* 1f7a44 */
    . += 8;
    *(.text._ZN14CollisionParts14makeEqualScaleEPA4_f)  /* 1f7a60 */
    . += 96;
    *(.text._ZN5Mario25doSpinPunchAroundPolygonsEv)  /* 1f7c48 */
    . += 40;
    *(.text._ZN14SpkSoundHolder9frameworkEv)  /* 1f7e28 */
    *(.text._ZN8SaveIcon8calcAnimEv)  /* 1f7f18 */
    . = ALIGN(8192);
    *(.text._ZNK14ActorLightCtrl13getActorLightEv)  /* 1f8000 */
    *(.text._ZN15JPABaseParticle6init_pEP18JPAEmitterWorkData)  /* 1f8060 */
    . += 1436;
    *(.text._ZN10LavaGeyser15updateHitSensorEP9HitSensor)  /* 1f8ca0 */
    *(.text._ZN2MR9showModelEP9LiveActor)  /* 1f8db0 */
    . += 76;
    *(.text._ZN4Coin17calcAndSetBaseMtxEv)  /* 1f8e70 */
    . += 16;
    *(.text._ZNK9GameScene6draw3DEv)  /* 1f9204 */
    . += 600;
    *(.text._ZN9JASDriver18mixInterleaveTrackEPsmPFS0_lE)  /* 1f9624 */
    *(.text._ZN15HitSensorKeeper8doObjColEv)  /* 1f96a0 */
    . += 4;
    *(.text._ZN11MapObjActor17tryEmitWaitEffectEv)  /* 1f9708 */
    *(.text._ZN10LavaGeyser13exeWaitSwitchEv)  /* 1f9798 */
    *(.text._ZN10PartsModel8calcAnimEv)  /* 1f97e4 */
    *(.text._ZN12TalkFunction15startTalkSystemEP15TalkMessageCtrlbbb)  /* 1f9840 */
    *(.text._ZN15CameraLocalUtil14setUpperOffsetEP6Cameraf)  /* 1f9880 */
    *(.text._ZNK15NrvGravityLight19GravityLightNrvWait7executeEP5Spine)  /* 1f988c */
    *(.text._ZNK13CameraContext13getInvViewMtxEv)  /* 1f9890 */
    *(.text._ZN2MR9getCamPosEv)  /* 1f9898 */
    . += 4;
    *(.text._ZN12XanimePlayer20changeTrackAnimationEhPKc)  /* 1f9908 */
    . += 8;
    *(.text._Z17J3DCalcYBBoardMtxPA4_f)  /* 1f9944 */
    . += 4;
    *(.text._ZN2MR20getStarPieceDirectorEv)  /* 1f9a00 */
    . += 4;
    *(.text._ZN5Syati17calcAndSetBaseMtxEv)  /* 1f9a18 */
    *(.text._ZN2MR26separateScalarAndDirectionEPfPN9JGeometry5TVec3IfEERKS3_)  /* 1f9a40 */
    . += 12;
    *(.text._ZN5Mario13slopeTiltHeadEPN9JGeometry5TVec3IfEE)  /* 1f9b14 */
    . += 68;
    *(.text._ZNK13NrvJumpBeamer17JumpBeamerNrvHide7executeEP5Spine)  /* 1f9bf8 */
    . += 32;
    *(.text._ZN14BenefitItemObj7controlEv)  /* 1f9c20 */
    *(.text.__wrap_snprintf)  /* 1f9dcc */
    . += 8;
    *(.text._ZL9lookAgainPK13MarioAnimator)  /* 1f9e00 */
    . = ALIGN(8192);
    *(.text.__wrap__ZN5Mario19checkBaseTransPointEv)  /* 1fa000 */
    *(.text._ZN2MR13makeMtxSideUpEPN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEERKNS0_5TVec3IfEESB_)  /* 1fa178 */
    . += 4;
    *(.text._ZN16TalkBalloonShort7exeTalkEv)  /* 1fa210 */
    . += 88;
    *(.text._Z20rvlNativeSetViewportPA4_KfPS_PKt)  /* 1fa344 */
    . += 36;
    *(.text._ZN12EffectKeeper21updateAttributeEffectEv)  /* 1fa440 */
    *(.text._ZN14AudSoundObject10setMapCodeEl)  /* 1fa450 */
    . += 20;
    *(.text._ZNK20NrvMapPartsRailMover31HostTypeStopAtPointBeforeRotate7executeEP5Spine)  /* 1fa470 */
    . += 24;
    *(.text.checkResident)  /* 1fa490 */
    *(.text._ZN13ChooChooTrain7controlEv)  /* 1fa4a0 */
    . += 68;
    *(.text._ZN26StarPointerTransformHolder8movementEv)  /* 1fa700 */
    . += 8;
    *(.text._ZN5Syati14exeHideOnShoreEv)  /* 1fa7cc */
    *(.text._ZN17GameSceneFunction24notifyEndScenarioStarterEv)  /* 1fa8a8 */
    *(.text._ZNK14NrvCoinCounter18CoinCounterNrvHide7executeEP5Spine)  /* 1fa8c0 */
    . += 80;
    *(.text._ZN16MapPartsFunction13sendMsgToHostEm)  /* 1fa93c */
    . += 12;
    *(.text._ZN5Metbo7controlEv)  /* 1fa9a0 */
    . += 32;
    *(.text.__wrap__ZN5Mario6updateEv)  /* 1faaa8 */
    . += 208;
    *(.text._ZN16TamakoroTutorial7controlEv)  /* 1fac10 */
    . += 20;
    *(.text._ZNK13ClippingJudge21isJudgedToClipFrustumERKN9JGeometry5TVec3IfEEf)  /* 1fac4c */
    . += 56;
    *(.text._ZN15BombHeiLauncher17calcAndSetBaseMtxEv)  /* 1facf4 */
    . += 8;
    *(.text._ZN17CollisionDirector8movementEv)  /* 1fad20 */
    . += 8;
    *(.text._ZN9UFOKinoko7controlEv)  /* 1fad58 */
    . += 8;
    *(.text._ZN15MorphItemObjNeo7controlEv)  /* 1fad84 */
    . += 36;
    *(.text._Z22JPAGenCalcTexCrdMtxAnmP18JPAEmitterWorkData)  /* 1faf50 */
    . += 12;
    *(.text._ZN14AudSoundObject15startLevelSoundE10JAISoundID)  /* 1fb0a0 */
    *(.text._ZN14AudSoundObject14isLimitedSoundE10JAISoundID)  /* 1fb198 */
    *(.text._ZN4Pole8calcAnimEv)  /* 1fb290 */
    *(.text._ZN6TDDraw18setDirectDepthModeEbhb)  /* 1fb2a0 */
    *(.text._ZNK17AstroDomeBlueStar4drawEv)  /* 1fb2cc */
    . += 8;
    *(.text._ZNK15CameraTargetArg9setTargetEv)  /* 1fb2e4 */
    *(.text._ZN5Mario19updateWallFloorCodeEv)  /* 1fb390 */
    *(.text._ZNK14SwingRopeGroup8initDrawEv)  /* 1fb420 */
    . += 12;
    *(.text._ZN8JASTrack5pauseEb)  /* 1fb480 */
    . += 24;
    *(.text._ZN12MultiEmitter6createEP12EffectSystem)  /* 1fb4e8 */
    *(.text._ZN2MR25isDrawSpinDriverPathAtOpaEv)  /* 1fb568 */
    . += 24;
    *(.text._ZNK2MR10FunctorV0MIPK14SwingRopeGroupMS1_KFvvEEclEv)  /* 1fb5a8 */
    . += 4;
    *(.text._ZN9JASDriver9updateDacEv)  /* 1fb5cc */
    *(.text._ZN17DemoSubPartKeeper6updateEv)  /* 1fb6f4 */
    . += 20;
    *(.text._ZN2MR10isOnPlayerEPK9LiveActor)  /* 1fb768 */
    *(.text.hostDebugTevSeen)  /* 1fb76c */
    . += 24;
    *(.text.C3Di_ClearShaderUniforms)  /* 1fb800 */
    . += 8;
    *(.text._ZN20SyncBckEffectChecker5resetEv)  /* 1fb82c */
    *(.text._ZN8Kabokuri15addVelocityBaseEv)  /* 1fb840 */
    . += 12;
    *(.text.C3D_TexEnvBufUpdate)  /* 1fb8a0 */
    . += 36;
    *(.text._ZN20ExterminationChecker11exeWatchingEv)  /* 1fb908 */
    . += 20;
    *(.text._ZN17WalkerStateWander7exeWalkEv)  /* 1fb9c4 */
    . += 108;
    *(.text._ZN19StageSwitchFunction22onSwitchBySwitchIdInfoERK12SwitchIdInfo)  /* 1fbb4c */
    . += 44;
    *(.text._ZNK18CameraTargetPlayer17getCubeCameraAreaEv)  /* 1fbc40 */
    *(.text._ZN13CameraManGame8setChunkERK18CameraParamChunkID)  /* 1fbc48 */
    *(.text._ZNK26NrvPeachCastleGardenPlanet30PeachCastleGardenPlanetNrvWait7executeEP5Spine)  /* 1fbd08 */
    . += 44;
    *(.text._ZN2MR17calcGravityVectorEPK9LiveActorPN9JGeometry5TVec3IfEEP11GravityInfom)  /* 1fbd60 */
    . += 16;
    *(.text._ZN19CameraHeightArrange8calcPoseEv)  /* 1fbdc0 */
    . = ALIGN(8192);
    *(.text._Z18rvlNativeLoadLightPK14ActorLightInfo)  /* 1fc000 */
    *(.text._ZN2MR22getCameraProjectionMtxEv)  /* 1fc010 */
    . += 8;
    *(.text._ZN13SingleEmitter4linkEP15ParticleEmitter)  /* 1fc04c */
    . += 32;
    *(.text._ZN2MR22loadProjectionMtxFor2DEv)  /* 1fc080 */
    *(.text._ZN2MR23isStarPointerPointing2PEPK9LiveActorPKcbb)  /* 1fc0a0 */
    . += 24;
    *(.text._ZN2MR14makeMtxFrontUpEPN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEERKNS0_5TVec3IfEESB_)  /* 1fc164 */
    . += 152;
    *(.text._ZN9Sandstorm12exeNonActiveEv)  /* 1fc290 */
    . += 40;
    *(.text.__wrap__ZN14CollisionParts11resetAllMtxERKN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEE)  /* 1fc32c */
    . += 4;
    *(.text._Z15JPARegistPrmEnvP18JPAEmitterWorkData)  /* 1fc348 */
    . += 32;
    *(.text._ZN12_GLOBAL__N_1L13sameLightInfoERK9LightInfoS2_)  /* 1fc440 */
    . += 16;
    *(.text._ZN10MarioActor14receiveMsgPushEP9HitSensorS1_)  /* 1fc500 */
    *(.text._ZN12MultiEmitter10setHostSRTEPKN9JGeometry5TVec3IfEES4_S4_)  /* 1fc8b0 */
    . += 40;
    *(.text._ZN21JointControlDelegatorI12PressureBaseE25calcJointMatrixAfterChildEPN9JGeometry10TPosition3INS2_9TMatrix34INS2_10SMatrix34CIfEEEEEERK19JointControllerInfo)  /* 1fc8e0 */
    *(.text._ZN4nw4r2ut10CharWriterD2Ev)  /* 1fc940 */
    *(.text._ZN4nw4r2ut14TextWriterBaseIwE13CalcLineWidthEPKwi)  /* 1fc944 */
    . += 12;
    *(.text._ZN7Penguin12attackSensorEP9HitSensorS1_)  /* 1fc9c4 */
    . += 8;
    *(.text._ZN13CameraManGame17tryStartPosCameraEv.part.0)  /* 1fca28 */
    *(.text._ZN17NWC24MessengerSub9SendState8calcAnimEv)  /* 1fcacc */
    . += 20;
    *(.text._ZN14LightPointCtrl17requestPointLightEPK9LiveActorN9JGeometry5TVec3IfEE6Color8fl)  /* 1fcb4c */
    *(.text._ZN4nw4r2ut16TagProcessorBaseIwE8CalcRectEPNS0_4RectEtPNS0_12PrintContextIwEE)  /* 1fcc48 */
    . += 44;
    *(.text._ZNK18CameraParamChunkIDeqERKS_)  /* 1fce04 */
    . += 36;
    *(.text._ZN2MR25getCorePadEnablePastCountEl)  /* 1fce80 */
    . += 28;
    *(.text._ZN13BreakableCage17calcAndSetBaseMtxEv)  /* 1fceb0 */
    . += 20;
    *(.text._ZNK17CameraTargetActor8getUpVecEv)  /* 1fd0f0 */
    . += 24;
    *(.text._ZNK15ParticleEmitter7isValidEv)  /* 1fd110 */
    *(.text._ZN5Mario19decDamageAfterTimerEv)  /* 1fd120 */
    . += 48;
    *(.text._ZN2MR16isEqualStageNameEPKc)  /* 1fd1c8 */
    . += 4;
    *(.text._ZN10MarioActor16tryTrampleAttackEP9HitSensor)  /* 1fd1e8 */
    . += 4;
    *(.text._Z19JPADrawRotBillboardP18JPAEmitterWorkDataP15JPABaseParticle)  /* 1fd2c0 */
    . += 200;
    *(.text._ZN14LightPointCtrl15blendPointLightEP14PointLightInfoRKS0_S3_f)  /* 1fd474 */
    *(.text._ZN11ValveSwitch7controlEv)  /* 1fd53c */
    . += 24;
    *(.text.__wrap__ZN17JPAEmitterManager4calcEh)  /* 1fd5b0 */
    . += 88;
    *(.text._ZN2MR13calcNerveRateEPK9LiveActorl)  /* 1fdcf0 */
    . += 16;
    *(.text._ZN18NameObjExecuteInfo14connectToSceneEv)  /* 1fdd60 */
    . += 20;
    *(.text._ZN14JASCallbackMgr8callbackEv)  /* 1fdde4 */
    . += 4;
    *(.text.LightLock_Lock)  /* 1fde2c */
    . += 136;
    *(.text._ZN2MR9makeMtxTREPA4_fPK9LiveActor)  /* 1fdf60 */
    . = ALIGN(8192);
    *(.text._ZN2MR12copyJointPosEPK9LiveActorPKcPN9JGeometry5TVec3IfEE)  /* 1fe000 */
    . += 16;
    *(.text._ZN10MarioActor12updateEffectEv)  /* 1fe06c */
    . += 12;
    *(.text.beginFrame.part.0)  /* 1fe52c */
    . += 116;
    *(.text._ZNK15StageSwitchCtrl19isOnAllSwitchAfterBEi)  /* 1febc8 */
    . += 4;
    *(.text._ZN13LightDirector8movementEv)  /* 1fecc0 */
    *(.text._ZN12EffectKeeper13deleteEmitterEPKc)  /* 1fecc8 */
    *(.text._ZNK10MarioActor13getGravityVecEv)  /* 1fecd8 */
    *(.text._ZN20OceanRingPipeOutside8movementEv)  /* 1fece0 */
    *(.text._ZN9RailRider7reverseEv)  /* 1fed28 */
    . += 8;
    *(.text._ZN14ActorLightCtrl19tryFindNewAreaLightEb)  /* 1fed40 */
    . += 60;
    *(.text._ZN2MR13orthogonalizeEPN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEE)  /* 1fef8c */
    . += 108;
    *(.text._memalign_r)  /* 1ff148 */
    . += 28;
    *(.text._ZN21J3DTexGenBlockPatched11getTexCoordEm)  /* 1ff2d0 */
    . += 84;
    *(.text._ZN6TDDraw18drawStateTrianglesEPKN9JGeometry5TVec3IfEEPA3_KNS0_5TVec2IfEEPKmRK12HostGfxStatem)  /* 1ff334 */
    *(.text.gxCmdQueueStop)  /* 1ff464 */
    *(.text._ZN11AudCallback8callbackEll)  /* 1ff4c8 */
    . += 60;
    *(.text._ZN15DrawBufferGroup5entryEv)  /* 1ff554 */
    *(.text._ZN15J3DMtxCalcNoAnmI28J3DMtxCalcCalcTransformBasic25J3DMtxCalcJ3DSysInitBasicE4initERK3VecRA3_A4_Kf)  /* 1ff588 */
    *(.text._ZN8J3DJoint13recursiveCalcEv)  /* 1ff594 */
    *(.text._ZNK12XanimePlayer5isRunEPKc)  /* 1ff710 */
    . += 32;
    *(.text._ZN16JAUSoundAnimator10playsSoundEPK22JAUSoundAnimationSoundRKN9JGeometry5TVec3IfEEf)  /* 1ff7c0 */
    . += 8;
    *(.text._ZN16GameDataFunction22getStockedStarPieceNumEv)  /* 1ff850 */
    . += 8;
    *(.text._ZNK10MarioActor8drawHandEv)  /* 1ff880 */
    . += 84;
    *(.text._ZN2MR13isSensorEnemyEPK9HitSensor)  /* 1ff9a0 */
    . += 8;
    *(.text._ZN2MR21turnDirectionToGroundEPK9LiveActorPN9JGeometry5TVec3IfEE)  /* 1ff9c0 */
    . += 36;
    *(.text._ZN11MarioAccess13isHipDropLandEv)  /* 1ffa80 */
    *(.text._ZN2MR7getFarZEv)  /* 1ffaa0 */
    *(.text._ZN19ClippingActorHolder8movementEv)  /* 1ffad4 */
    . += 24;
    *(.text._ZN21JointControlDelegatorI11BegomanBabyE15calcJointMatrixEPN9JGeometry10TPosition3INS2_9TMatrix34INS2_10SMatrix34CIfEEEEEERK19JointControllerInfo)  /* 1ffb34 */
    . += 44;
    *(.text._ZN20MultiEmitterCallBack8setColorEP14JPABaseEmitter)  /* 1ffbc0 */
    *(.text._ZN19PlaneGravityCreator10getGravityEv)  /* 1ffca4 */
    *(.text._ZN13HipDropSwitch8calcAnimEv)  /* 1ffcac */
    . += 44;
    *(.text._ZN14CameraDirector19checkStartConditionEv)  /* 1ffdd0 */
    . += 72;
    *(.text._ZNK14GameDataHolder12hasPowerStarEPKcl)  /* 1ffe9c */
    *(.text._ZN12CameraShaker29addSinglyHorizontalTaskOffsetEPN9JGeometry5TVec2IfEE)  /* 1ffec8 */
    . += 16;
    *(.text._ZN15BeamGoRoundBeam17calcAndSetBaseMtxEv)  /* 1fff3c */
    . = ALIGN(8192);
    *(.text._ZN17GroupCheckManager7isExistEPK7NameObjl)  /* 200000 */
    . += 16;
    *(.text._ZNK9NrvKameck13KameckNrvMove7executeEP5Spine)  /* 200028 */
    *(.text._ZN13TurnJointCtrl22updateJointMtxCallBackEPN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEERKNS_4CtrlE)  /* 200030 */
    *(.text._ZNK14NrvPackunPetit23PackunPetitNrvNonActive7executeEP5Spine)  /* 200460 */
    *(.text._ZN12StringSpider8reactDPDEv)  /* 200468 */
    . += 28;
    *(.text._ZNK13CameraContext9getAspectEv)  /* 2006e0 */
    . += 24;
    *(.text._ZN15FluffWindEffect12startClippedEv)  /* 200744 */
    *(.text._ZN2MR20moveAndTurnAlongRailEP9LiveActorfffffPb)  /* 200748 */
    . += 12;
    *(.text._ZNK15CameraTargetMtx10getSideVecEv)  /* 200850 */
    . += 12;
    *(.text._ZN12_GLOBAL__N_1L14dirTypeEmtrDirEPK18JPAEmitterWorkDataPK15JPABaseParticlePN9JGeometry5TVec3IfEE)  /* 200864 */
    . += 20;
    *(.text._ZN2MR19moveAndTurnToPlayerEP9LiveActorffff)  /* 200894 */
    . += 60;
    *(.text._ZN14JPAFieldVortex7prepareEP18JPAEmitterWorkDataP13JPAFieldBlock)  /* 200914 */
    . += 32;
    *(.text._ZNK4nw4r2ut10CharWriter13GetFontHeightEv)  /* 200984 */
    . += 16;
    *(.text._ZN19WalkerStateFunction19calcPassiveMovementEP9LiveActorPK16WalkerStateParam)  /* 2009c0 */
    . += 16;
    *(.text._ZN14AudSoundObject9writePortEP14JAISoundHandlemt)  /* 200a34 */
    . += 20;
    *(.text._ZN6TDDraw11directColorEm)  /* 200ad0 */
    . += 8;
    *(.text._ZNK11MarioModule10getCamDirXEv)  /* 200b10 */
    . += 40;
    *(.text._ZN15ScenarioStarter15receiveOtherMsgEmP9HitSensorS1_)  /* 200b48 */
    . += 44;
    *(.text.nw4cHostLock)  /* 200c70 */
    . += 40;
    *(.text._ZN15CameraLocalUtil13getWatchUpVecEPK9CameraMan)  /* 200ca4 */
    *(.text._ZN15CameraLocalUtil15getGlobalOffsetEPK9CameraMan)  /* 200cac */
    *(.text._ZNK13CameraManGame26isCorrectingErpPositionOffEv)  /* 200cb8 */
    . += 24;
    *(.text._ZNK12ModelManager12isBckStoppedEv)  /* 200d00 */
    . += 12;
    *(.text._ZNK13LightCylinder4drawEv)  /* 200d28 */
    . += 8;
    *(.text._ZN2MR30ProhibitSchedulerAndInterruptsD2Ev)  /* 200d40 */
    . += 8;
    *(.text._ZN16AstroOverlookObj7controlEv)  /* 200d68 */
    . += 12;
    *(.text._ZNK11LayoutActor4drawEv)  /* 200dc0 */
    . += 36;
    *(.text._ZNK16ShadowController16getProjectionPosEPN9JGeometry5TVec3IfEE)  /* 200e04 */
    . += 44;
    *(.text._ZN20ParticleDrawExecutor8initDrawEv)  /* 200e68 */
    *(.text._ZN6TDDraw16setDirectViewMtxEPA4_f)  /* 200e6c */
    *(.text._ZNK18NrvScenarioStarter32ScenarioStarterShowWelcomeLayout7executeEP5Spine)  /* 200e78 */
    *(.text._ZN19LavaHomeVolcanoFlow7exeWaitEv)  /* 200e80 */
    *(.text._ZN2MR8hidePaneEP11LayoutActorPKc)  /* 200f0c */
    . += 16;
    *(.text.noteStart)  /* 200f64 */
    . += 468;
    *(.text._ZNK10MarioActor14drawMarioModelEv)  /* 201824 */
    . += 120;
    *(.text._ZN12MultiEmitter20deleteForeverEmitterEv)  /* 201b08 */
    . += 16;
    *(.text._ZN2MR17updateModelDiffDLEP9LiveActor)  /* 201ba0 */
    *(.text._ZN12ModelManager8updateDLEb)  /* 201bac */
    *(.text._ZNK10MarioActor28selectInvalidMovingCollisionEPKc)  /* 201bc4 */
    . += 16;
    *(.text._ZNK14CameraManEvent18isZeroFrameMoveOffEv)  /* 201c04 */
    . += 20;
    *(.text._ZN15CameraLocalUtil13setWatchUpVecEP6CameraRKN9JGeometry5TVec3IfEE)  /* 201c60 */
    . += 32;
    *(.text._ZNK12AreaFormCube12calcWorldBoxEPN9JGeometry8TDirBox3IfEE)  /* 201ca0 */
    *(.text._ZN9LotusLeaf7exeWaitEv)  /* 201de0 */
    . += 16;
    *(.text._ZN2MR15setCollisionMtxEP9LiveActor)  /* 201e40 */
    *(.text._ZN9LiveActor17calcAndSetBaseMtxEv)  /* 201e68 */
    . = ALIGN(8192);
    *(.text._ZN13LightFunction21tryFindNewAreaLightIDERKN9JGeometry5TVec3IfEEP11ZoneLightID)  /* 202000 */
    *(.text._ZN2MR11getHashCodeEPKc)  /* 202034 */
    *(.text._ZN10MarioActor15tryStandardRushEv)  /* 202068 */
    . += 16;
    *(.text._ZN10MarioActor11tryCoinPullEv)  /* 2021c8 */
    *(.text._ZN2MR15rotateMtxMomentEPN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEERKS6_RKNS0_5TVec3IfEE)  /* 202254 */
    *(.text._ZN2MR9isInRangeEfff)  /* 202530 */
    . += 4;
    *(.text._ZNK16AreaFormCylinder9calcUpVecEPN9JGeometry5TVec3IfEE)  /* 202590 */
    . += 12;
    *(.text.__srefill_r)  /* 202628 */
    . += 20;
    *(.text._ZN2MR15turnVecToVecCosEPN9JGeometry5TVec3IfEERKS2_S5_fS5_f)  /* 2027e4 */
    . += 48;
    *(.text._ZN12_GLOBAL__N_1L11touchGroupsERKNS_10AwakeGroupES2_)  /* 202ac0 */
    . += 44;
    *(.text._ZN17JPAEmitterManager10calcYBBCamEv)  /* 202bec */
    . += 32;
    *(.text._ZN19ImageEffectDirector21setDepthOfFieldParamsEP15ImageEffectArea)  /* 202ce0 */
    . += 16;
    *(.text._ZN17MechanicKoopaMini17calcAndSetBaseMtxEv)  /* 202d68 */
    . += 8;
    *(.text._ZN17GameSceneFunction20isExecStageClearDemoEv)  /* 202dc8 */
    . += 24;
    *(.text._ZNK13NrvSpinDriver17SpinDriverNrvWait7executeEP5Spine)  /* 202df8 */
    . += 8;
    *(.text._ZN2MR19makeMtxTransRotateYEPA4_fPK9LiveActor)  /* 202e08 */
    . += 8;
    *(.text._ZNK14DemoTimeKeeper9isDemoEndEv)  /* 202e24 */
    *(.text._ZN16JAISeCategoryMgr20JAISeMgr_freeDeadSe_Ev)  /* 202e80 */
    . += 8;
    *(.text._ZNK28NrvKoopaBattleMapDamagePlate32KoopaBattleMapDamagePlateNrvWait7executeEP5Spine)  /* 202f14 */
    . += 8;
    *(.text._Z21rvlVIRetraceInterruptv)  /* 202f20 */
    . += 44;
    *(.text._ZNK5Mario9isWallingEv)  /* 202fc0 */
    . += 72;
    *(.text._ZNK13SysInfoWindow4drawEv)  /* 203020 */
    . += 4;
    *(.text._ZNK8WipeFade7isCloseEv)  /* 203064 */
    *(.text._ZN10KuriboMini17calcAndSetBaseMtxEv)  /* 20308c */
    *(.text._ZNK8ClipArea8isInAreaERKN9JGeometry5TVec3IfEEf)  /* 2030e8 */
    . += 8;
    *(.text._ZNK20ParticleDrawExecutor12drawIndirectEv)  /* 203104 */
    . += 20;
    *(.text._ZN13MarioAnimator11setWalkModeEv)  /* 2031a0 */
    *(.text._ZN11MarioModule15stopEffectForceEPKc)  /* 2032dc */
    . += 32;
    *(.text._ZN10KameckBeam11tryShootEndEv)  /* 203304 */
    . += 140;
    *(.text.C3D_FrameBegin)  /* 203460 */
    . += 12;
    *(.text._ZN19NameObjListExecutor11executeDrawEi)  /* 203554 */
    . += 4;
    *(.text._ZN2MR19addToClippingTargetEP9LiveActor)  /* 203560 */
    *(.text._ZN16DemoCameraKeeper11executeTypeEPK14DemoCameraInfo)  /* 203584 */
    . += 28;
    *(.text._ZN14GCaptureTarget7exeWaitEv)  /* 203664 */
    . += 16;
    *(.text._ZN4Fish11exeApproachEv)  /* 203714 */
    *(.text._ZN2MR18calcRailPosAtCoordEPN9JGeometry5TVec3IfEEPK9LiveActorf)  /* 2038ec */
    . += 4;
    *(.text._ZN2MR10isExistBvaEPK9LiveActorPKc)  /* 203900 */
    . += 20;
    *(.text.__sread)  /* 20397c */
    . += 4;
    *(.text._ZNK13MatrixControl7isExistEPKc)  /* 2039c4 */
    . += 4;
    *(.text._ZN13MarioAnimator13changeDefaultEPKc)  /* 2039e4 */
    . += 4;
    *(.text._ZNK15DrawBufferGroup7drawXluEv)  /* 203a20 */
    . += 64;
    *(.text._ZN11MarioModule11addVelocityERKN9JGeometry5TVec3IfEE)  /* 203ac0 */
    *(.text._ZNK11MarioModule9marioAcosEf)  /* 203afc */
    . += 16;
    *(.text._ZN13CameraManGame12setCubeChunkEN14CubeCameraArea9ECategoryE)  /* 203b10 */
    . += 8;
    *(.text._ZN14PunchingKinoko12attackSensorEP9HitSensorS1_)  /* 203ba8 */
    . += 4;
    *(.text._ZN12_GLOBAL__N_1L10dirTypeVelEPK18JPAEmitterWorkDataPK15JPABaseParticlePN9JGeometry5TVec3IfEE)  /* 203e44 */
    . += 16;
    *(.text._ZN11MarioAccess9isOnActorEPK9LiveActor)  /* 203e70 */
    . = ALIGN(8192);
    *(.text._ZN5Mario13createAtFieldEbf)  /* 204000 */
    . += 24;
    *(.text._ZNK16NrvMarioLauncher20MarioLauncherNrvWait7executeEP5Spine)  /* 2044fc */
    . += 48;
    *(.text.hostGfxEndFrame)  /* 204568 */
    *(.text._ZN13MarioSideStep6updateEv)  /* 2050d4 */
    *(.text._ZNK8NrvSyati9SyatiWait7executeEP5Spine)  /* 205570 */
    . += 36;
    *(.text._ZN11MirrorActor8movementEv)  /* 20559c */
    . += 492;
    *(.text._Z23rvlNativeLoadPointLightPK14PointLightInfo)  /* 205844 */
    . += 16;
    *(.text._ZNK11LayoutActor16getLayoutManagerEv)  /* 205a00 */
    *(.text._ZN2MR15isStopAnimFrameEPK11LayoutActor)  /* 205a08 */
    *(.text._ZN4nw4r3lyt4Pane14FindPaneByNameEPKcb)  /* 205a10 */
    *(.text._ZN13MarioAnimator17updateJointRumbleEv)  /* 205aa4 */
    . += 8;
    *(.text._ZN13CameraManGame17selectCameraChunkEv)  /* 205d98 */
    . += 88;
    *(.text._ZNK10NrvFireBar14FireBarNrvWait7executeEP5Spine)  /* 205f2c */
    . = ALIGN(8192);
    *(.text._Z16rvlTrianglesNearRKN9JGeometry5TVec3IfEEfP12TriangleNearm)  /* 206000 */
    *(.text._ZN6Kanina7exeWalkEv)  /* 206664 */
    . += 300;
    *(.text._ZN2MR12isNearPlayerEPK9LiveActorf)  /* 206a60 */
    *(.text._ZN2MR6isNearEPK9LiveActorRKN9JGeometry5TVec3IfEEf)  /* 206ad0 */
    . += 8;
    *(.text._ZN4nw4r3lyt4Pane11AnimateSelfEm)  /* 206b20 */
    *(.text._ZN13LayoutManager16animateRecursiveERmPN4nw4r3lyt4PaneE)  /* 206b9c */
    . += 4;
    *(.text._ZN4nw4r3lyt18AnimTransformBasic7AnimateEmPNS0_8MaterialE)  /* 206c4c */
    *(.text._ZN2MR21getStarPointerViewMtxEv)  /* 207020 */
    . += 152;
    *(.text._ZN9OceanBowl8movementEv)  /* 2070c8 */
    . += 24;
    *(.text._ZNK12NrvAstroDome16AstroDomeNrvWait7executeEP5Spine)  /* 2073d0 */
    . += 56;
    *(.text._ZN8JASProbe4stopEl)  /* 207440 */
    *(.text._ZNK10NrvPenguin14PenguinNrvDive7executeEP5Spine)  /* 207460 */
    *(.text._ZN14JAUSoundObject10startSoundE10JAISoundID)  /* 207468 */
    . += 32;
    *(.text._Z21rvlNativeCountLeftOutv)  /* 20756c */
    . += 16;
    *(.text._ZN10RvlGXDelta5clearEv)  /* 207594 */
    . += 40;
    *(.text._ZN13LayoutManager8calcAnimEv)  /* 2075c8 */
    . += 28;
    *(.text._ZNK12DemoDirector18getCurrentDemoNameEv)  /* 207620 */
    *(.text._ZN24CameraShakePatternSingly6updateEv)  /* 207634 */
    . += 36;
    *libgcc.a:_aeabi_uldivmod.o(.text)  /* 207704 */
    . += 76;
    *(.text._ZN21BlueStarCupsulePlanet7controlEv)  /* 20778c */
    . += 4;
    *(.text._ZN12_GLOBAL__N_1L9hitSphereEPK7KCLFilePK12KC_PrismDataffbRKNS_9DistancesEPfPh)  /* 2077cc */
    *(.text._ZN10XanimeCore16calcBlendSpecialEv)  /* 207a7c */
    *(.text._ZNK14NrvAstroMapObj18AstroMapObjNrvDead7executeEP5Spine)  /* 207e18 */
    *(.text._Z18JPAGenTexCrdMtxPrjP18JPAEmitterWorkData)  /* 207e20 */
    *(.text._ZN11JPAResource7setPTevEv)  /* 207e28 */
    . = ALIGN(8192);
    *(.text._ZN22ProjmapEffectMtxSetter19updateMtxUseBaseMtxEv)  /* 208000 */
    . += 32;
    *(.text._ZN2MR19setAnimFrameAndStopEP11LayoutActorfm)  /* 2081c8 */
    *(.text._ZNK11LayoutActor7isNerveEPK5Nerve)  /* 208204 */
    *(.text._ZN13NerveExecutor11updateNerveEv)  /* 208230 */
    *(.text._ZN18GameSystemFunction17isResetProcessingEv)  /* 208240 */
    *(.text._ZN14LayoutPaneCtrl16reflectFollowPosEv)  /* 208250 */
    . += 4;
    *(.text._ZN2MR11isBckLoopedEPK9LiveActor)  /* 208424 */
    . += 48;
    *(.text._ZN13HanachanParts12attackSensorEP9HitSensorS1_)  /* 208470 */
    . += 80;
    *(.text.__wrap__ZNK16AreaObjContainer10getManagerEPKc)  /* 208660 */
    . += 16;
    *(.text._ZN6Teresa7tryShayEv)  /* 20873c */
    . += 20;
    *(.text._ZN18NameObjExecuteInfo17disconnectToSceneEv)  /* 2087c8 */
    . += 72;
    *(.text._ZN8TriangleC2Ev)  /* 208880 */
    *(.text._ZNK11MarioModule10getCamDirZEv)  /* 2088ec */
    . += 4;
    *(.text._ZN12_GLOBAL__N_1L11channelWordEbmmmmm)  /* 208900 */
    . += 136;
    *(.text._ZN14CollisionParts19checkStrikeBallCoreEP7HitInfomRKN9JGeometry5TVec3IfEES6_fffPP12KC_PrismDataPfPhPK18TriangleFilterBasePS5_)  /* 208a00 */
    . += 16;
    *(.text._ZN7LodCtrl12showLowModelEv)  /* 208c84 */
    *(.text._ZN14CameraManEvent4calcEv)  /* 208d28 */
    . += 724;
    *(.text._ZN14CameraDirector9setTargetEP15CameraTargetObj)  /* 209138 */
    *(.text._ZN19ImageEffectDirector8movementEv)  /* 209140 */
    . += 76;
    *(.text._ZN6TDDraw13drawFillBox3DERKN9JGeometry5TVec3IfEES4_S4_S4_m)  /* 209280 */
    . += 44;
    *(.text.LightLock_TryLock)  /* 209564 */
    . += 100;
    *(.text._ZN4nw4r2ut16TagProcessorBaseIwE7ProcessEtPNS0_12PrintContextIwEE)  /* 20960c */
    . += 4;
    *(.text._ZN19ImageEffectDirector20setBloomSimpleParamsEP15ImageEffectArea)  /* 20968c */
    . += 28;
    *(.text._ZN12TalkFunction22onTalkStateEnableStartEP15TalkMessageCtrl)  /* 209730 */
    . += 4;
    *(.text._ZNK17JUTConsoleManager4drawEv)  /* 209740 */
    . += 8;
    *(.text.__ieee754_atan2f)  /* 2097cc */
    . += 32;
    *(.text._ZN10PlantGroup14emitHintEffectEv)  /* 2099a4 */
    . += 32;
    *(.text._ZNK13NrvGameSystem16GameSystemNormal7executeEP5Spine)  /* 209acc */
    *(.text._ZN2MR9setMicMtxEPA4_fl)  /* 209af4 */
    . += 4;
    *(.text._ZNK17NrvPlayTimerScene20PlayTimerSceneNormal7executeEP5Spine)  /* 209afc */
    . += 36;
    *(.text._ZN2MR12isDemoActiveEPKc)  /* 209b44 */
    . += 24;
    *(.text._ZN21JointControlDelegatorI11BegomanBaseE25calcJointMatrixAfterChildEPN9JGeometry10TPosition3INS2_9TMatrix34INS2_10SMatrix34CIfEEEEEERK19JointControllerInfo)  /* 209ba8 */
    . += 40;
    *(.text._ZNK11MarioModule9checkLvlZEv)  /* 209c30 */
    . += 16;
    *(.text._ZN9CameraFix4calcEv)  /* 209c50 */
    . += 28;
    *(.text._ZN20GameSequenceProgress9exeNormalEv)  /* 209ec4 */
    . = ALIGN(8192);
    *(.text._ZN10MarioActor13updateTornadoEv)  /* 20a000 */
    . += 180;
    *(.text._ZN5Mario9checkHangEv)  /* 20a190 */
    *(.text._ZN21FunctionAsyncExecutor6updateEv)  /* 20b060 */
    *(.text._ZNK16WPadAcceleration12isStationaryEv)  /* 20b068 */
    *(.text._ZN10WPadRumble6updateEv)  /* 20b070 */
    . += 28;
    *(.text._ZN12MultiEmitter17setGlobalPrmColorEhhhl)  /* 20b0c8 */
    . += 56;
    *(.text._ZN16CometEventKeeper22startCometEventIfExistEv)  /* 20b1c4 */
    . += 36;
    *(.text._ZN12ElectricBall4Ball14updatePositionERKN9JGeometry10TPosition3INS1_9TMatrix34INS1_10SMatrix34CIfEEEEEE)  /* 20b200 */
    . += 16;
    *(.text._ZN12_GLOBAL__N_1L11decorHiddenEP14J3DShapePacketP8J3DModelP12J3DModelDataRKNS_11NativeModelE)  /* 20b290 */
    . += 556;
    *(.text._ZN10JASChannel21receiveBankDisposeMsgEv)  /* 20b6a0 */
    . += 12;
    *(.text._ZN18ElectricRailHolder7controlEv)  /* 20b704 */
    *(.text._ZN12EffectKeeper9changeBckEv)  /* 20b790 */
    . += 28;
    *(.text._ZN2MR13offCalcShadowEP9LiveActorPKc)  /* 20b7bc */
    . += 8;
    *(.text._ZN5Mario13updateLookOfsEv)  /* 20b80c */
    . += 20;
    *(.text._ZN9PowerStar11processWaitEf)  /* 20be10 */
    . += 36;
    *(.text._ZN2MR26getCurrentMarioStartIdInfoEv)  /* 20bf64 */
    . = ALIGN(8192);
    *(.text._Z15JPACalcAlphaAnmP18JPAEmitterWorkDataP15JPABaseParticle)  /* 20c000 */
    . += 48;
    *(.text._ZN20ImageEffectStateImpl16StateBloomNormal12setThresholdEh)  /* 20c0d0 */
    *(.text._ZN15SimpleMirrorObj17calcAndSetBaseMtxEv)  /* 20c0d8 */
    . += 36;
    *(.text._ZN9LiveActor16calcViewAndEntryEv)  /* 20c180 */
    . += 12;
    *(.text._ZN2MR18getStageDataHolderEv)  /* 20c1a8 */
    . += 20;
    *(.text.nw4cHostFile)  /* 20c1d0 */
    . += 16;
    *(.text.C3D_FixedAttribGetWritePtr)  /* 20c288 */
    . += 16;
    *(.text._Z18J3DCalcViewBaseMtxPA4_fRK3VecRA3_A4_KfS0_)  /* 20c2e8 */
    . += 136;
    *(.text._ZN12JPAFieldSpin4calcEP18JPAEmitterWorkDataP13JPAFieldBlockP15JPABaseParticle)  /* 20c424 */
    . += 20;
    *(.text._ZN19FirePressureRadiate10exeRadiateEv)  /* 20c500 */
    . += 56;
    *(.text._ZNK22GameSystemErrorWatcher4drawEv)  /* 20c660 */
    . += 20;
    *(.text._ZN6JAISeq17JAISeqMgr_mixOut_ERK14JASSoundParams16JAISoundActivity)  /* 20c6d4 */
    . += 148;
    *(.text._ZN16SkeletalFishBaby7exeSwimEv)  /* 20c828 */
    . += 68;
    *(.text._ZN17StarPointerLayout11updateTouchEv)  /* 20c904 */
    *(.text._ZN17DummyDisplayModel13makeActorDeadEv)  /* 20c97c */
    . += 12;
    *(.text._ZN15JAISoundHandles17getHandleUserDataEm)  /* 20c9c4 */
    . += 20;
    *(.text.PSMTXRotTrig)  /* 20ca24 */
    . += 4;
    *(.text._ZN18CustomTagAlphaCtrl6updateEv)  /* 20cb04 */
    . += 12;
    *(.text._ZN13CollisionCode12getSoundCodeERK12JMapInfoIter)  /* 20cb60 */
    *(.text._ZN13CollisionCode7getCodeERK12JMapInfoIterP9CodeTablePKc)  /* 20cb70 */
    *(.text._ZN2MR21moveCoordToNearestPosEP9LiveActorRKN9JGeometry5TVec3IfEE)  /* 20cc98 */
    . += 64;
    *(.text.nw4cPlayerWriteVariable)  /* 20cce0 */
    *(.text._ZN15ScenarioStarter18updateBindPositionEv)  /* 20cd64 */
    . += 24;
    *(.text._ZN19GalaxyMapController8calcAnimEv)  /* 20ce2c */
    *(.text._ZN2MR23setCameraTargetToPlayerEP15CameraTargetArg)  /* 20ce9c */
    . += 40;
    *(.text._ZN19CameraHeightArrange11updateLowerEv)  /* 20cee8 */
    . += 16;
    *(.text._ZN11ActorShadow24getShadowControllerCountEPK9LiveActor)  /* 20d078 */
    *(.text._ZN2MR38hasPowerStarInCurrentStageWithDeclarerEPKcl)  /* 20d080 */
    *(.text._ZN18StringSpiderString17calcAndSetBaseMtxEv)  /* 20d084 */
    *(.text._ZN2MR14offCalcGravityEP9LiveActor)  /* 20d340 */
    . += 4;
    *(.text._ZN10GameSystem4drawEv)  /* 20d350 */
    . += 4;
    *(.text._ZNK10MarioActor14selectNoShadowEPK9HitSensor)  /* 20d3c8 */
    . += 8;
    *(.text._ZN2MR19getFrameBufferWidthEv)  /* 20d3e4 */
    . += 4;
    *(.text._ZNK21LavaHomeSeesawRotator16calcRotatedAngleEPfRKN9JGeometry10TPosition3INS1_9TMatrix34INS1_10SMatrix34CIfEEEEEE)  /* 20d400 */
    . += 56;
    *libg.a:libc_a-strcmp.o(.text)  /* 20d620 */
    . += 4;
    *(.text._ZN9AudSystem18isEnableStartSoundE10JAISoundID)  /* 20d9b4 */
    . += 32;
    *(.text._ZNK13LayoutManager11getPaneCtrlEPKc)  /* 20da40 */
    *(.text._ZN23CounterLayoutController22tryEndTicoEatStarPieceEv)  /* 20da94 */
    . += 20;
    *(.text._ZNK12_GLOBAL__N_119SaveDataHandlerWait7executeEP5Spine)  /* 20db24 */
    . += 4;
    *(.text._ZNK22SaveDataHandleSequence15isEnablePointerEv)  /* 20db2c */
    *(.text._ZN17WaterAreaFunction14tryInOceanAreaERKN9JGeometry5TVec3IfEEP9WaterInfo)  /* 20dbc4 */
    . += 28;
    *(.text.rvlGXDebugSetFramePhase)  /* 20dd00 */
    . += 4;
    *(.text._ZNK20NrvWaterCameraFilter23WaterCameraFilterNrvAir7executeEP5Spine)  /* 20dd28 */
    . += 4;
    *(.text._ZN4Mogu17calcAndSetBaseMtxEv)  /* 20dd58 */
    *(.text._ZN11BegomanBase17exeNoCalcWaitCoreEfPK5Nerve)  /* 20de24 */
    . += 44;
    *(.text._ZN10MarioMeter25requestForceAppearHPMeterEv)  /* 20df54 */
    . = ALIGN(8192);
    *(.text._ZNK10MarioActor21selectRecoverFlyMeterEPK9HitSensor)  /* 20e000 */
    *(.text._ZN9LiveActor4killEv)  /* 20e014 */
    *(.text._Z12JPALoadExTexP18JPAEmitterWorkData)  /* 20e020 */
    . += 4;
    *(.text._ZN12XanimePlayer13stopAnimationEPKc)  /* 20e124 */
    . += 4;
    *(.text._ZN2MR16tryStartReactionEP8NPCActor)  /* 20e150 */
    . += 20;
    *(.text._ZThn140_N9BrightSun14calcBrightInfoEtRK13BrightCamInfo)  /* 20e400 */
    . += 12;
    *(.text.hostGfxDrawNativeIndexed)  /* 20e440 */
    . += 108;
    *(.text._ZN2MR20calcPositionUpOffsetEPN9JGeometry5TVec3IfEEPK9LiveActorf)  /* 20e544 */
    . += 12;
    *(.text._ZN13CameraManGame23requestResetIfNecessaryEP16CameraParamChunk)  /* 20e5ac */
    . += 12;
    *(.text._ZN4nw4r2ut14TextWriterBaseIwED2Ev)  /* 20e684 */
    . += 8;
    *(.text._ZN13SceneFunction22executeDrawImageEffectEv)  /* 20e6a0 */
    . += 4;
    *(.text._ZN2MR9isInWaterEPK9LiveActorRKN9JGeometry5TVec3IfEE)  /* 20e728 */
    . += 52;
    *(.text._ZN2MR26isAnyAnimOneTimeAndStoppedEPK9LiveActorPKc)  /* 20e7a8 */
    *(.text._ZN19GameSystemObjHolder6updateEv)  /* 20e7ac */
    . += 24;
    *(.text._ZN29PlaneInCylinderGravityCreator10getGravityEv)  /* 20e888 */
    . += 4;
    *(.text._ZN13JointCtrlRate6updateEv)  /* 20e894 */
    . += 48;
    *(.text._ZN12TalkDirector5startEP15TalkMessageCtrlbbb)  /* 20e944 */
    . += 76;
    *(.text._ZNK14LiveActorGroup8getActorEi)  /* 20ea6c */
    . += 8;
    *(.text._ZNK18BaseMatrixFollower20getFollowTargetActorEv)  /* 20ea80 */
    *(.text._ZNK15BeamGoRoundBeam4drawEv)  /* 20ea8c */
    . += 4;
    *(.text._ZN13CameraManGame4calcEv)  /* 20eaa0 */
    . += 4;
    *(.text._ZN23HomeButtonStateNotifier6updateEb)  /* 20eb44 */
    . += 48;
    *(.text._ZNK4nw4r3lyt7TextBox15GetTextDrawRectEPNS_2ut14TextWriterBaseIwEE)  /* 20ebe0 */
    *(.text._ZNK14NrvRailMoveObj12HostTypeMove7executeEP5Spine)  /* 20ed4c */
    *(.text._ZN18GameEventFlagTable12getBeginIterEv)  /* 20ed54 */
    . += 12;
    *(.text._ZN2MR21isGreenEventPowerStarEPKcl)  /* 20ed68 */
    . += 8;
    *(.text._ZN16MapPartsFunction8movementEv)  /* 20eda4 */
    . += 4;
    *(.text._ZNK7Kinopio15isRestingFar3DSEv)  /* 20ee00 */
    . += 48;
    *(.text._ZNK4nw4r2ut6detail11ResFontBase14FindGlyphIndexEPKNS0_11FontCodeMapEt)  /* 20ef64 */
    *(.text._ZN15CameraShakeTask5startEmm)  /* 20f008 */
    . += 20;
    *(.text._ZN2MR18calcScreenPositionEPN9JGeometry5TVec2IfEERKNS0_5TVec3IfEE)  /* 20f044 */
    . += 36;
    *(.text._ZN5Mario15damageWallCheckEv)  /* 20f0e4 */
    . += 4;
    *(.text._ZN9JetTurtle7controlEv)  /* 20f290 */
    . += 20;
    *(.text._ZN2MR9isInDeathEPK9LiveActorRKN9JGeometry5TVec3IfEE)  /* 20f314 */
    . += 36;
    *(.text._ZNK11OceanSphere23getPlanePointRightLowerEii)  /* 20f384 */
    *(.text._ZN16JASRegisterParamC2Ev)  /* 20f460 */
    . += 28;
    *(.text._ZN12SoundEmitter12exePlaySoundEv)  /* 20f4a0 */
    . += 48;
    *(.text._ZN7MemPool8AllocateER8MemChunkmi)  /* 20f634 */
    . += 20;
    *(.text._ZNK8ResTable12findFileInfoEPKc)  /* 20f7c0 */
    . += 8;
    *(.text._ZN13MarioAnimator7setHandEv)  /* 20f824 */
    . += 12;
    *(.text._ZNK5Mario27isVisibleRecoveryWarpBubbleEv)  /* 20f8cc */
    . += 16;
    *(.text._ZN2MR37calcDistanceToCurrentAndNextRailPointEPK9LiveActorPfS3_)  /* 20f908 */
    . += 24;
    *(.text._ZThn4_NK15JAUStdSoundInfo12getAudibleSwE10JAISoundID)  /* 20fa18 */
    *(.text._ZNK19MapPartsRailRotator9isWorkingEv)  /* 20fa20 */
    . += 4;
    *(.text._ZNK14NrvJumpGuarder18JumpGuarderNrvHide7executeEP5Spine)  /* 20fa54 */
    . += 4;
    *(.text._ZN21BlueStarCupsulePlanet17calcAndSetBaseMtxEv)  /* 20fa60 */
    *(.text._ZNK12ScenarioData15getPowerStarNumEv)  /* 20fb70 */
    . += 352;
    *(.text._ZNK9LiveActor9getSensorEPKc)  /* 20fd50 */
    *(.text.keepStateCommands)  /* 20fd60 */
    . += 4;
    *(.text._ZN2MR9getRandomEff)  /* 20fe14 */
    . += 4;
    *(.text._ZNK22NrvStarPointerGuidance17HostTypeNrvWait1P7executeEP5Spine)  /* 20fe68 */
    . += 56;
    *(.text._ZN12JASSeqReader13readMidiValueEv)  /* 20ff24 */
    . = ALIGN(8192);
    *(.text._ZN2MR16isActiveClipAreaEv)  /* 210000 */
    . += 8;
    *(.text._ZN4nw4r3lyt8Material12GetTexSRTAryEv)  /* 210020 */
    . += 8;
    *(.text._ZN2MR14calcAnimDirectEP9LiveActor)  /* 210040 */
    . += 4;
    *(.text._ZN2MR16isThroughPolygonEPK8Triangle)  /* 210080 */
    . += 16;
    *(.text._ZN2MR16isSensorAutoRushEPK9HitSensor)  /* 210108 */
    . += 32;
    *(.text._ZN19NameObjCategoryList6removeEP7NameObji)  /* 210140 */
    *(.text._ZN13SceneFunction19executeCalcAnimListEv)  /* 2101a8 */
    . += 28;
    *(.text.nw4cHostVoiceStart)  /* 210248 */
    . += 12;
    *(.text._ZN11BegomanBaby13calcHeadJointEPN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEERK19JointControllerInfo)  /* 21033c */
    *(.text._ZN8BasaBasa10tuneHeightEv)  /* 2103c0 */
    . += 8;
    *(.text._ZN16WPadAcceleration16updateAccAverageEv)  /* 210524 */
    . += 24;
    *(.text._Z19JPACalcTexIdxRandomP18JPAEmitterWorkDataP15JPABaseParticle)  /* 210628 */
    . += 32;
    *(.text.hostGfxArenaEpoch)  /* 210680 */
    . += 88;
    *(.text._ZN8Tamakoro7controlEv)  /* 210710 */
    . += 48;
    *(.text._ZN23CounterLayoutController15exePlayerMovingEv)  /* 2107f0 */
    . += 28;
    *(.text._ZN21JointControlDelegatorI12PressureBaseE15calcJointMatrixEPN9JGeometry10TPosition3INS2_9TMatrix34INS2_10SMatrix34CIfEEEEEERK19JointControllerInfo)  /* 2108a0 */
    *(.text._ZN14J2DGrafContext8setColorEN8JUtility6TColorES1_S1_S1_)  /* 210900 */
    . += 36;
    *(.text._ZNK16KCollisionServer14getEdgeNormal1EPK12KC_PrismData)  /* 2109e8 */
    . += 72;
    *(.text._ZNK8ResTable6getResEPKc)  /* 210a48 */
    *(.text._ZN16ShadowController22onCalcCollisionOneTimeEv)  /* 210aa4 */
    . += 24;
    *(.text._ZN20ImageEffectStateImpl17StateDepthOfField14setBlurMinDistEl)  /* 210ad0 */
    . += 4;
    *(.text._ZN14JPAFieldRandom4calcEP18JPAEmitterWorkDataP13JPAFieldBlockP15JPABaseParticle)  /* 210af0 */
    *(.text._ZN12EffectKeeper18forceDeleteEmitterEPKc)  /* 210bf0 */
    . += 80;
    *(.text._ZN12DemoFunction22isDemoLastPartLastStepEv)  /* 210c50 */
    . += 8;
    *(.text._ZNK5Mario13getGravityVecEv)  /* 210ce0 */
    . += 4;
    *(.text._ZN10MarioActor12binderFilterEPK8Triangle)  /* 210d24 */
    *(.text._ZN13SysInfoWindow8calcAnimEv)  /* 210d40 */
    . += 52;
    *(.text._ZN11EarthenPipe7controlEv)  /* 210db4 */
    . += 8;
    *(.text._ZN2MR14extractMtxYDirEPA4_fPN9JGeometry5TVec3IfEE)  /* 210e04 */
    . += 8;
    *(.text._ZNK13AnmPlayerBase9isPlayingEPKc)  /* 210e28 */
    . += 16;
    *(.text._ZN2MR19turnDirectionDegreeEPK9LiveActorPN9JGeometry5TVec3IfEERKS5_f)  /* 210e70 */
    . += 36;
    *(.text._ZN13HanachanParts17calcAndSetBaseMtxEv)  /* 210ee0 */
    . += 12;
    *(.text._Z18JPACalcClrIdxMergeP18JPAEmitterWorkDataP15JPABaseParticle)  /* 211000 */
    *(.text._ZNK16NrvRotateMoveObj12HostTypeWait7executeEP5Spine)  /* 211050 */
    . += 16;
    *(.text._ZN5Mario11checkDamageEv)  /* 211064 */
    . += 56;
    *(.text._ZNK5Spine15getCurrentNerveEv)  /* 2112c0 */
    *(.text._ZNK9LiveActor7isNerveEPK5Nerve)  /* 2112d4 */
    *(.text._ZN2MR17getGroupFromArrayEPK9LiveActor)  /* 211300 */
    . += 12;
    *(.text._Z16JPACalcScaleCopyP18JPAEmitterWorkDataP15JPABaseParticle)  /* 21132c */
    . += 8;
    *(.text._ZNK16J3DAnmTexPattern8getTexNoEtPt)  /* 211340 */
    . += 8;
    *(.text._ZNK9PauseMenu4drawEv)  /* 2113c4 */
    *(.text._ZN23ActorStateBaseInterface6updateEv)  /* 211400 */
    . += 72;
    *(.text._ZN9HitSensor8validateEv)  /* 2114a4 */
    . += 8;
    *(.text._ZN5Mario17isEnableStickWallEv)  /* 2114e4 */
    . += 116;
    *(.text._ZN15CameraLocalUtil11getWatchPosEPK9CameraMan)  /* 211aa4 */
    . += 8;
    *(.text._ZN22CameraViewInterpolator14checkNearlyEndEPA4_f)  /* 211ab8 */
    *(.text._ZN10JAIAudibleD2Ev)  /* 211f34 */
    *(.text._ZNK8WipeFade9isWipeOutEv)  /* 211f38 */
    . += 4;
    *(.text._ZN13MarioAnimator14addRumblePowerEfm)  /* 211f64 */
    . += 304;
    *(.text._ZN12_GLOBAL__N_1L6runJobEPv)  /* 2120ac */
    . += 284;
    *(.text._ZN12JUTAssertion20flushMessage_dbPrintEv)  /* 2136a4 */
    . += 12;
    *(.text._ZN4Rock7exeMoveEv)  /* 213840 */
    . = ALIGN(8192);
    *(.text._ZN2MR25getAppearPowerStarObjNameEl)  /* 214000 */
    . += 12;
    *(.text._Z20JPARegistPrmAlphaEnvP18JPAEmitterWorkDataP15JPABaseParticle)  /* 214034 */
    . += 8;
    *(.text._ZN2MR26isRequestedCaptureOdhImageEv)  /* 214128 */
    *(.text.__wrap__ZN2MR23getFirstPolyOnLineBFastERKN9JGeometry5TVec3IfEES4_PS2_P8Triangle)  /* 214150 */
    *(.text.CondVar_WakeUp)  /* 214364 */
    *(.text.newTexture)  /* 214488 */
    *(.text.hostMainLoop)  /* 214504 */
    . += 44;
    *(.text._ZNK11RunawayTico14isStartRunawayEv)  /* 214574 */
    . += 16;
    *(.text.VISetNextFrameBuffer)  /* 21458c */
    . += 12;
    *(.text._ZN12_GLOBAL__N_1L16validNativeImageEmmmm)  /* 2145a8 */
    *(.text._ZNK11OceanSphere23getPlanePointRightUpperEii)  /* 214600 */
    . += 60;
    *(.text._ZN12_GLOBAL__N_1L18calcWaterShadowPosEPN9JGeometry5TVec3IfEERKS2_S5_)  /* 214718 */
    . += 8;
    *(.text._ZNK24NrvAnimationRandomPlayer12HostTypePlay7executeEP5Spine)  /* 21480c */
    *(.text.C3D_AlphaTest)  /* 214814 */
    . += 68;
    *(.text.PSVECScale)  /* 214884 */
    *(.text._ZN2MR11setMtxTransEPA4_ffff)  /* 2148ac */
    . += 4;
    *(.text.C3Di_SetTex)  /* 2148c0 */
    *(.text._ZN7UFOBase17calcAndSetBaseMtxEv)  /* 214a0c */
    . += 36;
    *(.text._ZNK26CollisionPartsFilterSensor14isInvalidPartsEPK14CollisionParts)  /* 214aa8 */
    . += 16;
    *(.text._ZN17AudAnmSoundObject10getSoundIDEPK22JAUSoundAnimationSoundRKN9JGeometry5TVec3IfEEf)  /* 214ad0 */
    *(.text._ZN7TakoHei12exeNonActiveEv)  /* 214c78 */
    . += 64;
    *(.text._ZN12JASSeqReader4initEv)  /* 214d80 */
    *(.text._ZN26CollisionCategorizedKeeper15checkStrikeBallERKN9JGeometry5TVec3IfEEfbPK24CollisionPartsFilterBasePK18TriangleFilterBase)  /* 214da0 */
    *(.text._ZN9Collision38checkStrikeBallToMapWithMovingReactionERKN9JGeometry5TVec3IfEEfPK24CollisionPartsFilterBasePK18TriangleFilterBase)  /* 214ff0 */
    . += 84;
    *(.text._ZN2MR23isExecuteCalcAnimLayoutEPK11LayoutActor)  /* 215088 */
    . += 72;
    *(.text._ZNK20GalaxyStatusAccessor20getActivePowerStarIdEl)  /* 2150f8 */
    . += 4;
    *(.text._ZN2MR15isNormalBloomOnEv)  /* 21512c */
    *(.text._ZNK16NrvBreakableCage20BreakableCageNrvWait7executeEP5Spine)  /* 215160 */
    *(.text._ZN2MR11isNormalizeERKN9JGeometry5TVec3IfEEf)  /* 215168 */
    . += 36;
    *(.text._ZNK9RailRider27getCurrentPointArgS32NoInitEPKcPl)  /* 2151c4 */
    *(.text._ZN21JointControlDelegatorI13TurnJointCtrlE15calcJointMatrixEPN9JGeometry10TPosition3INS2_9TMatrix34INS2_10SMatrix34CIfEEEEEERK19JointControllerInfo)  /* 215240 */
    . += 64;
    *(.text._ZN13SceneFunction34executeDrawSilhouetteAndFillShadowEv)  /* 2152e0 */
    . += 4;
    *(.text._ZNK10MarioActor14getSimpleModelEv)  /* 2152f8 */
    . += 44;
    *(.text._ZNK13MatrixControl12getBitOrNoneEPKch)  /* 21532c */
    *(.text._ZN7Trapeze15updateHitSensorEP9HitSensor)  /* 215380 */
    *(.text._ZN9Caretaker7controlEv)  /* 2154a8 */
    . += 8;
    *(.text._ZN12CategoryList7drawOpaEN2MR14DrawBufferTypeE)  /* 2154e4 */
    . += 8;
    *(.text._Z23rvlTevDefaultSwapTablesR10RvlTevDesc)  /* 215544 */
    . += 20;
    *(.text._ZNK2MR10FunctorV0MIPK19TrapezeRopeDrawInitMS1_KFvvEEclEv)  /* 215588 */
    *(.text._ZN12_GLOBAL__N_1L9uploadFarERNS_11NativeModelE)  /* 2155a8 */
    . += 108;
    *(.text._ZN2MR18isInSightFanPlayerEPK9LiveActorRKN9JGeometry5TVec3IfEEfff)  /* 215968 */
    . += 28;
    *(.text._ZN8JAISound12attachHandleEP14JAISoundHandle)  /* 215a54 */
    . += 32;
    *(.text._ZN2MR19isBindedGroundWaterEPK9LiveActor)  /* 215ac0 */
    . += 8;
    *(.text._ZNK17ClippingInfoGroup15isClippedNowAllEv)  /* 215b28 */
    . += 8;
    *(.text._ZN20DemoExecutorFunction19isPauseTimeKeepDemoEPK12DemoExecutor)  /* 215bb4 */
    *(.text._ZN6JPA3DS8setExTexEbb)  /* 215bc0 */
    . += 16;
    *(.text._ZN2MR40tryTalkNearPlayerAtEndAndStartTalkActionEP8NPCActor)  /* 215c64 */
    . += 52;
    *(.text._ZN9CameraMan8releasedEP14CameraDirector)  /* 215cb0 */
    . += 4;
    *(.text._ZNK18NrvSimpleEffectObj12HostTypeWait7executeEP5Spine)  /* 215cc0 */
    *(.text._ZNK8Triangle11isHostMovedEv)  /* 215cc4 */
    . += 8;
    *(.text._ZN15CameraLocalUtil8setUpVecEP6CameraRKN9JGeometry5TVec3IfEE)  /* 215ce0 */
    *(.text._ZN19CameraHeightArrange11updateUpperEv)  /* 215d00 */
    . = ALIGN(8192);
    *(.text._ZN12MultiEmitter15getValidEmitterElb)  /* 216000 */
    *(.text._ZNK15NrvQuestionCoin12HostTypeWait7executeEP5Spine)  /* 216024 */
    . += 8;
    *(.text._ZN12MultiEmitter15playCalcEmitterEl)  /* 216030 */
    . += 4;
    *(.text._ZN2MR17isInvalidClippingEPK9LiveActor)  /* 2160b4 */
    *(.text._ZN9LiveActor13makeActorDeadEv)  /* 2160bc */
    *(.text._ZN14CollisionParts28checkStrikeBallWithThicknessEP7HitInfomRKN9JGeometry5TVec3IfEEffPK18TriangleFilterBase)  /* 216140 */
    . += 8;
    *(.text._ZN12ElectricRail18updateHitSensorPosEv)  /* 2163c8 */
    *(.text._ZN2MR27turnDirectionToTargetDegreeEPK9LiveActorPN9JGeometry5TVec3IfEERKS5_f)  /* 2164d8 */
    . += 44;
    *(.text._ZNK13ClipAreaShape8isInAreaERKN9JGeometry5TVec3IfEEfRKNS0_10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEES4_)  /* 21658c */
    . += 24;
    *(.text._ZN2MR12setBaseTRMtxEP9LiveActorRKN9JGeometry6TQuat4IfEE)  /* 2167ec */
    . += 36;
    *(.text._ZN10MarioActor17cylinderPushCheckERKN9JGeometry5TVec3IfEEfff)  /* 2168e4 */
    *(.text._ZNK11DiskGravity20calcOwnGravityVectorEPN9JGeometry5TVec3IfEEPfRKS2_)  /* 216a84 */
    . += 44;
    *(.text._ZN2MR7setFovyEf)  /* 216ca4 */
    . += 24;
    *(.text._ZNK12NrvAstroCore16AstroCoreNrvWait7executeEP5Spine)  /* 216cfc */
    *(.text._ZN15CameraLocalUtil6setPosEP9CameraManRKN9JGeometry5TVec3IfEE)  /* 216d20 */
    . += 36;
    *(.text._ZN2MR11isTalkStartEPK15TalkMessageCtrl)  /* 216d64 */
    *(.text._ZN16DisplayListMaker13offCurFlagBtpEPK10J3DAnmBase)  /* 216d68 */
    *(.text._ZN12TalkFunction17isTalkSystemStartEPK15TalkMessageCtrl)  /* 216d78 */
    *(.text._ZNK21NrvRosettaPictureBook15HostTypeNrvWait7executeEP5Spine)  /* 216da0 */
    . += 56;
    *(.text._ZN13TurnJointCtrl11setStarePosERKN9JGeometry5TVec3IfEE)  /* 216de0 */
    . += 8;
    *(.text._ZN19CameraHeightArrange10checkStateEv)  /* 216ea0 */
    *(.text._ZNK20NrvSideSpikeMoveStep24SideSpikeMoveStepNrvWait7executeEP5Spine)  /* 217088 */
    *(.text._ZN10XanimeCore10calcSingleEPN9JGeometry5TVec3IfEES3_)  /* 217090 */
    . += 32;
    *(.text._ZNK10MarioActor11getJ3DModelEv)  /* 21736c */
    *(.text._ZNK9LiveActor10getBaseMtxEv)  /* 217380 */
    *(.text._ZNK12ModelManager11getJ3DModelEv)  /* 2173a4 */
    *(.text._ZN2MR9normalizeEPN9JGeometry5TVec3IfEE)  /* 2173b8 */
    *(.text._ZN9StarPiece16calcDistToCameraEv)  /* 2173c0 */
    *(.text._ZN14LavaHomeSeesaw7controlEv)  /* 217438 */
    . += 16;
    *(.text._ZNK16NrvHipDropSwitch19HipDropSwitchNrvOff7executeEP5Spine)  /* 2174a8 */
    . += 20;
    *(.text._ZN10JASPortCmd9TPortHead15execCommandOnceEv)  /* 2174c4 */
    *(.text._ZNK15TalkMessageCtrl12getMessageIDEv)  /* 217518 */
    . += 20;
    *(.text._ZN2MR10setBtkRateEPK9LiveActorf)  /* 21755c */
    . += 96;
    *(.text._ZN6Petari8calcAnimEv)  /* 2175e0 */
    . += 8;
    *(.text._ZN7NameObj15executeMovementEv)  /* 217660 */
    *(.text._ZN2MR22requestCalcActorShadowEP9LiveActor)  /* 217688 */
    *(.text._ZNK23NrvExterminationChecker31ExterminationCheckerNrvWatching7executeEP5Spine)  /* 217698 */
    *(.text._ZNK11NrvMeramera15MerameraNrvWait7executeEP5Spine)  /* 2176a0 */
    *(.text.__wrap__ZN16WPadAcceleration6updateEv)  /* 2176a8 */
    . += 4;
    *(.text._ZNK10SwitchArea8isUpdateEv)  /* 217780 */
    . += 4;
    *(.text._ZN17MechanicKoopaMini15updateHitSensorEP9HitSensor)  /* 217800 */
    . += 20;
    *(.text._ZNK7LodCtrl14isShowLowModelEv)  /* 217940 */
    . += 4;
    *(.text._ZNK11MarioModule18isPlayerModeHopperEv)  /* 217964 */
    *(.text.PSMTXRotRad)  /* 217980 */
    . += 96;
    *(.text._ZN14NWC24Messenger8calcAnimEv)  /* 217a64 */
    *(.text._ZN14SpkSpeakerCtrl9frameworkEv)  /* 217a6c */
    . += 56;
    *(.text._ZN2MR17getPlayerFrontVecEPN9JGeometry5TVec3IfEE)  /* 217b54 */
    *(.text._ZNK16AreaObjContainer10getManagerEPKc)  /* 217b7c */
    . += 52;
    *(.text._ZN19FirePressureRadiate7controlEv)  /* 217ca4 */
    . += 12;
    *(.text._ZN15SleepController6updateEv)  /* 217d28 */
    *(.text._ZNK9GameScene4drawEv)  /* 217da4 */
    . += 12;
    *(.text._ZN21SleepControllerHolder8movementEv)  /* 217e24 */
    . += 156;
    *(.text._ZN2MR8drawInitEv)  /* 217ef0 */
    *(.text._ZN9JASDriver10getDacRateEv)  /* 217ef4 */
    *(.text._ZN2MR11preScaleMtxEPA4_fRKN9JGeometry5TVec3IfEE)  /* 217f04 */
    . = ALIGN(8192);
    *(.text._ZN15ScenarioStarter18updateBindActorMtxEv.part.0)  /* 218000 */
    . += 200;
    *(.text._ZN6Petari7controlEv)  /* 218330 */
    . += 16;
    *(.text._ZN16SmallStoneMember11animControlEv)  /* 218720 */
    . += 64;
    *(.text._ZN2MR19getClippingDirectorEv)  /* 218840 */
    . += 12;
    *(.text.recordPretransformed)  /* 218860 */
    *(.text._ZN15JointController14staticCallBackEP8J3DJointi)  /* 2188e4 */
    . += 56;
    *(.text._ZNK20NrvWalkerStateWander24WalkerStateWanderNrvWait7executeEP5Spine)  /* 2189b8 */
    *(.text._ZN21StarPointerController13updateDpdInfoEv)  /* 2189c0 */
    . += 32;
    *(.text._ZN26GameEventFlagTableInstance8findFlagEPKc)  /* 218ad0 */
    . += 12;
    *(.text.__utf8_mbtowc)  /* 218b70 */
    *(.text._ZN15CameraLocalUtil13setUsedTargetEPK9CameraManP15CameraTargetObj)  /* 218eb0 */
    . += 12;
    *(.text._ZNK15NrvPressureBase19PressureBaseNrvWait7executeEP5Spine)  /* 218ec8 */
    *(.text._ZN16MapPartsFunction8setNerveEPK5Nerve)  /* 218ed0 */
    . += 8;
    *(.text._ZNK19DemoCastGroupHolder12getCastGroupEi)  /* 218ee0 */
    *(.text._ZNK20NrvMapPartsRailMover12HostTypeWait7executeEP5Spine)  /* 218eec */
    *(.text._ZN30FloaterFloatingForceTypeNormal7exeMoveEv)  /* 218ef0 */
    . += 48;
    *(.text._ZN15ParticleEmitter10invalidateEv)  /* 219010 */
    . += 12;
    *(.text._ZN14KoopaSequencer6updateEv)  /* 219028 */
    *(.text._ZN10MarioActor14updateDarkMaskEt)  /* 21902c */
    . += 112;
    *(.text._ZN14LayoutCoreUtil17setTextBoxMessageEPN4nw4r3lyt7TextBoxEPKw)  /* 219140 */
    *(.text._ZNK5Mario15isForceStopRushEv)  /* 219188 */
    . += 12;
    *(.text._ZNK10NrvSeaGull20SeaGullNrvHoverFront7executeEP5Spine)  /* 2191ec */
    *(.text._ZNK14CameraManEvent15isAnimCameraEndElPKc)  /* 2191f4 */
    . += 92;
    *(.text._ZN21JointControlDelegatorI19FirePressureRadiateE15calcJointMatrixEPN9JGeometry10TPosition3INS2_9TMatrix34INS2_10SMatrix34CIfEEEEEERK19JointControllerInfo)  /* 2192e8 */
    . += 52;
    *(.text._ZN14CameraDirector10startEventElPKcRK15CameraTargetArgl)  /* 21937c */
    *(.text._ZN2MR6isSameEPK7NameObjS2_)  /* 219510 */
    . += 4;
    *(.text._ZN15MapObjActorUtil14isBreakStoppedEPK11MapObjActor)  /* 219524 */
    . += 12;
    *(.text._ZN2MR18getPictureFontNW4REv)  /* 21956c */
    *(.text._ZNK10MarioActor16getGravityVectorEPN9JGeometry5TVec3IfEE)  /* 219584 */
    . += 28;
    *(.text._ZNK15StageDataHolder21makeMarioJMapInfoIterERK10JMapIdInfo)  /* 2195d8 */
    . += 232;
    *(.text._ZN18DinoPackunEggShell7controlEv)  /* 2197c0 */
    . += 32;
    *(.text._ZNK8ResTable10getResNameEPKv)  /* 2197f0 */
    *(.text._ZN10XanimeCore6setBckEmP15J3DAnmTransform)  /* 219834 */
    . += 132;
    *(.text._Z16J3DGetTextureMtxRK17J3DTextureSRTInfoRK3VecPA4_f)  /* 2198f4 */
    *(.text._ZNK14GameDataHolder12hasGrandStarEi)  /* 2199a8 */
    . += 72;
    *(.text._ZN5Mario18createDirectionMtxEPA4_f)  /* 219a28 */
    . += 12;
    *(.text._ZNK10MarioActor15checkButtonTypeEtb)  /* 219c08 */
    . += 16;
    *(.text._ZN12_GLOBAL__N_1L13groupMatricesEP14J3DShapePacketRKNS_8N3DGroupEPA3_A4_f)  /* 219d0c */
    . += 4;
    *(.text._ZNK10MarioActor15isCameraStateOnE25SPECIAL_STATUS_FOR_CAMERA)  /* 219e54 */
    . += 8;
    *(.text._ZNK4nw4r2ut6detail11ResFontBase14GetBaselinePosEv)  /* 219eac */
    *(.text._ZN2MR19isExecuteDrawLayoutEPK11LayoutActor)  /* 219ebc */
    *(.text._ZN6JPA3DS5flushEv)  /* 219ee4 */
    . += 12;
    *(.text._ZN4nw4r3lyt6detail13EqualsResNameEPKcS3_)  /* 219f28 */
    . = ALIGN(8192);
    *(.text._ZN9StarPiece7exeFallEv)  /* 21a000 */
    . += 56;
    *(.text._ZN2MR12isPlayerDeadEv)  /* 21a3e0 */
    *(.text._ZN2MR28tryStartReactionAndPushNerveEP8NPCActorPK5Nerve)  /* 21a3f8 */
    *(.text._ZN2MR18setUpBigBubbleDrawEv)  /* 21a440 */
    . += 12;
    *(.text._ZN19CameraHeightArrange5resetEv)  /* 21a47c */
    *(.text.pthread_once)  /* 21a750 */
    . += 28;
    *(.text._ZN2MR11sendMsgPushEP9HitSensorS1_)  /* 21a808 */
    . += 56;
    *(.text._ZN5Mario22recordRelativePositionEv)  /* 21a84c */
    . += 56;
    *(.text._ZN9Sandstorm17calcAndSetBaseMtxEv)  /* 21b214 */
    . += 8;
    *(.text._ZN12_GLOBAL__N_1L10colorInputEmRKNS_6InputsE)  /* 21b280 */
    . += 12;
    *(.text._ZN6JPA3DS15logFlushReasonsEv)  /* 21b634 */
    *(.text._ZN11MarioModule10stopEffectEPKc)  /* 21b890 */
    . += 72;
    *(.text._ZN2MR19isExistPriorDrawAirEv)  /* 21b8e0 */
    . += 44;
    *(.text._Z16rvlHasKeptStripsPKv)  /* 21b998 */
    . += 76;
    *(.text._ZN22CameraViewInterpolator26interpolateCameraSwitchingEPA4_fRKN9JGeometry5TVec3IfEEf)  /* 21ba24 */
    . = ALIGN(8192);
    *(.text._ZN5Mario9doLandingEv)  /* 21c000 */
    *(.text._ZN12_GLOBAL__N_1L11rippleCellsEPK13HostGfxVertex)  /* 21cfd4 */
    . += 20;
    *(.text._ZN21JointControlDelegatorI16SkeletalFishBabyE15calcJointMatrixEPN9JGeometry10TPosition3INS2_9TMatrix34INS2_10SMatrix34CIfEEEEEERK19JointControllerInfo)  /* 21d0ec */
    . += 20;
    *(.text._ZN2MR23getFirstPolyOnLineToMapEPN9JGeometry5TVec3IfEEP8TriangleRKS2_S7_)  /* 21d160 */
    . += 8;
    *(.text._ZNK16DemoActionKeeper22isRegisteredDemoActionEPK9LiveActorl)  /* 21d18c */
    *(.text._ZN14DemoTimeKeeper6updateEv)  /* 21d20c */
    . += 8;
    *(.text.do_insert)  /* 21d298 */
    *(.text._ZN12MultiEmitter15stopCalcEmitterEl)  /* 21d430 */
    . += 48;
    *(.text._ZNK16DrawBufferHolder7drawOpaEl)  /* 21d4e0 */
    . += 20;
    *(.text._ZN12_GLOBAL__N_1L13buildFunctionEPKhhhhbRKNS_6InputsEP4Half)  /* 21d510 */
    . += 36;
    *(.text._Z20JPACalcClrIdxReverseP18JPAEmitterWorkData)  /* 21dba0 */
    . += 4;
    *(.text._Z13JPACalcScaleXP18JPAEmitterWorkDataP15JPABaseParticle)  /* 21dbe8 */
    . += 16;
    *(.text._ZNK18ElectricRailHolder4drawEv)  /* 21dc64 */
    . += 12;
    *(.text._ZN11EarthenPipe7exeWaitEv)  /* 21dc80 */
    . = ALIGN(8192);
    *(.text.loadWantedWaves)  /* 21e000 */
    . += 48;
    *(.text._ZN2MR12clearZBufferEv)  /* 21e0cc */
    . += 88;
    *(.text._ZNK4WPad17getRumbleInstanceEv)  /* 21e200 */
    *(.text._ZN5Karon17calcAndSetBaseMtxEv)  /* 21e208 */
    . += 44;
    *(.text._ZN6JASDsp15invalChannelAllEv)  /* 21e28c */
    *(.text._ZNK12J3DModelData15syncJ3DSysFlagsEv)  /* 21e2a0 */
    . += 4;
    *(.text._ZNK11MarioModule13getGravityVecEv)  /* 21e2c8 */
    *(.text._ZN12_GLOBAL__N_1L9wrapTexelEllh.part.0)  /* 21e2d4 */
    . += 484;
    *(.text._ZN10MarioActor10tryGetItemEP9HitSensor)  /* 21e594 */
    *(.text._ZN10SpinDriver17calcAndSetBaseMtxEv)  /* 21e99c */
    . += 292;
    *(.text._ZN2MR11calcGravityEP9LiveActor)  /* 21ec20 */
    . += 28;
    *(.text._ZN2MR23moveCoordAndFollowTransEP9LiveActorf)  /* 21ec94 */
    *(.text._ZN16DrawBufferHolder5entryEl)  /* 21ece0 */
    *(.text._Z19J3DPSMtxArrayConcatPA4_fS0_S0_m)  /* 21ed14 */
    . += 24;
    *(.text._ZN2MR29setClippingRangeIncludeShadowEP9LiveActorPN9JGeometry5TVec3IfEEf)  /* 21ed70 */
    *(.text._ZN2MR17createBoundingBoxEPKN9JGeometry5TVec3IfEEmPS2_S5_)  /* 21edd4 */
    . += 4;
    *(.text._ZN14SpkSoundHolder13freeDeadSoundEl)  /* 21eea4 */
    . += 72;
    *(.text.hostDebugProfile)  /* 21ef70 */
    . += 4;
    *(.text._ZN9MarioSwim16updateUnderWaterEv)  /* 21ef84 */
    *(.text.__wrap__ZNK18JPAResourceManager11getResourceEt)  /* 21f330 */
    . += 16;
    *(.text._ZN13JASDSPChannel9updateAllEv)  /* 21f36c */
    *(.text.hostSemaphoreWait)  /* 21f3f4 */
    *(.text.nw4cHostHoldWave)  /* 21f3fc */
    . += 56;
    *(.text._ZN11JAUSoundMgr4calcEv)  /* 21f4c0 */
    *(.text._ZN12AudAudience_ILi4E17AudDopplerAudibleILi4EE23AudDopplerAudienceState31AudAudience_withSetting_dopplerE13mixChannelOutERK14JASSoundParamsP10JAIAudiblei)  /* 21f4ec */
    . += 20;
    *(.text._ZN6Binder22moveWithCollisionPartsEPN9JGeometry5TVec3IfEES3_)  /* 21f964 */
    . += 44;
    *(.text._ZNK10WPadRumble17getRumbleInstanceEv)  /* 21fa58 */
    . += 12;
    *(.text._ZN10J3DFogInfoaSERKS_)  /* 21fa80 */
    . += 48;
    *(.text._ZN14SpkSpeakerCtrl22continuousUsingProcessEl)  /* 21fb2c */
    . += 12;
    *(.text._ZN12AudAudience_ILi4E17AudDopplerAudibleILi4EE23AudDopplerAudienceState31AudAudience_withSetting_dopplerE12calcPriorityEP10JAIAudible)  /* 21fb80 */
    *(.text._ZN18JAISoundParamsMove9movePitchEfm)  /* 21ff40 */
    . = ALIGN(8192);
    *(.text._ZN11LayoutActor8setTransERKN9JGeometry5TVec2IfEE)  /* 220000 */
    . += 4;
    *(.text._ZN2MR10isOnGroundEPK9LiveActor)  /* 220040 */
    . += 12;
    *(.text._ZN2MR23setPaneAnimFrameAndStopEP11LayoutActorPKcfm)  /* 2200cc */
    . += 4;
    *(.text._ZN16ProjectionMapSky17calcAndSetBaseMtxEv)  /* 220110 */
    . += 4;
    *(.text._ZN2MR24getGameSceneLayoutHolderEv)  /* 220148 */
    . += 4;
    *(.text._ZNK5Mario9isCeilingEv)  /* 220160 */
    . += 44;
    *(.text._ZNK5Mario22isUseFooSpecialGravityERKN9JGeometry5TVec3IfEEPS2_)  /* 2201c0 */
    . += 132;
    *(.text.hostGfxDrawFilled)  /* 2202e4 */
    *(.text._ZN13SceneFunction46executeDrawBufferListNormalOpaBeforeSilhouetteEv)  /* 220328 */
    . += 16;
    *(.text._Balloc)  /* 220350 */
    . += 8;
    *(.text._ZN16KCollisionServer10checkPointEP4FxyzfPf)  /* 2203e0 */
    . += 4;
    *(.text._ZN12_GLOBAL__N_1L15basePlaneTypeXYEPA4_fff)  /* 2205c4 */
    . += 20;
    *(.text._ZN5JAISe22JAISeCategoryMgr_calc_Ev)  /* 220624 */
    . += 12;
    *(.text._ZN9AudSystem16seFanfareProcessEv)  /* 220700 */
    . += 28;
    *(.text._ZN12MultiEmitter16stopDrawParticleEl)  /* 2209ac */
    *(.text._ZNK15JAUStdSoundInfo9getSeInfoE10JAISoundIDP5JAISe)  /* 220a2c */
    . += 8;
    *(.text._ZN12DemoFunction16findDemoExecutorEPK9LiveActor)  /* 220ab0 */
    . += 12;
    *(.text._ZNK14ClipAreaHolder8isInAreaERKN9JGeometry5TVec3IfEEf.part.0)  /* 220b24 */
    . += 56;
    *(.text.__libc_lock_acquire_recursive)  /* 220be0 */
    . += 44;
    *(.text._ZNK15LightAreaHolder14tryFindLightIDERKN9JGeometry5TVec3IfEEP11ZoneLightID)  /* 220c28 */
    . += 28;
    *(.text._ZN12ValueControl6updateEv)  /* 220cc0 */
    *(.text._ZN14PlayTimerScene6updateEv)  /* 220cf4 */
    *(.text._ZN8JASTrackD2Ev)  /* 220da4 */
    . += 12;
    *(.text._ZN11CoinCounter7controlEv)  /* 220e00 */
    . += 8;
    *(.text._ZN15TalkStateNormal4testEv)  /* 220e28 */
    *(.text._ZNK13ClipAreaShape15drawVolumeShapeERKN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEERKNS0_5TVec3IfEE)  /* 220e64 */
    . += 8;
    *(.text._ZN14AudSoundObject17modifySe_KawamuraEP14JAISoundHandlel)  /* 221060 */
    . += 256;
    *(.text._ZN17AudAnmSoundObject14startAnimSoundERKN9JGeometry5TVec3IfEEfP15JAISoundStarter)  /* 2218c8 */
    *(.text._ZN12JASSeqParser7cmdWaitEP8JASTrackPm)  /* 221b10 */
    . += 4;
    *(.text._ZN5Mario14updateOnPoisonEv)  /* 221b40 */
    . += 88;
    *(.text._ZN15SimpleEffectObj7exeMoveEv)  /* 221c98 */
    . += 28;
    *(.text._ZN17MainLoopFramework8endFrameEv)  /* 221ec0 */
    . += 4;
    *(.text._ZN22AudBgmVolumeController7volDownEb)  /* 221f04 */
    . = ALIGN(8192);
    *(.text._ZN5Mario26invalidateRelativePositionEv)  /* 222000 */
    . += 4;
    *(.text._ZN10MarioActor26changeSpecialModeAnimationEPKc)  /* 222024 */
    . += 12;
    *(.text._ZN5Mario13powerAreaMoveEv)  /* 2220cc */
    . += 96;
    *(.text._ZNK20OceanRingPipeOutside4drawEv)  /* 222228 */
    *(.text._ZNK18NrvBombHeiLauncher15HostTypeNrvStop7executeEP5Spine)  /* 222770 */
    . += 8;
    *(.text._ZN17AudRemixSequencer6updateEv)  /* 2227c8 */
    . += 20;
    *(.text._ZN16TamakoroTutorial15updateHitSensorEP9HitSensor)  /* 222844 */
    . += 80;
    *(.text._ZN15CameraLocalUtil14getLocalOffsetEPK6Camera)  /* 222924 */
    . += 4;
    *(.text._ZN14CameraDirector21checkEndOfEventCameraEv)  /* 222934 */
    *(.text._ZN13CollapsePlane10tryDPDStopEv)  /* 2229b8 */
    *(.text._ZNK8Triangle18calcForceMovePowerEPN9JGeometry5TVec3IfEERKS2_)  /* 222a38 */
    *(.text._ZNK11MarioModule21isDefaultAnimationRunEPKc)  /* 222a40 */
    *(.text._ZNK9NrvTakobo15HostTypeNrvMove12executeOnEndEP5Spine)  /* 222a4c */
    . += 4;
    *(.text._ZN11JAUSoundMgr10startSoundE10JAISoundIDP14JAISoundHandlePKN9JGeometry5TVec3IfEE)  /* 222a80 */
    . += 248;
    *(.text.__swrite)  /* 222c50 */
    . += 8;
    *(.text._ZN16StarPieceShooter12attackSensorEP9HitSensorS1_)  /* 222cc0 */
    *(.text._ZNK10NrvKoteBug21HostTypeNrvNoCalcWait7executeEP5Spine)  /* 222d68 */
    *(.text._ZN13ChangeBgmCube8movementEv)  /* 222d70 */
    *(.text._ZN15MorphItemObjNeo17calcAndSetBaseMtxEv)  /* 2230a0 */
    . += 140;
    *(.text._ZN8JASTrack9updateSeqEbf)  /* 22346c */
    *(.text._ZN2MR15isCameraInWaterEv)  /* 223520 */
    . += 4;
    *(.text._ZNK9GameScene20isExecStageClearDemoEv)  /* 223528 */
    . += 44;
    *(.text._ZN12_GLOBAL__N_1L10findCachedEPKvS1_S1_mmm)  /* 223584 */
    . += 16;
    *(.text._ZN8JASTrack16updateTimedParamEv)  /* 22366c */
    . += 56;
    *(.text._ZN9GalaxyMap8calcAnimEv)  /* 2236ec */
    . += 12;
    *(.text._ZN16DesertMovingLand7exeWaitEv)  /* 22382c */
    . += 16;
    *(.text._ZNK20ShadowControllerList18getControllerCountEv)  /* 2238d8 */
    . += 4;
    *(.text._ZN13LightFunction18loadPointLightInfoEPK14PointLightInfo)  /* 2238e4 */
    *(.text._ZN8HoneyBee14exeDropLectureEv)  /* 2238e8 */
    . += 4;
    *(.text._ZNK9RailRider24getNextPointArgS32NoInitEPKcPl)  /* 2239a0 */
    *(.text._ZN6Kameck7exeMoveEv)  /* 223a24 */
    *(.text._ZNK4nw4r2ut6detail11ResFontBase9GetHeightEv)  /* 223b80 */
    . += 8;
    *(.text._ZNK4nw4r2ut6detail11ResFontBase8GetWidthEv)  /* 223b94 */
    . += 4;
    *(.text._ZN15AreaObjFollower6updateEv)  /* 223ba4 */
    *(.text._ZN19NameObjListExecutor16removeToMovementEP7NameObji)  /* 223bf8 */
    . += 16;
    *(.text._ZNK18NrvFluffWindEffect26FluffWindEffectNrvBrowWind7executeEP5Spine)  /* 223c10 */
    *(.text.appendLineLocked)  /* 223c18 */
    . += 164;
    *(.text.LightEvent_Clear)  /* 223d68 */
    . += 28;
    *(.text._ZN14GCaptureTarget15emitNerveEffectEv)  /* 223e3c */
    . = ALIGN(8192);
    *(.text._ZN2MR13isSubPadSwingEl)  /* 224000 */
    *(.text._ZN10MarioActor14updateBehaviorEv)  /* 224014 */
    . += 72;
    *(.text._ZN5Mario12decideSlipUpEv)  /* 2243ec */
    . += 104;
    *(.text._ZN12_GLOBAL__N_1L7placeOfEPKv)  /* 2246e0 */
    . += 28;
    *(.text._ZN4nw4r3lyt6detail8DrawQuadERKNS_4math4VEC2ERKNS0_4SizeEhPA4_S4_PKNS_2ut5ColorEh)  /* 2247a4 */
    . += 24;
    *(.text._ZN2MR13isWallPolygonERKN9JGeometry5TVec3IfEES4_)  /* 224870 */
    . += 20;
    *(.text._ZNK13NrvDemoRabbit17DemoRabbitNrvWait7executeEP5Spine)  /* 2248f8 */
    . += 12;
    *(.text._ZN2MR15deleteEffectAllEP9LiveActor)  /* 22490c */
    . += 48;
    *(.text._ZN6Binder19storeCurrentHitInfoEP7HitInfomb)  /* 224944 */
    . += 4;
    *(.text._ZNK13NrvLavaGeyser21HostTypeNrvWaitSwitch7executeEP5Spine)  /* 224ad0 */
    *(.text._ZN21ActorPadAndCameraCtrl6updateEv)  /* 224ad8 */
    . += 44;
    *(.text._ZNK12MultiEmitter11isEqualNameEt)  /* 224c00 */
    *(.text._ZNK12EffectKeeper10getEmitterEPKc)  /* 224c14 */
    . += 56;
    *(.text._ZNK9NrvBigFan13BigFanNrvWait7executeEP5Spine)  /* 224de0 */
    *(.text._ZN10MarioActor17getGlobalJointMtxEPKc)  /* 224de8 */
    . += 4;
    *(.text._ZNK17ClipAreaDropLaser4drawEv)  /* 224e64 */
    . += 32;
    *(.text._ZN9NoteFairy7exeHideEv)  /* 224f3c */
    . += 4;
    *(.text._ZNK10NrvKinopio14KinopioNrvWait7executeEP5Spine)  /* 22502c */
    *(.text._ZN2MR16getRailDirectionEPK9LiveActor)  /* 225034 */
    *(.text._ZN14ActorLightCtrl4copyEPKS_)  /* 225040 */
    *(.text._ZN12MultiEmitter23setGlobalRotationDegreeERKN9JGeometry5TVec3IfEEl)  /* 2250a0 */
    . += 20;
    *(.text._ZN5Mario16updateBinderInfoEv)  /* 225114 */
    . += 16;
    *(.text._ZN9BlackHole12attackSensorEP9HitSensorS1_)  /* 225ca0 */
    . += 64;
    *(.text.__wrap__ZN2MR11StageEffect20tryStageEffectMovingEP9LiveActorPKc)  /* 225d60 */
    . += 20;
    *(.text._ZN11RaceManager8movementEv)  /* 225dd0 */
    . += 4;
    *(.text._ZN2MR22isGroundCodeDamageFireEPK8Triangle)  /* 225dd8 */
    *(.text._ZN15CameraLocalUtil14setLocalOffsetEP6CameraRKN9JGeometry5TVec3IfEE)  /* 225e20 */
    *(.text._ZN14CameraManEvent10checkResetEPNS_13ChunkFIFOItemE)  /* 225e40 */
    . += 8;
    *(.text._ZN15HitSensorKeeper10invalidateEv)  /* 225f24 */
    . = ALIGN(8192);
    *(.text._ZN5Mario19saveLastSafetyTransEv)  /* 226000 */
    *(.text._ZN15TalkMessageInfoC2Ev)  /* 2264e4 */
    . += 40;
    *(.text._ZN12MultiEmitter7setRateEfl)  /* 22652c */
    *(.text._ZN12_GLOBAL__N_1L5isHitEPK7KCLFilePK12KC_PrismDataRKN9JGeometry5TVec3IfEESA_Pf.isra.0)  /* 2265ac */
    . += 8;
    *(.text._ZN6TDDraw16drawStageIndexedEPKN9JGeometry5TVec3IfEEPKNS0_5TVec2IfEEmPKtmP10JUTTexturemPK12HostGfxStagemPKm)  /* 22670c */
    . += 32;
    *(.text.nw4cBankKeyWaves)  /* 226ad8 */
    . += 64;
    *(.text._ZN2MR30hasMapPartsMoveStartSignMotionEl)  /* 226cf4 */
    . += 28;
    *(.text._ZNK14NrvEarthenPipe18EarthenPipeNrvHide7executeEP5Spine)  /* 226d2c */
    *(.text._ZN17LensFlareDirector8movementEv)  /* 226d30 */
    . += 56;
    *(.text.fread)  /* 226e40 */
    . += 40;
    *(.text._ZN2MR15makeAxisFrontUpEPN9JGeometry5TVec3IfEES3_RKS2_S5_)  /* 226ea0 */
    . += 32;
    *(.text._ZN20GameSequenceFunction19isReadyToStartSceneEv)  /* 226f00 */
    . += 32;
    *(.text._ZNK15SimpleEffectObj11isStateMoveEv)  /* 226f34 */
    . += 48;
    *(.text.hostGfxFallingBehind)  /* 226f70 */
    *(.text._ZN2MR13moveRailRiderEP9LiveActor)  /* 226f80 */
    *(.text._ZNK9RailRider14getNextPointNoEv)  /* 226f88 */
    *(.text._ZN16DisplayListMaker11isValidDiffEv)  /* 226fe4 */
    *(.text.hostInterruptPeek)  /* 226fec */
    . += 4;
    *(.text.__kernel_tanf)  /* 227000 */
    . += 24;
    *(.text._ZN12JASSeqParser5parseEP8JASTrack)  /* 227224 */
    . += 12;
    *(.text._ZN10MarioActor13sendWallTouchEP9HitSensorS1_)  /* 2272d0 */
    . += 20;
    *(.text._ZN13CollapsePlane17calcAndSetBaseMtxEv)  /* 22733c */
    . += 8;
    *(.text._ZN17AstroDomeBlueStar7controlEv)  /* 2273c4 */
    *(.text._ZNK4WPad19getPastAccelerationEPN9JGeometry5TVec3IfEElm)  /* 2274e4 */
    . += 16;
    *(.text._ZN13SceneFunction22executeDrawAlphaShadowEv)  /* 227504 */
    *(.text._ZL14captureMatchesRN12_GLOBAL__N_112CaptureEntryEPK10JUTTexture)  /* 227518 */
    . += 72;
    *(.text._ZNK5Mario9isHangingEv)  /* 227628 */
    . += 4;
    *(.text._ZN9FlipPanel7exeWaitEv)  /* 227644 */
    . += 8;
    *(.text._ZNK18CameraTargetPlayer9isJumpingEv)  /* 227708 */
    *(.text._ZN14TalkTextFormer13updateTalkingEv)  /* 227710 */
    . += 4;
    *(.text._ZN4Fish19tryEscapeFromPlayerEv)  /* 227720 */
    . += 108;
    *(.text._ZN11MarioAccess11getLastMoveEv)  /* 227820 */
    . += 8;
    *(.text._ZNK19OceanRingPipeInside4drawEv)  /* 227844 */
    *(.text._ZN2MR15rotateVecDegreeEPN9JGeometry5TVec3IfEERKS2_S5_f)  /* 227d44 */
    . += 140;
    *(.text._ZNK12_GLOBAL__N_123SkeletalFishBabyNrvSwim7executeEP5Spine)  /* 227f00 */
    *(.text._ZN2MR29getStringLengthWithMessageTagEPKw)  /* 227f08 */
    . = ALIGN(8192);
    *(.text._ZNK5Mario15isSkatableFloorEv)  /* 228000 */
    . += 36;
    *(.text.__wrap__ZN5Mario14calcFrontFloorEv)  /* 228040 */
    . += 116;
    *(.text._ZN15CameraShakeTask13updatePatternEv)  /* 228274 */
    . += 24;
    *(.text._ZN7HitInfoC2Ev)  /* 2282e4 */
    . += 16;
    *(.text.hostGfxCaptureToTexture)  /* 22838c */
    . += 32;
    *(.text._ZN17KoopaSequencerVs313exeWaitPlayerEv)  /* 2287b0 */
    . += 44;
    *(.text._ZNK10NrvKinopio15KinopioNrvMount7executeEP5Spine)  /* 228938 */
    . += 4;
    *(.text._ZN2MR12isSensorRideEPK9HitSensor)  /* 228944 */
    *(.text._ZN10MarioActor18attackOrPushSensorEP9HitSensorf)  /* 22895c */
    . += 4;
    *(.text._ZN10MarioActor15updateBindRatioEv)  /* 229160 */
    *(.text._ZN11MarioRabbit9forceJumpEv)  /* 2292d0 */
    *(.text._ZNK21ClippingActorInfoList8isInListEPK9LiveActor)  /* 2292f4 */
    . += 8;
    *(.text.C3D_FrameBufTransfer)  /* 229344 */
    . += 32;
    *(.text._fseeko_r)  /* 2293a8 */
    . += 28;
    *(.text._ZNK14PlayTimerScene4drawEv)  /* 22994c */
    . += 24;
    *(.text._ZN15HitSensorKeeper8validateEv)  /* 229a50 */
    . += 108;
    *(.text._ZN20AstroChangeStageCube8movementEv)  /* 229af8 */
    *(.text._ZN2MR21isStarPointerPointingEPK9LiveActorlbPKc)  /* 229cd8 */
    . += 8;
    *(.text.hostDebugNative)  /* 229d00 */
    *(.text._Z20rvlNativeLoadedLightv)  /* 229d10 */
    *(.text._ZNK10MarioActor10isSleepingEv)  /* 229d20 */
    *(.text._ZN2MR27applyVelocityDampAndGravityEP9LiveActorfffff)  /* 229d54 */
    . = ALIGN(8192);
    *(.text._ZNK10WPadButton11testButtonCEv)  /* 22a000 */
    . += 20;
    *(.text._ZN5Mario14updateCubeCodeEv)  /* 22a024 */
    *(.text._ZNK2MR8BitArray4isOnEi)  /* 22a478 */
    . += 4;
    *(.text._ZNK26NrvMapPartsRailGuideDrawer15HostTypeDrawAll7executeEP5Spine)  /* 22a4a0 */
    *(.text._ZNK11OceanSphere22getPlanePointLeftLowerEii)  /* 22a4a4 */
    *(.text._ZN20LavaProminenceTriple17calcAndSetBaseMtxEv)  /* 22a580 */
    . += 80;
    *(.text._ZN16JAUSoundAnimator15removeAnimationEv)  /* 22a6f4 */
    . += 8;
    *(.text.hostInterruptTakeIdleTicks)  /* 22a708 */
    . += 44;
    *(.text._ZNK8ClipArea10getBaseMtxEv)  /* 22a758 */
    *(.text._ZNK7AreaObj14isValidSwitchBEv)  /* 22a760 */
    *(.text._ZN2MR36isGalaxyRedCometAppearInCurrentStageEv)  /* 22a768 */
    . += 4;
    *(.text._ZNK21NrvDinoPackunEggshell25DinoPackunEggShellNrvWait7executeEP5Spine)  /* 22a778 */
    *(.text.__wrap__ZN2MR25setTextBoxNumberRecursiveEP11LayoutActorPKcl)  /* 22a77c */
    . += 20;
    *(.text._ZN2MR25getShadowProjectionLengthEPK9LiveActorPKc)  /* 22a8d4 */
    . += 24;
    *(.text._ZNK8ClipArea4drawEv)  /* 22a91c */
    . += 12;
    *(.text._ZNK14NrvSpaceCocoon18SpaceCocoonNrvStop7executeEP5Spine)  /* 22a9e8 */
    . += 20;
    *(.text.sinf)  /* 22aa40 */
    . += 4;
    *(.text._Z17Dsp_Running_Checkv)  /* 22aca8 */
    . += 32;
    *(.text._ZN19CameraHeightArrange14resetParameterEv)  /* 22ace4 */
    . += 20;
    *(.text._ZNK18BaseMatrixFollower16calcFollowMatrixEPN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEE)  /* 22ad88 */
    . += 160;
    *(.text.PSVECMag)  /* 22afe0 */
    . += 48;
    *(.text._ZN10MarioActor16updatePlayerModeEv)  /* 22b030 */
    . += 4;
    *(.text._ZN20ParticleCalcExecutor19movementCheckUpdateEv)  /* 22b060 */
    *(.text._ZN2MR17getPlayerVelocityEv)  /* 22b06c */
    *(.text._ZN11MarioAccess11getVelocityEv)  /* 22b070 */
    . += 12;
    *(.text._ZN16JAISeCategoryMgr15sortByPriority_Ev)  /* 22b0c0 */
    . += 16;
    *(.text._ZN10MarioActor13tryRushInRushEv)  /* 22b168 */
    . += 44;
    *(.text._ZN12_GLOBAL__N_1L8rotTypeYEffRA3_A4_f)  /* 22b35c */
    . += 4;
    *(.text.hostGfxArenaIsKept)  /* 22b3a0 */
    . += 12;
    *(.text._ZN5Metbo11tryDPDSwoonEv)  /* 22b3c0 */
    . += 64;
    *(.text._ZN2MR21isJudgedToClipFrustumERKN9JGeometry5TVec3IfEEf)  /* 22b538 */
    . += 8;
    *(.text._ZN9JASDriver14finishDSPFrameEv)  /* 22b568 */
    . += 4;
    *(.text._ZN2MR31makeCurrentGalaxyStatusAccessorEv)  /* 22b640 */
    . += 4;
    *(.text._ZN13J3DTevBlock1611getTevColorEm)  /* 22b664 */
    . += 24;
    *(.text._ZN12_GLOBAL__N_1L20tryUpdateCameraShakeEPKc)  /* 22b688 */
    . += 12;
    *(.text._ZNK16WPadReadDataInfo13getKPadStatusEm)  /* 22b780 */
    . += 4;
    *(.text._ZN13RunawayRabbit7controlEv)  /* 22b7a0 */
    . += 12;
    *(.text._ZN10MarioActor26updateSpecialModeAnimationEv)  /* 22b82c */
    *(.text._ZN18WaterPlantDrawInit8movementEv)  /* 22ba10 */
    . += 32;
    *(.text.__wrap__ZN2MR36executeRequirementDisconnectMovementEv)  /* 22bb28 */
    . += 36;
    *(.text._ZN23CamTranslatorFixedThere8setParamEPK16CameraParamChunk)  /* 22bb90 */
    . += 36;
    *(.text._ZN2MR15startBckIfExistEPK9LiveActorPKc)  /* 22bbdc */
    . += 36;
    *(.text._ZNK11MessageData7getNodeEm)  /* 22bcac */
    . += 4;
    *(.text._ZN16HomeButtonLayout8movementEv)  /* 22bcc0 */
    . += 16;
    *(.text._ZN17JPAEmitterManager4drawEPK11JPADrawInfoh)  /* 22bcf0 */
    . += 88;
    *(.text._ZN20ExterminationChecker7controlEv)  /* 22be4c */
    *(.text._ZNK26TextBoxRecursiveSetMessage7executeEPN4nw4r3lyt7TextBoxE)  /* 22be50 */
    *(.text._ZN9HitSensor10invalidateEv)  /* 22be60 */
    . += 8;
    *(.text._ZN14SwingRopePoint8addAccelERKN9JGeometry5TVec3IfEE)  /* 22becc */
    . += 44;
    *(.text.touch)  /* 22bf2c */
    . = ALIGN(8192);
    *(.text._ZNK11MarioModule18isPlayerModeTeresaEv)  /* 22c000 */
    *(.text._ZN5Mario13calcShadowPosEv)  /* 22c01c */
    . += 8;
    *(.text._ZN9SnowFloor13createTextureEv)  /* 22c3ac */
    *(.text._ZN4Rock4moveEf)  /* 22c460 */
    *(.text._ZN18ElectricRailMoving18updateHitSensorPosEv)  /* 22c4f0 */
    . += 360;
    *(.text._ZN12_GLOBAL__N_1L12setLightListERNS_9LightListEmRK14ActorLightInfobPA4_KfPK19RvlNativePointLight)  /* 22c7e8 */
    . += 8;
    *(.text._ZNK5Mario17getCameraCubeCodeEv)  /* 22ca04 */
    *(.text._ZN2MR19isOppositeDirectionERKN9JGeometry5TVec3IfEES4_f)  /* 22cac4 */
    *(.text._ZN15LayoutAnmPlayer8movementEv)  /* 22cb00 */
    *(.text._ZN16StarPieceCounter13updateCounterEv)  /* 22cb14 */
    . += 12;
    *(.text.hostAudioOutputGain)  /* 22cc04 */
    . += 32;
    *(.text._ZNK13BrightObjBase9getBrightEv)  /* 22cc4c */
    . += 4;
    *(.text._ZNK11MarioModule9getPlayerEv)  /* 22cc60 */
    *(.text.__wrap__ZNK5Mario13getGravityVecEv)  /* 22cc6c */
    *(.text._ZN20SkeletalFishBossHead8movementEv)  /* 22cfa0 */
    . += 32;
    *(.text._ZN9JASDriver16subframeCallbackEv)  /* 22d060 */
    . += 4;
    *(.text._Z16DSPSendCommands2PmmPFvtE)  /* 22d070 */
    . += 8;
    *(.text._ZN13MarioAnimator9resetTiltEv)  /* 22d1a8 */
    . += 12;
    *(.text.__wrap__ZN5Mario14checkHeadPointEv)  /* 22d1e0 */
    . += 96;
    *(.text._ZNK10PlantStalk10drawGrowUpEv)  /* 22d3a0 */
    . += 80;
    *(.text._ZN2MR19moveAndTurnToTargetEP9LiveActorRKN9JGeometry5TVec3IfEEffff)  /* 22d740 */
    *(.text._ZN5Mario18fixPositionInTowerEv)  /* 22d800 */
    . += 148;
    *(.text._ZN13GameDataConst27getPowerStarNumToOpenGalaxyEPKc)  /* 22d99c */
    . += 20;
    *(.text._ZN10XanimeCore18calcScaleBlendMayaERKN9JGeometry5TVec3IfEES4_)  /* 22da40 */
    . = ALIGN(8192);
    *(.text._ZN2MR16isRailGoingToEndEPK9LiveActor)  /* 22e000 */
    . += 12;
    *(.text._ZNK9NrvKanina12HostTypeWalk7executeEP5Spine)  /* 22e018 */
    . += 8;
    *(.text._ZL9noLoadPrjPK18JPAEmitterWorkDataPA4_Kf)  /* 22e028 */
    *(.text._ZN2MR19isActiveMoviePlayerEv)  /* 22e02c */
    . += 16;
    *(.text._ZN9MarioSwim14checkWaterCubeEb)  /* 22e064 */
    . += 4;
    *(.text._ZNK18DrawBufferExecuter7drawOpaEv)  /* 22e684 */
    *(.text._ZN12CameraFollow16reflectRotOffsetEv)  /* 22e6c0 */
    . += 64;
    *(.text._ZN5Mario24fixHeadFrontVecByGravityEv)  /* 22e790 */
    . += 1352;
    *(.text._ZN19StarPointerGuidance14checkRequest2PEv)  /* 22f58c */
    *(.text._ZN12_GLOBAL__N_1L10boxOutsideEPKffPA4_S0_fPKh)  /* 22f690 */
    . += 16;
    *(.text._ZN18LavaJamboSunPlanet7controlEv)  /* 22f714 */
    . += 80;
    *(.text._ZN16ShadowController15getShadowDrawerEv)  /* 22f76c */
    . += 4;
    *(.text._ZN2MR16isOnSwitchAppearEPK9LiveActor)  /* 22f778 */
    *(.text._ZNK13NrvDemoRabbit17DemoRabbitNrvDemo7executeEP5Spine)  /* 22f780 */
    . += 24;
    *(.text._ZN8Triangle8fillDataEP14CollisionPartsmP9HitSensor)  /* 22f7e4 */
    *(.text._ZN2MR10setBckRateEPK9LiveActorf)  /* 22fb00 */
    *(.text._ZN2MR10getBckRateEPK9LiveActor)  /* 22fb24 */
    . += 28;
    *(.text._ZN2MR12setSeVersionEPK9LiveActorm)  /* 22fb54 */
    . += 20;
    *(.text._ZN21JointControlDelegatorI20DynamicJointCtrlNodeE15calcJointMatrixEPN9JGeometry10TPosition3INS2_9TMatrix34INS2_10SMatrix34CIfEEEEEERK19JointControllerInfo)  /* 22fb74 */
    *(.text._ZNK14CameraManEvent26isCorrectingErpPositionOffEv)  /* 22fbd4 */
    . += 68;
    *(.text._ZN2MR11StageEffect15rumblePadMovingEP9LiveActorPKc)  /* 22fc48 */
    . += 56;
    *(.text._ZN2MR13getLinerValueEffff)  /* 22fd0c */
    . += 4;
    *(.text._ZN2MR16getHashCodeLowerEPKc)  /* 22fd24 */
    . += 24;
    *(.text._ZNK5Mario8isRisingEv)  /* 22fd84 */
    . += 60;
    *(.text._ZNK10MarioActor14isAnimationRunEPKc)  /* 22fe44 */
    *(.text.__wrap__ZNK11MarioModule14isAnimationRunEPKc)  /* 22fe4c */
    . += 12;
    *(.text._ZN20KoopaBattleMapPlanet7controlEv)  /* 22ff34 */
    . = ALIGN(8192);
    *(.text._ZN16CameraFixedThere17updateNormalUpVecERKN9JGeometry5TVec3IfEE)  /* 230000 */
    . += 12;
    *(.text._ZN5Mario9doAirWalkEv)  /* 230168 */
    . += 88;
    *(.text._ZN22CameraViewInterpolator13calcCollisionERKN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEE.part.0)  /* 230e80 */
    . += 180;
    *(.text._ZNK20PowerStarEventKeeper5isRedEPKcl)  /* 231228 */
    . += 32;
    *(.text._ZN12_GLOBAL__N_1L15billboardMatrixEP14J3DShapePacketmtPA4_f.isra.0)  /* 2312b8 */
    *(.text._ZN20MultiEmitterCallBack7executeEP14JPABaseEmitter)  /* 231340 */
    *(.text.C3D_SetFrameBuf)  /* 231380 */
    . += 80;
    *(.text._ZNK14AudSoundObject27convertSoundIdFromSeVersionE10JAISoundID)  /* 231414 */
    . += 56;
    *(.text._ZNK12XanimePlayer23getDefaultAnimationNameEv)  /* 2315d8 */
    . += 16;
    *(.text._ZN8AudMeMgr6updateEv)  /* 231600 */
    *(.text._ZN14SubmarineSteam8exeSteamEv)  /* 231620 */
    . += 32;
    *(.text._ZNK17JAUSoundAnimation18getStartSoundIndexEf)  /* 2316a8 */
    . += 8;
    *(.text._ZNK7BckCtrl16changeBckSettingEPKcP12XanimePlayer)  /* 231748 */
    . += 640;
    *(.text._ZN2MR17getFloorCodeIndexEPK8Triangle)  /* 231a44 */
    . += 4;
    *(.text._ZNK10WPadButton11testButtonAEv)  /* 231a84 */
    *(.text._ZNK10MarioActor10isDamagingEv)  /* 231a94 */
    *(.text._ZNK11MarioModule14isInputDisableEv)  /* 231a9c */
    *(.text._ZN4Mogu11exeHideWaitEv)  /* 231c50 */
    . += 68;
    *(.text._ZN15CameraLocalUtil11setWatchPosEP9CameraManRKN9JGeometry5TVec3IfEE)  /* 231d80 */
    . += 20;
    *(.text._ZN18TreasureBoxCracked7controlEv)  /* 231db4 */
    . += 184;
    *(.text._ZN2MR30isMoveStartTypePlayerOnStopEndEl)  /* 231f50 */
    . = ALIGN(8192);
    *(.text._ZN11MarioModule15calcWorldPadDirEPN9JGeometry5TVec3IfEEffb)  /* 232000 */
    . += 24;
    *(.text._ZN15JointController37calcJointMatrixAfterChildAndSetSystemEP8J3DJoint)  /* 2321c4 */
    . += 4;
    *(.text._ZN12_GLOBAL__N_1L10fillValuesEP11J3DMaterialRNS_9MatValuesE)  /* 232250 */
    . += 36;
    *(.text.waitForGpu.part.0)  /* 232440 */
    . += 84;
    *(.text._ZNK11LayoutActor12getNerveStepEv)  /* 2325e0 */
    *(.text._ZN2MR16isEqualSceneNameEPKc)  /* 2325ec */
    . += 4;
    *(.text._ZN2MR16clearAlphaBufferEh)  /* 232608 */
    *(.text._ZNK21NrvBigBubbleGenerator30BigBubbleGeneratorNrvNonActive7executeEP5Spine)  /* 232660 */
    . += 32;
    *(.text._ZN12JAIStreamMgr6mixOutEv)  /* 2326cc */
    *(.text._ZN8Hanachan7controlEv)  /* 232700 */
    . += 4;
    *(.text._ZN11AstroMapObj15receiveOtherMsgEmP9HitSensorS1_)  /* 232860 */
    . += 12;
    *(.text._ZNK14FurDrawManager4drawEv)  /* 232874 */
    . += 80;
    *(.text._ZN2MR13tmpMtxRotXRadEf)  /* 232a04 */
    . += 60;
    *(.text._ZN11AstroMapObj7controlEv)  /* 232ac4 */
    *(.text._ZNK11MarioModule9isStickOnEv)  /* 232b48 */
    . += 16;
    *(.text._Z10JPACalcEnvP18JPAEmitterWorkDataP15JPABaseParticle)  /* 232b80 */
    *(.text._ZNK14NWC24Messenger10selectTaskEv)  /* 232ba0 */
    *(.text._ZN17CameraObjParallel4calcEv)  /* 232bfc */
    . += 108;
    *(.text._ZN6TDDraw21drawTextureBrightPassERKN9JGeometry5TVec2IfEEP10JUTTextureS4_hPKh)  /* 232f98 */
    *(.text._ZN18DrawBufferExecuter16calcViewAndEntryEv)  /* 233260 */
    . += 8;
    *(.text._ZN13BrightObjBase12checkVisibleEPNS_8CheckArgERKN9JGeometry5TVec3IfEERKNS2_10TPosition3INS2_9TMatrix34INS2_10SMatrix34CIfEEEEEERKNS2_12TProjection3INS2_9TMatrix44INS2_10SMatrix44CIfEEEEEE)  /* 23329c */
    *(.text._Z18rvlNativeBoxHalvesPKffPh)  /* 233408 */
    . += 40;
    *(.text._ZN12_GLOBAL__N_1L14channelControlEPKh)  /* 2334a4 */
    . += 28;
    *(.text.listAreas)  /* 23353c */
    . += 8;
    *(.text._ZN2MR11isExistRailEPK9LiveActor)  /* 233680 */
    *(.text._ZN2MR18getNextRailPointNoEPK9LiveActor)  /* 233690 */
    . += 8;
    *(.text._ZN19NameObjListExecutor7drawOpaEi)  /* 2336a0 */
    *(.text._ZN12_GLOBAL__N_1L9encodeFogERK10J3DFogInfoR12HostGfxState)  /* 2336a8 */
    . += 8;
    *(.text._ZN30GameSystemResetAndPowerProcess7controlEv)  /* 233914 */
    . += 36;
    *(.text._ZN13AudSeStrategy4calcEP5JAISe)  /* 233964 */
    . += 36;
    *(.text._ZNK13MatrixControl8getValueEPKch)  /* 233b44 */
    . += 12;
    *(.text._ZN16GravityLightRoad15updateHitSensorEP9HitSensor)  /* 233b8c */
    . += 32;
    *(.text.C3D_TexBind)  /* 233c20 */
    . += 36;
    *(.text._ZN15CameraLocalUtil7setFovyEP6Cameraf)  /* 233c88 */
    . += 16;
    *(.text._ZN13LensFlareRing11controlAnimEv)  /* 233ca4 */
    . += 36;
    *(.text._ZN28J3DMtxCalcCalcTransformBasic13calcTransformERK16J3DTransformInfo)  /* 233d7c */
    . += 84;
    *(.text._ZN18TreasureBoxCracked7exeWaitEv)  /* 233ec8 */
    . += 140;
    *(.text._ZN8JAISound13die_JAISound_Ev)  /* 23400c */
    *(.text._ZN14AudSoundObject15setMapCodeExtraEl)  /* 234080 */
    . += 8;
    *(.text._ZN5Mario15updateSoundCodeEv)  /* 23409c */
    . += 24;
    *(.text._Z15JPAVolumeCircleP18JPAEmitterWorkData)  /* 2341c8 */
    . += 36;
    *(.text._ZN8Hanachan17moveHeadAlongRailEf)  /* 234368 */
    *(.text._ZNK20PowerStarEventKeeper9isSuccessEPKcl)  /* 234510 */
    *(.text._ZN10KameckBeam19startBeamLevelSoundEv)  /* 234580 */
    *(.text.C3Di_EffectBind)  /* 2345e0 */
    . += 68;
    *(.text._ZN2MR15isSameDirectionERKN9JGeometry5TVec3IfEES4_f)  /* 2347d0 */
    . += 108;
    *(.text._ZN13AnmPlayerBase12reflectFrameEv)  /* 2348e4 */
    *(.text._ZN12ModelManager8updateDLEb.part.0)  /* 2348f8 */
    . += 32;
    *(.text._ZNK18CameraTargetPlayer11getLastMoveEv)  /* 234a0c */
    *(.text._ZN14JASSoundParams7combineERKS_S1_)  /* 234a40 */
    . += 68;
    *(.text._ZN12PressureBase17calcAndSetBaseMtxEv)  /* 234ae4 */
    *(.text._ZNK19XanimeResourceTable16findStringMotionEPKc)  /* 234b08 */
    . += 4;
    *(.text._ZN5Scene4initEv)  /* 234b24 */
    *(.text._ZN2MR20captureScreenIfAllowEPKc)  /* 234b28 */
    *(.text.hostGetTick)  /* 234b44 */
    *(.text.memset)  /* 234b48 */
    *(.text._ZN9JGeometry11TPartition3IfE3setERKNS_5TVec3IfEES5_S5_)  /* 234be8 */
    . += 388;
    *(.text._ZNK4nw4r2ut10CharWriter13GetFontAscentEv)  /* 234e24 */
    . += 12;
    *(.text._ZNK10MarioActor15isNeedDamageFogEv)  /* 234e5c */
    . += 4;
    *(.text._ZN2MR22getGameSystemObjHolderEv)  /* 234ecc */
    *(.text._ZNK17AstroDomeBlueStar12isActiveBindEv)  /* 234ee0 */
    . += 52;
    *(.text._ZNK11LavaFloater19getCurrentSinkDepthEv)  /* 234fa4 */
    . += 36;
    *(.text._ZNK14CameraDirector20isStartAnimCameraEndEv)  /* 235084 */
    . += 24;
    *(.text._ZN10MarioActor20recordScoutingObjectEP9HitSensor)  /* 2350e4 */
    . += 8;
    *(.text.waitForRun)  /* 235204 */
    . += 152;
    *(.text._ZN12CameraFollow22checkShiftStateToRoundERKN9JGeometry5TVec3IfEES4_)  /* 2354c4 */
    . += 408;
    *(.text._ZNK20NrvMapPartsRailMover12HostTypeMove7executeEP5Spine)  /* 235800 */
    . += 4;
    *(.text._ZN21ActorPadAndCameraCtrl13updateInfoBckEv.part.0)  /* 23580c */
    . += 84;
    *(.text._ZN10GameSystem9frameLoopEv)  /* 2358c0 */
    *(.text._Z26rvl3DSDrawGalaxyMapCapturev)  /* 2359b4 */
    . += 108;
    *(.text.__wrap__ZN2MR28disconnectToSceneTemporarilyEP7NameObj)  /* 235b04 */
    . += 100;
    *(.text._ZN13MessageSystem19getSceneMessageDataEv)  /* 235bc8 */
    . += 72;
    *(.text._ZNK15TalkMessageCtrl12isNearPlayerEf)  /* 235c24 */
    . += 36;
    *(.text.__wrap__ZN12ModelManager8calcAnimEv)  /* 235e80 */
    . += 8;
    *(.text.acosf)  /* 235efc */
    . = ALIGN(8192);
    *(.text._ZN15CameraLocalUtil7setFovyEP9CameraManf)  /* 236000 */
    *(.text._ZN19CameraHeightArrange10calcOffsetEf)  /* 23600c */
    . += 4;
    *(.text._ZN2MR22calcAndSetFloatBaseMtxEP8NPCActorf)  /* 2362ec */
    . += 36;
    *(.text._ZN14ActorJointCtrl6updateEv)  /* 2363c8 */
    *(.text._ZNK11MarioModule14getWorldPadDirEv)  /* 236440 */
    *(.text._ZNK18PlantStalkDrawInit8initDrawEv)  /* 236450 */
    . += 24;
    *(.text._ZNK14NrvCandlestand16HostTypeWaitFire7executeEP5Spine)  /* 2364bc */
    *(.text._ZN2MR23isAspectRatioFlag16Per9Ev)  /* 2364c0 */
    *(.text._ZN2MR24isPowerStarGetDemoActiveEv)  /* 2364d8 */
    *(.text._ZN2MR14isScreen16Per9Ev)  /* 2364dc */
    . += 4;
    *(.text._ZNK10WaterPoint10calcHeightEffffff)  /* 2364e4 */
    . += 8;
    *(.text._Z14rvlNativeBeginP11J3DMaterialP14J3DShapePacketb)  /* 2365e0 */
    . += 12;
    *(.text._ZN14AudSoundObject13limitVoiceOneE10JAISoundID)  /* 237d80 */
    . = ALIGN(8192);
    *(.text._ZN5JAISe16JAISound_tryDie_Ev)  /* 238000 */
    *(.text._ZNK16SystemWipeHolder14isCurrentAliveEv)  /* 238060 */
    . += 8;
    *(.text._ZN2MR23calcGravityVectorOrZeroEPK7NameObjRKN9JGeometry5TVec3IfEEPS5_P11GravityInfom)  /* 2380ec */
    . += 8;
    *(.text._ZN2MR19isDemoPartFirstStepEPKc)  /* 238144 */
    . += 24;
    *(.text._ZN13SingleEmitter6unlinkEv)  /* 238184 */
    *(.text._ZN10MarioActor17updateThrowVectorEv)  /* 2381a4 */
    . += 88;
    *(.text.__wrap_gspSubmitGxCommand)  /* 238428 */
    . += 12;
    *(.text._ZNK28NrvGameSystemSceneController31GameSystemSceneControllerNormal7executeEP5Spine)  /* 2384c0 */
    *(.text._ZNK16HomeButtonLayout4drawEv)  /* 2384c4 */
    *(.text.KPADRead)  /* 2384c8 */
    . += 24;
    *(.text._ZN2MR18isMsgUpdateBaseMtxEm)  /* 238bc8 */
    . += 8;
    *(.text._ZNK25GameSystemSceneController20getCurrentScenarioNoEv)  /* 238be0 */
    *(.text._ZNK5JMath10TAtanTableILl1024EfE6atan2_Eff)  /* 238be8 */
    . += 48;
    *(.text._ZNK20NrvPurpleCoinCounter24PurpleCoinCounterNrvWait7executeEP5Spine)  /* 238de0 */
    *(.text.hostGfxDirectTotals)  /* 238de4 */
    . += 40;
    *(.text._ZNK22NrvAstroCountDownPlate26AstroCountDownPlateNrvDead7executeEP5Spine)  /* 238e44 */
    . += 212;
    *(.text._ZNK18ElectricRailMoving12isValidCoordEf)  /* 238fb0 */
    . += 32;
    *(.text._ZN13CollapsePlane7controlEv)  /* 239044 */
    . += 8;
    *(.text._ZNK19BigBubbleCameraArea10isInVolumeERKN9JGeometry5TVec3IfEE)  /* 239068 */
    *(.text._ZNK20PowerStarEventKeeper7isGreenEPKcl)  /* 239090 */
    . += 4;
    *(.text.C3Di_LoadShaderUniforms)  /* 239104 */
    . += 16;
    *(.text._ZN2MR18getRailTotalLengthEPK9LiveActor)  /* 2391e4 */
    *(.text._ZN4Tico17calcAndSetBaseMtxEv)  /* 2391ec */
    *(.text._ZNK12NrvStarPiece19HostTypeNrvRailMove7executeEP5Spine)  /* 2391f4 */
    . += 24;
    *(.text.__d2b)  /* 239214 */
    . += 12;
    *(.text.__ieee754_acosf)  /* 239340 */
    . += 28;
    *(.text.hostGfxArenaAlloc)  /* 2395c0 */
    . += 24;
    *(.text._ZN9EyeBeamer12attackSensorEP9HitSensorS1_)  /* 2397cc */
    . += 8;
    *(.text.DSPCheckMailFromDSP)  /* 239828 */
    . += 16;
    *(.text._ZN14EventSequencer8movementEv)  /* 239874 */
    . += 36;
    *(.text._ZNK13LightDirector15loadLightPlayerEv)  /* 2398e4 */
    . += 36;
    *(.text._ZN2MR16isAnyAnimStoppedEPK9LiveActorPKc)  /* 239924 */
    . += 16;
    *(.text.__wrap__ZN12J3DMtxBuffer21calcWeightEnvelopeMtxEv)  /* 239a10 */
    *(.text._ZNK14NrvOceanSphere18OceanSphereNrvWait7executeEP5Spine)  /* 239c3c */
    *(.text._ZN2MR25isJudgedToClipFrustum300mERKN9JGeometry5TVec3IfEEf)  /* 239c40 */
    . += 68;
    *(.text._ZN10XanimeCore4calcEv)  /* 239cb0 */
    . += 16;
    *(.text._ZN4nw4r3lyt12_GLOBAL__N_1L17GetStepCurveValueEfPKNS0_3res7StepKeyEm)  /* 239e08 */
    . += 4;
    *(.text._ZNK13CameraManGame18isInterpolationOffEv)  /* 239ee8 */
    . = ALIGN(8192);
    *(.text._ZNK10MarioActor11swapTextureEPKch)  /* 23a000 */
    *(.text._ZN2MR17getWallCodeStringEPK8Triangle)  /* 23a0a4 */
    . += 24;
    *libgcc.a:_divsi3.o(.text)  /* 23a0e0 */
    . += 148;
    *(.text.storeTexels)  /* 23a3b4 */
    *(.text._ZNK16CameraParamChunk14isCollisionOffEv)  /* 23ae44 */
    . += 4;
    *(.text._ZN10OnlyCamera19moveToIdealPositionEPN9JGeometry5TVec3IfEE)  /* 23ae58 */
    *(.text._ZN12DemoFunction27isRegisteredDemoActionNerveEPK9LiveActor)  /* 23b030 */
    *(.text._ZNK18J3DAnmTransformKey13calcTransformEftP16J3DTransformInfo)  /* 23b050 */
    . += 32;
    *(.text._ZNK14FlexibleSphere4drawEv)  /* 23b400 */
    . += 24;
    *(.text._ZN6Teresa17calcAndSetBaseMtxEv)  /* 23b4c4 */
    . += 36;
    *(.text._ZN11RailMoveObj7exeMoveEv)  /* 23b540 */
    . += 72;
    *(.text._ZN7Penguin7exeDiveEv)  /* 23b6cc */
    . += 4;
    *(.text._ZN2MR18rotateQuatRollBallEPN9JGeometry6TQuat4IfEERKNS0_5TVec3IfEES7_f)  /* 23b738 */
    . += 36;
    *(.text._ZN14DemoWipeKeeper6updateEv)  /* 23b868 */
    . += 32;
    *(.text._ZN2MR11offCalcAnimEP9LiveActor)  /* 23b908 */
    *(.text.__wrap__ZN2MR18calcNearestRailPosEPN9JGeometry5TVec3IfEEPK9LiveActorRKS2_)  /* 23b914 */
    . += 28;
    *(.text._ZN2MR25isPlayerElementModeHopperEv)  /* 23bb20 */
    . += 4;
    *(.text._ZN11CrystalCage7exeWaitEv)  /* 23bb44 */
    *(.text._ZNK21KeyCamAnmDataAccessor6getPosEPN9JGeometry5TVec3IfEEf)  /* 23bc7c */
    *(.text._ZN8Tamakoro12updateMomentEv)  /* 23bd88 */
    *(.text._Z20JPARegistChildPrmEnvP18JPAEmitterWorkData)  /* 23be58 */
    *(.text._ZN18SimpleBreakableObj7controlEv)  /* 23be5c */
    . = ALIGN(8192);
    *(.text._ZN2MR15getPlayerLevelAEv)  /* 23c000 */
    *(.text._ZN13FixedPosition4calcEv)  /* 23c018 */
    . += 48;
    *(.text._ZN2MR20copyTransRotateScaleEPK9LiveActorPS0_)  /* 23c2b4 */
    . += 28;
    *(.text._ZN10MarioActor9lockOnDPDEv)  /* 23c31c */
    . += 16;
    *(.text.nw4cWaveParse)  /* 23c330 */
    . += 60;
    *(.text._ZN12TornadoMario8calcAnimEv)  /* 23c4e0 */
    . += 4;
    *(.text._ZN15J3DMtxCalcNoAnmI27J3DMtxCalcCalcTransformMaya24J3DMtxCalcJ3DSysInitMayaE4initERK3VecRA3_A4_Kf)  /* 23c4e8 */
    . += 4;
    *(.text.__wrap__ZN9LiveActor8calcAnimEv)  /* 23c4f8 */
    . += 40;
    *(.text._ZN17StarPointerLayout7exeHideEv)  /* 23c5a0 */
    . += 280;
    *(.text._ZN15CollisionShadow6createERKN9JGeometry5TVec3IfEES4_S4_)  /* 23c850 */
    *(.text._ZN5Mario15doExtraServicesEv)  /* 23d138 */
    *(.text._ZN2MR15getMirrorCameraEv)  /* 23d400 */
    . += 12;
    *(.text._ZNK9OceanRing24calcCurrentFlowSpeedRateEf)  /* 23d420 */
    *(.text._ZN15BombHeiLauncher7controlEv)  /* 23d4cc */
    *(.text._ZN2MR30calcRailPosAndDirectionAtCoordEPN9JGeometry5TVec3IfEES3_PK9LiveActorf)  /* 23d4e0 */
    . += 12;
    *(.text._Z13rvlCalcSinglePK18J3DAnmTransformKeytP10XjointInfobfPN9JGeometry5TVec3IfEES7_PA4_f)  /* 23d528 */
    . += 8;
    *(.text.loadWave)  /* 23d8f8 */
    *(.text._ZN6TDDraw18resetViewMtxDirectEv)  /* 23d968 */
    . += 16;
    *(.text._ZN2MR22turnVecToVecCosOnPlaneEPN9JGeometry5TVec3IfEERKS2_S5_f)  /* 23d990 */
    *(.text._ZNK4Rock13isMoveEnabledEv)  /* 23d9a0 */
    . += 4;
    *(.text._ZNK11NrvTamakoro26TamakoroNrvStandByTutorial7executeEP5Spine)  /* 23da04 */
    *(.text._ZN2MR21checkHitSegmentSphereERKN9JGeometry5TVec3IfEES4_S4_fPS2_)  /* 23da64 */
    . += 104;
    *(.text._ZN12CategoryList7executeEN2MR8DrawTypeE)  /* 23dc40 */
    . += 56;
    *(.text._ZN5Karon7controlEv)  /* 23dcd0 */
    . += 20;
    *(.text._ZN15LayoutAnmPlayer5startEPKc)  /* 23df1c */
    . = ALIGN(8192);
    *(.text._ZNK10BezierRail7calcPosEPN9JGeometry5TVec3IfEEf)  /* 23e000 */
    . += 20;
    *(.text._ZN5Mario16recordLastGroundEv)  /* 23e054 */
    . += 4;
    *(.text._ZN6JPA3DS11setTevColorE11_GXTevRegID8_GXColor)  /* 23e104 */
    *(.text._ZN9FlipPanel17calcAndSetBaseMtxEv)  /* 23e1ac */
    *(.text._ZN4nw4r3lyt8Material15SetColorElementEms)  /* 23e1e4 */
    . += 36;
    *(.text._ZNK11NrvChipBase15ChipBaseNrvWait7executeEP5Spine)  /* 23e328 */
    . += 32;
    *(.text._ZNK7HitInfo17isCollisionAtEdgeEv)  /* 23e380 */
    . += 8;
    *(.text.hostGfxSetStencilAmbient)  /* 23e3a0 */
    . += 28;
    *(.text._ZN18AudTamakoroBgmCtrl7controlEfbl)  /* 23e418 */
    . += 24;
    *(.text._ZN12_GLOBAL__N_1L13deltaRegisterERK10RvlGXDeltamPs)  /* 23e5c0 */
    . += 92;
    *(.text._ZNK9NrvTeresa13TeresaNrvWalk7executeEP5Spine)  /* 23e694 */
    . += 4;
    *(.text._ZNK5Mario14isStatusActiveEm)  /* 23e6a0 */
    . += 8;
    *(.text.__wrap__ZN14LayoutCoreUtil17setTextBoxMessageEPN4nw4r3lyt7TextBoxEPKw)  /* 23e6e0 */
    . += 8;
    *(.text._ZNK6Kanina19isStateStayOnGroundEv)  /* 23e710 */
    . += 96;
    *(.text.PSVECAdd)  /* 23e800 */
    . += 8;
    *(.text._ZN10MarioActor13updateRealMtxEv)  /* 23e83c */
    . += 64;
    *(.text._ZN2MR29getCurrentRailPointArg0NoInitEPK9LiveActorPf)  /* 23eca0 */
    *(.text._ZN2MR9getRandomEll)  /* 23ece0 */
    . += 24;
    *(.text._ZNK10WPadButton15testButtonMinusEv)  /* 23ed60 */
    . += 8;
    *(.text._ZN16ShadowController16offCalcCollisionEv)  /* 23ed78 */
    . += 28;
    *(.text._ZN7SurfRay13exeWaitPlayerEv)  /* 23eda0 */
    . += 32;
    *(.text._ZNK9RailRider12copyPointPosEPN9JGeometry5TVec3IfEEl)  /* 23ee28 */
    . += 20;
    *(.text._ZN10MarioActor7endRushEPK11RushEndInfo)  /* 23ee78 */
    . += 1880;
    *(.text._ZN15MapPartsRotator9exeRotateEv)  /* 23fe48 */
    . = ALIGN(8192);
    *(.text._ZN14CubeCameraArea8movementEv)  /* 240000 */
    . += 32;
    *(.text.C_MTXLightPerspective)  /* 240090 */
    . += 12;
    *(.text._ZN11MarioModule11addVelocityERKN9JGeometry5TVec3IfEEf)  /* 240154 */
    *(.text._ZNK10WPadButton11testButtonBEv)  /* 240190 */
    *(.text._ZN17MapPartsRailMover22tryResetPositionRepeatEv)  /* 2401a0 */
    . += 12;
    *(.text._ZNK13LayoutManager16getAnimTransformEPKc)  /* 240218 */
    *(.text._ZN13SceneFunction30executeDrawBufferListNormalXluEv)  /* 2402a4 */
    . += 12;
    *(.text._ZN18AudRhythmSeqParser11passCommandEP8JASTrackht)  /* 240348 */
    . += 28;
    *(.text._ZNK16OceanWaveFloater19getCurrentSinkDepthEv)  /* 2405b8 */
    *(.text._ZN10MarioActor15stopEffectForceEPKc)  /* 240674 */
    . += 4;
    *(.text._ZN2MR22validateCollisionPartsEP9LiveActor)  /* 240708 */
    . += 16;
    *(.text._ZN19ClippingActorHolder15setTypeToSphereEP9LiveActorfPKN9JGeometry5TVec3IfEE)  /* 2407a0 */
    *(.text.extrasFind)  /* 2407c8 */
    *(.text._ZNK10MarioActor4drawEv)  /* 240844 */
    *(.text._ZN2MR21setNerveAtAnimStoppedEP11LayoutActorPK5Nervem)  /* 2408f4 */
    *(.text._ZN13MarioAnimator15runningCallbackEv)  /* 240940 */
    . += 4;
    *(.text._ZN11MarioModule28cutGravityElementFromJumpVecEb)  /* 2409fc */
    . += 4;
    *(.text._ZN2MR11startActionEPK9LiveActorPKc)  /* 240a4c */
    . += 8;
    *(.text.RecursiveLock_Lock)  /* 240aac */
    . += 40;
    *(.text._ZN20GameSequenceProgress6updateEv)  /* 240b28 */
    . += 4;
    *(.text._ZN14CameraManEvent11setSafePoseEv)  /* 240bb8 */
    . += 912;
    *(.text._ZN2MR12tryRumblePadEPKvPKcl)  /* 24147c */
    *(.text._ZN13BrightObjBase23checkVisibilityOfSphereEtRK13BrightCamInfo)  /* 2414a8 */
    . = ALIGN(8192);
    *(.text._ZN4nw4r2ut14TextWriterBaseIwE5PrintEPKwi)  /* 242000 */
    . += 28;
    *(.text._ZNK9RailRider20calcDirectionAtCoordEPN9JGeometry5TVec3IfEEf)  /* 242078 */
    *(.text._ZNK11MarioModule22isPlayerModeInvincibleEv)  /* 242080 */
    . += 8;
    *(.text._ZN5Mario20checkAndTryForceJumpEv)  /* 2420a4 */
    . += 16;
    *(.text._free_r)  /* 242438 */
    *(.text._ZN2MR8startBckEPK9LiveActorPKcS4_)  /* 24274c */
    . += 20;
    *(.text._ZN12AudAudience_ILi4E17AudDopplerAudibleILi4EE23AudDopplerAudienceState31AudAudience_withSetting_dopplerE10newAudibleERKN9JGeometry5TVec3IfEE10JAISoundIDPS8_m)  /* 2427a4 */
    . += 24;
    *(.text._ZN2MR29getCurrentRailPointArg5NoInitEPK9LiveActorPl)  /* 242b0c */
    *(.text._Z17JPASetRMtxfromMtxPA4_KfPA4_f)  /* 242b20 */
    *(.text._Z10JPACalcPrmP18JPAEmitterWorkData)  /* 242b3c */
    *(.text._ZN8Kabokuri10updatePoseEv)  /* 242b60 */
    . += 56;
    *(.text._ZN2MR22getRailPointArg0NoInitEPK9LiveActorlPf)  /* 242cf0 */
    . += 16;
    *(.text._ZN2MR15turnQuatZDirRadEPN9JGeometry6TQuat4IfEERKS2_RKNS0_5TVec3IfEEf)  /* 242d44 */
    . += 8;
    *(.text.PSQUATMultiply)  /* 242dcc */
    *(.text._ZN12MultiEmitter21playEmitterOffClippedEv)  /* 242e40 */
    . += 16;
    *(.text._ZN15JointController16registerCallBackEv)  /* 242f20 */
    . += 40;
    *(.text._ZN2MR22getCorePadAccelerationEPN9JGeometry5TVec3IfEEl)  /* 242f80 */
    . += 8;
    *(.text._ZN21JointControlDelegatorI7KoteBugE15calcJointMatrixEPN9JGeometry10TPosition3INS2_9TMatrix34INS2_10SMatrix34CIfEEEEEERK19JointControllerInfo)  /* 242fa8 */
    *(.text.hostLog)  /* 243008 */
    . = ALIGN(8192);
    *(.text._ZN7AreaObj10offSwitchAEv)  /* 244000 */
    *(.text._ZN2MR19getPaneAnimFrameMaxEPK11LayoutActorPKcm)  /* 244008 */
    . += 44;
    *(.text._ZNK16CameraParamChunk9getZoneIDEv)  /* 244064 */
    *(.text._ZNK16CameraParamChunk11isOnUseFovyEv)  /* 244070 */
    *(.text._ZN12_GLOBAL__N_1L6searchEP16KCollisionServerP4FxyzffbmPP12KC_PrismDataPfPhf)  /* 244080 */
    *(.text._ZNK8WipeFade8isWipeInEv)  /* 2449dc */
    . += 8;
    *(.text._ZN19FollowCollisionArea8movementEv)  /* 244a08 */
    . += 72;
    *(.text._ZN20GalaxyStatusAccessorC2EPK12ScenarioData)  /* 244c74 */
    . += 12;
    *(.text._ZN2MR17isShadowProjectedEPK9LiveActorPKc)  /* 244c88 */
    . += 12;
    *(.text._ZNK12TalkNodeCtrl19getCurrentNodeEventEv)  /* 244ca4 */
    *(.text._ZN2MR30calcClippingRangeIncludeShadowEPN9JGeometry5TVec3IfEEPfPK9LiveActorf)  /* 244cc0 */
    *(.text._ZN2MR15isPlayerOnPressEv)  /* 244d9c */
    . += 32;
    *(.text._ZN6JASDsp11releaseHaltEm)  /* 244dc0 */
    *(.text.DSPCheckMailToDSP)  /* 244dc4 */
    *(.text.DCInvalidateRange)  /* 244dcc */
    *(.text._ZNK15NrvPenguinCoach19PenguinCoachNrvPrep7executeEP5Spine)  /* 244dd0 */
    *(.text._ZN9JASDriver15DSPSyncCallbackEv)  /* 244dd8 */
    *(.text._ZN5Karon10exeFixWaitEv)  /* 244de4 */
    . += 8;
    *(.text._ZN13CameraManGame16keepAwayWatchPosEPN9JGeometry5TVec3IfEERKS2_)  /* 244e80 */
    . += 76;
    *(.text._ZN16SystemWipeHolder8calcAnimEv)  /* 24500c */
    . += 4;
    *(.text._ZN10MarioActor12tryStartRushEb.part.0)  /* 245068 */
    . += 4;
    *(.text._ZN6TDDraw14directPositionEfff)  /* 245280 */
    . += 1056;
    *(.text._ZN2MR28addVelocityToGravityOrGroundEP9LiveActorf)  /* 2457a4 */
    . += 8;
    *(.text._ZNK17MaterialAnmBuffer11getDiffFlagEl)  /* 245820 */
    *(.text._Z19J3DGetTextureMtxOldRK17J3DTextureSRTInfoRK3VecPA4_f)  /* 24582c */
    *(.text._Z21rvlNativePacketInViewP14J3DShapePacket)  /* 2458e0 */
    *(.text._ZN2MR23getMapPartsArgAccelTimeEPlPK9LiveActor)  /* 245b3c */
    . += 4;
    *(.text._ZN12JPAFieldSpin7prepareEP18JPAEmitterWorkDataP13JPAFieldBlock)  /* 245b50 */
    . += 8;
    *(.text.__wrap__ZN17ClippingActorInfo13judgeClippingEv)  /* 245be0 */
    *(.text._ZN2MR25isPlayerElementModeTeresaEv)  /* 245c00 */
    . += 4;
    *(.text._ZN2MR10isDemoCastEPK9LiveActorPKc)  /* 245c24 */
    . += 28;
    *(.text._ZN10WPadButton6updateEv)  /* 245c90 */
    . += 64;
    *(.text._ZN15ScenarioStarter17updateShootMotionEv)  /* 245d40 */
    . += 60;
    *(.text._ZN2MR14isAngleBetweenEfff)  /* 245e78 */
    . = ALIGN(8192);
    *(.text.C_QUATMtx)  /* 246000 */
    *(.text._ZN2MR14getScreenWidthEv)  /* 2461c0 */
    *(.text._ZN2MR11isFirstStepEPK13NerveExecutor)  /* 2461d8 */
    *(.text._ZN2MR17isEqualStringCaseEPKcS1_)  /* 2461ec */
    . += 36;
    *(.text._ZN12PenguinCoach17calcAndSetBaseMtxEv)  /* 246224 */
    . += 32;
    *(.text._ZN2MR15getSubPadStickXEl)  /* 246260 */
    *(.text._ZN2MR8startBtpEPK9LiveActorPKc)  /* 246274 */
    . += 4;
    *(.text._ZN15CollisionShadow10setViewMtxERKN9JGeometry5TVec3IfEE)  /* 246280 */
    . += 32;
    *(.text._ZNK12AreaFormCube10isInVolumeERKN9JGeometry5TVec3IfEE)  /* 246480 */
    *(.text._ZN2MR12getPlayerPosEv)  /* 2465c0 */
    *(.text._ZNK7AreaObj10isInVolumeERKN9JGeometry5TVec3IfEE)  /* 2465d0 */
    *(.text._ZN2MR19getAreaObjContainerEv)  /* 246604 */
    *(.text._ZN2MR9isClippedEPK9LiveActor)  /* 246618 */
    *(.text._ZN17WalkerStateWander7exeWaitEv)  /* 246620 */
    . += 24;
    *(.text._ZN9HitSensor16validateBySystemEv)  /* 2466a4 */
    *(.text._ZN23CounterLayoutController7controlEv)  /* 246700 */
    *(.text._ZN2MR22testCorePadTriggerDownEl)  /* 24670c */
    . += 4;
    *(.text._ZN13HanachanParts7exeWalkEv)  /* 246724 */
    . += 92;
    *(.text._ZNK16DemoActionKeeper27isRegisteredDemoActionNerveEPK9LiveActor)  /* 246888 */
    . += 8;
    *(.text._ZN6Teresa12tryHideWaterEv)  /* 246898 */
    . += 68;
    *(.text._ZNK15ParallelGravity17isInCylinderRangeERKN9JGeometry5TVec3IfEEPf)  /* 2469c0 */
    . += 56;
    *(.text._ZN12EffectKeeper13syncEffectBckEP12MultiEmitter)  /* 246ac0 */
    . += 76;
    *(.text.C_MTXLightOrtho)  /* 246c04 */
    . += 8;
    *(.text._ZN12_GLOBAL__N_1L10viewToClipEv)  /* 246c84 */
    . += 28;
    *(.text._ZN15SuperSpinDriver12exeNonActiveEv)  /* 246ddc */
    *(.text._ZNK9StrayTico9isRescuedEv)  /* 246e68 */
    . += 72;
    *(.text._ZN17StarPointerLayout16updateDecorationEv)  /* 246ee0 */
    . += 8;
    *(.text._ZN2MR14getClingNumMaxEv)  /* 246f28 */
    . += 16;
    *(.text._Z17rvlNativeViewTestPA4_KfmS1_S1_PA4_Khm)  /* 246f60 */
    . += 36;
    *(.text.strstr)  /* 247004 */
    . += 44;
    *(.text._ZN10MarioActor13calcCenterPosEv)  /* 2470a4 */
    . += 208;
    *(.text.hostGfxArenaBytes)  /* 247304 */
    . += 32;
    *(.text._ZN9OceanRing8movementEv)  /* 247358 */
    . += 60;
    *(.text._ZNK10NrvUFOBase14UFOBaseNrvWait7executeEP5Spine)  /* 247468 */
    . += 12;
    *(.text._ZN2MR16isPlayerSleepingEv)  /* 2474b0 */
    . += 4;
    *(.text._ZN6TDDraw12cameraInit3DEv)  /* 2474c4 */
    . += 20;
    *(.text._ZN19CamTranslatorFollow8setParamEPK16CameraParamChunk)  /* 247520 */
    *(.text._ZN19NameObjListExecutor17entryDrawBuffer3DEv)  /* 247550 */
    . += 12;
    *(.text._ZNK8NrvSyati16SyatiHideOnShore7executeEP5Spine)  /* 247568 */
    . += 12;
    *(.text._ZN14J2DGrafContext10setScissorEv)  /* 24757c */
    *(.text._ZN6TDDraw17setModelMtxDirectEPA4_f)  /* 24794c */
    *(.text._ZN2MR33isStarPointer1PInvalid2PValidModeEv)  /* 247974 */
    . += 12;
    *(.text._ZNK16DepthOfFieldArea12getIntensityEv)  /* 2479ac */
    . += 12;
    *(.text._ZNK14NrvMapObjActor12HostTypeMove7executeEP5Spine)  /* 2479e0 */
    . += 4;
    *(.text._ZN11JAUSoundMgr6mixOutEv)  /* 2479ec */
    . += 8;
    *(.text._ZNK11BloomEffect20getIntensity2DefaultEv)  /* 247a20 */
    . += 8;
    *(.text._ZN9JGeometry6TQuat4IfE5slerpERKS1_f)  /* 247a30 */
    *(.text._ZN16CameraFixedThere15makeAxisAndRollEv)  /* 247ca8 */
    . += 160;
    *(.text._ZN9StarPiece18emitGettableEffectEf)  /* 247e38 */
    . = ALIGN(8192);
    *(.text._Z15rvlGatherAroundRKN9JGeometry5TVec3IfEE)  /* 248000 */
    . = ALIGN(8192);
    *(.text._ZN2MR9makeMtxTREPA4_fRKN9JGeometry5TVec3IfEES6_)  /* 24a000 */
    . += 28;
    *(.text._ZN20ImageEffectStateImpl16StateBloomNormal13setIntensity1Eh)  /* 24a038 */
    *(.text.PSMTXInverse)  /* 24a040 */
    . += 36;
    *(.text._ZL15isConstantTrackRK18J3DAnmKeyTableBasePKs.isra.0)  /* 24a1c4 */
    *(.text.textureFormat)  /* 24a240 */
    . += 16;
    *(.text._ZN14CameraDirector13createViewMtxEv)  /* 24a304 */
    *(.text.PSVECDistance)  /* 24a368 */
    . += 48;
    *(.text._ZN6TDDraw20flushDirectPrimitiveEv)  /* 24a3d0 */
    . += 56;
    *(.text._ZN2MR39tryTalkNearPlayerAndStartMoveTalkActionEP8NPCActor)  /* 24a420 */
    . += 4;
    *(.text._ZNK9OceanRing14calcWaveHeightERKN9JGeometry5TVec3IfEEfPS2_)  /* 24a43c */
    *(.text._ZN28MapPartsRailPointPassChecker8movementEv)  /* 24a784 */
    . += 8;
    *(.text._Z16JPACalcColorCopyP18JPAEmitterWorkDataP15JPABaseParticle)  /* 24a7a4 */
    . += 4;
    *(.text._ZN2MR18makeAxisVerticalZXEPN9JGeometry5TVec3IfEERKS2_)  /* 24a7c0 */
    . += 36;
    *(.text._ZNK18CaptureScreenActor4drawEv)  /* 24a8ec */
    *(.text._ZN6JPA3DS9setTexGenEm)  /* 24a8f4 */
    . += 60;
    *(.text._ZNK24NrvCounterLayoutAppearer28CounterLayoutAppearerNrvHide7executeEP5Spine)  /* 24a940 */
    *(.text._ZN21CounterLayoutAppearer6updateEv)  /* 24a944 */
    *(.text._ZNK26NrvCounterLayoutController38CounterLayoutControllerNrvPlayerMoving7executeEP5Spine)  /* 24a948 */
    *(.text._ZNK14NrvMeterLayout18MeterLayoutNrvWait7executeEP5Spine)  /* 24a950 */
    *(.text._ZN18CountUpPaneRumbler6updateEv)  /* 24a958 */
    *(.text._ZN19J2DOrthoGraphSimpleC2Ev)  /* 24a980 */
    . += 20;
    *(.text._ZN20DemoExecutorFunction27isRegisteredDemoActionNerveEPK12DemoExecutorPK9LiveActor)  /* 24aa64 */
    *(.text._ZN5Mario15calcTornadoTiltEv)  /* 24aa6c */
    . += 84;
    *(.text._ZNK15ParticleEmitter20isContinuousParticleEv)  /* 24ad44 */
    *(.text._ZNK13SingleEmitter9isOneTimeEv)  /* 24ad5c */
    *(.text._ZN13SpotMarkLight17calcAndSetBaseMtxEv)  /* 24ad90 */
    *(.text.nw4cEchoStart)  /* 24ad94 */
    *(.text._ZN14AudSoundObject11isPlayingIDE10JAISoundID)  /* 24ae20 */
    *(.text._ZN7AudWrap9getSystemEv)  /* 24ae50 */
    . += 4;
    *(.text._ZN14JPAFieldNewton7prepareEP18JPAEmitterWorkDataP13JPAFieldBlock)  /* 24ae64 */
    . += 24;
    *(.text._ZN13RotateMoveObj7exeMoveEv)  /* 24aee0 */
    . += 36;
    *(.text._ZN11MarioModule11startCamVibEm)  /* 24afe4 */
    . += 12;
    *(.text._ZN11MarioAccess17getCameraCubeCodeEv)  /* 24b020 */
    . += 4;
    *(.text._ZN24PauseButtonCheckerInGame6updateEv)  /* 24b03c */
    . += 36;
    *(.text._ZNK17DemoSubPartKeeper16isDemoPartActiveEPKc)  /* 24b0f0 */
    . += 12;
    *(.text._ZN22DynamicJointCtrlKeeper19setCallBackFunctionEv)  /* 24b15c */
    . += 36;
    *(.text._ZNK10BezierRail28calcCurrentRailCtrlPointIterEP12JMapInfoIterfb)  /* 24b1e8 */
    *(.text._ZNK10BezierRail14getTotalLengthEv)  /* 24b20c */
    . += 32;
    *(.text._ZNK8GCapture4drawEv)  /* 24b240 */
    *(.text._ZNK14GCaptureRibbon4drawEv)  /* 24b250 */
    *(.text.hostClipOutcode)  /* 24b260 */
    . += 12;
    *(.text._ZN2MR12showMaterialEPK9LiveActorPKc)  /* 24b344 */
    . += 36;
    *(.text._ZN11CinemaFrame16tryFrameToScreenEv)  /* 24b3c8 */
    *(.text._ZN14AudSoundObject15setCutoffToPortEP14JAISoundHandle10JAISoundID.part.0)  /* 24b454 */
    . += 32;
    *(.text._ZNK19LightZoneDataHolder26getAreaLightNameInZoneDataERK11ZoneLightID)  /* 24b5a0 */
    . += 20;
    *(.text._ZN2MR16calcRailPointPosEPN9JGeometry5TVec3IfEEPK9LiveActori)  /* 24b618 */
    . += 8;
    *(.text.hostGfxTakeGpuTime)  /* 24b630 */
    . += 16;
    *(.text._ZN2MR13setPaneRotateEPK11LayoutActorfffPKc)  /* 24b6a4 */
    . += 8;
    *(.text._ZN8JASTrack7seqMainEv)  /* 24b708 */
    . += 32;
    *(.text._ZN16JAUSoundAnimator13getFreeHandleEPK22JAUSoundAnimationSound)  /* 24bc10 */
    . += 8;
    *(.text._ZN2MR11calcSideVecEPN9JGeometry5TVec3IfEEPK9LiveActor)  /* 24bc58 */
    *(.text._ZN12J3DJointTree4calcEP12J3DMtxBufferRK3VecRA3_A4_Kf)  /* 24bc8c */
    . += 36;
    *(.text._ZN2MR11isTalkEntryEPK15TalkMessageCtrl)  /* 24bd04 */
    . += 8;
    *(.text._ZN2MR12crossToPolarERKN9JGeometry5TVec3IfEES4_PfS5_S5_)  /* 24bd20 */
    . += 8;
    *(.text._ZN2MR30convertPaneLocalPosToScreenPosEPN9JGeometry5TVec2IfEEPKN4nw4r3lyt4PaneERKS2_)  /* 24bdc8 */
    . += 44;
    *(.text._ZN12EffectKeeper20stopEmitterOnClippedEv)  /* 24be44 */
    . += 112;
    *(.text._ZN15DemoSoundKeeper6updateEv)  /* 24bee0 */
    . = ALIGN(8192);
    *(.text._ZN8Tamakoro15updateRingUpVecEv)  /* 24c000 */
    . += 8;
    *(.text._ZN2MR13isCalcGravityEPK9LiveActor)  /* 24c104 */
    *(.text._ZN2MR20isTimeKeepDemoActiveEv)  /* 24c10c */
    . += 16;
    *(.text._ZN2MR21checkStrikePointToMapERKN9JGeometry5TVec3IfEEP7HitInfo)  /* 24c144 */
    . += 8;
    *(.text.__wrap__ZN2MR23getFirstPolyOnLineToMapEPN9JGeometry5TVec3IfEEP8TriangleRKS2_S7_PK24CollisionPartsFilterBasePK18TriangleFilterBase)  /* 24c184 */
    . += 72;
    *(.text._ZN12_GLOBAL__N_1L12registerTermEmbbRKNS_6InputsE.part.0.isra.0)  /* 24c340 */
    . += 28;
    *(.text._ZNK14ActorLightCtrl9loadLightEv)  /* 24c6a0 */
    . += 28;
    *(.text._ZN2MR16blendQuatUpFrontEPN9JGeometry6TQuat4IfEERKS2_RKNS0_5TVec3IfEES9_ff)  /* 24c720 */
    . += 64;
    *(.text._ZN13MarioAnimator14initWalkWeightEv)  /* 24cba4 */
    . += 4;
    *(.text._ZN4nw4r3lyt4Pane15UnbindAnimationEPNS0_13AnimTransformEb)  /* 24cbc4 */
    . += 16;
    *(.text._ZN9Butterfly12attackSensorEP9HitSensorS1_)  /* 24cc84 */
    . += 4;
    *(.text.hostGfxLogPacing)  /* 24ccd4 */
    *(.text._ZNK7Rosetta17canUpdateStarePosEv)  /* 24cdf4 */
    . += 4200;
    *(.text._ZNK10PlantStalk4drawEv)  /* 24df28 */
    . += 4;
    *(.text._ZN19CameraHeightArrange9resetJumpEv)  /* 24df6c */
    . = ALIGN(8192);
    *(.text._ZNK14PlayTimerScene16isEndGlobalTimerEv)  /* 24e000 */
    . += 12;
    *(.text._ZN12_GLOBAL__N_1L10setupUnitsEPKhmS1_)  /* 24e04c */
    . += 52;
    *(.text._ZNK5Mario18getTargetWalkSpeedEv)  /* 24e2c8 */
    . += 68;
    *(.text._ZN6Takobo17calcAndSetBaseMtxEv)  /* 24e404 */
    . += 116;
    *(.text._ZN13SceneFunction48executeDrawBufferListNormalOpaBeforeVolumeShadowEv)  /* 24e4ec */
    . += 8;
    *(.text._ZN9Collision33checkStrikeBallToMapWithThicknessERKN9JGeometry5TVec3IfEEffPK24CollisionPartsFilterBasePK18TriangleFilterBase)  /* 24e5d0 */
    . += 12;
    *(.text._ZN12PressureBase7controlEv)  /* 24e624 */
    . += 28;
    *(.text._ZN2MR32convertScreenPosToFrameBufferPosEPN9JGeometry5TVec2IfEERKS2_)  /* 24e680 */
    *(.text._ZNK10MarioActor14selectAutoBindEPKcPh)  /* 24e6e4 */
    *(.text._ZN2MR10isBpkExistEPK9LiveActorPKc)  /* 24e6f8 */
    . += 28;
    *(.text._ZN13EventFunction15startCometEventEv)  /* 24e754 */
    . += 12;
    *(.text._ZNK19LiveActorGroupArray17getLiveActorGroupEPK9LiveActor)  /* 24e790 */
    *(.text._ZN2MR9isInDeathERKN9JGeometry5TVec3IfEE)  /* 24e794 */
    . += 4;
    *(.text._ZN7SeaGull12exeHoverLeftEv)  /* 24e7a8 */
    *(.text.__wrap__ZN21ParticleEmitterHolder6updateEb)  /* 24e810 */
    . += 224;
    *(.text._ZNK17MapPartsRailMover12isReachedEndEv)  /* 24ea48 */
    . += 32;
    *(.text._ZN10MarioActor13updateScouterEv)  /* 24eaa8 */
    . += 16;
    *(.text._ZNK15CameraShakeTask5isEndEv)  /* 24eca0 */
    *(.text._ZN12CameraShaker21addInfinityTaskOffsetEPN9JGeometry5TVec2IfEE)  /* 24eca8 */
    *(.text._ZN18ElectricRailMoving4moveEv)  /* 24ed0c */
    . += 312;
    *(.text._ZN18DinoPackunEggShell17calcAndSetBaseMtxEv)  /* 24efbc */
    . += 32;
    *(.text._ZN2MR16diffAngleAbsFastERKN9JGeometry5TVec3IfEES4_)  /* 24f12c */
    . += 20;
    *(.text._ZN21JointControlDelegatorI5SyatiE25calcJointMatrixAfterChildEPN9JGeometry10TPosition3INS2_9TMatrix34INS2_10SMatrix34CIfEEEEEERK19JointControllerInfo)  /* 24f20c */
    . += 4;
    *(.text.rbtree_node_next)  /* 24f270 */
    *(.text.rvlGXFramePhase)  /* 24f2d0 */
    . += 24;
    *(.text._ZN5Metbo7exeWaitEv)  /* 24f44c */
    . += 144;
    *(.text._ZN12StringSpider16reactStringForceEv)  /* 24f5b0 */
    . += 112;
    *(.text._ZN20ImageEffectStateImpl16StateBloomNormal20setIntensity2DefaultEv)  /* 24f760 */
    . += 4;
    *(.text._ZN14AudSoundObject15startLevelSoundEPKc)  /* 24f784 */
    *(.text._ZN7AudWrap11getStageBgmEv)  /* 24f7e0 */
    *(.text._ZN15ImageEffectBase8calcAnimEv)  /* 24f7f4 */
    . += 12;
    *(.text._ZN21JointControlDelegatorI8TamakoroE25calcJointMatrixAfterChildEPN9JGeometry10TPosition3INS2_9TMatrix34INS2_10SMatrix34CIfEEEEEERK19JointControllerInfo)  /* 24f88c */
    . += 12;
    *(.text._Z18JPAGenTexCrdMtxIdtP18JPAEmitterWorkData)  /* 24f8f8 */
    *(.text._Z24rvl3DSMapJUTTextureCoordPK10JUTTextureffRfS2_)  /* 24f900 */
    . += 72;
    *(.text._ZN2MR10fillScreenERK8_GXColor)  /* 24fa14 */
    *(.text._ZN6Teresa7controlEv)  /* 24fa6c */
    . += 32;
    *(.text._ZN21LavaHomeSeesawRotator14updateVelocityEv)  /* 24fba8 */
    *(.text._ZN12MultiEmitter18forceDeleteEmitterEv)  /* 24fd10 */
    . += 44;
    *(.text._ZN16RumbleCalculator4calcEv)  /* 24fda0 */
    *(.text._ZN12_GLOBAL__N_1L15calcVecToPlayerEPN9JGeometry5TVec3IfEEPK9LiveActor)  /* 24ff20 */
    . += 236;
    *(.text.nw4cSoundWaves)  /* 25006c */
    . += 36;
    *(.text._ZN7LodCtrl13showHighModelEv)  /* 250b40 */
    . += 12;
    *(.text._ZNK11NrvJumpHole15JumpHoleNrvWait7executeEP5Spine)  /* 250bec */
    . += 20;
    *(.text._ZN16GameDataFunction12hasGrandStarEi)  /* 250c40 */
    . += 4;
    *(.text._ZN22SphereSelectorFunction20calcHandledRotateMtxERKN9JGeometry5TVec3IfEEPNS0_10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEE)  /* 250c7c */
    . += 8;
    *(.text.hostStreamFrame)  /* 250e68 */
    . += 24;
    *(.text._ZN8NPCActor15updateScaleCtrlEv)  /* 250fc0 */
    *(.text._ZNK17ClippingActorInfo15isGroupClippingEv)  /* 2510f0 */
    . += 8;
    *(.text._ZN2MR30tryToUpdatePlayerRestartIdInfoERKN9JGeometry5TVec3IfEE)  /* 251108 */
    . += 32;
    *(.text._ZN10MarioActor14sendBodyAttackEP9HitSensor)  /* 251164 */
    . += 4;
    *(.text._ZNK11MarioModule12checkPreLvlZEv)  /* 251358 */
    *(.text._ZN2MR12setBaseScaleEP9LiveActorRKN9JGeometry5TVec3IfEE)  /* 251368 */
    . += 8;
    *(.text._ZN2MR10isExistBpkEPK9LiveActorPKc)  /* 2513a4 */
    *(.text._ZN9EyeBeamer21updateWaterSurfaceMtxEv)  /* 25140c */
    . += 52;
    *(.text._ZN6JAISeq7mixOut_ERK14JASSoundParams16JAISoundActivity)  /* 2516c4 */
    *(.text._ZN14AudSoundObject12clearMapCodeEv)  /* 25182c */
    *(.text._ZNK13NrvTripodBoss22TripodBossNrvNonActive7executeEP5Spine)  /* 25183c */
    . += 4;
    *(.text._ZNK15HitSensorKeeper9getSensorEPKc)  /* 251844 */
    . += 4;
    *(.text._ZNK19LiveActorGroupArray9findGroupEPK9LiveActor)  /* 2518d8 */
    . += 8;
    *(.text._ZL15JPAVolumeSphereP18JPAEmitterWorkData)  /* 251970 */
    . += 40;
    *(.text._ZN11IconAButton4termEv)  /* 251bb8 */
    . += 12;
    *(.text._Z14rvlAIInterruptv)  /* 251c20 */
    . += 72;
    *(.text._ZN5Mario12tryForceJumpERKN9JGeometry5TVec3IfEEb)  /* 251d3c */
    *(.text._ZN14StarPieceGroup7exeFlowEv)  /* 251ea8 */
    . = ALIGN(8192);
    *(.text._ZN5Mario19checkForceGroundingEv)  /* 252000 */
    . += 32;
    *(.text._ZN21MirrorReflectionModel8calcAnimEv)  /* 252468 */
    . += 16;
    *(.text._ZN6TDDraw16setDirectStencilEbhhhhhhh)  /* 2524c4 */
    *(.text._ZN18CustomTagProcessor14exeSystemGroupEPN4nw4r2ut4RectERK23MessageEditorMessageTagPNS1_12PrintContextIwEE)  /* 252548 */
    *(.text.hostDebugPressedKeys)  /* 2525e0 */
    . += 28;
    *(.text._ZN9Collision16getStrikeInfoMapEm)  /* 252660 */
    *(.text._ZNK16KCollisionServer7toIndexEPK12KC_PrismData)  /* 252688 */
    *(.text._ZN12MultiEmitter13createEmitterEv)  /* 2526a0 */
    . += 8;
    *(.text._ZN12StringSpider11calcPostureEfb)  /* 2526c4 */
    *(.text._ZL10removeDeadR7JPAListI15JPABaseParticleES2_l)  /* 252880 */
    . += 12;
    *(.text._ZN21TimeAttackEventKeeper19startEventIfExecuteEv)  /* 25292c */
    *(.text.hostDebugMerge)  /* 252944 */
    *(.text.C3D_DepthTest)  /* 252954 */
    . += 28;
    *(.text._ZN2MR27isOnGameEventFlagGalaxyOpenEPKc)  /* 25299c */
    . += 132;
    *(.text._ZNK13NrvKuriboMini19KuriboMiniNrvWander7executeEP5Spine)  /* 252a24 */
    . += 84;
    *(.text._ZN4nw4r4math7SinFIdxEf)  /* 252a80 */
    . += 1360;
    *(.text._ZN11MarioModule15changeAnimationEPKcm)  /* 253080 */
    *(.text._ZN10MarioActor8setBlinkEPKc)  /* 2530d4 */
    . += 40;
    *(.text._ZNK12_GLOBAL__N_113PetariNrvLurk7executeEP5Spine)  /* 253178 */
    *(.text._ZN2MR13makeMtxRotateEPA4_fRKN9JGeometry5TVec3IfEE)  /* 2531f0 */
    . += 144;
    *(.text._ZN11FireBarBall10endClippedEv)  /* 2532c8 */
    . += 4;
    *(.text._ZNK9BrightObj4drawEv)  /* 2532d0 */
    *(.text._ZN2MR14isPlayerInBindEv)  /* 253300 */
    *(.text._ZNK10MarioActor19isEnableNerveChangeEv)  /* 253304 */
    . += 8;
    *(.text._ZN2MR33moveCoordAndTransToNearestRailPosEP9LiveActorRKN9JGeometry5TVec3IfEE)  /* 25333c */
    . += 12;
    *(.text._ZN10MarioState4procEm)  /* 253378 */
    . += 224;
    *(.text._ZNK19TrapezeRopeDrawInit8initDrawEv)  /* 2534fc */
    *(.text._ZNK20ParticleDrawExecutor6draw2DEv)  /* 253550 */
    . += 200;
    *(.text._ZN9RailRider4moveEv)  /* 253780 */
    . += 8;
    *(.text.hostFileClose)  /* 2537c8 */
    *(.text._ZN8JASTrackC2Ev)  /* 253820 */
    . += 4;
    *(.text._ZNK13NrvCameraInfo17CameraInfoNrvHide7executeEP5Spine)  /* 2538c0 */
    . += 8;
    *(.text._Z18nw4cChannelsUpdatev)  /* 2538ec */
    . += 300;
    *(.text._ZN7WoodBox7controlEv)  /* 253de4 */
    *(.text._ZNK21NrvTreasureBoxCracked25TreasureBoxCrackedNrvWait7executeEP5Spine)  /* 253df8 */
    *(.text._ZN7Rosetta17calcAndSetBaseMtxEv)  /* 253e00 */
    . += 4;
    *(.text._ZNK5Mario10isSwimmingEv)  /* 253e20 */
    *(.text._ZN7JGadget11getHashCodeEPKc)  /* 253e48 */
    *(.text._ZNK8JMapInfo12getValueTypeEPKc)  /* 253e7c */
    *(.text._ZN14ActorLightCtrl21resetCurrentLightInfoEv)  /* 253ef0 */
    . = ALIGN(8192);
    *(.text._ZN15DrawBufferGroup6activeEP9LiveActorl)  /* 254000 */
    *(.text._ZN6Kanina17calcAndSetBaseMtxEv)  /* 254050 */
    . += 384;
    *(.text._ZNK17NWC24MessengerSub9SendState4drawEv)  /* 254688 */
    . += 36;
    *(.text._ZN30FloaterFloatingForceTypeSpring5tryOnEv)  /* 254718 */
    . += 32;
    *(.text._ZN8BasaBasa22tryClippingAndResetPosEv)  /* 2547a8 */
    *(.text.logFlushThread)  /* 2548d0 */
    . += 28;
    *(.text._ZN2MR24endBindAndSpinDriverJumpEP9LiveActorRKN9JGeometry5TVec3IfEE)  /* 254930 */
    . += 4;
    *(.text._ZN13HipDropSwitch6exeOffEv)  /* 254978 */
    *(.text._ZN10JSUPtrList6removeEP10JSUPtrLink)  /* 254a80 */
    *(.text._ZN9PowerStar17requestPointLightEPK9LiveActorPK7NameObjl)  /* 254b18 */
    . += 76;
    *(.text._ZN5Syati7controlEv)  /* 254c1c */
    *(.text._ZN2MR16blendQuatUpFrontEPN9JGeometry6TQuat4IfEERKNS0_5TVec3IfEES7_ff)  /* 254c44 */
    . += 24;
    *(.text._ZN13CameraManGame14applyParameterEv)  /* 254c6c */
    *(.text._ZN16CameraFixedThere5resetEv)  /* 254e54 */
    . += 76;
    *(.text._ZN21LavaHomeSeesawRotator7tryStayEv)  /* 254ee4 */
    . += 8;
    *(.text._ZN2MR23checkPlayerSwingTriggerEv)  /* 255020 */
    . += 8;
    *(.text._ZN18CubeGravityCreator10getGravityEv)  /* 255038 */
    . += 4;
    *(.text._ZNK11MarioModule8getTransEv)  /* 255044 */
    . += 12;
    *(.text._ZNK4Rock11calcBaseMtxEPN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEE)  /* 255060 */
    . += 28;
    *(.text._ZN2MR14getBtkFrameMaxEPK9LiveActor)  /* 2552c4 */
    . += 8;
    *(.text._ZN11IconAButton6isOpenEv)  /* 2552e8 */
    . += 4;
    *(.text._ZN9J3DModelX12setDynamicDLEPhm)  /* 255300 */
    . += 12;
    *(.text._ZN8J3DModel19prepareShapePacketsEv)  /* 255320 */
    . += 32;
    *(.text._ZN10JASSeqCtrl4initEv)  /* 2553a0 */
    . += 28;
    *(.text.malloc)  /* 255400 */
    . += 36;
    *(.text._ZN13J3DTevBlock1612getTevKColorEm)  /* 255464 */
    . += 56;
    *(.text._ZN2MR10makeMtxTRSEPA4_fRKN9JGeometry5TVec3IfEES6_S6_)  /* 2554a8 */
    *(.text._ZL6mixJobRK6MixJob)  /* 2554d0 */
    . += 32;
    *(.text._ZN14CollisionParts6setMtxEv)  /* 255960 */
    . += 8;
    *(.text._ZNK15NrvAstroDomeSky19AstroDomeSkyNrvHide7executeEP5Spine)  /* 2559a8 */
    . += 24;
    *(.text._ZN16MultiEventCamera17endForceAtLandingEv)  /* 255a18 */
    *(.text.linearAlloc)  /* 255a78 */
    . += 36;
    *(.text._ZN2MR20isInitializeStateEndEv)  /* 255aa4 */
    . += 4;
    *(.text._ZN5Mario13fixWallingTopEv)  /* 255ac0 */
    . += 12;
    *(.text.__libc_cond_broadcast)  /* 255b98 */
    . += 4;
    *(.text._ZN14CameraDirector8calcPoseEv)  /* 255bc0 */
    . += 136;
    *(.text._ZN15CameraLocalUtil14tryCameraResetEv)  /* 255e84 */
    *(.text._ZN13OceanRingPipe8movementEv)  /* 255eb8 */
    . += 20;
    *(.text._ZNK18BaseMatrixFollower7isValidEv)  /* 255f2c */
    . = ALIGN(8192);
    *(.text._ZN8JMapInfo6attachEPKv)  /* 256000 */
    *(.text._ZN13GameDataConst16isPowerStarGreenEPKcl)  /* 256018 */
    *(.text._ZN12_GLOBAL__N_1L19makeMtxRotVecDegreeEPA4_fRKN9JGeometry5TVec3IfEES6_f)  /* 256024 */
    . += 40;
    *(.text._ZN21StorySequenceExecutor6updateEv)  /* 256120 */
    *(.text._ZNK17CameraTargetActor10getSideVecEv)  /* 256124 */
    *(.text._ZN8JAISeMgr6mixOutEv)  /* 25612c */
    *(.text.PSMTXMultVecSR)  /* 256160 */
    *(.text.hostVBlankCount)  /* 2561c4 */
    . += 24;
    *(.text._ZN15JPABaseParticle6init_cEP18JPAEmitterWorkDataPS_)  /* 2561ec */
    . += 24;
    *(.text._ZN12_GLOBAL__N_1L10findAroundEP16KCollisionServerRK4Fxyzff)  /* 256718 */
    *(.text._ZN12_GLOBAL__N_1L9findFirstERKN9JGeometry5TVec3IfEES4_PS2_P8Triangle)  /* 256994 */
    *(.text._ZNK21GameEventFlagAccessor17isTypeSpecialStarEv)  /* 25707c */
    . += 8;
    *(.text._ZN23SkeletalFishRailControl6getMtxEPN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEEf)  /* 25709c */
    . += 32;
    *(.text.__wrap__ZN13TurnJointCtrl19setCallBackFunctionEv)  /* 25728c */
    . += 12;
    *(.text._Z19rvl3DSGetJUTTexturePK10JUTTexture)  /* 2572e4 */
    . += 312;
    *(.text._ZN4nw4r3lyt4Pane16AddAnimationLinkEPNS0_13AnimationLinkE)  /* 257b0c */
    . += 4;
    *(.text._ZN17GameSceneFunction27isExecScenarioOpeningCameraEv)  /* 257b24 */
    . += 68;
    *(.text._ZN7Kinopio7exeJumpEv)  /* 257b80 */
    *(.text._ZN19CameraHeightArrange13arrangeHeightEv)  /* 257d08 */
    . += 20;
    *(.text._ZNK10CameraInfo4drawEv)  /* 257e50 */
    *(.text._ZNK13PlanetGravity11calcGravityEPN9JGeometry5TVec3IfEERKS2_)  /* 257e60 */
    . = ALIGN(8192);
    *(.text.__wrap__ZN26CollisionCategorizedKeeper15checkStrikeBallERKN9JGeometry5TVec3IfEEfbPK24CollisionPartsFilterBasePK18TriangleFilterBase)  /* 258000 */
    *(.text._ZN5Mario18fixWallingPositionEb)  /* 2582a0 */
    . += 12;
    *(.text.hostNw4cInit)  /* 258304 */
    . += 36;
    *(.text._ZN12_GLOBAL__N_1L13computeBoundsEPKhmmRNS_11GroupBoundsE)  /* 2585b0 */
    *(.text._ZN9Butterfly13updatePostureEv)  /* 2587c0 */
    . += 64;
    *(.text._ZN12EffectKeeper16deleteEmitterAllEv)  /* 258b68 */
    . += 12;
    *(.text._ZNK11WPadPointer13getHorizonVecEPN9JGeometry5TVec2IfEE)  /* 258ba0 */
    *(.text._ZN2MR18isActionContinuousEPK9LiveActor)  /* 258be0 */
    . += 4;
    *(.text._ZN11MarioModule11startPadVibEm)  /* 258c18 */
    . += 16;
    *(.text._ZN2MR13isGreaterStepEPK13NerveExecutorl)  /* 258c78 */
    *(.text._ZN17DummyDisplayModel7controlEv)  /* 258ca0 */
    . += 28;
    *(.text._ZN25GameSystemSceneController26checkRequestAndChangeSceneEv)  /* 258cec */
    *(.text.hostInputGet)  /* 258d34 */
    . += 84;
    *(.text._ZN9SnowFloor13calcCoverSnowERKN9JGeometry5TVec2IfEEf)  /* 258e54 */
    *(.text._ZN12ClipAreaDrop7exeWaitEv)  /* 258f8c */
    . += 24;
    *(.text._ZN11MarioAccess8isFlyingEv)  /* 259020 */
    . += 28;
    *(.text._ZN12_GLOBAL__N_1L15buildMaskStagesEP12HostGfxStagebm)  /* 259078 */
    . += 56;
    *(.text._ZN9LiveActor8setNerveEPK5Nerve)  /* 25916c */
    *(.text._ZN2MR10getRailPosEPK9LiveActor)  /* 259174 */
    . += 4;
    *(.text._ZN13J3DTevBlock1614getIndTevStageEm)  /* 259184 */
    . += 20;
    *(.text._ZNK21CaptureScreenDirector10getResTIMGEv)  /* 2591a4 */
    *(.text._ZN6JPA3DS10loadPosMtxEPA4_Kf)  /* 2591b0 */
    *(.text._ZNK11OceanSphere10drawSphereEbb)  /* 2591bc */
    . += 44;
    *(.text._Z13rvlIsLineFreeRKN9JGeometry5TVec3IfEES3_)  /* 259474 */
    *(.text._ZN8JumpHole7controlEv)  /* 2599d8 */
    . += 56;
    *(.text._ZN12TalkFunction15isTalkSystemEndEPK15TalkMessageCtrl)  /* 259a14 */
    . += 40;
    *(.text._ZNK14NrvLavaFloater13HostTypeFloat7executeEP5Spine)  /* 259a64 */
    *(.text._ZN16KCollisionServer11checkArea3DEP4FxyzS1_PP12KC_PrismDatam)  /* 259a6c */
    . += 16;
    *(.text._ZN6Kameck7controlEv)  /* 259eac */
    *(.text._ZN7JASCalc8imixcopyEPKsS1_Psm)  /* 259f14 */
    . = ALIGN(8192);
    *(.text._ZN16AudCameraWatcher8movementEv)  /* 25a000 */
    . += 8;
    *(.text._ZN12CameraFollow15arrangeLookDownEv)  /* 25a064 */
    *(.text._Z19rvlTevCompileCachedRK10RvlTevDescR13RvlTevProgramPKv)  /* 25a120 */
    . += 224;
    *(.text._ZNK17NrvGCaptureTarget21GCaptureTargetNrvWait7executeEP5Spine)  /* 25a2e8 */
    . += 84;
    *(.text.GX_DisplayTransfer)  /* 25a344 */
    . += 20;
    *(.text._ZL10knowsFloorPK5MarioRKN9JGeometry5TVec3IfEEf)  /* 25a3cc */
    *(.text._ZN9PlanetMap12startClippedEv)  /* 25a4e8 */
    *(.text._ZN2MR16getRailPointPos0ERK12JMapInfoIterPN9JGeometry5TVec3IfEE)  /* 25a518 */
    . += 12;
    *(.text._ZN12JASSeqParser11parseNoteOnEP8JASTrackh)  /* 25a6a0 */
    . += 20;
    *(.text._ZN10SwitchArea8movementEv)  /* 25a800 */
    . += 68;
    *(.text._ZN17SideSpikeMoveStep17calcAndSetBaseMtxEv)  /* 25a8f0 */
    . += 48;
    *(.text._ZNK18NrvSimpleEffectObj12HostTypeMove7executeEP5Spine)  /* 25a98c */
    *(.text._ZN18CameraParamChunkID12createCubeIDElt)  /* 25a994 */
    . += 8;
    *(.text._ZNK8Triangle14getPrevBaseMtxEv)  /* 25aa24 */
    *(.text._Z8rvlTouchRK12TriangleNearRKN9JGeometry5TVec3IfEEf)  /* 25aa30 */
    *(.text._ZN13EventFunction17isStartCometEventEPKc)  /* 25ac74 */
    *(.text._ZNK14NrvValveSwitch18ValveSwitchNrvWait7executeEP5Spine)  /* 25ac98 */
    *(.text._ZNK21NrvTrickRabbitFreeRun26TrickRabbitSnowNrvWaitSnow7executeEP5Spine)  /* 25aca0 */
    . += 52;
    *(.text._ZNK12AreaFormCube12calcWorldPosEPN9JGeometry5TVec3IfEE)  /* 25ad20 */
    . += 68;
    *(.text._ZNK12NrvItemBlock19ItemBlockNrvStandby7executeEP5Spine)  /* 25ae04 */
    . += 48;
    *(.text._ZN11CameraTower12calcIdealPosEv)  /* 25ae64 */
    *(.text._ZN2MR13getMaterialNoEP12J3DModelDataPKc)  /* 25b0a8 */
    . += 4;
    *(.text._ZN5Mario10actionMainEv.part.0)  /* 25b0c0 */
    *(.text._ZNK20NrvPhantomShipBridge12HostTypeWait7executeEP5Spine)  /* 25b280 */
    *(.text._ZN5Mario19checkBaseTransPointEv)  /* 25b284 */
    *(.text._ZN8TicoRail7controlEv)  /* 25b56c */
    . += 8;
    *(.text._ZN5Mario10playSoundJEPKcl)  /* 25b57c */
    . += 68;
    *(.text._ZN26CollisionCategorizedKeeper16checkStrikePointERKN9JGeometry5TVec3IfEEP7HitInfo)  /* 25b724 */
    *(.text._ZN2MR22turnVecToVecCosOnPlaneEPN9JGeometry5TVec3IfEERKS2_S5_S5_f)  /* 25b920 */
    . += 20;
    *(.text.hostInterruptTakePending)  /* 25ba60 */
    *(.text.hostSemaphoreSignal)  /* 25ba88 */
    *(.text.hostDebugTurbo)  /* 25ba90 */
    . += 52;
    *(.text._ZN16CameraFixedThere24copyStatusFromPrevCameraEv)  /* 25bafc */
    . += 32;
    *(.text._ZN2MR18calcPlayerJointMtxEPN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEEPKc)  /* 25bdcc */
    *(.text._ZN2MR22calcPlayerFaceStarePosEPN9JGeometry5TVec3IfEEPA4_fS5_)  /* 25be18 */
    . += 136;
    *(.text._ZN6TDDraw20beginDirectPrimitiveEmm)  /* 25bf08 */
    . = ALIGN(8192);
    *(.text._Z15rvlNativePacketP14J3DShapePacketPK14ActorLightInfob)  /* 25c000 */
    . = ALIGN(8192);
    *(.text.hostNw4cPrepare)  /* 25e000 */
    *(.text._ZN3rvl12formatStringIwEEjPT_jPKS1_St9__va_list)  /* 25e1a8 */
    . += 12;
    *(.text._ZN19NameObjCategoryList7executeEi)  /* 25e960 */
    *(.text._ZN11MarioAccess12isOffControlEv)  /* 25ea6c */
    *(.text._ZN6JPA3DS13setShapeStateEhhhbhb)  /* 25ea80 */
    . += 56;
    *(.text._ZN2MR17makeMtxUpFrontPosEPN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEERKNS0_5TVec3IfEESB_SB_)  /* 25eba0 */
    . += 4;
    *(.text._ZN14CollisionParts9updateMtxEv)  /* 25ebe0 */
    . += 16;
    *(.text._ZN13CollisionArea8movementEv)  /* 25ed6c */
    . += 20;
    *(.text._ZN10MarioActor16calcBaseFrontVecERKN9JGeometry5TVec3IfEE)  /* 25f004 */
    . += 8;
    *(.text._ZN2MR14isWaterPolygonEPK8Triangle)  /* 25f184 */
    . += 16;
    *(.text.C3D_TexDelete)  /* 25f1f8 */
    . += 20;
    *(.text._ZN2MR7getWPadEl)  /* 25f280 */
    *(.text._ZN13BrightObjBase9setResultERKNS_8CheckArgE)  /* 25f2a4 */
    . += 8;
    *(.text._ZNK17MoviePlayerSimple13isMovieActiveEv)  /* 25f36c */
    *(.text._ZN2MR25diffAngleSignedHorizontalERKN9JGeometry5TVec3IfEES4_S4_)  /* 25f3e4 */
    *(.text._ZN6JPA3DS9setArraysEPKhS1_m)  /* 25f4a8 */
    *(.text._ZNK15NrvTalkDirector19TalkDirectorNrvPrep7executeEP5Spine)  /* 25f518 */
    . += 8;
    *(.text._ZN2MR28isPowerStarRedInCurrentStageEl)  /* 25f528 */
    *(.text._ZN12_GLOBAL__N_1L17calcRailDirectionEPN9JGeometry5TVec3IfEEPK8RailPartf)  /* 25f548 */
    . += 44;
    *(.text._ZNK18CameraTargetHolder10isOnGroundEv)  /* 25f648 */
    . += 52;
    *(.text._ZNK16MapPartsFunction7getStepEv)  /* 25f730 */
    . += 8;
    *(.text._ZN13HitSensorInfo6updateEv)  /* 25f744 */
    *(.text._ZN9LiveActor12attackSensorEP9HitSensorS1_)  /* 25f8fc */
    *(.text._ZN2MR29getCurrentRailPointArg0NoInitEPK9LiveActorPl)  /* 25f900 */
    . += 40;
    *(.text.__syscall_cond_broadcast)  /* 25f93c */
    *(.text._ZN12JASSeqParser12parseNoteOffEP8JASTrackh)  /* 25f950 */
    . += 32;
    *(.text._ZN11RunawayTico9exeGuide0Ev)  /* 25f9c4 */
    . += 4;
    *(.text.C3D_BindProgram)  /* 25fb28 */
    . += 68;
    *(.text._ZN13J3DMtxBuffer212calcDrawMtx2EmRK3VecRA3_A4_KfP12J3DMtxBuffer)  /* 25fd00 */
    . += 12;
    *(.text._ZN2MR22getMapPartsArgStopTimeEPlPK9LiveActor)  /* 25fdd0 */
    . += 4;
    *(.text._ZN2MR18polarToCrossDegreeERKN9JGeometry5TVec3IfEEPS2_fff)  /* 25fde4 */
}
.rodata : {
    *(.rodata._ZN12_GLOBAL__N_1L11decodeImageEPKhmmmS1_mPmm)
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
    *(.rodata._ZTV15LayoutAnmPlayer)
    *(.rodata.hostVoiceFrame)
    *(.rodata._ZN9J3DTexMtx10calcTexMtxEPA4_Kf)
    *(.rodata._ZN21J3DTexGenBlockPatched4calcEPA4_Kf)
    *(.rodata._ZTV10XanimeCore)
    *(.rodata._ZNK15ParallelGravity12isInBoxRangeERKN9JGeometry5TVec3IfEEPf)
    *(.rodata._ZTV8J3DModel)
    *(.rodata._ZTV11J3DMaterial)
    *(.rodata._ZN6JPA3DS15setAlphaCompareE10_GXCompareh10_GXAlphaOpS0_h)
    *(.rodata._ZZN4nw4r3lyt6detail8DrawQuadERKNS_4math4VEC2ERKNS0_4SizeEhPA4_S4_PKNS_2ut5ColorEE7kCorner)
    *(.rodata._ZTV12AreaFormCube)
    *(.rodata._ZL5p_prj)
    *(.rodata._ZTV12FlashingCtrl)
    *(.rodata._ZTV19J3DTexGenBlockBasic)
    *(.rodata._ZZN12_GLOBAL__N_1L18drawShadowPolygonsERK15CollisionShadowbbE9kTriangle)
    *(.rodata.kSameRows)
    *(.rodata._ZTV12J3DJointTree)
    *(.rodata._ZNK14ActorLightCtrl9loadLightEv)
    *(.rodata._ZN14CollisionParts19calcCollidePositionEPN9JGeometry5TVec3IfEERK12KC_PrismDatah)
    *(.rodata._ZTV28MultiEmitterParticleCallBack)
    *(.rodata._ZTV15ParallelGravity)
    *(.rodata._ZTV15J3DMtxCalcNoAnmI28J3DMtxCalcCalcTransformBasic25J3DMtxCalcJ3DSysInitBasicE)
    *(.rodata._ZTV14JPAFieldVortex)
    *(.rodata._ZTV14JPAFieldNewton)
    *build/3ds/obj/src/Game/MapObj/SnowFloor.o(.rodata)
    *(.rodata._ZTVN4nw4r3lyt4PaneE)
    *(.rodata._ZTV13SwitchWatcher)
    *(.rodata._ZTV12MatColorCtrl)
    *(.rodata._ZTV17AudAnmSoundObject)
    *(.rodata._ZTV9StarPiece)
    *(.rodata._ZTVN4nw4r3lyt18AnimTransformBasicE)
    *(.rodata._ZTVN4nw4r3lyt7PictureE)
    *(.rodata._ZTVN4nw4r3lyt8MaterialE)
    *(.rodata._ZN2MR14orderRotateMtxEsRKN9JGeometry5TVec3IfEEPA4_f)
    *(.rodata.depthFmtSizes)
    *(.rodata.colorFmtSizes)
    *(.rodata._ZTV20MultiEmitterCallBack)
    *(.rodata._ZTV17AudDopplerAudibleILi4EE)
    *(.rodata._ZN12_GLOBAL__N_1L22kParticleConstantWhiteE)
    *(.rodata._ZTV13AudSeStrategy)
    *(.rodata._ZTV11AudAudienceILi4EE)
    *(.rodata._ZN14LayoutPaneCtrl16reflectFollowPosEv)
    *(.rodata._ZTV11IconAButton)
    *(.rodata._ZTV15J3DIndBlockFull)
    *(.rodata.kOrders.14)
    *(.rodata._ZTVN12NrvStarPiece19HostTypeNrvFloatingE)
    *(.rodata._ZTV21StopSceneDelayRequest)
    *(.rodata.gHostShowcase)
    *(.rodata._ZTVN22NrvAnimScaleController26AnimScaleControllerNrvStopE)
    *(.rodata._ZZN12ModelManager15findMovingFlagsEvE5flags)
    *(.rodata._ZZN11GXToCitro3D17destinationFactorEmE12kDestination)
    *(.rodata._ZZN11GXToCitro3D12sourceFactorEmE7kSource)
    *(.rodata._ZZN11GXToCitro3D9depthTestEmE6kDepth)
    *(.rodata._ZN6JAISeq17JAISeqMgr_mixOut_ERK14JASSoundParams16JAISoundActivity)
    *(.rodata._ZZN12_GLOBAL__N_1L10validImageEmmmmE12bitsPerPixel)
    *(.rodata._ZTV11PlantMember)
    *(.rodata._ZN12_GLOBAL__N_1L20kParticleSecondStageE)
    *(.rodata._ZTV10SwitchArea)
    *(.rodata._ZN13ViewGroupCtrl6updateEv)
    *(.rodata._ZTV14J3DPEBlockFull)
    *(.rodata._ZN12_GLOBAL__N_1L4p_dlE)
    *(.rodata._ZTVN7NrvCoin10CoinNrvFixE)
    *(.rodata._ZTVN2MR10FunctorV0MIP20ParticleCalcExecutorMS1_FvvEEE)
    *(.rodata._ZTV5JAISe)
    *(.rodata._ZTV9DeathArea)
    *(.rodata._ZTV14JPAFieldRandom)
    *(.rodata._ZN2MR13getAreaObjArgEPK7AreaObjl)
    *(.rodata._ZTV15JPAFieldGravity)
    *(.rodata._ZTV13SysInfoWindow)
    *(.rodata._ZTV7AreaObj)
    *(.rodata.kStrip)
    *(.rodata._ZTV11JPAFieldAir)
    *(.rodata._ZN12_GLOBAL__N_1L20kParticleColorStagesE)
    *(.rodata._ZTVN2MR10FunctorV0FE)
    *(.rodata._ZTVN4nw4r3lyt7TextBoxE)
    *(.rodata._ZTVN2MR10FunctorV0MIPK20ParticleDrawExecutorMS1_KFvvEEE)
    *(.rodata._ZTVN2MR10FunctorV0MIPK10MarioActorMS1_KFvvEEE)
    *(.rodata._ZTVN22NrvStarPointerGuidance18HostTypeNrvEndWaitE)
    *(.rodata._ZZL13countForPlaceRK16JPADynamicsBlockE6COUNTS)
    *(.rodata._ZTV4Coin)
    *(.rodata._ZTVN24NrvCounterLayoutAppearer28CounterLayoutAppearerNrvHideE)
    *(.rodata._ZN12_GLOBAL__N_1L5p_prjE)
    *(.rodata._ZN12_GLOBAL__N_1L7p_planeE)
    *(.rodata._ZTV10PartsModel)
    *(.rodata._ZTV8ModelObj)
    *(.rodata._ZTV14NameObjAdaptor)
    *(.rodata._ZTV17ElectricRailPoint)
    *(.rodata._ZNK10MarioActor15checkButtonTypeEtb)
    *(.rodata._ZTVN12NrvStarPiece15HostTypeNrvFallE)
    *(.rodata._ZTV15J3DMtxCalcNoAnmI27J3DMtxCalcCalcTransformMaya24J3DMtxCalcJ3DSysInitMayaE)
    *(.rodata._ZN12_GLOBAL__N_1L11p_directionE)
    *(.rodata._ZTV12PointGravity)
    *(.rodata._ZTV12JPAFieldDrag)
    *(.rodata._ZTV16TalkBalloonShort)
    *(.rodata._ZN11JPAResource7calcKeyEP18JPAEmitterWorkData)
    *(.rodata._ZTV17StarPointerLayout)
    *(.rodata._ZTVN16NrvCollapsePlane20CollapsePlaneNrvWaitE)
    *(.rodata._ZTV14SubMeterLayout)
    *(.rodata._ZN8JASTrack12sPitchEnvOscE)
    *(.rodata._ZN8JASTrack7sEnvOscE)
    *(.rodata._ZL12sDefaultAdsr)
    *(.rodata._ZZN20ImageEffectLocalUtil11drawTextureEP10JUTTexturellhNS_12ETexDrawTypeEE9kNoOffset)
    *build/3ds/obj/src/Game/Util/DrawUtil.o(.rodata)
    *(.rodata._ZNK15CollisionShadow4drawEv)
    *(.rodata._ZNK14ActorLightCtrl13getActorLightEv)
    *(.rodata._ZTVN19NrvStarPieceShooter15HostTypeNrvWaitE)
    *(.rodata._ZTV9J3DModelX)
    *(.rodata._ZTV11DiskGravity)
    *(.rodata._ZN12_GLOBAL__N_1L5p_rotE)
    *(.rodata._ZTV14SwingRopePoint)
    *(.rodata._ZTV17MapPartsRailMover)
    *(.rodata._ZTV14CubeCameraArea)
    *(.rodata._ZTV26CollisionCategorizedKeeper)
    *(.rodata._ZTV15AreaObjFollower)
    *(.rodata._ZTV12JPAFieldSpin)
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
    *(.rodata._ZTV18JPAFieldConvection)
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
    *(.rodata._ZTV16StarPointerPeekZ)
    *(.rodata._ZZN11GXToCitro3D9alphaTestEmE6kAlpha)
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
    *(.rodata._ZN5JAISe8prepare_Ev)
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
    *(.rodata._ZTV4Tico)
    *(.rodata._ZTV14J3DAnmColorKey)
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
    *(.rodata._ZTV16AudSeStrategyMgr)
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
    *build/3ds/obj/src/Game/Map/Flag.o(.rodata)
    *(.rodata._ZTV28BaseMatrixFollowTargetHolder)
    *(.rodata._ZTV26TextBoxRecursiveSetMessage)
    *(.rodata._ZN10MarioState4procEm)
    *(.rodata._ZTV7KoteBug)
    *(.rodata.nw4cTick)
    *(.rodata._ZTV4Flag)
    *(.rodata._ZTV16GlobalGravityObj)
    *(.rodata.dotab_stdnull)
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
    *(.rodata._ZN14AudSoundObject13limitVoiceOneE10JAISoundID)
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
    *(.rodata._ZTV17VolumeModelDrawer)
    *(.rodata._ZTV15WaterAreaHolder)
    *(.rodata._ZTV18JAUDisposerObject_I15JAUStdSoundInfoE)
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
    *(.rodata._ZTV27JAUSeqDataMgr_SeqCollection)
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
    *(.rodata.table.1)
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
    *(.rodata._ZN14ActorLightCtrl21resetCurrentLightInfoEv)
    *(.rodata._ZN14ActorLightCtrl5resetEv)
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
    *(.data.sNative)
    *(.data.sPersistentIndexDirtyLo)
    *(.data.sPersistentDirtyLo)
    *(.data.sBoundWindow)
    *(.data._ZN12_GLOBAL__N_1L7sSerialE)
    *(.data._ZN12_GLOBAL__N_1L11sDeltaAlphaE)
    *(.data.sKickCheckEvery)
    *(.data.sRunLock)
    *(.data._ZL19sCaptureImagesEpoch)
    *(.data._ZL11sNameTables)
    *(.data._ZN12_GLOBAL__N_1L15sDirectViewModeE)
    *(.data._ZN12_GLOBAL__N_1L4sPrmE)
    *(.data._ZN12_GLOBAL__N_1L13sPartsChangesE)
    *(.data._ZN9JASDriver10sSubFramesE)
    *(.data._ZL6jpa_dl)
    *(.data.sBoundLayout)
    *(.data._ZL12sOutputLevel)
    *(.data._ZN12_GLOBAL__N_1L8sFarPassE)
    *(.data.sDrawnAgainFirst)
    *(.data._ZZN9J3DTexMtx10calcTexMtxEPA4_KfE5qMtx2)
    *(.data._ZN12_GLOBAL__N_1L14sDirectScissorE)
    *(.data.sPerfDetail)
    *(.data._ZN6TDDraw12_GLOBAL__N_1L21sImmediateVertexColorE)
    *(.data._ZL7jpa_crd)
    *(.data._ZL13sGravityCount)
    *(.data._ZN12_GLOBAL__N_1L8sMeSoundE)
    *(.data._ZN9JASDriver8sDacRateE)
    *(.data._ZL6sLinks)
    *(.data.sGpuKick)
    *(.data._ZN12_GLOBAL__N_1L10sColorModeE)
    *(.data.sMerge)
    *(.data._ZN12NrvStarPiece19HostTypeNrvFloating9sInstanceE)
    *(.data._ZZN9J3DTexMtx10calcTexMtxEPA4_KfE4qMtx)
    *(.data._ZN22NrvAnimScaleController26AnimScaleControllerNrvStop9sInstanceE)
    *(.data._ZL9tmpmtx_ry)
    *(.data._ZN7NrvCoin10CoinNrvFix9sInstanceE)
    *(.data._ZN12_GLOBAL__N_1L10sAlphaHighE)
    *(.data.sLoopMs)
    *(.data.sFrameMs)
    *(.data._ZN22NrvStarPointerGuidance18HostTypeNrvEndWait9sInstanceE)
    *(.data._ZL9tmpmtx_rz)
    *(.data._ZL9tmpmtx_rx)
    *(.data.sEfbDoneFrame)
    *(.data._ZN24NrvCounterLayoutAppearer28CounterLayoutAppearerNrvHide9sInstanceE)
    *(.data._ZN12_GLOBAL__N_1L6jpa_dlE)
    *(.data._ZN12NrvStarPiece15HostTypeNrvFall9sInstanceE)
    *(.data._ZN16NrvCollapsePlane20CollapsePlaneNrvWait9sInstanceE)
    *(.data._ZN12_GLOBAL__N_1L8jpa_dl_xE)
    *(.data.sLastBeginVBlank)
    *(.data.framerateCounter)
    *(.data.framerate)
    *(.data.sClearColor)
    *(.data.sLastEfbReadFrame)
    *(.data._ZL14DSP_MIXERLEVEL)
    *(.data._ZN19NrvStarPieceShooter15HostTypeNrvWait9sInstanceE)
    *(.data.sUndrawnLoopMs)
    *(.data.sDrawnLoopMs)
    *(.data.sLogThreadRunning)
    *(.data.sConsoleLog)
    *(.data._ZN12NrvStarPiece19HostTypeNrvRailMove9sInstanceE)
    *(.data._ZZN9JASDriver9updateDSPEvE7history)
    *(.data._ZN7NrvFish13FishNrvWander9sInstanceE)
    *(.data._ZN14NrvAstroMapObj18AstroMapObjNrvDead9sInstanceE)
    *(.data._ZN20NrvMapPartsRailMover12HostTypeMove9sInstanceE)
    *(.data._ZN12NrvSpaceMine12HostTypeWait9sInstanceE)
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
    *(.data.sEfbCopyFrame)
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
    *(.data.__sglue)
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
    *(.data.sInstRandom)
    *(.data.sRandom)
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
    *(.bss.gMovedPartsOnly)
    *(.bss.gMarioAsks)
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
    *(.bss.C3D_BoolUnifsDirty)
    *(.bss.sLocPalette)
    *(.bss.sLoopLate)
    *(.bss.sLocTexMtx)
    *(.bss.sDrawOneInFour)
    *(.bss._ZN6J3DSys11mCurrentMtxE)
    *(.bss._ZN10J3DMtxCalc6mJointE)
    *(.bss.sLocMaterial)
    *(.bss.sLocClip)
    *(.bss.sLocSrtg)
    *(.bss.sLocLights)
    *build/3ds/obj/src/Game/Util/DirectDraw.o(.bss._ZN12_GLOBAL__N_1L17sDirectProjectionE)
    *(.bss._ZN12_GLOBAL__N_1L22sCameraContextOverrideE)
    *(.bss._ZN12_GLOBAL__N_1L16sFrameDrewModelsE)
    *(.bss._ZN12_GLOBAL__N_1L15sDirectAlphaRefE)
    *(.bss.sOnWorker)
    *(.bss.sLocTexPost)
    *(.bss._ZN12_GLOBAL__N_1L6sDeltaE)
    *(.bss.sSent)
    *(.bss.sVoiceCount)
    *(.bss._ZN12_GLOBAL__N_1L9sTexturesE)
    *(.bss._ZN12_GLOBAL__N_1L8mViewMtxE)
    *(.bss.sPendingIrqs)
    *(.bss._ZN6J3DSys9mCurrentSE)
    *(.bss._ZN12_GLOBAL__N_1L6sModelE)
    *(.bss._ZN12_GLOBAL__N_1L5sClipE)
    *(.bss._ZN12_GLOBAL__N_1L12sGlyphHeightE)
    *(.bss._ZN12_GLOBAL__N_1L11sGlyphWidthE)
    *(.bss._ZN12_GLOBAL__N_1L15sUploadKeyExactE)
    *(.bss._ZN12_GLOBAL__N_1L14sAlphaSplitRefE)
    *(.bss._ZN12_GLOBAL__N_1L10sGenTexMtxE)
    *(.bss._ZN10J3DMtxCalc10mMtxBufferE)
    *(.bss._ZN6J3DSys8mParentSE)
    *(.bss.sGxSkip)
    *(.bss._ZL9sIsUnseen)
    *(.bss.sLocNrmCofactor)
    *(.bss._ZN12_GLOBAL__N_1L8sUnitMapE)
    *(.bss._ZN12_GLOBAL__N_1L13sCaptureEpochE)
    *(.bss._ZN8J3DJoint15mCurrentMtxCalcE)
    *(.bss._ZN12_GLOBAL__N_1L4sFurE)
    *(.bss._ZN12_GLOBAL__N_1L11sClipSourceE)
    *(.bss._ZN12_GLOBAL__N_1L14sBegunMaterialE)
    *(.bss._ZN12_GLOBAL__N_1L13sPendingCountE)
    *(.bss._ZN12_GLOBAL__N_1L8sUnitRowE)
    *(.bss.sGpuFrameEndCount)
    *(.bss.gRvl3DSStillMaterials)
    *(.bss._ZN12_GLOBAL__N_1L10sUnitCoordE)
    *(.bss._ZN12_GLOBAL__N_1L8sUnitStqE)
    *(.bss._ZN12_GLOBAL__N_1L9sUnitAbc1E)
    *(.bss.__OSCurrentThread)
    *(.bss._ZN12_GLOBAL__N_1L12sLastTextureE)
    *(.bss._ZL9sMixReady)
    *(.bss._ZL14sMixStartTried)
    *(.bss._ZN12_GLOBAL__N_1L15sDirectDstAlphaE)
    *(.bss._ZN12_GLOBAL__N_1L7sModelsE)
    *(.bss._ZZN12_GLOBAL__N_1L9findModelEPK12J3DModelDataE5sLast)
    *(.bss._ZN12_GLOBAL__N_1L10sPassCountE)
    *(.bss._ZN12_GLOBAL__N_1L15sOverrideMatrixE)
    *(.bss.sFlushIndexHi)
    *(.bss.sFlushVertexHi)
    *(.bss.sTransformVersion)
    *(.bss.sOpsUnsignaled)
    *(.bss.sPersistentIndexDirtyHi)
    *(.bss.sPersistentDirtyHi)
    *(.bss.sWorkerOps)
    *(.bss._ZZN14WaterRender3DS6cameraEvE7sCamera)
    *(.bss.sKickHolds)
    *(.bss._ZN12_GLOBAL__N_1L15sBuiltTransformE)
    *(.bss._ZL12RunQueueBits)
    *(.bss._ZN12_GLOBAL__N_1L11sModelCountE)
    *(.bss._ZN12_GLOBAL__N_1L16sDirectDepthTestE)
    *(.bss._ZN12_GLOBAL__N_1L17sLastCaptureEpochE)
    *(.bss.sDrawCallsThisFrame)
    *(.bss._ZN12_GLOBAL__N_1L20sDirectBlendEquationE)
    *(.bss.sLocLit)
    *(.bss._ZL12RunQueueHint)
    *(.bss.sMode)
    *(.bss.sKickCheckCount)
    *(.bss._ZN12_GLOBAL__N_1L11sTextureUseE)
    *(.bss._ZN2MR11MutexHolderILi0EE6sMutexE)
    *(.bss._ZN12_GLOBAL__N_1L15sAlphaSplitFuncE)
    *(.bss._ZN12_GLOBAL__N_1L6sBatchE)
    *(.bss._ZL10Reschedule)
    *(.bss._ZN12_GLOBAL__N_1L21sPersistentBoundCountE)
    *(.bss._ZN12_GLOBAL__N_1L10sUploadKeyE)
    *(.bss._ZN12_GLOBAL__N_1L10sPositionsE)
    *(.bss._ZN12_GLOBAL__N_1L10sSnapshotsE)
    *(.bss._ZN12_GLOBAL__N_1L7sPosMtxE)
    *(.bss.sNativeDrawsThisFrame)
    *(.bss.sTransientUsed)
    *(.bss._ZN12_GLOBAL__N_1L8sNextJobE)
    *(.bss._ZN12_GLOBAL__N_1L10sDrawsSentE)
    *(.bss._ZN12_GLOBAL__N_1L8sAppliedE)
    *(.bss.sSubmitCalls)
    *(.bss._ZN12_GLOBAL__N_1L13sLeftOutCountE)
    *(.bss.C3D_BoolUnifs)
    *(.bss._ZL12sHaveCommand)
    *(.bss.sIndexCount)
    *(.bss.sSubmitBinds)
    *(.bss._ZN12_GLOBAL__N_1L12sLeftOutNextE)
    *(.bss._ZN12_GLOBAL__N_1L11sGlyphCountE)
    *(.bss._ZL8sChanges)
    *(.bss._ZN12_GLOBAL__N_1L19sSubmittedTrianglesE)
    *(.bss._ZN12_GLOBAL__N_1L11sAlphaKnownE)
    *(.bss._ZN12_GLOBAL__N_1L16sShapeStateKnownE)
    *(.bss._ZN12_GLOBAL__N_1L7sMeHeldE)
    *(.bss.sStartPending)
    *(.bss._ZN12_GLOBAL__N_1L10sTexCoordsE)
    *(.bss._ZN12_GLOBAL__N_1L10sSubLookedE)
    *(.bss._ZN12_GLOBAL__N_1L10sPrimitiveE)
    *(.bss._ZL18sGravityPlacesBusy)
    *(.bss._ZN12_GLOBAL__N_1L12sLoadedLightE)
    *(.bss._ZN6TDDraw12_GLOBAL__N_1L15sImmediateCountE)
    *(.bss.sCpuClip)
    *(.bss.gRvl3DSViewJointOf)
    *(.bss.C3D_IVUnifDirty)
    *(.bss._ZL13sReplyPending)
    *(.bss._ZN12_GLOBAL__N_1L11sBatchCountE)
    *(.bss.sIndicesPublished)
    *(.bss.sTransientPublished)
    *(.bss.sVariant)
    *(.bss._ZN12_GLOBAL__N_1L10sLoneShapeE)
    *(.bss._ZN12_GLOBAL__N_1L7sTexGenE)
    *(.bss.sWorkerQuit)
    *(.bss.sBoundSwap)
    *(.bss._ZN12_GLOBAL__N_1L16sBatchIndexCountE)
    *(.bss._ZN12_GLOBAL__N_1L11sClipSerialE)
    *(.bss._ZN12_GLOBAL__N_1L12sBatchUploadE)
    *(.bss.sDrawnList)
    *(.bss.sStencilAmbient)
    *(.bss._ZN12_GLOBAL__N_1L4sMatE)
    *(.bss._ZN12_GLOBAL__N_1L9sIndirectE)
    *(.bss._ZN12_GLOBAL__N_1L7sSecondE)
    *(.bss.sArenaFrame)
    *(.bss.sBufferBase)
    *(.bss._ZN12_GLOBAL__N_1L13sSubFrameMadeE)
    *(.bss.sHead)
    *(.bss.sStencilApplied)
    *(.bss._ZN12_GLOBAL__N_1L11sPointLightE)
    *(.bss.sTail)
    *(.bss._ZN12_GLOBAL__N_1L11sGlyphImageE)
    *(.bss._ZN12_GLOBAL__N_1L10sGlyphModeE)
    *(.bss._ZN12_GLOBAL__N_1L12sGlyphFormatE)
    *(.bss._ZN12_GLOBAL__N_1L9sGlyphMinE)
    *(.bss._ZN12_GLOBAL__N_1L9sGlyphMaxE)
    *(.bss.sOpsReady)
    *(.bss._ZN12_GLOBAL__N_1L15sTexMtxOverrideE)
    *build/3ds/obj/platform/3ds/host/audio.o(.bss.sReady)
    *(.bss._ZL18sCaptureImageCount)
    *(.bss._ZN12_GLOBAL__N_1L25sPreviousTransformVersionE)
    *(.bss._ZN12_GLOBAL__N_1L12sRippleCountE)
    *(.bss._ZL15sStillMaterials)
    *(.bss._ZN12_GLOBAL__N_1L6sFrameE)
    *(.bss._ZN14JASAudioThread10snIntCountE)
    *(.bss._ZN9AudSystem7msBasicE)
    *(.bss._ZN12_GLOBAL__N_1L13sTicksBatchesE)
    *(.bss._ZL10sViewJoint)
    *(.bss._ZN12_GLOBAL__N_1L12sIndirectMtxE)
    *(.bss.sTimeInitialized)
    *(.bss.sEngineLock)
    *(.bss.sVBlankCount)
    *build/3ds/obj/platform/3ds/host/gpu_commands.o(.bss.sConstants)
    *(.bss.sStartsDone)
    *(.bss.sStartsAsked)
    *(.bss._ZN12_GLOBAL__N_1L14sTicksVerticesE)
    *(.bss.sBlackScreen)
    *(.bss.sHeld)
    *build/3ds/obj/platform/3ds/host/stream.o(.bss.sLock)
    *(.bss._ZL12lbl_806B75B9)
    *(.bss._ZL16DspRunningStatus)
    *(.bss.inSafeTransfer)
    *(.bss._ZL10sJobsMixed)
    *(.bss._ZL11sJobsQueued)
    *(.bss._ZZN12TalkDirector7requestEP15TalkMessageCtrlbE5sTurn)
    *(.bss._ZN12_GLOBAL__N_1L16sModeDeltasReadyE)
    *(.bss._ZN8JUTVideo8sManagerE)
    *(.bss._ZZN6JPA3DS15setAlphaCompareE10_GXCompareh10_GXAlphaOpS0_hE4sRef)
    *(.bss._ZZN6JPA3DS15setAlphaCompareE10_GXCompareh10_GXAlphaOpS0_hE5sFunc)
    *(.bss._ZZN6JPA3DS15setAlphaCompareE10_GXCompareh10_GXAlphaOpS0_hE5sRef1)
    *(.bss._ZZN6JPA3DS15setAlphaCompareE10_GXCompareh10_GXAlphaOpS0_hE5sRef0)
    *build/3ds/obj/platform/3ds/gx/particle.o(.bss._ZN12_GLOBAL__N_1L11sStripCountE)
    *(.bss._ZN12_GLOBAL__N_1L14sDirectStencilE)
    *(.bss.sDebugTraceSequence)
    *(.bss.gRvl3DSSkipLayoutMtx)
    *(.bss.gMarioSkinPending3DS)
    *(.bss._ZN12_GLOBAL__N_1L11sIsDisabledE)
    *(.bss._ZL16sFloorPending3DS)
    *(.bss.sDirectCalls)
    *(.bss._ZN12_GLOBAL__N_1L4sEnvE)
    *(.bss._ZN12_GLOBAL__N_1L10sStatQuadsE)
    *(.bss.sLocLightLoop)
    *(.bss._ZL7sOutput)
    *(.bss._ZL8sRunning)
    *(.bss._ZN17JASGlobalInstanceI13JAUSoundTableE9sInstanceE)
    *(.bss.sDirectTicks)
    *(.bss._ZL10sMailCount)
    *(.bss._ZN12_GLOBAL__N_1L11sAppliedRefE)
    *(.bss._ZN12_GLOBAL__N_1L12sAppliedFuncE)
    *(.bss._ZN12_GLOBAL__N_1L24sDirectFillScreenStencilE)
    *(.bss._ZN12_GLOBAL__N_1L27sDirectFillScreenAlphaBlendE)
    *(.bss._ZL10sMailsLeft)
    *(.bss.sIndices)
    *(.bss.sLocHasLights)
    *(.bss._ZN12_GLOBAL__N_1L7sShapesE)
    *(.bss._ZN12_GLOBAL__N_1L17sSkinVertexBufferE)
    *(.bss.sJ3dSkip)
    *(.bss.sPendingIndexCount)
    *(.bss._ZL12sEffectNames)
    *(.bss.sSubframe)
    *(.bss._ZN12_GLOBAL__N_1L8sPendingE)
    *build/3ds/obj/platform/3ds/host/stream.o(.bss.sQuit)
    *build/3ds/obj/platform/3ds/host/stream.o(.bss.sReady)
    *(.bss.sNoteMailNew)
    *(.bss._ZL9sMixOwner)
    *(.bss.sLocTexFinal)
    *(.bss.sDrawNextFrame)
    *(.bss.sNativeBudgetReported)
    *(.bss.sStallReported)
    *(.bss.sPendingFirstIndex)
    *(.bss._ZN6JPA3DS6sSidesE)
    *(.bss.sTurboArmed)
    *(.bss.sIrqEvent)
    *(.bss.sDirectRecordTicks)
    *(.bss.sPlayed)
    *(.bss.sTurbo)
    *(.bss.sWorkerBusyTicks)
    *(.bss._ZN18JPAResourceManager14sLoadedTextureE)
    *(.bss._ZL6sReply)
    *(.bss._ZN12_GLOBAL__N_1L14sBatchTexturesE)
    *(.bss._ZN12_GLOBAL__N_1L15sBatchedPacketsE)
    *(.bss.sIndexBufferSize)
    *(.bss._ZN8J3DShape13sOldVcdVatCmdE)
    *(.bss.sBegunVBlank)
    *(.bss.isTopStereo)
    *(.bss.needSwapBot)
    *(.bss.needSwapTop)
    *(.bss.measureGpuTime)
    *(.bss._ZL11sStarBitKey)
    *(.bss._ZL13sPointerShown)
    *(.bss.sOwnsTop)
    *(.bss.sStarted)
    *build/3ds/obj/platform/3ds/host/stream.o(.bss.sWake)
    *(.bss.inFrame)
    *(.bss._ZN12_GLOBAL__N_1L16sDebugFramePhaseE)
    *(.bss._ZN12_GLOBAL__N_1L5sLensE)
    *(.bss.sArena)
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
    *(.bss._ZN17JASGlobalInstanceI12JAUSoundInfoE9sInstanceE)
    *(.bss._ZL8sCommand)
    *(.bss._ZL17sNextGravityPlace)
    *(.bss._ZN12_GLOBAL__N_1L11sBatchDrawsE)
    *(.bss._ZL9sMixTicks)
    *(.bss._ZL13sMixSemaphore)
    *(.bss._ZL10sFrameNext)
    *(.bss._ZZN8JASTrack5TList7seqMainEvE10sSubFrames)
    *(.bss._ZZN9JASDriver9updateDSPEvE8old_time)
    *(.bss._ZN9JASDriver16sSubFrameCounterE)
    *(.bss._ZN6JASDsp6CH_BUFE)
    *(.bss.sPendingAny)
    *(.bss.sLinked)
    *(.bss.sAccel)
    *(.bss.sCstick)
    *(.bss._ZN12_GLOBAL__N_1L13sSubTrianglesE)
    *(.bss._ZN12_GLOBAL__N_1L10gAcosTableE)
    *(.bss.sProjectionTexture.15)
    *(.bss.sBlankTexture)
    *(.bss._ZN12_GLOBAL__N_1L10sLastEntryE)
    *(.bss.sBaseTick)
    *(.bss.sBaseTime)
    *(.bss._ZN12_GLOBAL__N_1L11sStatCulledE)
    *(.bss.sStarter)
    *(.bss.sDrawPartRuns)
    *(.bss.gJPAUndrawnGroups)
    *(.bss.gRvl3DSAreaChanges)
    *(.bss._ZN12_GLOBAL__N_1L7sTexMtxE)
    *(.bss._ZZN6JPA3DS15setAlphaCompareE10_GXCompareh10_GXAlphaOpS0_hE6sKnown)
    *(.bss._ZN12_GLOBAL__N_1L12sHandoffTickE)
    *(.bss.sLastTransient)
    *(.bss._ZN12_GLOBAL__N_1L12sEarlyCulledE)
    *(.bss.sStartsReady)
    *build/3ds/obj/platform/3ds/host/nw4c_io.o(.bss.sLock)
    *(.bss._ZN12_GLOBAL__N_1L13sVisibleDrawsE)
    *(.bss._ZN12_GLOBAL__N_1L17sRippleIndexCountE)
    *(.bss._ZN12_GLOBAL__N_1L10sFadeCountE)
    *(.bss._ZN12_GLOBAL__N_1L11sTextureMapE)
    *(.bss.sLastKickTick)
    *(.bss.sLastIndices)
    *(.bss.sLocDivide)
    *(.bss._ZN12_GLOBAL__N_1L11sPhaseStartE)
    *(.bss.sKickTicks)
    *(.bss._ZL15sFrameSubframes)
    *(.bss._ZL11sFrameLevel)
    *(.bss._ZL11sFrameRight)
    *(.bss._ZL10sFrameLeft)
    *(.bss._ZN17JASGlobalInstanceI14JASAudioThreadE9sInstanceE)
    *(.bss.sTarget)
    *(.bss.sFrameNumber)
    *(.bss._ZN12_GLOBAL__N_1L10sAlphaModeE)
    *(.bss._ZN12_GLOBAL__N_1L11sTicksWholeE)
    *(.bss._ZN12_GLOBAL__N_1L11sSessionEndE)
    *(.bss._ZL13sRetraceCount)
    *(.bss._ZN12_GLOBAL__N_1L11sFarPacketsE)
    *(.bss.sFrames)
    *(.bss.sPlayedPart)
    *(.bss.sDirectUsed)
    *(.bss._ZL5sTask)
    *build/3ds/obj/platform/3ds/snd/JASAramStream.o(.bss._ZN12_GLOBAL__N_1L5sLiveE)
    *(.bss._ZN10JASChannel20sBankDisposeListSizeE)
    *(.bss._ZN6JASDsp6FX_BUFE)
    *(.bss._ZN12_GLOBAL__N_1L24sReadyGameCapturePendingE)
    *(.bss._ZN12_GLOBAL__N_1L22sInitialCapturePendingE)
    *(.bss.gRvl3DSPictureBookOpen)
    *(.bss.sFinishAsked)
    *(.bss.sAttrWhole)
    *(.bss._ZN12_GLOBAL__N_1L14sStatHostDrawsE)
    *(.bss._ZN12_GLOBAL__N_1L12sStatBatchesE)
    *(.bss._ZN12_GLOBAL__N_1L12sTicksRecordE)
    *(.bss._ZN12_GLOBAL__N_1L10sTicksHostE)
    *(.bss._ZN12_GLOBAL__N_1L11sTicksSetupE)
    *(.bss._ZN17JASGlobalInstanceI8JAISeMgrE9sInstanceE)
    *(.bss._ZN9JASDriver17sDspDacReadBufferE)
    *(.bss.sLocVtxMtx)
    *(.bss._ZN18AudSingletonHolderI21AudSoundNameConverterE9sInstanceE)
    *(.bss._ZN12_GLOBAL__N_1L13sSessionStartE)
    *(.bss.sIdleTicks)
    *(.bss._ZN9JASDriver18sDspDacWriteBufferE)
    *(.bss.sEfbReads)
    *(.bss._ZN14CubeCameraArea13sCubeCategoryE)
    *(.bss._ZN6JASLfo11sFreeRunLfoE)
    *(.bss._ZN12_GLOBAL__N_1L12sOwnerColorsE)
    *(.bss._ZN15SingletonHolderI30GameSystemResetAndPowerProcessE9sInstanceE)
    *build/3ds/obj/src/JSystem/JParticle/JPAEmitterManager.o(.bss._ZN12_GLOBAL__N_1L17sDirectProjectionE)
    *(.bss._ZN6TDDraw12_GLOBAL__N_1L16sIsKeepingStripsE)
    *(.bss._ZZ18rvlNativeFarPacketP14J3DShapePacketPK14ActorLightInfoE10sFarMatrix)
    *(.bss._ZL14sCaptureImages)
    *(.bss.nw4cTrace)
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
    *(.bss._ZN6TDDraw12_GLOBAL__N_1L17sImmediateCombineE)
    *(.bss._ZN12_GLOBAL__N_1L9sClipJobsE)
    *(.bss._ZN12_GLOBAL__N_1L11sShapeStateE)
    *(.bss.__hndl_lock)
    *(.bss.sDrawnFrame)
    *(.bss._ZL6sTexts)
    *(.bss.sEfbCopy)
    *(.bss._ZZ14rvl3DSEndFramevE11sFrameCount)
    *(.bss._ZZN12_GLOBAL__N_1L11waitForTickEmtE9nextCount)
    *(.bss._ZN8JUTVideo14sVideoLastTickE)
    *(.bss._ZN12_GLOBAL__N_1L16sViewportScissorE)
    *(.bss.sLocNormalize)
    *(.bss.sJobKeptUsed)
    *(.bss.sQueued)
    *(.bss._ZL7sLength)
    *(.bss._ZL6sStart)
    *(.bss._ZN9JASDriver12lastRspMadepE)
    *(.bss._ZN9JASDriver10sDspStatusE)
    *build/3ds/obj/platform/3ds/host/nw4c_io.o(.bss.sArchive)
    *(.bss._ZZL13isCeilingFreePK5MarioE7sIsFree)
    *(.bss.sJobTransientUsed)
    *(.bss._ZZN6JPA3DS15setAlphaCompareE10_GXCompareh10_GXAlphaOpS0_hE5sHigh)
    *(.bss._ZZN6JPA3DS15setAlphaCompareE10_GXCompareh10_GXAlphaOpS0_hE6sComp0)
    *(.bss.sWaves)
    *(.bss.sUndrawnLoops)
    *(.bss.sJobIndexFlushed)
    *(.bss._ZN12_GLOBAL__N_1L13sSwappedDrawsE)
    *(.bss._ZL7sPlaces)
    *(.bss._ZZN6JPA3DS15setAlphaCompareE10_GXCompareh10_GXAlphaOpS0_hE3sOp)
    *(.bss._ZZN6JPA3DS15setAlphaCompareE10_GXCompareh10_GXAlphaOpS0_hE6sComp1)
    *(.bss._ZN12_GLOBAL__N_1L12sAppliedHighE)
    *(.bss.sJobTransientFlushed)
    *(.bss._ZN10JASPortCmd16sCommandListStayE)
    *(.bss._ZN10JASPortCmd16sCommandListOnceE)
    *(.bss._ZN6TDDraw12_GLOBAL__N_1L17sImmediateTextureE)
    *(.bss.sLogLock)
    *(.bss._ZN4nw4r3lyt6detailL15sNativeMaterialE)
    *(.bss._ZN12_GLOBAL__N_1L9sSubFrameE)
    *(.bss._ZN8JASTrack10sTrackListE)
    *(.bss._ZN12_GLOBAL__N_1L19sViewportProjectionE)
    *(.bss._ZN6TDDraw12_GLOBAL__N_1L19sImmediatePrimitiveE)
    *(.bss._ZZNK10MarioActor14drawSilhouetteEvE9sIsBehind)
    *(.bss.sPlayerSerial)
    *(.bss.sPacingLate)
    *(.bss.sPacingDrawn)
    *(.bss.sPacingLoops)
    *(.bss.sJobKeptFull)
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
    *(.bss.sGpuWaitTicks)
    *(.bss._ZZL9logMixingmE7sFrames)
    *(.bss.sDump)
    *(.bss.sFiles)
    *(.bss.sSlots)
    *(.bss._ZL6sMails)
    *(.bss._ZN8JASProbe11sProbeTableE)
    *(.bss.sJobKeptFlushed)
    *(.bss._ZZNK10MarioActor14drawSilhouetteEvE5sTurn)
    *(.bss.sFrameOps)
    *(.bss._ZN12_GLOBAL__N_1L9sFarDrawnE)
    *(.bss._ZL5sPose)
    *(.bss.sAttrCompact)
    *(.bss._ZN12_GLOBAL__N_1L11sPhaseTicksE)
    *(.bss.__malloc_recursive_mutex)
    *(.bss.sPendingDeleteCount)
    *(.bss._ZN4nw4r2ut10CharWriter15mLoadingTextureE)
    *(.bss.sLastFrameEndTick)
    *(.bss.sIndicesFrom)
    *(.bss.sTransientFrom)
    *(.bss.sStartEnds)
    *(.bss.sDroppedDrawsThisFrame)
    *build/3ds/obj/platform/3ds/host/nw4c_io.o(.bss.sReady)
    *(.bss._ZL6sSteps)
    *(.bss._ZN17JASGlobalInstanceI15JAISoundStarterE9sInstanceE)
    *(.bss.gIsLuigi)
    *(.bss._ZN12_GLOBAL__N_1L10sNextBatchE)
    *(.bss._ZN12_GLOBAL__N_1L12sCulledDrawsE)
    *(.bss._ZN12_GLOBAL__N_1L12sStatRippledE)
    *(.bss._ZN12_GLOBAL__N_1L11sRippleUsedE)
    *(.bss.gpuTime)
    *(.bss.C3D_IVUnif)
    *(.bss.sLogLength)
    *(.bss._ZZL13isCeilingFreePK5MarioE5sStep)
    *(.bss._ZZL13isCeilingFreePK5MarioE9sPosition)
    *(.bss._ZL13sWritesNumber)
    *(.bss._ZZL13isCeilingFreePK5MarioE5sDown)
    *(.bss._ZN12_GLOBAL__N_1L17sUploadCacheBytesE)
    *(.bss._ZN12_GLOBAL__N_1L22sDirectFillScreenColorE)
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
    *(.bss._ZL9sCallback)
    *(.bss._ZN9JASDriver14extMixCallbackE)
    *(.bss._ZN9JASDriver15dacCallbackFuncE)
    *(.bss._ZN9JASDriver15sDspDacCallbackE)
    *(.bss._ZN12_GLOBAL__N_1L11sUploadIdleE)
    *(.bss.sSoundWaves)
    *(.bss.cpuTime)
    *(.bss._ZN10JASChannel16sBankDisposeMsgQE)
    *(.bss._ZN12_GLOBAL__N_1L12sDecorHiddenE)
    *(.bss.sEfbCopySize)
    *(.bss._ZGVZL13isCeilingFreePK5MarioE5sDown)
    *(.bss._ZGVZL13isCeilingFreePK5MarioE9sPosition)
    *(.bss._ZN12_GLOBAL__N_1L12sRippleFrameE)
    *(.bss._ZN12_GLOBAL__N_1L9sSubDrawsE)
    *(.bss._ZN12_GLOBAL__N_1L13sPassOwnUnitsE)
    *(.bss._ZN12_GLOBAL__N_1L13sIndirectRowsE)
    *(.bss._ZN12_GLOBAL__N_1L10sClipTicksE)
    *(.bss._ZN12_GLOBAL__N_1L15sSubSubmitTicksE)
    *(.bss._ZN12_GLOBAL__N_1L8sSubMadeE)
    *(.bss.sToVideoCount)
    *(.bss.sLogWrites)
    *(.bss.sLogTicks)
    *(.bss._ZN12_GLOBAL__N_1L11sGridWindowE)
    *(.bss._ZN12_GLOBAL__N_1L13sFlushReasonsE)
    *(.bss._ZN12_GLOBAL__N_1L6sColorE)
    *(.bss.sNoWaves)
    *(.bss._ZN32JASPoolAllocObject_MultiThreadedI8JASTrackE8memPool_E)
    *(.bss._ZN12_GLOBAL__N_1L11sLastVBlankE)
    *(.bss._ZN2MRL10mDrawTimerE)
    *(.bss.gRvl3DSLodShown)
    *(.bss.mShadowVec)
    *build/3ds/obj/platform/3ds/host/nw4c/nw4c_seq.o(.bss.sArchive)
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
    *(.bss._ZN12_GLOBAL__N_1L9sPassIdleE)
    *build/3ds/obj/platform/3ds/host/bcsar.o(.bss.sArchive)
    *(.bss._ZN12_GLOBAL__N_1L9sCellSizeE)
    *(.bss._ZN6TDDraw12_GLOBAL__N_1L17sImmediateHandlesE)
    *(.bss.sLogFilling)
    *(.bss.sLogFile)
    *(.bss.sLogCardLock)
    *(.bss._ZN12_GLOBAL__N_1L15sSubWholePassesE)
    *(.bss._ZN12_GLOBAL__N_1L13sSubLoopTicksE)
    *(.bss._ZN12_GLOBAL__N_1L14sSubSetupTicksE)
    *(.bss._ZL9audiotask)
    *(.bss._ZN18JASPoolAllocObjectI13AudSeStrategyE8memPool_E)
    *(.bss._ZN18JASPoolAllocObjectI17AudDopplerAudibleILi4EEE8memPool_E)
    *(.bss._ZN18JASPoolAllocObjectI5JAISeE8memPool_E)
    *(.bss.sSlotSilence)
    *(.bss.sSlotData)
    *(.bss._ZN12_GLOBAL__N_1L9sStampNowE)
    *(.bss._ZN12_GLOBAL__N_1L13sPassChannelsE)
    *(.bss._ZN12_GLOBAL__N_1L10sSubReusedE)
    *(.bss._ZN12_GLOBAL__N_1L9sBentMeshE)
    *(.bss._ZN12_GLOBAL__N_1L14sBloomSyncStepE)
    *build/3ds/obj/src/Game/MapObj/ItemBlock.o(.bss._ZN12_GLOBAL__N_1L11hPointLightE)
    *(.bss._ZN12_GLOBAL__N_1L14sMatrixReportsE)
    *(.bss._ZN17JASGlobalInstanceI12JAISoundInfoE9sInstanceE)
    *(.bss.gGXProfile)
    *(.bss.sTevSeen)
    *(.bss.sWaveBytes)
    *build/3ds/obj/src/Game/Ride/Trapeze.o(.bss._ZN12_GLOBAL__N_1L12sColorMinusXE)
    *build/3ds/obj/src/Game/Ride/Trapeze.o(.bss._ZN12_GLOBAL__N_1L11sColorPlusXE)
    *build/3ds/obj/src/Game/Ride/Trapeze.o(.bss._ZN12_GLOBAL__N_1L11sColorPlusZE)
    *(.bss._ZN12_GLOBAL__N_1L10sSubCopiedE)
    *build/3ds/obj/platform/3ds/host/nw4c_io.o(.bss.sFile)
    *(.bss.sLoads)
    *(.bss._ZN12_GLOBAL__N_1L16sListsGenerationE)
    *(.bss._ZN12_GLOBAL__N_1L10sCornerMapE)
    *(.bss._ZN12_GLOBAL__N_1L8sLeftOutE)
    *(.bss._ZN6TDDraw12_GLOBAL__N_1L16sImmediateStagesE)
    *(.bss.sLastTime.5)
    *(.bss.sSerial)
    *(.bss._ZN15DrawSyncManager9sInstanceE)
    *(.bss._ZN12_GLOBAL__N_1L11cSpdRotateYE)
    *(.bss._ZN12_GLOBAL__N_1L11sThanksDataE)
    *(.bss.__pthread_once_lock)
    *(.bss._ZZN12_GLOBAL__N_1L8cutoffOfEPK8JASTrackE5sLast)
    *(.bss.sWaveQueueTail)
    *(.bss.sWaveQueueHead)
    *build/3ds/obj/src/Game/Ride/Creeper.o(.bss._ZN12_GLOBAL__N_1L12sColorMinusXE)
    *build/3ds/obj/src/Game/Ride/Creeper.o(.bss._ZN12_GLOBAL__N_1L11sColorPlusXE)
    *build/3ds/obj/src/Game/Ride/Creeper.o(.bss._ZN12_GLOBAL__N_1L11sColorPlusZE)
    *(.bss.sInOrder)
    *(.bss.sPackTried)
    *(.bss._ZN12_GLOBAL__N_1L19sCaptureDeltasReadyE)
    *(.bss._ZN12_GLOBAL__N_1L11sShapeColorE)
    *(.bss._ZN12_GLOBAL__N_1L18sOceanSphereListedE)
    *(.bss._ZN4nw4r3lyt4Pane8typeInfoE)
    *(.bss.sWaveBudget)
    *(.bss._ZN12_GLOBAL__N_1L16sPassCaptureMaskE)
    *build/3ds/obj/src/Game/Camera/CameraFollow.o(.bss._ZN12_GLOBAL__N_1L14sRoundIntervalE)
    *build/3ds/obj/src/Game/Camera/CameraTower.o(.bss._ZN12_GLOBAL__N_1L14sRoundIntervalE)
    *(.bss._ZN10JASSeqCtrl14sDefaultParserE)
    *(.bss._ZN12_GLOBAL__N_1L8sDecodesE)
    *(.bss.sKeepFrom)
    *(.bss._ZN12_GLOBAL__N_1L12sPassRecordsE)
    *(.bss._ZN12_GLOBAL__N_1L12sDecodeTicksE)
    *(.bss._ZL6sSlope)
    *(.bss._ZN15SingletonHolderI26GameEventFlagTableInstanceE9sInstanceE)
    *(.bss.sExtrasCount)
    *(.bss.sExtras)
    *(.bss.sDropReasons)
    *(.bss.sFileBytes)
    *(.bss._ZN12_GLOBAL__N_1L7sCornerE)
    *(.bss._ZN12_GLOBAL__N_1L8sDrawVecE)
    *build/3ds/obj/platform/3ds/host/nw4c_io.o(.bss.sWake)
    *(.bss._ZN12_GLOBAL__N_1L10fake_mutexE)
    *(.bss.sShotRequested)
    *(.bss.sShotNextFrame)
    *(.bss.sQueueTail)
    *(.bss.sQueueHead)
    *build/3ds/obj/platform/3ds/host/nw4c_io.o(.bss.sQuit)
    *(.bss._ZN12_GLOBAL__N_1L14sLookDownAngleE)
    *(.bss._ZN26THPSimplePlayerStaticAudio7mPlayerE)
    *build/3ds/obj/src/Game/Enemy/KuriboMini.o(.bss._ZN12_GLOBAL__N_1L6sParamE)
    *(.bss.sStartTime)
    *(.bss.sArenaPool)
    *(.bss.sReadCount)
    *(.bss.sOpenCount)
    *(.bss._ZN12_GLOBAL__N_1L10sFillColorE)
    *(.bss._ZN12_GLOBAL__N_1L13hBinderOffsetE)
    *(.bss._ZN12_GLOBAL__N_1L12static_mutexE)
    *(.bss.sShotPending)
    *(.bss.sPackLock)
    *(.bss.sSoundsUnfollowed)
    *(.bss.sSoundsPartial)
    *(.bss.sSoundsWalked)
    *(.bss.sState)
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
    *(.bss.sStateCommandsNext)
    *(.bss.sReadBytes)
    *(.bss.sReadTicks)
    *(.bss.sOpenTicks)
    *(.bss._ZN12_GLOBAL__N_1L17sUploadCacheClockE)
    *(.bss._ZN12_GLOBAL__N_1L16sUploadFileTicksE)
    *(.bss._ZN12_GLOBAL__N_1L17sUploadedVerticesE)
    *(.bss._ZN12_GLOBAL__N_1L18sPersistentUploadsE)
    *(.bss.sArenaEpoch)
    *(.bss._ZN12_GLOBAL__N_1L21sPersistentBoundEpochE)
    *(.bss._ZN12_GLOBAL__N_1L24sPersistentBoundCapacityE)
    *(.bss.sArenaPieces)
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
    *(.bss.sAheadStart)
    *(.bss.sAheadFile)
    *build/3ds/obj/platform/3ds/host/bcsar.o(.bss.sReady)
    *(.bss.sTried)
    *(.bss.sRetryAt)
    *(.bss._ZN12_GLOBAL__N_1L17sRunCullCopyTicksE)
    *(.bss._ZN12_GLOBAL__N_1L17sRunCullTestTicksE)
    *(.bss._ZN12_GLOBAL__N_1L15sInvalidReportsE)
    *(.bss.sProfile)
    *(.bss.sSubmitDrawTicks)
    *(.bss.sSubmitStateTicks)
    *(.bss._ZN12_GLOBAL__N_1L9fake_condE)
    *(.bss._ZN12_GLOBAL__N_1L15sUploadFileHitsE)
    *(.bss._ZN12_GLOBAL__N_1L17sNextIndirectGridE)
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
    *(.bss._ZL12sLongestWait)
    *(.bss._ZL10sWaitTicks)
    *(.bss.sWindowsFreed)
    *build/3ds/obj/src/Game/Enemy/Kuribo.o(.bss._ZN12_GLOBAL__N_1L6sParamE)
    *build/3ds/obj/platform/3ds/host/nw4c_io.o(.bss.sQueue)
    *(.bss.sMoving)
}
