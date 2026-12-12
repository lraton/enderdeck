package dev.enderdeck.mobile.ui

import android.graphics.Bitmap
import android.media.MediaPlayer
import androidx.compose.foundation.BorderStroke
import androidx.compose.foundation.Canvas
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.clickable
import androidx.compose.foundation.interaction.MutableInteractionSource
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.Surface
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.DisposableEffect
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableIntStateOf
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.FilterQuality
import androidx.compose.ui.graphics.asImageBitmap
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.text.font.FontFamily
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.IntOffset
import androidx.compose.ui.unit.IntSize
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.delay
import kotlinx.coroutines.isActive
import kotlinx.coroutines.withContext
import java.io.DataInputStream
import java.util.zip.GZIPInputStream
import kotlin.math.roundToInt

private const val ASCII_RAMP = " .:-=+*#%@"

private class BadAppleVideo(
    val width: Int,
    val height: Int,
    val fps: Int,
    val frameCount: Int,
    val packedFrames: ByteArray
) {
    val bytesPerFrame: Int = (width * height) / 8
}

@Composable
fun BadAppleEasterEggOverlay(onClose: () -> Unit) {
    val context = LocalContext.current
    var video by remember { mutableStateOf<BadAppleVideo?>(null) }
    var loadFailed by remember { mutableStateOf(false) }
    var asciiMode by remember { mutableStateOf(false) }
    var muted by remember { mutableStateOf(false) }
    var frameIdx by remember { mutableIntStateOf(0) }
    var restartSignal by remember { mutableIntStateOf(0) }

    val mediaPlayer = remember { MediaPlayer() }
    var audioReady by remember { mutableStateOf(false) }

    // Load compressed 1-bit BAP1 video frames from assets/bad_apple.bin.gz
    LaunchedEffect(Unit) {
        val loaded = withContext(Dispatchers.IO) {
            try {
                context.assets.open("bad_apple.bin.gz").use { rawStream ->
                    DataInputStream(GZIPInputStream(rawStream).buffered()).use { dis ->
                        val magic = ByteArray(4)
                        dis.readFully(magic)
                        if (String(magic, Charsets.US_ASCII) != "BAP1") {
                            return@withContext null
                        }
                        val w = dis.readUnsignedShort()
                        val h = dis.readUnsignedShort()
                        val fps = dis.readUnsignedShort().coerceAtLeast(1)
                        val count = dis.readInt().coerceAtLeast(1)
                        val bytesPerFrame = (w * h) / 8
                        val allFrames = ByteArray(count * bytesPerFrame)
                        val delta = ByteArray(bytesPerFrame)
                        val prev = ByteArray(bytesPerFrame)
                        for (f in 0 until count) {
                            dis.readFully(delta)
                            val offset = f * bytesPerFrame
                            for (i in 0 until bytesPerFrame) {
                                val v = (prev[i].toInt() xor delta[i].toInt()).toByte()
                                prev[i] = v
                                allFrames[offset + i] = v
                            }
                        }
                        BadAppleVideo(w, h, fps, count, allFrames)
                    }
                }
            } catch (_: Exception) {
                null
            }
        }
        if (loaded != null) {
            video = loaded
        } else {
            loadFailed = true
        }
    }

    // Load original MP3 audio from assets/bad_apple.mp3
    DisposableEffect(Unit) {
        try {
            context.assets.openFd("bad_apple.mp3").use { afd ->
                mediaPlayer.setDataSource(afd.fileDescriptor, afd.startOffset, afd.length)
                mediaPlayer.isLooping = true
                mediaPlayer.prepare()
                mediaPlayer.start()
                audioReady = true
            }
        } catch (_: Exception) {
            audioReady = false
        }
        onDispose {
            try {
                if (mediaPlayer.isPlaying) mediaPlayer.stop()
            } catch (_: Exception) {
            }
            try {
                mediaPlayer.release()
            } catch (_: Exception) {
            }
        }
    }

    LaunchedEffect(muted, audioReady) {
        if (audioReady) {
            val vol = if (muted) 0f else 1f
            try {
                mediaPlayer.setVolume(vol, vol)
            } catch (_: Exception) {
            }
        }
    }

    // Sync video frame index to MediaPlayer position (or monotonic clock fallback)
    LaunchedEffect(video, audioReady, restartSignal) {
        val vid = video ?: return@LaunchedEffect
        val startMs = System.currentTimeMillis()
        while (isActive) {
            val posMs = if (audioReady) {
                try {
                    mediaPlayer.currentPosition.toLong().coerceAtLeast(0L)
                } catch (_: Exception) {
                    System.currentTimeMillis() - startMs
                }
            } else {
                System.currentTimeMillis() - startMs
            }
            frameIdx = ((posMs * vid.fps) / 1000L).toInt() % vid.frameCount
            delay(30L)
        }
    }

    Box(
        modifier = Modifier
            .fillMaxSize()
            .background(Color.Black)
            .clickable(
                interactionSource = remember { MutableInteractionSource() },
                indication = null,
                onClick = {}
            )
    ) {
        val vid = video
        if (vid != null) {
            if (asciiMode) {
                val asciiText = remember(vid, frameIdx) {
                    renderPackedFrameAscii(vid, frameIdx)
                }
                Box(
                    modifier = Modifier
                        .fillMaxSize()
                        .padding(top = 48.dp, bottom = 8.dp, start = 8.dp, end = 8.dp),
                    contentAlignment = Alignment.Center
                ) {
                    Text(
                        text = asciiText,
                        fontFamily = FontFamily.Monospace,
                        fontSize = 8.sp,
                        lineHeight = 8.5.sp,
                        color = Color.White
                    )
                }
            } else {
                val pixelBuf = remember(vid) { IntArray(vid.width * vid.height) }
                val bitmap = remember(vid) {
                    Bitmap.createBitmap(vid.width, vid.height, Bitmap.Config.ARGB_8888)
                }
                val imageBitmap = remember(bitmap) { bitmap.asImageBitmap() }

                unpackFrameToPixels(vid, frameIdx, pixelBuf)
                bitmap.setPixels(pixelBuf, 0, vid.width, 0, 0, vid.width, vid.height)

                Canvas(
                    modifier = Modifier
                        .fillMaxSize()
                        .padding(top = 44.dp)
                ) {
                    val availW = size.width
                    val availH = size.height
                    val aspect = vid.width.toFloat() / vid.height.toFloat()
                    val dstW: Int
                    val dstH: Int
                    if (availW / availH > aspect) {
                        dstH = availH.roundToInt()
                        dstW = (availH * aspect).roundToInt()
                    } else {
                        dstW = availW.roundToInt()
                        dstH = (availW / aspect).roundToInt()
                    }
                    val left = ((availW - dstW) / 2f).roundToInt()
                    val top = ((availH - dstH) / 2f).roundToInt()
                    drawImage(
                        image = imageBitmap,
                        dstOffset = IntOffset(left, top),
                        dstSize = IntSize(dstW, dstH),
                        filterQuality = FilterQuality.None
                    )
                }
            }
        } else {
            Column(
                modifier = Modifier.fillMaxSize(),
                verticalArrangement = Arrangement.Center,
                horizontalAlignment = Alignment.CenterHorizontally
            ) {
                Text(
                    text = if (loadFailed) {
                        "Bad Apple!! asset not bundled in this local build."
                    } else {
                        "Loading Bad Apple!! PV..."
                    },
                    fontFamily = FontFamily.Monospace,
                    fontSize = 13.sp,
                    color = Color.White
                )
                if (loadFailed) {
                    Spacer(Modifier.height(6.dp))
                    Text(
                        text = "Run scripts/build_bad_apple_asset.py or use the CI APK.",
                        fontFamily = FontFamily.Monospace,
                        fontSize = 11.sp,
                        color = Color(0xFF94A3B8)
                    )
                }
            }
        }

        // Top HUD Bar
        Row(
            modifier = Modifier
                .fillMaxWidth()
                .background(Color.Black.copy(alpha = 0.78f))
                .border(1.dp, Color(0xFF2A2A2A))
                .padding(horizontal = 12.dp, vertical = 8.dp),
            verticalAlignment = Alignment.CenterVertically,
            horizontalArrangement = Arrangement.SpaceBetween
        ) {
            Row(verticalAlignment = Alignment.CenterVertically) {
                Text(
                    text = "BAD APPLE!! // ORIGINAL PV",
                    fontFamily = FontFamily.Monospace,
                    fontWeight = FontWeight.Bold,
                    fontSize = 12.sp,
                    color = Color(0xFF4ADE80)
                )
                if (vid != null) {
                    Spacer(Modifier.width(10.dp))
                    Text(
                        text = "${frameIdx.toString().padStart(4, '0')}/${vid.frameCount} · ${vid.fps} FPS",
                        fontFamily = FontFamily.Monospace,
                        fontSize = 11.sp,
                        color = Color(0xFF94A3B8)
                    )
                }
            }

            Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                HudPill(
                    label = if (asciiMode) "[PIXEL]" else "[ASCII]",
                    active = asciiMode,
                    onClick = { asciiMode = !asciiMode }
                )
                HudPill(
                    label = if (muted) "[UNMUTE]" else "[MUTE]",
                    active = muted,
                    onClick = { muted = !muted }
                )
                HudPill(
                    label = "[RESTART]",
                    active = false,
                    onClick = {
                        if (audioReady) {
                            try {
                                mediaPlayer.seekTo(0)
                                if (!mediaPlayer.isPlaying) mediaPlayer.start()
                            } catch (_: Exception) {
                            }
                        }
                        frameIdx = 0
                        restartSignal++
                    }
                )
                HudPill(
                    label = "[EXIT]",
                    active = false,
                    accent = Color(0xFFEF4444),
                    onClick = onClose
                )
            }
        }
    }
}

