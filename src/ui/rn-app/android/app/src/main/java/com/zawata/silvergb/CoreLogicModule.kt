package com.zawata.silvergb

import com.facebook.react.bridge.ReactApplicationContext
import com.facebook.react.module.annotations.ReactModule
import com.zawata.silvergb.specs.NativeCoreLogicSpec

@ReactModule(name = CoreLogicModule.NAME)
class CoreLogicModule(reactContext: ReactApplicationContext) :
    NativeCoreLogicSpec(reactContext) {

    override fun install(): Boolean {
        val runtimePtr = reactApplicationContext.javaScriptContextHolder?.get() ?: return false
        return nativeInstallJsi(runtimePtr)
    }

    override fun setInput(buttonMask: Double) {
        nativeSetInput(buttonMask.toInt())
    }

    companion object {
        const val NAME = "CoreLogicModule"

        @JvmStatic external fun nativeInstallJsi(runtimePtr: Long): Boolean
        @JvmStatic external fun nativeSetInput(buttonMask: Int)
    }
}
