package dev.enderdeck.mobile.data

import android.content.Context
import dev.enderdeck.mobile.model.DeckButton
import dev.enderdeck.mobile.model.MobileSettings
import dev.enderdeck.mobile.model.RotationLockMode
import dev.enderdeck.mobile.model.VolumeKeysMode
import dev.enderdeck.mobile.model.defaultDeckButtons
import org.json.JSONArray
import org.json.JSONObject

class SettingsStore(context: Context) {
    private val prefs = context.getSharedPreferences("enderdeck_mobile_prefs", Context.MODE_PRIVATE)

    fun loadSettings(): MobileSettings {
        return MobileSettings(
            brightness = prefs.getInt("brightness", 85).coerceIn(10, 100),
            keepScreenOn = prefs.getBoolean("keepScreenOn", true),
            immersiveFullscreen = prefs.getBoolean("immersiveFullscreen", true),
            amoledBlack = prefs.getBoolean("amoledBlack", false),
            uiStyle = prefs.getInt("uiStyle", 0).coerceIn(0, 2),
            dimTimeoutIdx = prefs.getInt("dimTimeoutIdx", 0).coerceIn(0, 3),
            volumeKeysMode = VolumeKeysMode.fromId(prefs.getInt("volumeKeysMode", 0)),
            hapticsEnabled = prefs.getBoolean("hapticsEnabled", true),
            soundsEnabled = prefs.getBoolean("soundsEnabled", true),
            startupTab = prefs.getInt("startupTab", 0).coerceIn(0, 4),
            rotationLock = RotationLockMode.fromId(prefs.getInt("rotationLock", 0)),
            usbPort = prefs.getInt("usbPort", 17351).coerceIn(1024, 65535)
        )
    }

    fun saveSettings(s: MobileSettings) {
        prefs.edit()
            .putInt("brightness", s.brightness)
            .putBoolean("keepScreenOn", s.keepScreenOn)
            .putBoolean("immersiveFullscreen", s.immersiveFullscreen)
            .putBoolean("amoledBlack", s.amoledBlack)
            .putInt("uiStyle", s.uiStyle)
            .putInt("dimTimeoutIdx", s.dimTimeoutIdx)
            .putInt("volumeKeysMode", s.volumeKeysMode.id)
            .putBoolean("hapticsEnabled", s.hapticsEnabled)
            .putBoolean("soundsEnabled", s.soundsEnabled)
            .putInt("startupTab", s.startupTab)
            .putInt("rotationLock", s.rotationLock.id)
            .putInt("usbPort", s.usbPort)
            .apply()
    }

    fun loadButtons(): List<DeckButton> {
        val raw = prefs.getString("deck_buttons_json", null) ?: return defaultDeckButtons()
        return try {
            val arr = JSONArray(raw)
            val defaults = defaultDeckButtons().toMutableList()
            for (i in 0 until arr.length()) {
                val obj = arr.getJSONObject(i)
                val p = obj.optInt("page", 0)
                val idx = obj.optInt("index", 0)
                val slot = defaults.indexOfFirst { it.page == p && it.index == idx }
                if (slot >= 0) {
                    defaults[slot] = DeckButton(
                        page = p,
                        index = idx,
                        id = obj.optString("id", defaults[slot].id),
                        label = obj.optString("label", defaults[slot].label),
                        color = obj.optLong("color", defaults[slot].color),
                        activeToggle = obj.optBoolean("activeToggle", false)
                    )
                }
            }
            defaults
        } catch (_: Exception) {
            defaultDeckButtons()
        }
    }

    fun saveButtons(buttons: List<DeckButton>) {
        val arr = JSONArray()
        buttons.forEach { b ->
            arr.put(
                JSONObject().apply {
                    put("page", b.page)
                    put("index", b.index)
                    put("id", b.id)
                    put("label", b.label)
                    put("color", b.color)
                    put("activeToggle", b.activeToggle)
                }
            )
        }
        prefs.edit().putString("deck_buttons_json", arr.toString()).apply()
    }
}
