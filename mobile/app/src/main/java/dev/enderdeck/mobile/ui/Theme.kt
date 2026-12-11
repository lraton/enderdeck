package dev.enderdeck.mobile.ui

import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.darkColorScheme
import androidx.compose.runtime.Composable
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.unit.Dp
import androidx.compose.ui.unit.dp

object DeckPalette {
    val BgDefault = Color(0xFF0B1117)
    val BgAmoled = Color(0xFF000000)
    val SurfaceDefault = Color(0xFF131B24)
    val SurfaceAmoled = Color(0xFF0A0E13)
    val SurfaceElevated = Color(0xFF1A2531)
    val Border = Color(0xFF233140)
    val Accent = Color(0xFF4ADE80)
    val Cyan = Color(0xFF38BDF8)
    val Amber = Color(0xFFF59E0B)
    val Red = Color(0xFFEF4444)
    val TextPrimary = Color(0xFFF1F5F9)
    val TextMuted = Color(0xFF94A3B8)
}

fun cardCornerRadius(uiStyle: Int): Dp = when (uiStyle) {
    1 -> 4.dp   // Flat
    2 -> 8.dp   // Minimal
    else -> 16.dp // Rounded
}

@Composable
fun EnderDeckTheme(
    amoledBlack: Boolean,
    content: @Composable () -> Unit
) {
    val bg = if (amoledBlack) DeckPalette.BgAmoled else DeckPalette.BgDefault
    val surface = if (amoledBlack) DeckPalette.SurfaceAmoled else DeckPalette.SurfaceDefault

    MaterialTheme(
        colorScheme = darkColorScheme(
            primary = DeckPalette.Accent,
            secondary = DeckPalette.Cyan,
            background = bg,
            surface = surface,
            onPrimary = Color(0xFF052E16),
            onBackground = DeckPalette.TextPrimary,
            onSurface = DeckPalette.TextPrimary,
            error = DeckPalette.Red
        ),
        content = content
    )
}