@Composable
private fun HudPill(
    label: String,
    active: Boolean,
    accent: Color = Color(0xFF4ADE80),
    onClick: () -> Unit
) {
    Surface(
        onClick = onClick,
        shape = RoundedCornerShape(6.dp),
        color = if (active) accent.copy(alpha = 0.2f) else Color(0xFF14181E),
        border = BorderStroke(1.dp, if (active) accent else Color(0xFF334155))
    ) {
        Text(
            text = label,
            fontFamily = FontFamily.Monospace,
            fontSize = 11.sp,
            fontWeight = FontWeight.Bold,
            color = if (active) accent else Color.White,
            modifier = Modifier.padding(horizontal = 10.dp, vertical = 4.dp)
        )
    }
}

private fun unpackFrameToPixels(vid: BadAppleVideo, frameIdx: Int, out: IntArray) {
    val base = frameIdx * vid.bytesPerFrame
    val frames = vid.packedFrames
    var px = 0
    for (byteIdx in 0 until vid.bytesPerFrame) {
        val b = frames[base + byteIdx].toInt()
        for (bit in 7 downTo 0) {
            out[px++] = if (((b ushr bit) and 1) != 0) 0xFFFFFFFF.toInt() else 0xFF000000.toInt()
        }
    }
}

private fun renderPackedFrameAscii(vid: BadAppleVideo, frameIdx: Int): String {
    val cols = 48
    val rows = 24
    val cellW = (vid.width / cols).coerceAtLeast(1)
    val cellH = (vid.height / rows).coerceAtLeast(1)
    val base = frameIdx * vid.bytesPerFrame
    val frames = vid.packedFrames
    val sb = StringBuilder(rows * (cols + 1))

    for (r in 0 until rows) {
        val y0 = r * cellH
        for (c in 0 until cols) {
            val x0 = c * cellW
            var lit = 0
            var total = 0
            for (dy in 0 until cellH) {
                val y = y0 + dy
                if (y >= vid.height) continue
                for (dx in 0 until cellW) {
                    val x = x0 + dx
                    if (x >= vid.width) continue
                    val p = y * vid.width + x
                    val b = frames[base + (p ushr 3)].toInt()
                    if (((b ushr (7 - (p and 7))) and 1) != 0) {
                        lit++
                    }
                    total++
                }
            }
            val density = if (total > 0) lit.toFloat() / total.toFloat() else 0f
            val idx = (density.coerceIn(0f, 1f) * (ASCII_RAMP.length - 1)).roundToInt()
            sb.append(ASCII_RAMP[idx])
        }
        if (r < rows - 1) sb.append('\n')
    }
    return sb.toString()
}
