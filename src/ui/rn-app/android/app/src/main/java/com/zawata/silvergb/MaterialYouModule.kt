package com.zawata.silvergb

import android.content.res.Configuration
import androidx.core.content.ContextCompat
import com.facebook.react.bridge.Arguments
import com.facebook.react.bridge.LifecycleEventListener
import com.facebook.react.bridge.Promise
import com.facebook.react.bridge.ReactApplicationContext
import com.facebook.react.bridge.WritableMap
import com.facebook.react.module.annotations.ReactModule
import com.facebook.react.modules.core.DeviceEventManagerModule
import com.zawata.silvergb.specs.NativeMaterialYouSpec

@ReactModule(name = MaterialYouModule.NAME)
class MaterialYouModule(private val reactContext: ReactApplicationContext) :
    NativeMaterialYouSpec(reactContext), LifecycleEventListener {

    init {
        reactContext.addLifecycleEventListener(this)
    }

    override fun getTheme(promise: Promise) {
        try {
            promise.resolve(buildSnapshot())
        } catch (t: Throwable) {
            promise.reject("MATERIAL_YOU_FAILED", t)
        }
    }

    override fun addListener(eventName: String) { /* RN bookkeeping */ }

    override fun removeListeners(count: Double) { /* RN bookkeeping */ }

    override fun onHostResume() {
        emit(buildSnapshot())
    }

    override fun onHostPause() {}
    override fun onHostDestroy() {}

    private fun emit(payload: WritableMap) {
        reactContext
            .getJSModule(DeviceEventManagerModule.RCTDeviceEventEmitter::class.java)
            .emit("MaterialYouChanged", payload)
    }

    private fun buildSnapshot(): WritableMap {
        val out = Arguments.createMap()
        out.putMap("light", buildPalette(dark = false))
        out.putMap("dark", buildPalette(dark = true))
        return out
    }

    private fun buildPalette(dark: Boolean): WritableMap {
        val ctx = if (dark) {
            val cfg = Configuration(reactContext.resources.configuration)
            cfg.uiMode = (cfg.uiMode and Configuration.UI_MODE_NIGHT_MASK.inv()) or
                Configuration.UI_MODE_NIGHT_YES
            reactContext.createConfigurationContext(cfg)
        } else {
            reactContext
        }

        fun hex(resId: Int): String {
            val c = ContextCompat.getColor(ctx, resId)
            return String.format("#%06X", 0xFFFFFF and c)
        }

        val m = Arguments.createMap()
        m.putString("primary", hex(android.R.color.system_accent1_600))
        m.putString("onPrimary", hex(android.R.color.system_accent1_0))
        m.putString("primaryContainer", hex(android.R.color.system_accent1_100))
        m.putString("onPrimaryContainer", hex(android.R.color.system_accent1_900))
        m.putString("secondary", hex(android.R.color.system_accent2_600))
        m.putString("onSecondary", hex(android.R.color.system_accent2_0))
        m.putString("secondaryContainer", hex(android.R.color.system_accent2_100))
        m.putString("onSecondaryContainer", hex(android.R.color.system_accent2_900))
        m.putString("tertiary", hex(android.R.color.system_accent3_600))
        m.putString("onTertiary", hex(android.R.color.system_accent3_0))
        m.putString("tertiaryContainer", hex(android.R.color.system_accent3_100))
        m.putString("onTertiaryContainer", hex(android.R.color.system_accent3_900))
        m.putString("background", hex(android.R.color.system_neutral1_10))
        m.putString("onBackground", hex(android.R.color.system_neutral1_900))
        m.putString("surface", hex(android.R.color.system_neutral1_50))
        m.putString("onSurface", hex(android.R.color.system_neutral1_900))
        m.putString("surfaceVariant", hex(android.R.color.system_neutral2_100))
        m.putString("onSurfaceVariant", hex(android.R.color.system_neutral2_700))
        m.putString("outline", hex(android.R.color.system_neutral2_500))
        m.putString("outlineVariant", hex(android.R.color.system_neutral2_200))
        return m
    }

    companion object {
        const val NAME = "MaterialYouModule"
    }
}
