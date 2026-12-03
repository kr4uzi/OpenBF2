# Admin module for the server scenario variant "categories" (Python 2.3). scenario_server.py mounts
# it in place of rr_scenario.py.
#
# Reads the console category of a sample of bindings through the dedicated server's own reflection
# command Console.getCategory <object> <method> (the ELF's Console_getCategory, 0x084FEDB0), which
# answers the category's name. The sample spreads over the translation units of the bindings list
# (docs/tracks/bf2/console-bindings.csv): in each TU the first bindings of each category, then
# bindings spread over the TU, more in ModuleWorldObjTemplBase / Fx / BF; names registered more
# than once are kept out of the main sample and read in a separate block (which binding the lookup
# finds). Most ObjectTemplate bindings answer only while a template of their class is active, so a
# second block creates one template per class (ObjectTemplate.create activates it) and reads up to
# eight of that class's bindings, then a few component bindings after createComponent. Then three
# malformed requests. All commands run at boot; after the first level reaches
# Playing and settles, the module quits. Record format as in rr_scenario.py.

import host
import sys

OUT = 'rr_out/'
SETTLE_FRAMES = 5

COMMANDS = [
    'Console.getCategory ragDoll reset',   # ModuleBoneAnimation.cpp
    'Console.getCategory ragDoll linkMode',   # ModuleBoneAnimation.cpp
    'Console.getCategory animationSystem create',   # ModuleBoneAnimation.cpp
    'Console.getCategory animationSystem deleteActiveTrigger',   # ModuleBoneAnimation.cpp
    'Console.getCategory animationSystem createValueHolder',   # ModuleBoneAnimation.cpp
    'Console.getCategory animationSystem cameraSpring.hit',   # ModuleBoneAnimation.cpp
    'Console.getCategory animationManager originalLength',   # ModuleBoneAnimation.cpp
    'Console.getCategory animationBundle isLooping',   # ModuleBoneAnimation.cpp
    'Console.getCategory animationBundle setAnimationLength',   # ModuleBoneAnimation.cpp
    'Console.getCategory animationTrigger addChild',   # ModuleBoneAnimation.cpp
    'Console.getCategory material active',   # ModuleMaterialSystem.cpp
    'Console.getCategory material type',   # ModuleMaterialSystem.cpp
    'Console.getCategory material elasticity',   # ModuleMaterialSystem.cpp
    'Console.getCategory material projectileCollisionHardness',   # ModuleMaterialSystem.cpp
    'Console.getCategory material minDamageLoss',   # ModuleMaterialSystem.cpp
    'Console.getCategory material penetrationDeviation',   # ModuleMaterialSystem.cpp
    'Console.getCategory material hasWaterPhysics',   # ModuleMaterialSystem.cpp
    'Console.getCategory material isOneSided',   # ModuleMaterialSystem.cpp
    'Console.getCategory materialManager attMaterial',   # ModuleMaterialSystem.cpp
    'Console.getCategory materialManager createCell',   # ModuleMaterialSystem.cpp
    'Console.getCategory scoreManager death',   # ModuleScoreSystem.cpp
    'Console.getCategory scoreManager ammo',   # ModuleScoreSystem.cpp
    'Console.getCategory scoreManager inDirectKill',   # ModuleScoreSystem.cpp
    'Console.getCategory scoreManager heal',   # ModuleScoreSystem.cpp
    'Console.getCategory scoreManager repair',   # ModuleScoreSystem.cpp
    'Console.getCategory scoreManager flagCapture',   # ModuleScoreSystem.cpp
    'Console.getCategory scoreManager controlPointCapture',   # ModuleScoreSystem.cpp
    'Console.getCategory scoreManager driverPassenger',   # ModuleScoreSystem.cpp
    'Console.getCategory scoreManager teamVehicleDamage',   # ModuleScoreSystem.cpp
    'Console.getCategory scoreManager repairScoreLimit',   # ModuleScoreSystem.cpp
    'Console.getCategory objectTemplate cullRadiusScale',   # ModuleWorldObjTemplBase.cpp (FILE 759)
    'Console.getCategory objectTemplate networkableInfo',   # ModuleWorldObjTemplBase.cpp (FILE 759)
    'Console.getCategory objectTemplate createComponent',   # ModuleWorldObjTemplBase.cpp (FILE 759)
    'Console.getCategory objectTemplate treeCollisionDiameter',   # ModuleWorldObjTemplBase.cpp (FILE 759)
    'Console.getCategory objectTemplate physicsFrequency',   # ModuleWorldObjTemplBase.cpp (FILE 759)
    'Console.getCategory objectTemplate grip',   # ModuleWorldObjTemplBase.cpp (FILE 759)
    'Console.getCategory objectTemplate animatedUVTranslation',   # ModuleWorldObjTemplBase.cpp (FILE 759)
    'Console.getCategory objectTemplate animatedUVTranslationSpeed',   # ModuleWorldObjTemplBase.cpp (FILE 759)
    'Console.getCategory objectTemplate animatedUVTranslationSize',   # ModuleWorldObjTemplBase.cpp (FILE 759)
    'Console.getCategory objectTemplate material',   # ModuleWorldObjTemplBase.cpp (FILE 759)
    'Console.getCategory objectTemplate isPortalPassing',   # ModuleWorldObjTemplBase.cpp (FILE 759)
    'Console.getCategory objectTemplate portalPassingPosition',   # ModuleWorldObjTemplBase.cpp (FILE 759)
    'Console.getCategory objectTemplate clearTemplateList',   # ModuleWorldObjTemplBase.cpp (FILE 759)
    'Console.getCategory objectTemplate minRotation',   # ModuleWorldObjTemplBase.cpp (FILE 759)
    'Console.getCategory objectTemplate maxRotation',   # ModuleWorldObjTemplBase.cpp (FILE 759)
    'Console.getCategory objectTemplate PivotPosition',   # ModuleWorldObjTemplBase.cpp (FILE 759)
    'Console.getCategory objectTemplate setHasTarget',   # ModuleWorldObjTemplBase.cpp (FILE 759)
    'Console.getCategory objectTemplate cameraId',   # ModuleWorldObjTemplBase.cpp (FILE 759)
    'Console.getCategory objectTemplate CVMInside',   # ModuleWorldObjTemplBase.cpp (FILE 759)
    'Console.getCategory objectTemplate windType',   # ModuleWorldObjTemplBase.cpp (FILE 759)
    'Console.getCategory objectTemplate windIsDynamic',   # ModuleWorldObjTemplBase.cpp (FILE 759)
    'Console.getCategory objectTemplate windBlowTime',   # ModuleWorldObjTemplBase.cpp (FILE 759)
    'Console.getCategory objectTemplate lightType',   # ModuleWorldObjTemplBase.cpp (FILE 759)
    'Console.getCategory objectTemplate affectingType',   # ModuleWorldObjTemplBase.cpp (FILE 759)
    'Console.getCategory objectTemplate isDynamic',   # ModuleWorldObjTemplBase.cpp (FILE 759)
    'Console.getCategory objectTemplate isOvergrowth',   # ModuleWorldObjTemplBase.cpp (FILE 759)
    'Console.getCategory objectTemplate animatedUVRotationIndex',   # ModuleWorldObjTemplBase.cpp (FILE 759)
    'Console.getCategory objectTemplate rotateAsAnimatedUVObject',   # ModuleWorldObjTemplBase.cpp (FILE 759)
    'Console.getCategory objectTemplate setActiveTemplate',   # ModuleWorldObjTemplBase.cpp (FILE 759)
    'Console.getCategory objectTemplate setExplodePartAtDestroy',   # ModuleWorldObjTemplBase.cpp (FILE 759)
    'Console.getCategory objectTemplate continousRotationSpeed',   # ModuleWorldObjTemplBase.cpp (FILE 759)
    'Console.getCategory objectTemplate snapToZeroOnNoInput',   # ModuleWorldObjTemplBase.cpp (FILE 759)
    'Console.getCategory objectTemplate automaticPitchStabilization',   # ModuleWorldObjTemplBase.cpp (FILE 759)
    'Console.getCategory objectTemplate CVMFlyBy',   # ModuleWorldObjTemplBase.cpp (FILE 759)
    'Console.getCategory objectTemplate followStiffness',   # ModuleWorldObjTemplBase.cpp (FILE 759)
    'Console.getCategory objectTemplate cameraSwaySensitivity',   # ModuleWorldObjTemplBase.cpp (FILE 759)
    'Console.getCategory effectTweak setAlphaIntensityForAllEffects',   # ModuleWorldObjTemplFx.cpp
    'Console.getCategory effectTweak setEmitScaleFactorForAllEffects',   # ModuleWorldObjTemplFx.cpp
    'Console.getCategory effectTweak setEmitSpeedScaleFactorForAllEffects',   # ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate emitterType',   # ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate isLocalSystem',   # ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate emitFrequency',   # ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate blendMode',   # ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate writeZ',   # ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate particleType',   # ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate randomTimeToLive',   # ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate LightAffectionFactor',   # ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate color1',   # ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate directionalScale',   # ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate alignRotationToSpeed',   # ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate rotationGraph',   # ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate randomAgeFactor',   # ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate addWorkOnMaterial',   # ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate startOnEffects',   # ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate alphaIntensityRange',   # ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate alphaIntensityUsed',   # ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate alphaIntensityFromSpeed',   # ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate emitScaleFactorRange',   # ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate emitScaleFactorUsed',   # ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate emitScaleFactorFromSpeed',   # ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate emitSpeedScaleRange',   # ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate emitSpeedScaleUsed',   # ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate emitSpeedScaleFromSpeed',   # ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate startAgeRange',   # ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate startAgeUsed',   # ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate startAgeFromSpeed',   # ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate soundIntensityRange',   # ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate soundIntensityUsed',   # ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate soundIntensityFromSpeed',   # ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate AgeScaleFactorRange',   # ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate AgeScaleFactorUsed',   # ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate AgeScaleFactorFromSpeed',   # ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate emitFrequencyScaleFactorLowerBound',   # ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate startLodPercentageOfLodDistance',   # ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate minDistanceUnderWaterSurface',   # ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate armor.wreckHitPoints',   # ModuleGameLogicComp.cpp
    'Console.getCategory objectTemplate armor.speedMod',   # ModuleGameLogicComp.cpp
    'Console.getCategory objectTemplate armor.explosionForce',   # ModuleGameLogicComp.cpp
    'Console.getCategory objectTemplate armor.wreckExplosionMaterial',   # ModuleGameLogicComp.cpp
    'Console.getCategory objectTemplate armor.hpLostWhileUpSideDown',   # ModuleGameLogicComp.cpp
    'Console.getCategory objectTemplate armor.waterLevel',   # ModuleGameLogicComp.cpp
    'Console.getCategory objectTemplate armor.timeToStayAfterDestroyed',   # ModuleGameLogicComp.cpp
    'Console.getCategory objectTemplate armor.canBeDestroyed',   # ModuleGameLogicComp.cpp
    'Console.getCategory objectTemplate armor.addWreckArmorEffect',   # ModuleGameLogicComp.cpp
    'Console.getCategory objectTemplate radio.failMessage',   # ModuleGameLogicComp.cpp
    'Console.getCategory objectTemplate postProcess.tvInterference',   # ModuleHudComp.cpp
    'Console.getCategory objectTemplate vehicleHud.addAbilityIcon',   # ModuleHudComp.cpp
    'Console.getCategory objectTemplate vehicleHud.disableOnSprint',   # ModuleHudComp.cpp
    'Console.getCategory objectTemplate vehicleHud.getShowOnCamMode',   # ModuleHudComp.cpp
    'Console.getCategory objectTemplate weaponHud.guiIndex',   # ModuleHudComp.cpp
    'Console.getCategory objectTemplate weaponHud.ammoBarFrontIcon',   # ModuleHudComp.cpp
    'Console.getCategory objectTemplate weaponHud.hasFireRate',   # ModuleHudComp.cpp
    'Console.getCategory objectTemplate weaponHud.enablePostProcessingOnGuiIndex',   # ModuleHudComp.cpp
    'Console.getCategory objectTemplate abilityHud.ammoSound',   # ModuleHudComp.cpp
    'Console.getCategory objectTemplate helpHud.closeToHelpStringKeyNeutral',   # ModuleHudComp.cpp
    'Console.getCategory objectTemplate engineType',   # ModuleWorldObjTemplVehicle.cpp
    'Console.getCategory Sound startEngines',   # ModuleWorldObjTemplVehicle.cpp
    'Console.getCategory objectTemplate inverseHeatBar',   # ModuleWorldObjTemplVehicle.cpp
    'Console.getCategory objectTemplate horizontalDampAngleFactor',   # ModuleWorldObjTemplVehicle.cpp
    'Console.getCategory objectTemplate trackTurnLowAmplitude',   # ModuleWorldObjTemplVehicle.cpp
    'Console.getCategory objectTemplate sprintGear2Dampen',   # ModuleWorldObjTemplVehicle.cpp
    'Console.getCategory objectTemplate newCar2.engineBrakeTorque',   # ModuleWorldObjTemplVehicle.cpp
    'Console.getCategory objectTemplate newCar2.wheelLatPeakAt',   # ModuleWorldObjTemplVehicle.cpp
    'Console.getCategory objectTemplate floatMaxLift',   # ModuleWorldObjTemplVehicle.cpp
    'Console.getCategory objectTemplate debugForceGearUp',   # ModuleWorldObjTemplVehicle.cpp
    'Console.getCategory Object create',   # ModuleToolObject.cpp
    'Console.getCategory Object listObjectsOfTemplate',   # ModuleToolObject.cpp
    'Console.getCategory Object setObjectToGround',   # ModuleToolObject.cpp
    'Console.getCategory ObjectTemplate updateAll',   # ModuleToolObject.cpp
    'Console.getCategory Editor saveAllUsedTemplates',   # ModuleToolObject.cpp
    'Console.getCategory Editor saveAllSpawners',   # ModuleToolObject.cpp
    'Console.getCategory Editor listTemplates',   # ModuleToolObject.cpp
    'Console.getCategory Editor printObjectCreationScript',   # ModuleToolObject.cpp
    'Console.getCategory Editor saveAllEffects',   # ModuleToolObject.cpp
    'Console.getCategory Editor getActiveLayer',   # ModuleToolObject.cpp
    'Console.getCategory objectTemplate soundFilename',   # BfSound.cpp
    'Console.getCategory objectTemplate minDistance',   # BfSound.cpp
    'Console.getCategory objectTemplate reverbLevel',   # BfSound.cpp
    'Console.getCategory objectTemplate is3dSound',   # BfSound.cpp
    'Console.getCategory objectTemplate coneDirection',   # BfSound.cpp
    'Console.getCategory objectTemplate globalEffectLevel',   # BfSound.cpp
    'Console.getCategory sound dopplerEffect',   # BfSound.cpp
    'Console.getCategory sound addSound',   # BfSound.cpp
    'Console.getCategory sound tinnitusSetup',   # BfSound.cpp
    'Console.getCategory sound showSoundSources',   # BfSound.cpp
    'Console.getCategory spawnManager listSpawnGroups',   # ModuleSpawnSystem.cpp
    'Console.getCategory objectTemplate setSpawnPositionOffset',   # ModuleSpawnSystem.cpp
    'Console.getCategory objectTemplate setSpawnRotation',   # ModuleSpawnSystem.cpp
    'Console.getCategory objectTemplate setSpawnPreventionDelay',   # ModuleSpawnSystem.cpp
    'Console.getCategory objectTemplate group',   # ModuleSpawnSystem.cpp
    'Console.getCategory objectTemplate setSpawnAsParaTroper',   # ModuleSpawnSystem.cpp
    'Console.getCategory objectTemplate setAIEnterOnSpawn',   # ModuleSpawnSystem.cpp
    'Console.getCategory objectTemplate setEnterOnSpawn',   # ModuleSpawnSystem.cpp
    'Console.getCategory objectTemplate setScatterSpawnPositions',   # ModuleSpawnSystem.cpp
    'Console.getCategory objectTemplate setOnlyForAI',   # ModuleSpawnSystem.cpp
    'Console.getCategory squadManager joinSquad',   # Module.cpp (FILE 765)
    'Console.getCategory pythonHost reinitialize',   # Module.cpp (FILE 765)
    'Console.getCategory sv welcomeMessage',   # Module.cpp (FILE 765)
    'Console.getCategory sv numPlayersNeededToStart',   # Module.cpp (FILE 765)
    'Console.getCategory sv timeLimit',   # Module.cpp (FILE 765)
    'Console.getCategory sv votingEnabled',   # Module.cpp (FILE 765)
    'Console.getCategory sv voipBFServerPort',   # Module.cpp (FILE 765)
    'Console.getCategory sv coopBotRatio',   # Module.cpp (FILE 765)
    'Console.getCategory sv adminScript',   # Module.cpp (FILE 765)
    'Console.getCategory sv friendlyFireWithMines',   # Module.cpp (FILE 765)
    'Console.getCategory aITemplate create',   # AIInterfaceModule.cpp
    'Console.getCategory aITemplatePlugIn create',   # AIInterfaceModule.cpp
    'Console.getCategory aITemplatePlugIn avoidCollisionLookAhead',   # AIInterfaceModule.cpp
    'Console.getCategory aITemplatePlugIn setStrategicStrength',   # AIInterfaceModule.cpp
    'Console.getCategory aITemplatePlugIn rollSensitivity',   # AIInterfaceModule.cpp
    'Console.getCategory aITemplatePlugIn pitchScale',   # AIInterfaceModule.cpp
    'Console.getCategory aITemplatePlugIn driveThrottleControl',   # AIInterfaceModule.cpp
    'Console.getCategory aITemplatePlugIn maxRollAngle',   # AIInterfaceModule.cpp
    'Console.getCategory weaponTemplate useAimerOnly',   # AIInterfaceModule.cpp
    'Console.getCategory weaponTemplate setStrength',   # AIInterfaceModule.cpp
    'Console.getCategory Console workingPath',   # Module.cpp (FILE 751)
    'Console.getCategory Console bindKeyToConsoleScript',   # Module.cpp (FILE 751)
    'Console.getCategory Console hasBundledType',   # Module.cpp (FILE 751)
    'Console.getCategory Console getActiveMethods',   # Module.cpp (FILE 751)
    'Console.getCategory SettingsManager stringSet',   # Module.cpp (FILE 751)
    'Console.getCategory SettingsManager boolGet',   # Module.cpp (FILE 751)
    'Console.getCategory controlMap create',   # Module.cpp (FILE 751)
    'Console.getCategory controlMap setDoubleTapTime',   # Module.cpp (FILE 751)
    'Console.getCategory controlMap addButtonToTriggerMapping',   # Module.cpp (FILE 751)
    'Console.getCategory controlMap InvertMouse',   # Module.cpp (FILE 751)
    'Console.getCategory network globalPredictionMode',   # ModuleNetwork.cpp
    'Console.getCategory networkableInfo createNewInfo',   # ModuleNetwork.cpp
    'Console.getCategory networkableInfo deleteInfo',   # ModuleNetwork.cpp
    'Console.getCategory networkableInfo setPredictionMode',   # ModuleNetwork.cpp
    'Console.getCategory networkableInfo setBasePriority',   # ModuleNetwork.cpp
    'Console.getCategory networkableInfo setIsUnique',   # ModuleNetwork.cpp
    'Console.getCategory networkableInfo setForceNetworkableId',   # ModuleNetwork.cpp
    'Console.getCategory game unload',   # ModuleBF2.cpp
    'Console.getCategory Game radioMessage',   # ModuleBF2.cpp
    'Console.getCategory game simulationRate',   # ModuleBF2.cpp
    'Console.getCategory game sayAll',   # ModuleBF2.cpp
    'Console.getCategory game sayTeam',   # ModuleBF2.cpp
    'Console.getCategory game lockFps',   # ModuleBF2.cpp
    'Console.getCategory game allowToggleFullscreen',   # ModuleBF2.cpp
    'Console.getCategory game toggleFullscreen',   # ModuleBF2.cpp
    'Console.getCategory Vars set',   # ModuleBF2.cpp
    'Console.getCategory demo recordDemo',   # ModuleBF2.cpp
    'Console.getCategory windManager globalWindSpeed',   # ModuleWorld.cpp
    'Console.getCategory objectTemplate saveInSeparateFile',   # ModuleWorld.cpp
    'Console.getCategory object attenuationRange2',   # ModuleWorld.cpp
    'Console.getCategory object setAsSkyLight',   # ModuleWorld.cpp
    'Console.getCategory object isOvergrowth',   # ModuleWorld.cpp
    'Console.getCategory object layer',   # ModuleWorld.cpp
    'Console.getCategory object isVisible',   # ModuleWorld.cpp
    'Console.getCategory object setIsVisibleRecursive',   # ModuleWorld.cpp
    'Console.getCategory ObjectTemplate create',   # ModuleWorld.cpp
    'Console.getCategory objectTemplate isNotSaveable',   # ModuleWorld.cpp
    'Console.getCategory portal showStats',   # ModuleWorldObjTemplPortal.cpp
    'Console.getCategory portal debugLevel',   # ModuleWorldObjTemplPortal.cpp
    'Console.getCategory physics gravity',   # ModulePhysics.cpp
    'Console.getCategory heightmapcluster create',   # ModulePhysics.cpp
    'Console.getCategory heightmapcluster intersectCameraRay',   # ModulePhysics.cpp
    'Console.getCategory heightmapcluster smoothEdges',   # ModulePhysics.cpp
    'Console.getCategory heightmap setBitResolution',   # ModulePhysics.cpp
    'Console.getCategory heightmap loadMaterialData',   # ModulePhysics.cpp
    'Console.getCategory collisionManager setActiveLod',   # ModulePhysics.cpp
    'Console.getCategory collisionManager drawMeshes',   # ModulePhysics.cpp
    'Console.getCategory collisionManager drawTestedFaces',   # ModulePhysics.cpp
    'Console.getCategory collisionManager drawForces',   # ModulePhysics.cpp
    'Console.getCategory object setTeam',   # ModuleWorldObjTemplBF.cpp
    'Console.getCategory object team',   # ModuleWorldObjTemplBF.cpp
    'Console.getCategory object setActive',   # ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate projectileTemplate',   # ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate secondaryProjectileTemplate',   # ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate keepProjectiles',   # ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate hasOnTimeEffect',   # ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate invisible',   # ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate minDamage',   # ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate seatParent',   # ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate seatPosition',   # ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate seatRotation',   # ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate pcoFlags',   # ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate vehicleCategory',   # ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate controlsCategory',   # ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate velocity',   # ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate canFireGuiIndex',   # ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate fire.maxProjectilesInWorld',   # ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate fire.fireLaunchDelaySoft',   # ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate ammo.reloadTime',   # ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate deviation.minDev',   # ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate deviation.speedDevMax',   # ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate zoom.changeFovDelay',   # ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate recoil.recoilGraphExponent',   # ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate target.setTargetAtMaxDistance',   # ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate sound.noisy',   # ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate tracerTemplate',   # ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate penetrate.neverPenetrate',   # ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate detonation.showMineIndicationIcon',   # ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate detonation.maxDepthForExplosion',   # ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate detonation.flashbangMotionBlurMinAlpha',   # ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate seek.directionBonus',   # ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate effectTemplateBaseName',   # ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate effectOnSpawn',   # ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate geometry.kit',   # ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate destroyOnExit',   # ModuleWorldObjTemplBF.cpp
    'Console.getCategory terrain refreshTerrainSampling',   # ModuleWorldObject.cpp
    'Console.getCategory gameLogic togglePause',   # ModuleGameLogic.cpp
    'Console.getCategory gameLogic enableVoHelp',   # ModuleGameLogic.cpp
    'Console.getCategory gameLogic noVehiclesOmit',   # ModuleGameLogic.cpp
    'Console.getCategory gameLogic teleportCameraTo',   # ModuleGameLogic.cpp
    'Console.getCategory gameLogic getBeforeSpawnCameraDirection',   # ModuleGameLogic.cpp
    'Console.getCategory gameLogic setTicketLossPerMin',   # ModuleGameLogic.cpp
    'Console.getCategory player pickup',   # ModuleGameLogic.cpp
    'Console.getCategory combatArea min',   # ModuleGameLogic.cpp
    'Console.getCategory admin runNextLevel',   # ModuleGameLogic.cpp
    'Console.getCategory admin listBannedAddresses',   # ModuleGameLogic.cpp
    'Console.getCategory objectTemplate geometry',   # ModuleWorldObjTemplBase.cpp (FILE 759)
    'Console.getCategory objectTemplate geometryPart',   # ModuleWorldObjTemplBase.cpp (FILE 759)
    'Console.getCategory objectTemplate collisionPart',   # ModuleWorldObjTemplBase.cpp (FILE 759)
    'Console.getCategory objectTemplate collisionMesh',   # ModuleWorldObjTemplBase.cpp (FILE 759)
    'Console.getCategory objectTemplate mapMaterial',   # ModuleWorldObjTemplBase.cpp (FILE 759)
    'Console.getCategory objectTemplate hasMobilePhysics',   # ModuleWorldObjTemplBase.cpp (FILE 759)
    'Console.getCategory objectTemplate hasCollisionPhysics',   # ModuleWorldObjTemplBase.cpp (FILE 759)
    'Console.getCategory objectTemplate hasPointPhysics',   # ModuleWorldObjTemplBase.cpp (FILE 759)
    # Template-class bindings: each needs an active template of its class (ObjectTemplate.create
    # activates the new template), so a template of each class is created first.
    'ObjectTemplate.create SimpleObject rr_cat_00',
    'Console.getCategory objectTemplate networkableInfo',   # SimpleObjectTemplate, ModuleWorldObjTemplBase.cpp (FILE 759)
    'Console.getCategory objectTemplate createComponent',   # SimpleObjectTemplate, ModuleWorldObjTemplBase.cpp (FILE 759)
    'Console.getCategory objectTemplate hasMobilePhysics',   # SimpleObjectTemplate, ModuleWorldObjTemplBase.cpp (FILE 759)
    'Console.getCategory objectTemplate hasCollisionPhysics',   # SimpleObjectTemplate, ModuleWorldObjTemplBase.cpp (FILE 759)
    'Console.getCategory objectTemplate animatedUVTranslation',   # SimpleObjectTemplate, ModuleWorldObjTemplBase.cpp (FILE 759)
    'Console.getCategory objectTemplate animatedUVTranslationSpeed',   # SimpleObjectTemplate, ModuleWorldObjTemplBase.cpp (FILE 759)
    'Console.getCategory objectTemplate material',   # SimpleObjectTemplate, ModuleWorldObjTemplBase.cpp (FILE 759)
    'Console.getCategory objectTemplate isPortalPassing',   # SimpleObjectTemplate, ModuleWorldObjTemplBase.cpp (FILE 759)
    'ObjectTemplate.create Bundle rr_cat_01',
    'Console.getCategory objectTemplate listTemplates',   # BundleTemplate, ModuleWorldObjTemplBase.cpp (FILE 759)
    'Console.getCategory objectTemplate clearTemplateList',   # BundleTemplate, ModuleWorldObjTemplBase.cpp (FILE 759)
    'Console.getCategory objectTemplate addTemplate',   # BundleTemplate, ModuleWorldObjTemplBase.cpp (FILE 759)
    'Console.getCategory objectTemplate setPosition',   # BundleTemplate, ModuleWorldObjTemplBase.cpp (FILE 759)
    'Console.getCategory objectTemplate getRotation',   # BundleTemplate, ModuleWorldObjTemplBase.cpp (FILE 759)
    'ObjectTemplate.create DynamicBundle rr_cat_02',
    'Console.getCategory objectTemplate respawnDelay',   # DynamicBundleTemplate, ModuleWorldObjTemplBase.cpp (FILE 759)
    'ObjectTemplate.create RotationalBundle rr_cat_03',
    'Console.getCategory objectTemplate minRotation',   # RotationalBundleTemplate, ModuleWorldObjTemplBase.cpp (FILE 759)
    'Console.getCategory objectTemplate maxRotation',   # RotationalBundleTemplate, ModuleWorldObjTemplBase.cpp (FILE 759)
    'Console.getCategory objectTemplate deAcceleration',   # RotationalBundleTemplate, ModuleWorldObjTemplBase.cpp (FILE 759)
    'Console.getCategory objectTemplate snapToZeroOnNoInput',   # RotationalBundleTemplate, ModuleWorldObjTemplBase.cpp (FILE 759)
    'Console.getCategory objectTemplate startAutoRotateOnEnter',   # RotationalBundleTemplate, ModuleWorldObjTemplBase.cpp (FILE 759)
    'Console.getCategory objectTemplate capMaxSpeed',   # RotationalBundleTemplate, ModuleWorldObjTemplBase.cpp (FILE 759)
    'ObjectTemplate.create Camera rr_cat_04',
    'Console.getCategory objectTemplate setHasTarget',   # CameraTemplate, ModuleWorldObjTemplBase.cpp (FILE 759)
    'Console.getCategory objectTemplate pcoId',   # CameraTemplate, ModuleWorldObjTemplBase.cpp (FILE 759)
    'Console.getCategory objectTemplate toggleMouseLook',   # CameraTemplate, ModuleWorldObjTemplBase.cpp (FILE 759)
    'Console.getCategory objectTemplate cameraSwayRightMin',   # CameraTemplate, ModuleWorldObjTemplBase.cpp (FILE 759)
    'Console.getCategory objectTemplate bounceDamping',   # CameraTemplate, ModuleWorldObjTemplBase.cpp (FILE 759)
    'Console.getCategory objectTemplate insideStaticSunAmbientColor',   # CameraTemplate, ModuleWorldObjTemplBase.cpp (FILE 759)
    'ObjectTemplate.create FreeCamera rr_cat_05',
    'Console.getCategory objectTemplate worldFOV',   # FreeCameraTemplate, ModuleWorldObjTemplBase.cpp (FILE 759)
    'Console.getCategory objectTemplate insideFOV',   # FreeCameraTemplate, ModuleWorldObjTemplBase.cpp (FILE 759)
    'ObjectTemplate.create OverheadCamera rr_cat_06',
    'Console.getCategory objectTemplate fOV',   # OverheadCameraTemplate, ModuleWorldObjTemplBase.cpp (FILE 759)
    'Console.getCategory objectTemplate speed',   # OverheadCameraTemplate, ModuleWorldObjTemplBase.cpp (FILE 759)
    'Console.getCategory objectTemplate height',   # OverheadCameraTemplate, ModuleWorldObjTemplBase.cpp (FILE 759)
    'ObjectTemplate.create EntryPoint rr_cat_07',
    'Console.getCategory objectTemplate entryRadius',   # EntryPointTemplate, ModuleWorldObjTemplBase.cpp (FILE 759)
    'ObjectTemplate.create LightSource rr_cat_08',
    'Console.getCategory objectTemplate geometry',   # LightSourceTemplate, ModuleWorldObjTemplBase.cpp (FILE 759)
    'Console.getCategory objectTemplate lightType',   # LightSourceTemplate, ModuleWorldObjTemplBase.cpp (FILE 759)
    'Console.getCategory objectTemplate supportsPerVertex',   # LightSourceTemplate, ModuleWorldObjTemplBase.cpp (FILE 759)
    'Console.getCategory objectTemplate speccolor',   # LightSourceTemplate, ModuleWorldObjTemplBase.cpp (FILE 759)
    'Console.getCategory objectTemplate projectorNear',   # LightSourceTemplate, ModuleWorldObjTemplBase.cpp (FILE 759)
    'Console.getCategory objectTemplate objectShadows',   # LightSourceTemplate, ModuleWorldObjTemplBase.cpp (FILE 759)
    'ObjectTemplate.create EnvMap rr_cat_09',
    'Console.getCategory objectTemplate isStatic',   # EnvMapTemplate, ModuleWorldObjTemplFx.cpp
    'ObjectTemplate.create Decal rr_cat_10',
    'Console.getCategory objectTemplate isStatic',   # DecalTemplate, ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate usedOnTransparentMaterials',   # DecalTemplate, ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate color',   # DecalTemplate, ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate rotation',   # DecalTemplate, ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate animationFrameHeight',   # DecalTemplate, ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate animationFrameCount',   # DecalTemplate, ModuleWorldObjTemplFx.cpp
    'ObjectTemplate.create Emitter rr_cat_11',
    'Console.getCategory objectTemplate useCameraOrientation',   # EmitterTemplate, ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate looping',   # EmitterTemplate, ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate delay',   # EmitterTemplate, ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate rotationalSpeedInDof',   # EmitterTemplate, ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate showInThirdPerson',   # EmitterTemplate, ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate randomizeGeomPart',   # EmitterTemplate, ModuleWorldObjTemplFx.cpp
    'ObjectTemplate.create Particle rr_cat_12',
    'Console.getCategory objectTemplate geometry',   # ParticleTemplate, ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate geometryPart',   # ParticleTemplate, ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate hasPointPhysics',   # ParticleTemplate, ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate dragOffset',   # ParticleTemplate, ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate transparencyGraph',   # ParticleTemplate, ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate mapMaterial',   # ParticleTemplate, ModuleWorldObjTemplFx.cpp
    'ObjectTemplate.create SpriteParticleSystem rr_cat_13',
    'Console.getCategory objectTemplate nearCullingEnable',   # SpriteParticleSystemTemplate, ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate particleType',   # SpriteParticleSystemTemplate, ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate drawOrder',   # SpriteParticleSystemTemplate, ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate animationEnable',   # SpriteParticleSystemTemplate, ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate animationPlayOnce',   # SpriteParticleSystemTemplate, ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate selfShadowIntensity',   # SpriteParticleSystemTemplate, ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate randomRotationSpeed',   # SpriteParticleSystemTemplate, ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate rotationSpeed',   # SpriteParticleSystemTemplate, ModuleWorldObjTemplFx.cpp
    'ObjectTemplate.create MeshParticleSystem rr_cat_14',
    'Console.getCategory objectTemplate blendMode',   # MeshParticleSystemTemplate, ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate drawOrder',   # MeshParticleSystemTemplate, ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate directionalScale',   # MeshParticleSystemTemplate, ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate randomRotationSpeed',   # MeshParticleSystemTemplate, ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate writeZ',   # MeshParticleSystemTemplate, ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate rotationSpeed',   # MeshParticleSystemTemplate, ModuleWorldObjTemplFx.cpp
    'ObjectTemplate.create NonScreenAlignedParticleSystem rr_cat_15',
    'Console.getCategory objectTemplate textureName',   # NonScreenAlignedParticleSystemTemplate, ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate animationEnable',   # NonScreenAlignedParticleSystemTemplate, ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate animationPlayOnce',   # NonScreenAlignedParticleSystemTemplate, ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate selfShadowIntensity',   # NonScreenAlignedParticleSystemTemplate, ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate randomRotationSpeed',   # NonScreenAlignedParticleSystemTemplate, ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate rotationSpeed',   # NonScreenAlignedParticleSystemTemplate, ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate animationFrameWidth',   # NonScreenAlignedParticleSystemTemplate, ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate animationRandomizedStartFrame',   # NonScreenAlignedParticleSystemTemplate, ModuleWorldObjTemplFx.cpp
    'ObjectTemplate.create TrailSystem rr_cat_16',
    'Console.getCategory objectTemplate textureName',   # TrailSystemTemplate, ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate numPlanes',   # TrailSystemTemplate, ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate animationEnable',   # TrailSystemTemplate, ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate animationSpeed',   # TrailSystemTemplate, ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate fadeInFactor',   # TrailSystemTemplate, ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate fadeOutFactor',   # TrailSystemTemplate, ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate textureOffsetVelocity',   # TrailSystemTemplate, ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate animationFrameWidth',   # TrailSystemTemplate, ModuleWorldObjTemplFx.cpp
    'ObjectTemplate.create ParticleSystemEmitter rr_cat_17',
    'Console.getCategory objectTemplate particleSystemTemplate',   # ParticleSystemEmitterTemplate, ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate transparencyGraph',   # ParticleSystemEmitterTemplate, ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate randomRotationSpeed',   # ParticleSystemEmitterTemplate, ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate rotationSpeed',   # ParticleSystemEmitterTemplate, ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate randomRotation',   # ParticleSystemEmitterTemplate, ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate speedFromParticle',   # ParticleSystemEmitterTemplate, ModuleWorldObjTemplFx.cpp
    'ObjectTemplate.create AirDraftEffectBundle rr_cat_18',
    'Console.getCategory objectTemplate startDistance',   # AirDraftEffectBundleTemplate, ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate maxDistance',   # AirDraftEffectBundleTemplate, ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate engineInfluence',   # AirDraftEffectBundleTemplate, ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate alignEffectTransformation',   # AirDraftEffectBundleTemplate, ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate engineName',   # AirDraftEffectBundleTemplate, ModuleWorldObjTemplFx.cpp
    'ObjectTemplate.create GroundEffectBundle rr_cat_19',
    'Console.getCategory objectTemplate maxTriggerDistance',   # GroundEffectBundleTemplate, ModuleWorldObjTemplFx.cpp
    'ObjectTemplate.create EffectBundle rr_cat_20',
    'Console.getCategory objectTemplate timeToLive',   # EffectBundleTemplate, ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate randomAgeFactor',   # EffectBundleTemplate, ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate emitFrequencyScaleFactorLowerBound',   # EffectBundleTemplate, ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate startLodPercentageOfLodDistance',   # EffectBundleTemplate, ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate startOnEffects',   # EffectBundleTemplate, ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate speedFromPhysics',   # EffectBundleTemplate, ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate minDistanceUnderWaterSurface',   # EffectBundleTemplate, ModuleWorldObjTemplFx.cpp
    'Console.getCategory objectTemplate hasAltEffect',   # EffectBundleTemplate, ModuleWorldObjTemplFx.cpp
    'ObjectTemplate.create WheelEffectBundle rr_cat_21',
    'Console.getCategory objectTemplate emitDirectionZFromSpeedDof',   # WheelEffectBundleTemplate, ModuleWorldObjTemplFx.cpp
    'ObjectTemplate.create Engine rr_cat_22',
    'Console.getCategory objectTemplate engineType',   # EngineTemplate, ModuleWorldObjTemplVehicle.cpp
    'Console.getCategory objectTemplate torque',   # EngineTemplate, ModuleWorldObjTemplVehicle.cpp
    'Console.getCategory objectTemplate horizontalSpeedMagnifier',   # EngineTemplate, ModuleWorldObjTemplVehicle.cpp
    'Console.getCategory objectTemplate trackTurnLowOffset',   # EngineTemplate, ModuleWorldObjTemplVehicle.cpp
    'Console.getCategory objectTemplate newCar2.useClutchedTorque',   # EngineTemplate, ModuleWorldObjTemplVehicle.cpp
    'Console.getCategory objectTemplate newCar2.wheelLatScale',   # EngineTemplate, ModuleWorldObjTemplVehicle.cpp
    'ObjectTemplate.create Spring rr_cat_23',
    'Console.getCategory objectTemplate setPositionalFixation',   # SpringTemplate, ModuleWorldObjTemplVehicle.cpp
    'Console.getCategory objectTemplate setAxisFixation',   # SpringTemplate, ModuleWorldObjTemplVehicle.cpp
    'Console.getCategory objectTemplate strength',   # SpringTemplate, ModuleWorldObjTemplVehicle.cpp
    'Console.getCategory objectTemplate damping',   # SpringTemplate, ModuleWorldObjTemplVehicle.cpp
    'Console.getCategory objectTemplate rotateUV',   # SpringTemplate, ModuleWorldObjTemplVehicle.cpp
    'Console.getCategory objectTemplate fixAxisSpring',   # SpringTemplate, ModuleWorldObjTemplVehicle.cpp
    'ObjectTemplate.create FloatingBundle rr_cat_24',
    'Console.getCategory objectTemplate waterHeight',   # FloatingBundleTemplate, ModuleWorldObjTemplVehicle.cpp
    'Console.getCategory objectTemplate hullHeight',   # FloatingBundleTemplate, ModuleWorldObjTemplVehicle.cpp
    'Console.getCategory objectTemplate floatMaxLift',   # FloatingBundleTemplate, ModuleWorldObjTemplVehicle.cpp
    'Console.getCategory objectTemplate floatMinLift',   # FloatingBundleTemplate, ModuleWorldObjTemplVehicle.cpp
    'Console.getCategory objectTemplate dragModifier',   # FloatingBundleTemplate, ModuleWorldObjTemplVehicle.cpp
    'Console.getCategory objectTemplate sinkingSpeedMod',   # FloatingBundleTemplate, ModuleWorldObjTemplVehicle.cpp
    'ObjectTemplate.create LandingGear rr_cat_25',
    'Console.getCategory objectTemplate gearDownHeight',   # LandingGearTemplate, ModuleWorldObjTemplVehicle.cpp
    'Console.getCategory objectTemplate gearUpHeight',   # LandingGearTemplate, ModuleWorldObjTemplVehicle.cpp
    'Console.getCategory objectTemplate gearDownSpeed',   # LandingGearTemplate, ModuleWorldObjTemplVehicle.cpp
    'Console.getCategory objectTemplate gearDownDelay',   # LandingGearTemplate, ModuleWorldObjTemplVehicle.cpp
    'Console.getCategory objectTemplate invertGear',   # LandingGearTemplate, ModuleWorldObjTemplVehicle.cpp
    'ObjectTemplate.create Rotor rr_cat_26',
    'Console.getCategory objectTemplate changeLodAt',   # RotorTemplate, ModuleWorldObjTemplVehicle.cpp
    'Console.getCategory objectTemplate tolerance',   # RotorTemplate, ModuleWorldObjTemplVehicle.cpp
    'Console.getCategory objectTemplate engineName',   # RotorTemplate, ModuleWorldObjTemplVehicle.cpp
    'Console.getCategory objectTemplate rotationSpeedMod',   # RotorTemplate, ModuleWorldObjTemplVehicle.cpp
    'Console.getCategory objectTemplate rotationSpeedModBlur',   # RotorTemplate, ModuleWorldObjTemplVehicle.cpp
    'Console.getCategory objectTemplate rotationAxle',   # RotorTemplate, ModuleWorldObjTemplVehicle.cpp
    'ObjectTemplate.create Wing rr_cat_27',
    'Console.getCategory objectTemplate listTemplates',   # WingTemplate, ModuleWorldObjTemplVehicle.cpp
    'Console.getCategory objectTemplate pitchOffset',   # WingTemplate, ModuleWorldObjTemplVehicle.cpp
    'Console.getCategory objectTemplate positionOffset',   # WingTemplate, ModuleWorldObjTemplVehicle.cpp
    'Console.getCategory objectTemplate flapLift',   # WingTemplate, ModuleWorldObjTemplVehicle.cpp
    'Console.getCategory objectTemplate regulateToLift',   # WingTemplate, ModuleWorldObjTemplVehicle.cpp
    'Console.getCategory objectTemplate startDelay',   # WingTemplate, ModuleWorldObjTemplVehicle.cpp
    'ObjectTemplate.create ForceObject rr_cat_28',
    'Console.getCategory objectTemplate input',   # ForceObjectTemplate, ModuleWorldObjTemplVehicle.cpp
    'Console.getCategory objectTemplate force',   # ForceObjectTemplate, ModuleWorldObjTemplVehicle.cpp
    'Console.getCategory objectTemplate rotationalForce',   # ForceObjectTemplate, ModuleWorldObjTemplVehicle.cpp
    'Console.getCategory objectTemplate isCounterForce',   # ForceObjectTemplate, ModuleWorldObjTemplVehicle.cpp
    'Console.getCategory objectTemplate onlyWhenOccupied',   # ForceObjectTemplate, ModuleWorldObjTemplVehicle.cpp
    'ObjectTemplate.create Soldier rr_cat_29',
    'Console.getCategory objectTemplate geometry1P',   # SoldierTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate geometry3P',   # SoldierTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate animationSystem1P',   # SoldierTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate setSkeletonCollisionBone',   # SoldierTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate sprintRecoverTime',   # SoldierTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate gasMaskSprintFactor',   # SoldierTemplate, ModuleWorldObjTemplBF.cpp
    'ObjectTemplate.create AnimatedBundle rr_cat_30',
    'Console.getCategory objectTemplate skeleton',   # AnimatedBundleTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate animationSystem1P',   # AnimatedBundleTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate animationSystem3P',   # AnimatedBundleTemplate, ModuleWorldObjTemplBF.cpp
    'ObjectTemplate.create AntennaObject rr_cat_31',
    'Console.getCategory objectTemplate antenna.skeleton',   # AntennaObjectTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate antenna.maxSwayAngle',   # AntennaObjectTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate antenna.stiffness',   # AntennaObjectTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate antenna.damping',   # AntennaObjectTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate antenna.accelerationFactor',   # AntennaObjectTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate antenna.speedFactor',   # AntennaObjectTemplate, ModuleWorldObjTemplBF.cpp
    'ObjectTemplate.create Item rr_cat_32',
    'Console.getCategory objectTemplate itemType',   # ItemTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate yawSpeed',   # ItemTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate team',   # ItemTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate teamChange',   # ItemTemplate, ModuleWorldObjTemplBF.cpp
    'ObjectTemplate.create ItemContainer rr_cat_33',
    'Console.getCategory objectTemplate unlockLevel',   # ItemContainerTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate replaceItem',   # ItemContainerTemplate, ModuleWorldObjTemplBF.cpp
    'ObjectTemplate.create GenericFireArm rr_cat_34',
    'Console.getCategory objectTemplate projectileTemplate',   # GenericFireArmTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate secondaryProjectileTemplate',   # GenericFireArmTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate itemIndex',   # GenericFireArmTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate inheritHeatFromPrimary',   # GenericFireArmTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate blockInputOnRotBundle',   # GenericFireArmTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate cannotFireGuiIndex',   # GenericFireArmTemplate, ModuleWorldObjTemplBF.cpp
    'ObjectTemplate.create GenericProjectile rr_cat_35',
    'Console.getCategory objectTemplate hasOnTimeEffect',   # GenericProjectileTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate timeToLive',   # GenericProjectileTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate distToMinDamage',   # GenericProjectileTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate tracerTemplate',   # GenericProjectileTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate armingDelay',   # GenericProjectileTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate trailEffectTemplate',   # GenericProjectileTemplate, ModuleWorldObjTemplBF.cpp
    'ObjectTemplate.create DestroyableObject rr_cat_36',
    'Console.getCategory objectTemplate respawnDelay',   # DestroyableObjectTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate nrOfRespawns',   # DestroyableObjectTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate usedByAi',   # DestroyableObjectTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate initiallyWalkable',   # DestroyableObjectTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate minCorner',   # DestroyableObjectTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate maxCorner',   # DestroyableObjectTemplate, ModuleWorldObjTemplBF.cpp
    'ObjectTemplate.create DestroyableWindowsBundle rr_cat_37',
    'Console.getCategory objectTemplate respawnDelay',   # DestroyableWindowsBundleTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate windowSizeVector',   # DestroyableWindowsBundleTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate effectTemplateBaseName',   # DestroyableWindowsBundleTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate clientHitDetection',   # DestroyableWindowsBundleTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate setNumWindows',   # DestroyableWindowsBundleTemplate, ModuleWorldObjTemplBF.cpp
    'ObjectTemplate.create ObjectSpawner rr_cat_38',
    'Console.getCategory objectTemplate setObjectTemplate',   # ObjectSpawnerTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate setSpawnDelay',   # ObjectSpawnerTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate timeToLive',   # ObjectSpawnerTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate nrOfObjectToSpawn',   # ObjectSpawnerTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate useButtonRadius',   # ObjectSpawnerTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate holdObject',   # ObjectSpawnerTemplate, ModuleWorldObjTemplBF.cpp
    'ObjectTemplate.create KitPart rr_cat_39',
    'Console.getCategory objectTemplate boneName',   # KitPartTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate copyLinksCount',   # KitPartTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate setTeamGeometry',   # KitPartTemplate, ModuleWorldObjTemplBF.cpp
    'ObjectTemplate.create Kit rr_cat_40',
    'Console.getCategory objectTemplate timeToLiveAfterDeath',   # KitTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate kitType',   # KitTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate unlockIndex',   # KitTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate sprintStaminaDissipationFactor',   # KitTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate abilityRestoreRate',   # KitTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate abilityInVehicleStrength',   # KitTemplate, ModuleWorldObjTemplBF.cpp
    'ObjectTemplate.create MaskObject rr_cat_41',
    'Console.getCategory objectTemplate maskType',   # MaskObjectTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate maskOffset',   # MaskObjectTemplate, ModuleWorldObjTemplBF.cpp
    'ObjectTemplate.create SupplyDepot rr_cat_42',
    'Console.getCategory objectTemplate radius',   # SupplyDepotTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate team',   # SupplyDepotTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate addAmmoType',   # SupplyDepotTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate addVehicleType',   # SupplyDepotTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate setHealth',   # SupplyDepotTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate workOnVehicles',   # SupplyDepotTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate workOnSoldiers',   # SupplyDepotTemplate, ModuleWorldObjTemplBF.cpp
    'ObjectTemplate.create SupplyObject rr_cat_43',
    'Console.getCategory objectTemplate radius',   # SupplyObjectTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate team',   # SupplyObjectTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate healSpeed',   # SupplyObjectTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate healStorageSize',   # SupplyObjectTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate teamFromClosestCP',   # SupplyObjectTemplate, ModuleWorldObjTemplBF.cpp
    'ObjectTemplate.create Obstacle rr_cat_44',
    'Console.getCategory objectTemplate damage',   # ObstacleTemplate, ModuleWorldObjTemplBF.cpp
    'ObjectTemplate.create AreaObject rr_cat_45',
    'Console.getCategory objectTemplate addLinePoint',   # AreaObjectTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate triggerRadius',   # AreaObjectTemplate, ModuleWorldObjTemplBF.cpp
    'ObjectTemplate.create PlayerControlObject rr_cat_46',
    'Console.getCategory objectTemplate seatAnimationSystem',   # PlayerControlObjectTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate seatParent',   # PlayerControlObjectTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate pcoId',   # PlayerControlObjectTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate pcoFlags',   # PlayerControlObjectTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate vehicleCameraShake',   # PlayerControlObjectTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate regulateVerticalPos',   # PlayerControlObjectTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate crewKitIndex',   # PlayerControlObjectTemplate, ModuleWorldObjTemplBF.cpp
    'ObjectTemplate.create Ladder rr_cat_47',
    'Console.getCategory objectTemplate seatAnimationSystem',   # LadderTemplate, ModuleWorldObjTemplBF.cpp
    'ObjectTemplate.create Zipline rr_cat_48',
    'Console.getCategory objectTemplate MaxZiplineLength',   # ZiplineTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate EntryRadius',   # ZiplineTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate collisionStartRadius',   # ZiplineTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate Timeout',   # ZiplineTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate heightOffset',   # ZiplineTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate ziplineSoldierHeight',   # ZiplineTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate distanceCannotEnter',   # ZiplineTemplate, ModuleWorldObjTemplBF.cpp
    'ObjectTemplate.create ZiplineRope rr_cat_49',
    'Console.getCategory objectTemplate ropeScaleFactor',   # ZiplineRopeTemplate, ModuleWorldObjTemplBF.cpp
    'ObjectTemplate.create GrapplingHookRope rr_cat_50',
    'Console.getCategory objectTemplate MaxRopeLength',   # GrapplingHookRopeTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate NumberOfLinks',   # GrapplingHookRopeTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate throwStrength2',   # GrapplingHookRopeTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate dismountCheckOffset',   # GrapplingHookRopeTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate elasticity',   # GrapplingHookRopeTemplate, ModuleWorldObjTemplBF.cpp
    'ObjectTemplate.create TargetObject rr_cat_51',
    'Console.getCategory objectTemplate targetType',   # TargetObjectTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate timeToLive',   # TargetObjectTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate disableWhenEmptyVehicle',   # TargetObjectTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate disableWhenEmptyVehicleDelay',   # TargetObjectTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate disableWhenWreck',   # TargetObjectTemplate, ModuleWorldObjTemplBF.cpp
    'ObjectTemplate.create RemoteControlledObject rr_cat_52',
    'Console.getCategory objectTemplate rcType',   # RemoteControlledObjectTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate minTimeBetweenActivation',   # RemoteControlledObjectTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate uavVehicleTemplate',   # RemoteControlledObjectTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate uavVehicleSpeed',   # RemoteControlledObjectTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate uavVehicleRadius',   # RemoteControlledObjectTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate uavVehicleFlightHeight',   # RemoteControlledObjectTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate uavVehicleSampleResolution',   # RemoteControlledObjectTemplate, ModuleWorldObjTemplBF.cpp
    'ObjectTemplate.create DropVehicle rr_cat_53',
    'Console.getCategory objectTemplate noPassengerTimeToLive',   # DropVehicleTemplate, ModuleWorldObjTemplBF.cpp
    'ObjectTemplate.create TurnableRemoteControlledObject rr_cat_54',
    'Console.getCategory objectTemplate turnVelocity',   # TurnableRemoteControlledObjectTemplate, ModuleWorldObjTemplBF.cpp
    'ObjectTemplate.create AmbientEffectArea rr_cat_55',
    'Console.getCategory objectTemplate radius',   # AmbientEffectAreaTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate triggerId',   # AmbientEffectAreaTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate playAtPlayerPosition',   # AmbientEffectAreaTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate projectOnHeightmap',   # AmbientEffectAreaTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate linkedEffectContainer',   # AmbientEffectAreaTemplate, ModuleWorldObjTemplBF.cpp
    'ObjectTemplate.create Trigger rr_cat_56',
    'Console.getCategory objectTemplate radius',   # TriggerTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate triggerId',   # TriggerTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate events',   # TriggerTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate chance',   # TriggerTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate averageTimeBetweenTests',   # TriggerTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate minimumTimeBetweenTriggering',   # TriggerTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate triggerForEachActivatingPlayer',   # TriggerTemplate, ModuleWorldObjTemplBF.cpp
    'ObjectTemplate.create Triggerable rr_cat_57',
    'Console.getCategory objectTemplate radius',   # TriggerableTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate triggerId',   # TriggerableTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate events',   # TriggerableTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate averageTimeBetweenTests',   # TriggerableTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate triggerForEachActivatingPlayer',   # TriggerableTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate notCycledIfOccupied',   # TriggerableTemplate, ModuleWorldObjTemplBF.cpp
    'ObjectTemplate.create TriggerableTarget rr_cat_58',
    'Console.getCategory objectTemplate movementSpeed',   # TriggerableTargetTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate movementType',   # TriggerableTargetTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate clockwise',   # TriggerableTargetTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate delayBeforeStart',   # TriggerableTargetTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate delayBeforeEnd',   # TriggerableTargetTemplate, ModuleWorldObjTemplBF.cpp
    'ObjectTemplate.create ControlPoint rr_cat_59',
    'Console.getCategory objectTemplate radius',   # ControlPointTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate team',   # ControlPointTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate areaValueTeam1',   # ControlPointTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate showOnMinimap',   # ControlPointTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate HasGreyCapturingState',   # ControlPointTemplate, ModuleWorldObjTemplBF.cpp
    # Component bindings after creating the component on a fresh template.
    'ObjectTemplate.create GenericProjectile rr_cat_c_GenericProjectile',
    'ObjectTemplate.createComponent DefaultDetonationComp',
    'Console.getCategory objectTemplate detonation.explosionMaterial',   # DefaultDetonationCompTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate detonation.explosionRadius',   # DefaultDetonationCompTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate detonation.explosionInnerConeRadius',   # DefaultDetonationCompTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate detonation.flashbangRadiusWithNightVision',   # DefaultDetonationCompTemplate, ModuleWorldObjTemplBF.cpp
    'ObjectTemplate.create GenericFireArm rr_cat_c_GenericFireArm',
    'ObjectTemplate.createComponent FireComp',
    'Console.getCategory objectTemplate fire.roundsPerMinute',   # FireCompTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate fire.fireStartDelay',   # FireCompTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate fire.fireLaunchDelay',   # FireCompTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate fire.fireInput',   # FireCompTemplate, ModuleWorldObjTemplBF.cpp
    'ObjectTemplate.createComponent AmmoComp',
    'Console.getCategory objectTemplate ammo.autoReload',   # AmmoCompTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate ammo.instantReloadOnEnable',   # AmmoCompTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate ammo.ammoType',   # AmmoCompTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate ammo.magSize',   # AmmoCompTemplate, ModuleWorldObjTemplBF.cpp
    'ObjectTemplate.createComponent DefaultZoomComp',
    'Console.getCategory objectTemplate zoom.addZoomFactor',   # DefaultZoomCompTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate zoom.zoomDelay',   # DefaultZoomCompTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate zoom.zoomLod',   # DefaultZoomCompTemplate, ModuleWorldObjTemplBF.cpp
    'Console.getCategory objectTemplate zoom.changeFovDelay',   # DefaultZoomCompTemplate, ModuleWorldObjTemplBF.cpp
    # Restored dedicated bindings (round 9): HUD components, sound, IO. Each: its category, then the
    # binding invoked without arguments (an inactive binding answers 'Unknown object or method!';
    # an active one refuses the missing arguments or, for a property, returns its value). Bindings
    # without arguments that would act (min 0, not a property) are not invoked.
    'Console.getCategory sound masterVolume',   # BfSound.cpp
    'sound.masterVolume',
    'Console.getCategory sound listenerReverb',   # BfSound.cpp
    'sound.listenerReverb',
    'Console.getCategory sound dopplerEffect',   # BfSound.cpp
    'sound.dopplerEffect',
    'Console.getCategory sound removeAllTriggers',   # BfSound.cpp
    'Console.getCategory sound interactiveMode',   # BfSound.cpp
    'sound.interactiveMode',
    'Console.getCategory sound initialize',   # BfSound.cpp
    'sound.initialize',
    'Console.getCategory sound addSound',   # BfSound.cpp
    'sound.addSound',
    'Console.getCategory sound addMenuSound',   # BfSound.cpp
    'sound.addMenuSound',
    'Console.getCategory sound playSound',   # BfSound.cpp
    'sound.playSound',
    'Console.getCategory sound stopSound',   # BfSound.cpp
    'sound.stopSound',
    'Console.getCategory sound tinnitusSetup',   # BfSound.cpp
    'sound.tinnitusSetup',
    'Console.getCategory sound windSetup',   # BfSound.cpp
    'sound.windSetup',
    'Console.getCategory sound addTrigger',   # BfSound.cpp
    'sound.addTrigger',
    'Console.getCategory sound showStats',   # BfSound.cpp
    'sound.showStats',
    'Console.getCategory sound showSoundSources',   # BfSound.cpp
    'sound.showSoundSources',
    'Console.getCategory sound setProperty',   # BfSound.cpp
    'sound.setProperty',
    'Console.getCategory sound getProperty',   # BfSound.cpp
    'sound.getProperty',
    'Console.getCategory sound setReverb',   # BfSound.cpp
    'sound.setReverb',
    'Console.getCategory sound getAllSoundTemplates',   # BfSound.cpp
    'Console.getCategory sound tweakTemplate',   # BfSound.cpp
    'sound.tweakTemplate',
    'Console.getCategory sound loadMusic',   # BfSound.cpp
    'sound.loadMusic',
    'Console.getCategory sound playMusic',   # BfSound.cpp
    'Console.getCategory sound stopMusic',   # BfSound.cpp
    'sound.stopMusic',
    'Console.getCategory sound setVolumeForGroup',   # BfSound.cpp
    'sound.setVolumeForGroup',
    'Console.getCategory sound getVolumeForGroup',   # BfSound.cpp
    'sound.getVolumeForGroup',
    'Console.getCategory controlMap create',   # Module.cpp (FILE 751)
    'controlMap.create',
    'Console.getCategory controlMap setActive',   # Module.cpp (FILE 751)
    'controlMap.setActive',
    'Console.getCategory controlMap deleteControlMap',   # Module.cpp (FILE 751)
    'controlMap.deleteControlMap',
    'Console.getCategory controlMap dump',   # Module.cpp (FILE 751)
    'Console.getCategory controlMap setButtonRiseTime',   # Module.cpp (FILE 751)
    'controlMap.setButtonRiseTime',
    'Console.getCategory controlMap setButtonFallTime',   # Module.cpp (FILE 751)
    'controlMap.setButtonFallTime',
    'Console.getCategory controlMap setDoubleTapTime',   # Module.cpp (FILE 751)
    'controlMap.setDoubleTapTime',
    'Console.getCategory controlMap addAxisToAxisMapping',   # Module.cpp (FILE 751)
    'controlMap.addAxisToAxisMapping',
    'Console.getCategory controlMap addButtonsToAxisMapping',   # Module.cpp (FILE 751)
    'controlMap.addButtonsToAxisMapping',
    'Console.getCategory controlMap addKeyAndButtonToAxisMapping',   # Module.cpp (FILE 751)
    'controlMap.addKeyAndButtonToAxisMapping',
    'Console.getCategory controlMap addButtonAndKeyToAxisMapping',   # Module.cpp (FILE 751)
    'controlMap.addButtonAndKeyToAxisMapping',
    'Console.getCategory controlMap addKeysToAxisMapping',   # Module.cpp (FILE 751)
    'controlMap.addKeysToAxisMapping',
    'Console.getCategory controlMap addButtonToTriggerMapping',   # Module.cpp (FILE 751)
    'controlMap.addButtonToTriggerMapping',
    'Console.getCategory controlMap AddKeyToTriggerMapping',   # Module.cpp (FILE 751)
    'controlMap.AddKeyToTriggerMapping',
    'Console.getCategory controlMap setAxisScale',   # Module.cpp (FILE 751)
    'controlMap.setAxisScale',
    'Console.getCategory controlMap setYawFactor',   # Module.cpp (FILE 751)
    'controlMap.setYawFactor',
    'Console.getCategory controlMap setPitchFactor',   # Module.cpp (FILE 751)
    'controlMap.setPitchFactor',
    'Console.getCategory controlMap addAxisToTriggerMapping',   # Module.cpp (FILE 751)
    'controlMap.addAxisToTriggerMapping',
    'Console.getCategory controlMap InvertMouse',   # Module.cpp (FILE 751)
    'controlMap.InvertMouse',
    'Console.getCategory controlMap mouseSensitivity',   # Module.cpp (FILE 751)
    'controlMap.mouseSensitivity',
    'Console.getCategory controlMap keyboardSensitivity',   # Module.cpp (FILE 751)
    'controlMap.keyboardSensitivity',
    'Console.getCategory fileManager addPath',   # Module.cpp (FILE 751)
    'fileManager.addPath',
    'Console.getCategory fileManager mountArchive',   # Module.cpp (FILE 751)
    'fileManager.mountArchive',
    'Console.getCategory fileManager fileExists',   # Module.cpp (FILE 751)
    'fileManager.fileExists',
    'Console.getCategory fileManager deleteFile',   # Module.cpp (FILE 751)
    'fileManager.deleteFile',
    'Console.getCategory fileManager moveFile',   # Module.cpp (FILE 751)
    'fileManager.moveFile',
    'Console.getCategory fileManager copyFile',   # Module.cpp (FILE 751)
    'fileManager.copyFile',
    'ObjectTemplate.create PlayerControlObject rr_hud_0',
    'ObjectTemplate.createComponent PostProcess',
    'Console.getCategory objectTemplate postProcess.tvInterference',   # ModuleHudComp.cpp
    'objectTemplate.postProcess.tvInterference',
    'Console.getCategory objectTemplate postProcess.tvDistortionRoll',   # ModuleHudComp.cpp
    'objectTemplate.postProcess.tvDistortionRoll',
    'Console.getCategory objectTemplate postProcess.tvDistortionFreq',   # ModuleHudComp.cpp
    'objectTemplate.postProcess.tvDistortionFreq',
    'Console.getCategory objectTemplate postProcess.tvDistortionScale',   # ModuleHudComp.cpp
    'objectTemplate.postProcess.tvDistortionScale',
    'ObjectTemplate.create PlayerControlObject rr_hud_1',
    'ObjectTemplate.createComponent VehicleHud',
    'Console.getCategory objectTemplate vehicleHud.guiIndex',   # ModuleHudComp.cpp
    'objectTemplate.vehicleHud.guiIndex',
    'Console.getCategory objectTemplate vehicleHud.hudName',   # ModuleHudComp.cpp
    'objectTemplate.vehicleHud.hudName',
    'Console.getCategory objectTemplate vehicleHud.vehicleIcon',   # ModuleHudComp.cpp
    'objectTemplate.vehicleHud.vehicleIcon',
    'Console.getCategory objectTemplate vehicleHud.addVehicleIcon',   # ModuleHudComp.cpp
    'objectTemplate.vehicleHud.addVehicleIcon',
    'Console.getCategory objectTemplate vehicleHud.AbilityIcon',   # ModuleHudComp.cpp
    'objectTemplate.vehicleHud.AbilityIcon',
    'Console.getCategory objectTemplate vehicleHud.addAbilityIcon',   # ModuleHudComp.cpp
    'objectTemplate.vehicleHud.addAbilityIcon',
    'ObjectTemplate.create GenericFireArm rr_hud_2',
    'ObjectTemplate.createComponent WeaponHud',
    'Console.getCategory objectTemplate weaponHud.guiIndex',   # ModuleHudComp.cpp
    'objectTemplate.weaponHud.guiIndex',
    'Console.getCategory objectTemplate weaponHud.altGuiIndex',   # ModuleHudComp.cpp
    'objectTemplate.weaponHud.altGuiIndex',
    'Console.getCategory objectTemplate weaponHud.hudName',   # ModuleHudComp.cpp
    'objectTemplate.weaponHud.hudName',
    'Console.getCategory objectTemplate weaponHud.enableMouse',   # ModuleHudComp.cpp
    'objectTemplate.weaponHud.enableMouse',
    'Console.getCategory objectTemplate weaponHud.crosshairIcon',   # ModuleHudComp.cpp
    'objectTemplate.weaponHud.crosshairIcon',
    'Console.getCategory objectTemplate weaponHud.crosshairIconSize',   # ModuleHudComp.cpp
    'objectTemplate.weaponHud.crosshairIconSize',
    'ObjectTemplate.create PlayerControlObject rr_hud_3',
    'ObjectTemplate.createComponent AbilityHud',
    'Console.getCategory objectTemplate abilityHud.healingSound',   # ModuleHudComp.cpp
    'objectTemplate.abilityHud.healingSound',
    'Console.getCategory objectTemplate abilityHud.repairingSound',   # ModuleHudComp.cpp
    'objectTemplate.abilityHud.repairingSound',
    'Console.getCategory objectTemplate abilityHud.ammoSound',   # ModuleHudComp.cpp
    'objectTemplate.abilityHud.ammoSound',
    'ObjectTemplate.create PlayerControlObject rr_hud_4',
    'ObjectTemplate.createComponent WarningHud',
    'Console.getCategory objectTemplate warningHud.warningType',   # ModuleHudComp.cpp
    'objectTemplate.warningHud.warningType',
    'Console.getCategory objectTemplate warningHud.firstWarningSound',   # ModuleHudComp.cpp
    'objectTemplate.warningHud.firstWarningSound',
    'Console.getCategory objectTemplate warningHud.secondWarningSound',   # ModuleHudComp.cpp
    'objectTemplate.warningHud.secondWarningSound',
    'Console.getCategory objectTemplate warningHud.warningIcon',   # ModuleHudComp.cpp
    'objectTemplate.warningHud.warningIcon',
    'ObjectTemplate.create PlayerControlObject rr_hud_5',
    'ObjectTemplate.createComponent HelpHud',
    'Console.getCategory objectTemplate helpHud.helpStringKey',   # ModuleHudComp.cpp
    'objectTemplate.helpHud.helpStringKey',
    'Console.getCategory objectTemplate helpHud.helpSoundKey',   # ModuleHudComp.cpp
    'objectTemplate.helpHud.helpSoundKey',
    'Console.getCategory objectTemplate helpHud.altHelpStringKey',   # ModuleHudComp.cpp
    'objectTemplate.helpHud.altHelpStringKey',
    'Console.getCategory objectTemplate helpHud.altHelpSoundKey',   # ModuleHudComp.cpp
    'objectTemplate.helpHud.altHelpSoundKey',
    'Console.getCategory objectTemplate helpHud.closeToHelpStringKeyNeutral',   # ModuleHudComp.cpp
    'objectTemplate.helpHud.closeToHelpStringKeyNeutral',
    'Console.getCategory objectTemplate helpHud.closeToHelpSoundKeyNeutral',   # ModuleHudComp.cpp
    'objectTemplate.helpHud.closeToHelpSoundKeyNeutral',
    'ObjectTemplate.create PlayerControlObject rr_hud_6',
    'ObjectTemplate.createComponent StrategicObject',
    'Console.getCategory objectTemplate strategicObject.strategicObjectName',   # ModuleHudComp.cpp
    'objectTemplate.strategicObject.strategicObjectName',
    'Console.getCategory objectTemplate strategicObject.destroyedIcon',   # ModuleHudComp.cpp
    'objectTemplate.strategicObject.destroyedIcon',
    'Console.getCategory objectTemplate strategicObject.intactIcon',   # ModuleHudComp.cpp
    'objectTemplate.strategicObject.intactIcon',
    'Console.getCategory objectTemplate strategicObject.part',   # ModuleHudComp.cpp
    'objectTemplate.strategicObject.part',
    'Console.getCategory objectTemplate strategicObject.3dMapIcon',   # ModuleHudComp.cpp
    'objectTemplate.strategicObject.3dMapIcon',
    'Console.getCategory objectTemplate strategicObject.isOnePiece',   # ModuleHudComp.cpp
    'objectTemplate.strategicObject.isOnePiece',
    'Console.getCategory NoSuchObject noSuchMethod',
    'Console.getCategory ObjectTemplate',
    'Console.getCategory',
]

