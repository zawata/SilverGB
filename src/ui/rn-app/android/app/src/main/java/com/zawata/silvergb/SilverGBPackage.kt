package com.zawata.silvergb

import com.facebook.react.BaseReactPackage
import com.facebook.react.bridge.NativeModule
import com.facebook.react.bridge.ReactApplicationContext
import com.facebook.react.module.model.ReactModuleInfo
import com.facebook.react.module.model.ReactModuleInfoProvider

class SilverGBPackage : BaseReactPackage() {
    override fun getModule(name: String, ctx: ReactApplicationContext): NativeModule? =
        when (name) {
            CoreLogicModule.NAME -> CoreLogicModule(ctx)
            MaterialYouModule.NAME -> MaterialYouModule(ctx)
            RomLibraryModule.NAME -> RomLibraryModule(ctx)
            else -> null
        }

    override fun getReactModuleInfoProvider(): ReactModuleInfoProvider =
        ReactModuleInfoProvider {
            mapOf(
                CoreLogicModule.NAME to ReactModuleInfo(
                    CoreLogicModule.NAME,
                    CoreLogicModule::class.java.name,
                    /* canOverrideExistingModule */ false,
                    /* needsEagerInit */ false,
                    /* isCxxModule */ false,
                    /* isTurboModule */ true,
                ),
                MaterialYouModule.NAME to ReactModuleInfo(
                    MaterialYouModule.NAME,
                    MaterialYouModule::class.java.name,
                    false, false, false, true,
                ),
                RomLibraryModule.NAME to ReactModuleInfo(
                    RomLibraryModule.NAME,
                    RomLibraryModule::class.java.name,
                    false, false, false, true,
                ),
            )
        }
}