state = {'n': 0, 'frames': -1, 'stage': 0}


def emit(kind, name, value):
    state['n'] = state['n'] + 1
    f = open(OUT + 'scenario.log', 'a')
    f.write('%d\t%s\t%s\t%s\n' % (state['n'], kind, name, repr(value)))
    f.close()


def rcon(cmd):
    try:
        value = host.rcon_invoke(cmd)
    except Exception, e:
        value = ['exception', e.__class__.__name__, str(e)]
    emit('rcon', cmd, value)


def on_status(status):
    emit('status', 'gameStatus', status)
    if status == 1 and state['stage'] == 0 and state['frames'] < 0:
        state['frames'] = 0


def init():
    emit('admin', 'init', 0)
    host.registerGameStatusHandler(on_status)
    emit('stage', 'boot', 'categories')
    for cmd in COMMANDS:
        rcon(cmd)


def shutdown():
    emit('admin', 'shutdown', state['stage'])
    try:
        host.unregisterGameStatusHandler(on_status)
    except Exception, e:
        emit('error', 'shutdown', [e.__class__.__name__, str(e)])


def update():
    try:
        if state['frames'] < 0 or state['stage'] == 1:
            return
        state['frames'] = state['frames'] + 1
        if state['frames'] < SETTLE_FRAMES:
            return
        state['stage'] = 1
        emit('action', 'quit', 1)
        rcon('quit')
    except Exception:
        kind, value = sys.exc_info()[:2]
        emit('error', 'update', [str(kind), str(value)])
