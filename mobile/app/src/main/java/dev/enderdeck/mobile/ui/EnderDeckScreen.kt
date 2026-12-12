package dev.enderdeck.mobile.ui

import android.os.Build
import android.view.RoundedCorner
import androidx.compose.animation.AnimatedVisibility
import androidx.compose.foundation.BorderStroke
import androidx.compose.foundation.ExperimentalFoundationApi
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.clickable
import androidx.compose.foundation.combinedClickable
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.PaddingValues
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxHeight
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.lazy.items
import androidx.compose.foundation.pager.HorizontalPager
import androidx.compose.foundation.pager.rememberPagerState
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.shape.CircleShape
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.foundation.verticalScroll
import androidx.compose.material.icons.Icons
import androidx.compose.material.icons.rounded.Apps
import androidx.compose.material.icons.rounded.Bedtime
import androidx.compose.material.icons.rounded.Build
import androidx.compose.material.icons.rounded.Calculate
import androidx.compose.material.icons.rounded.Check
import androidx.compose.material.icons.rounded.Close
import androidx.compose.material.icons.rounded.Code
import androidx.compose.material.icons.rounded.ContentCut
import androidx.compose.material.icons.rounded.Email
import androidx.compose.material.icons.rounded.Folder
import androidx.compose.material.icons.rounded.GraphicEq
import androidx.compose.material.icons.rounded.GridView
import androidx.compose.material.icons.rounded.Lock
import androidx.compose.material.icons.rounded.Memory
import androidx.compose.material.icons.rounded.Mic
import androidx.compose.material.icons.rounded.MicOff
import androidx.compose.material.icons.rounded.MusicNote
import androidx.compose.material.icons.rounded.Notifications
import androidx.compose.material.icons.rounded.Pause
import androidx.compose.material.icons.rounded.PlayArrow
import androidx.compose.material.icons.rounded.Public
import androidx.compose.material.icons.rounded.Refresh
import androidx.compose.material.icons.rounded.Science
import androidx.compose.material.icons.rounded.Settings
import androidx.compose.material.icons.rounded.SkipNext
import androidx.compose.material.icons.rounded.SkipPrevious
import androidx.compose.material.icons.rounded.SmartToy
import androidx.compose.material.icons.rounded.Sync
import androidx.compose.material.icons.rounded.Terminal
import androidx.compose.material.icons.rounded.Usb
import androidx.compose.material.icons.rounded.Videocam
import androidx.compose.material.icons.rounded.VolumeOff
import androidx.compose.material.icons.rounded.VolumeUp
import androidx.compose.material3.Button
import androidx.compose.material3.ButtonDefaults
import androidx.compose.material3.Icon
import androidx.compose.material3.IconButton
import androidx.compose.material3.LinearProgressIndicator
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.OutlinedButton
import androidx.compose.material3.OutlinedTextField
import androidx.compose.material3.Slider
import androidx.compose.material3.SliderDefaults
import androidx.compose.material3.Surface
import androidx.compose.material3.Switch
import androidx.compose.material3.SwitchDefaults
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableIntStateOf
import androidx.compose.runtime.mutableLongStateOf
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.rememberCoroutineScope
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.vector.ImageVector
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.platform.LocalDensity
import androidx.compose.ui.platform.LocalView
import androidx.compose.ui.text.font.FontFamily
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.Dp
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import dev.enderdeck.mobile.BuildConfig
import dev.enderdeck.mobile.model.AgentInfo
import dev.enderdeck.mobile.model.AgentLogLine
import dev.enderdeck.mobile.model.DeckButton
import dev.enderdeck.mobile.model.DeckPage
import dev.enderdeck.mobile.model.DeckUiState
import dev.enderdeck.mobile.model.MixerChannel
import dev.enderdeck.mobile.model.MobileSettings
import dev.enderdeck.mobile.model.RotationLockMode
import dev.enderdeck.mobile.model.VolumeKeysMode
import dev.enderdeck.mobile.net.MobileUpdateInfo
import dev.enderdeck.mobile.net.checkForMobileUpdate
import dev.enderdeck.mobile.net.downloadAndInstallApk
import kotlinx.coroutines.delay
import kotlinx.coroutines.isActive
import kotlinx.coroutines.launch

enum class MobileTab(val index: Int, val label: String, val icon: ImageVector) {
    DECK(0, "Deck", Icons.Rounded.GridView),
    TELEM(1, "Telem", Icons.Rounded.Memory),
    AUDIO(2, "Audio", Icons.Rounded.GraphicEq),
    AGENTS(3, "Agents", Icons.Rounded.SmartToy),
    SETTINGS(4, "Setup", Icons.Rounded.Settings);

    companion object {
        fun fromIndex(idx: Int): MobileTab = entries.firstOrNull { it.index == idx } ?: DECK
    }
}

private data class DisplayAdaptation(
    val outerPad: Dp,
    val cardRadius: Dp,
    val leftCutoutHeightDp: Dp,
    val hasLeftCenterCutout: Boolean,
    val rightCutoutPad: Dp,
    val topCenterCutoutWidth: Dp
)

@Composable
private fun rememberDisplayAdaptation(uiStyle: Int): DisplayAdaptation {
    val view = LocalView.current
    val density = LocalDensity.current
    val insets = view.rootWindowInsets
    val screenW = view.width
    val screenH = view.height

    return remember(view, density, insets, screenW, screenH, uiStyle) {
        val cornerDp = if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.S) {
            val radii = listOf(
                RoundedCorner.POSITION_TOP_LEFT,
                RoundedCorner.POSITION_TOP_RIGHT,
                RoundedCorner.POSITION_BOTTOM_LEFT,
                RoundedCorner.POSITION_BOTTOM_RIGHT
            ).mapNotNull { pos -> insets?.getRoundedCorner(pos)?.radius }
            val maxPx = radii.maxOrNull() ?: 0
            if (maxPx > 0) with(density) { maxPx.toDp() } else 16.dp
        } else {
            16.dp
        }
        val outerPad = (cornerDp * 0.14f).coerceIn(2.dp, 6.dp)
        val baseCardRadius = cardCornerRadius(uiStyle)
        val cardRadius = when (uiStyle) {
            0 -> (cornerDp * 0.55f).coerceIn(12.dp, 22.dp)
            else -> baseCardRadius
        }

        var leftCutoutHeightDp = 0.dp
        var hasLeftCenterCutout = false
        var rightCutoutPad = 0.dp
        var topCenterCutoutWidth = 0.dp

        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.P && screenW > 0 && screenH > 0) {
            val rects = insets?.displayCutout?.boundingRects.orEmpty()
            for (rect in rects) {
                if (rect.left < screenW / 4 && rect.right > 0) {
                    val hDp = with(density) { rect.height().toDp() }
                    if (hDp > leftCutoutHeightDp) leftCutoutHeightDp = hDp
                    val cy = rect.centerY()
                    if (cy in (screenH / 4)..(screenH * 3 / 4)) {
                        hasLeftCenterCutout = true
                    }
                } else if (rect.right > screenW * 3 / 4 && rect.left < screenW) {
                    val wDp = with(density) { rect.width().toDp() }
                    if (wDp > rightCutoutPad) rightCutoutPad = wDp
                } else if (rect.top < screenH / 4 && rect.centerX() in (screenW / 4)..(screenW * 3 / 4)) {
                    val wDp = with(density) { rect.width().toDp() }
                    if (wDp > topCenterCutoutWidth) topCenterCutoutWidth = wDp
                }
            }
        }

        DisplayAdaptation(
            outerPad = outerPad,
            cardRadius = cardRadius,
            leftCutoutHeightDp = leftCutoutHeightDp,
            hasLeftCenterCutout = hasLeftCenterCutout,
            rightCutoutPad = rightCutoutPad,
            topCenterCutoutWidth = topCenterCutoutWidth
        )
    }
}

@Composable
fun EnderDeckRoot(
    uiState: DeckUiState,
    settings: MobileSettings,
    isDimmed: Boolean,
    onWakeFromDim: () -> Unit,
    onToggleManualDim: () -> Unit,
    onButtonClick: (DeckButton, String) -> Unit,
    onMixerChange: (MixerChannel, Int, Boolean) -> Unit,
    onMediaCmd: (String) -> Unit,
    onAgentRespond: (String, Boolean) -> Unit,
    onUpdateSettings: ((MobileSettings) -> MobileSettings) -> Unit,
    onReconnect: () -> Unit
) {
    var activeTab by remember(settings.startupTab) {
        mutableStateOf(MobileTab.fromIndex(settings.startupTab))
    }
    var showBadApple by remember { mutableStateOf(false) }
    var secretTapCount by remember { mutableIntStateOf(0) }
    var secretLastTapMs by remember { mutableLongStateOf(0L) }
    val onSecretTap = {
        val now = System.currentTimeMillis()
        if (now - secretLastTapMs > 3000L) {
            secretTapCount = 1
        } else {
            secretTapCount++
        }
        secretLastTapMs = now
        if (secretTapCount >= 7) {
            secretTapCount = 0
            showBadApple = true
        }
    }

    val pagerState = rememberPagerState(pageCount = { uiState.pages.size.coerceAtLeast(1) })
    val adaptation = rememberDisplayAdaptation(settings.uiStyle)
    val adaptedRadius = adaptation.cardRadius
    val pendingApprovals = uiState.agents.count { it.state == "wait" }

    Box(
        modifier = Modifier
            .fillMaxSize()
            .background(MaterialTheme.colorScheme.background)
            .padding(adaptation.outerPad)
    ) {
        Row(modifier = Modifier.fillMaxSize()) {
            // Left Landscape Navigation Rail (flows around left-edge camera cutout)
            Surface(
                color = MaterialTheme.colorScheme.surface,
                shape = RoundedCornerShape(adaptedRadius),
                modifier = Modifier
                    .width(76.dp)
                    .fillMaxHeight()
                    .border(1.dp, DeckPalette.Border, RoundedCornerShape(adaptedRadius))
            ) {
                Column(
                    modifier = Modifier
                        .fillMaxSize()
                        .verticalScroll(rememberScrollState())
                        .padding(vertical = 6.dp, horizontal = 5.dp),
                    verticalArrangement = Arrangement.SpaceBetween,
                    horizontalAlignment = Alignment.CenterHorizontally
                ) {
                    val renderNavTab: @Composable (MobileTab) -> Unit = { tab ->
                        val selected = activeTab == tab
                        val badgeCount = if (tab == MobileTab.AGENTS) pendingApprovals else 0
                        Surface(
                            onClick = { activeTab = tab },
                            shape = RoundedCornerShape(10.dp),
                            color = if (selected) DeckPalette.Accent.copy(alpha = 0.16f) else Color.Transparent,
                            border = if (selected) BorderStroke(1.dp, DeckPalette.Accent.copy(alpha = 0.55f)) else null,
                            modifier = Modifier.fillMaxWidth()
                        ) {
                            Box(
                                modifier = Modifier.padding(vertical = 4.dp, horizontal = 3.dp),
                                contentAlignment = Alignment.Center
                            ) {
                                Column(horizontalAlignment = Alignment.CenterHorizontally) {
                                    Icon(
                                        imageVector = tab.icon,
                                        contentDescription = tab.label,
                                        tint = if (selected) DeckPalette.Accent else DeckPalette.TextMuted,
                                        modifier = Modifier.size(18.dp)
                                    )
                                    Spacer(Modifier.height(1.dp))
                                    Text(
                                        text = tab.label,
                                        fontSize = 9.sp,
                                        fontWeight = if (selected) FontWeight.SemiBold else FontWeight.Normal,
                                        color = if (selected) DeckPalette.Accent else DeckPalette.TextMuted,
                                        maxLines = 1
                                    )
                                }
                                if (badgeCount > 0) {
                                    Box(
                                        modifier = Modifier
                                            .align(Alignment.TopEnd)
                                            .padding(end = 4.dp)
                                            .size(14.dp)
                                            .clip(CircleShape)
                                            .background(DeckPalette.Amber),
                                        contentAlignment = Alignment.Center
                                    ) {
                                        Text(
                                            text = badgeCount.toString(),
                                            fontSize = 8.sp,
                                            fontWeight = FontWeight.Bold,
                                            color = Color.Black
                                        )
                                    }
                                }
                            }
                        }
                    }

                    if (adaptation.hasLeftCenterCutout) {
                        Column(
                            verticalArrangement = Arrangement.spacedBy(3.dp),
                            horizontalAlignment = Alignment.CenterHorizontally
                        ) {
                            Row(
                                verticalAlignment = Alignment.CenterVertically,
                                modifier = Modifier
                                    .clip(RoundedCornerShape(8.dp))
                                    .clickable { onSecretTap() }
                                    .padding(horizontal = 6.dp, vertical = 3.dp)
                            ) {
                                Box(
                                    modifier = Modifier
                                        .size(8.dp)
                                        .clip(CircleShape)
                                        .background(
                                            if (uiState.pcConnected) DeckPalette.Accent else DeckPalette.Amber
                                        )
                                )
                                Spacer(Modifier.width(4.dp))
                                Text(
                                    text = "ED",
                                    fontWeight = FontWeight.Bold,
                                    fontSize = 12.sp,
                                    color = DeckPalette.TextPrimary
                                )
                            }
                            renderNavTab(MobileTab.DECK)
                            renderNavTab(MobileTab.TELEM)
                        }

                        Spacer(Modifier.height((adaptation.leftCutoutHeightDp + 6.dp).coerceAtLeast(28.dp)))

                        Column(
                            verticalArrangement = Arrangement.spacedBy(3.dp),
                            horizontalAlignment = Alignment.CenterHorizontally
                        ) {
                            renderNavTab(MobileTab.AUDIO)
                            renderNavTab(MobileTab.AGENTS)
                            renderNavTab(MobileTab.SETTINGS)
                            Box(
                                modifier = Modifier
                                    .size(30.dp)
                                    .clip(CircleShape)
                                    .clickable { onToggleManualDim() },
                                contentAlignment = Alignment.Center
                            ) {
                                Icon(
                                    imageVector = Icons.Rounded.Bedtime,
                                    contentDescription = "Dim Screen",
                                    tint = DeckPalette.TextMuted,
                                    modifier = Modifier.size(17.dp)
                                )
                            }
                        }
                    } else {
                        Column(
                            verticalArrangement = Arrangement.spacedBy(3.dp),
                            horizontalAlignment = Alignment.CenterHorizontally
                        ) {
                            Row(
                                verticalAlignment = Alignment.CenterVertically,
                                modifier = Modifier
                                    .clip(RoundedCornerShape(8.dp))
                                    .clickable { onSecretTap() }
                                    .padding(horizontal = 6.dp, vertical = 3.dp)
                            ) {
                                Box(
                                    modifier = Modifier
                                        .size(8.dp)
                                        .clip(CircleShape)
                                        .background(
                                            if (uiState.pcConnected) DeckPalette.Accent else DeckPalette.Amber
                                        )
                                )
                                Spacer(Modifier.width(4.dp))
                                Text(
                                    text = "ED",
                                    fontWeight = FontWeight.Bold,
                                    fontSize = 12.sp,
                                    color = DeckPalette.TextPrimary
                                )
                            }

                            MobileTab.entries.forEach { tab ->
                                renderNavTab(tab)
                            }
                        }

                        Box(
                            modifier = Modifier
                                .size(30.dp)
                                .clip(CircleShape)
                                .clickable { onToggleManualDim() },
                            contentAlignment = Alignment.Center
                        ) {
                            Icon(
                                imageVector = Icons.Rounded.Bedtime,
                                contentDescription = "Dim Screen",
                                tint = DeckPalette.TextMuted,
                                modifier = Modifier.size(17.dp)
                            )
                        }
                    }
                }
            }

            // Main Landscape Workspace
            Column(
                modifier = Modifier
                    .weight(1f)
                    .fillMaxHeight()
                    .padding(start = 10.dp, end = 6.dp + adaptation.rightCutoutPad, top = 4.dp, bottom = 4.dp)
            ) {
                val activePageName = if (activeTab == MobileTab.DECK) {
                    uiState.pages.getOrNull(pagerState.currentPage)?.name
                } else {
                    null
                }
                TopStatusStrip(
                    uiState = uiState,
                    pendingApprovals = pendingApprovals,
                    activePageName = activePageName,
                    topCenterCutoutWidth = adaptation.topCenterCutoutWidth,
                    onJumpAgents = { activeTab = MobileTab.AGENTS },
                    onReconnect = onReconnect
                )

                Box(modifier = Modifier.weight(1f).fillMaxWidth()) {
                    when (activeTab) {
                        MobileTab.DECK -> DeckGridScreen(
                            uiState = uiState,
                            radius = adaptedRadius,
                            pagerState = pagerState,
                            onButtonClick = onButtonClick,
                            onOpenSetup = { activeTab = MobileTab.SETTINGS }
                        )
                        MobileTab.TELEM -> TelemetryScreen(uiState = uiState, radius = adaptedRadius)
                        MobileTab.AUDIO -> AudioMediaScreen(
                            uiState = uiState,
                            radius = adaptedRadius,
                            onMixerChange = onMixerChange,
                            onMediaCmd = onMediaCmd
                        )
                        MobileTab.AGENTS -> AgentsScreen(
                            uiState = uiState,
                            radius = adaptedRadius,
                            onAgentRespond = onAgentRespond
                        )
                        MobileTab.SETTINGS -> SettingsScreen(
                            uiState = uiState,
                            settings = settings,
                            radius = adaptedRadius,
                            onUpdateSettings = onUpdateSettings,
                            onReconnect = onReconnect,
                            onTriggerEasterEgg = onSecretTap
                        )
                    }
                }
            }
        }

        if (showBadApple) {
            BadAppleEasterEggOverlay(onClose = { showBadApple = false })
        }

        // Auto-dim / Sleep overlay
        if (isDimmed) {
            Box(
                modifier = Modifier
                    .fillMaxSize()
                    .background(Color.Black.copy(alpha = 0.88f))
                    .clickable(onClick = onWakeFromDim),
                contentAlignment = Alignment.Center
            ) {
                Column(horizontalAlignment = Alignment.CenterHorizontally) {
                    Text(
                        text = uiState.clockHhmm,
                        fontSize = 48.sp,
                        fontWeight = FontWeight.Bold,
                        color = DeckPalette.TextPrimary.copy(alpha = 0.45f)
                    )
                    Text(
                        text = "Tap anywhere to wake EnderDeck",
                        fontSize = 13.sp,
                        color = DeckPalette.TextMuted.copy(alpha = 0.6f)
                    )
                }
            }
        }
    }
}

@Composable
private fun TopStatusStrip(
    uiState: DeckUiState,
    pendingApprovals: Int,
    activePageName: String?,
    topCenterCutoutWidth: Dp,
    onJumpAgents: () -> Unit,
    onReconnect: () -> Unit
) {
    Row(
        modifier = Modifier
            .fillMaxWidth()
            .padding(bottom = 8.dp),
        verticalAlignment = Alignment.CenterVertically,
        horizontalArrangement = Arrangement.SpaceBetween
    ) {
        Row(
            verticalAlignment = Alignment.CenterVertically,
            horizontalArrangement = Arrangement.spacedBy(8.dp)
        ) {
            Surface(
                shape = RoundedCornerShape(999.dp),
                color = if (uiState.pcConnected) DeckPalette.Accent.copy(alpha = 0.14f) else DeckPalette.Amber.copy(alpha = 0.14f),
                border = BorderStroke(
                    1.dp,
                    if (uiState.pcConnected) DeckPalette.Accent.copy(alpha = 0.5f) else DeckPalette.Amber.copy(alpha = 0.5f)
                )
            ) {
                Row(
                    modifier = Modifier.padding(horizontal = 10.dp, vertical = 4.dp),
                    verticalAlignment = Alignment.CenterVertically
                ) {
                    Icon(
                        imageVector = Icons.Rounded.Usb,
                        contentDescription = null,
                        tint = if (uiState.pcConnected) DeckPalette.Accent else DeckPalette.Amber,
                        modifier = Modifier.size(14.dp)
                    )
                    Spacer(Modifier.width(5.dp))
                    Text(
                        text = if (uiState.pcConnected) "LIVE · USB CABLE" else "WAITING USB",
                        fontSize = 11.sp,
                        fontWeight = FontWeight.Bold,
                        color = if (uiState.pcConnected) DeckPalette.Accent else DeckPalette.Amber
                    )
                }
            }

            if (activePageName != null) {
                Text(
                    text = activePageName.uppercase(),
                    fontSize = 10.sp,
                    fontWeight = FontWeight.Bold,
                    color = DeckPalette.Cyan,
                    fontFamily = FontFamily.Monospace
                )
            }

            if (pendingApprovals > 0) {
                Surface(
                    onClick = onJumpAgents,
                    shape = RoundedCornerShape(999.dp),
                    color = DeckPalette.Amber.copy(alpha = 0.22f),
                    border = BorderStroke(1.dp, DeckPalette.Amber)
                ) {
                    Text(
                        text = "$pendingApprovals AGENT APPROVAL",
                        fontSize = 11.sp,
                        fontWeight = FontWeight.Bold,
                        color = DeckPalette.Amber,
                        modifier = Modifier.padding(horizontal = 10.dp, vertical = 4.dp)
                    )
                }
            }
        }

        if (topCenterCutoutWidth > 0.dp) {
            Spacer(Modifier.width(topCenterCutoutWidth + 8.dp))
        }

        Row(
            verticalAlignment = Alignment.CenterVertically,
            horizontalArrangement = Arrangement.spacedBy(12.dp)
        ) {
            if (uiState.pcConnected) {
                Text(
                    text = "CPU ${uiState.sys.cpu}% · RAM ${uiState.sys.ram}% · VOL ${if (uiState.masterMuted) "MUTE" else "${uiState.masterVol}%"}",
                    fontSize = 11.sp,
                    color = DeckPalette.TextMuted,
                    fontFamily = FontFamily.Monospace
                )
            }
            Text(
                text = uiState.clockHhmm,
                fontSize = 14.sp,
                fontWeight = FontWeight.Bold,
                color = DeckPalette.TextPrimary,
                fontFamily = FontFamily.Monospace
            )
            if (!uiState.pcConnected) {
                OutlinedButton(
                    onClick = onReconnect,
                    contentPadding = PaddingValues(horizontal = 10.dp, vertical = 0.dp),
                    modifier = Modifier.height(28.dp)
                ) {
                    Icon(Icons.Rounded.Refresh, contentDescription = null, modifier = Modifier.size(14.dp))
                    Spacer(Modifier.width(4.dp))
                    Text("Retry USB", fontSize = 11.sp)
                }
            }
        }
    }
}

@OptIn(ExperimentalFoundationApi::class)
@Composable
private fun DeckGridScreen(
    uiState: DeckUiState,
    radius: Dp,
    pagerState: androidx.compose.foundation.pager.PagerState,
    onButtonClick: (DeckButton, String) -> Unit,
    onOpenSetup: () -> Unit
) {
    val pages = uiState.pages.ifEmpty { listOf(DeckPage(0, "Apps", 4, 2)) }

    Column(modifier = Modifier.fillMaxSize()) {
        if (!uiState.pcConnected) {
            Surface(
                onClick = onOpenSetup,
                color = MaterialTheme.colorScheme.surface,
                shape = RoundedCornerShape(radius),
                border = BorderStroke(1.dp, DeckPalette.Amber.copy(alpha = 0.45f)),
                modifier = Modifier
                    .fillMaxWidth()
                    .padding(bottom = 8.dp)
            ) {
                Row(
                    modifier = Modifier.padding(horizontal = 12.dp, vertical = 6.dp),
                    verticalAlignment = Alignment.CenterVertically,
                    horizontalArrangement = Arrangement.SpaceBetween
                ) {
                    Text(
                        text = "Plug USB cable into PC with EnderDeck Companion running & USB Debugging enabled.",
                        fontSize = 11.sp,
                        color = DeckPalette.Amber,
                        maxLines = 1,
                        overflow = TextOverflow.Ellipsis,
                        modifier = Modifier.weight(1f)
                    )
                    Text(
                        text = "Setup Guide →",
                        fontSize = 11.sp,
                        fontWeight = FontWeight.Bold,
                        color = DeckPalette.Accent
                    )
                }
            }
        }

        HorizontalPager(
            state = pagerState,
            modifier = Modifier.weight(1f).fillMaxWidth()
        ) { pageIdx ->
            val pageDef = pages.getOrNull(pageIdx) ?: DeckPage(pageIdx, "Page ${pageIdx + 1}", 4, 2)
            val cols = pageDef.cols.coerceIn(3, 6)
            val rows = pageDef.rows.coerceIn(2, 4)
            val pageButtons = uiState.buttons.filter { it.page == pageDef.index }.sortedBy { it.index }

            Column(
                modifier = Modifier.fillMaxSize(),
                verticalArrangement = Arrangement.spacedBy(8.dp)
            ) {
                for (rowIdx in 0 until rows) {
                    Row(
                        modifier = Modifier
                            .weight(1f)
                            .fillMaxWidth(),
                        horizontalArrangement = Arrangement.spacedBy(8.dp)
                    ) {
                        for (colIdx in 0 until cols) {
                            val btn = pageButtons.firstOrNull { it.index == rowIdx * cols + colIdx }
                                ?: pageButtons.getOrNull(rowIdx * cols + colIdx)
                            if (btn != null) {
                                val accent = Color((0xFF000000L or (btn.color and 0xFFFFFFL)))
                                Surface(
                                    color = MaterialTheme.colorScheme.surface,
                                    shape = RoundedCornerShape(radius),
                                    border = BorderStroke(
                                        width = if (btn.activeToggle) 2.dp else 1.dp,
                                        color = if (btn.activeToggle) accent else accent.copy(alpha = 0.45f)
                                    ),
                                    modifier = Modifier
                                        .weight(1f)
                                        .fillMaxHeight()
                                        .clip(RoundedCornerShape(radius))
                                        .combinedClickable(
                                            onClick = { onButtonClick(btn, "click") },
                                            onLongClick = { onButtonClick(btn, "long") }
                                        )
                                ) {
                                    Column(
                                        modifier = Modifier
                                            .fillMaxSize()
                                            .padding(if (cols >= 5 || rows >= 3) 6.dp else 10.dp),
                                        verticalArrangement = Arrangement.Center,
                                        horizontalAlignment = Alignment.CenterHorizontally
                                    ) {
                                        Box(
                                            modifier = Modifier
                                                .size(if (cols >= 5 || rows >= 3) 30.dp else 38.dp)
                                                .clip(RoundedCornerShape(9.dp))
                                                .background(accent.copy(alpha = 0.16f)),
                                            contentAlignment = Alignment.Center
                                        ) {
                                            Icon(
                                                imageVector = deckIconForId(btn.id),
                                                contentDescription = btn.label,
                                                tint = accent,
                                                modifier = Modifier.size(if (cols >= 5 || rows >= 3) 18.dp else 22.dp)
                                            )
                                        }
                                        Spacer(Modifier.height(5.dp))
                                        Text(
                                            text = btn.label,
                                            fontSize = if (cols >= 5 || rows >= 3) 11.sp else 13.sp,
                                            fontWeight = FontWeight.SemiBold,
                                            color = DeckPalette.TextPrimary,
                                            maxLines = 1,
                                            overflow = TextOverflow.Ellipsis
                                        )
                                    }
                                }
                            } else {
                                Spacer(Modifier.weight(1f))
                            }
                        }
                    }
                }
            }
        }

        if (pages.size > 1) {
            Row(
                modifier = Modifier
                    .fillMaxWidth()
                    .padding(top = 6.dp),
                horizontalArrangement = Arrangement.Center,
                verticalAlignment = Alignment.CenterVertically
            ) {
                repeat(pages.size) { idx ->
                    val sel = pagerState.currentPage == idx
                    Box(
                        modifier = Modifier
                            .padding(horizontal = 4.dp)
                            .size(width = if (sel) 18.dp else 6.dp, height = 6.dp)
                            .clip(CircleShape)
                            .background(if (sel) DeckPalette.Accent else DeckPalette.Border)
                    )
                }
            }
        }
    }
}

@Composable
private fun TelemetryScreen(uiState: DeckUiState, radius: Dp) {
    val sys = uiState.sys

    Row(
        modifier = Modifier.fillMaxSize(),
        horizontalArrangement = Arrangement.spacedBy(10.dp)
    ) {
        Column(
            modifier = Modifier
                .weight(1.3f)
                .fillMaxHeight(),
            verticalArrangement = Arrangement.spacedBy(10.dp)
        ) {
            Row(
                modifier = Modifier.weight(1f),
                horizontalArrangement = Arrangement.spacedBy(10.dp)
            ) {
                StatBarCard("CPU Load", "${sys.cpu}%", sys.cpu / 100f, DeckPalette.Accent, radius, Modifier.weight(1f))
                StatBarCard("RAM Usage", "${sys.ram}%", sys.ram / 100f, DeckPalette.Cyan, radius, Modifier.weight(1f))
            }
            Row(
                modifier = Modifier.weight(1f),
                horizontalArrangement = Arrangement.spacedBy(10.dp)
            ) {
                StatBarCard("Disk Usage", "${sys.diskPct}%", sys.diskPct / 100f, DeckPalette.Amber, radius, Modifier.weight(1f))
                StatBarCard("GPU / Temp", "${sys.gpu}% · ${sys.tempC}°C", sys.gpu / 100f, Color(0xFFA78BFA), radius, Modifier.weight(1f))
            }
        }

        Surface(
            color = MaterialTheme.colorScheme.surface,
            shape = RoundedCornerShape(radius),
            border = BorderStroke(1.dp, DeckPalette.Border),
            modifier = Modifier
                .weight(0.9f)
                .fillMaxHeight()
        ) {
            Column(
                modifier = Modifier
                    .fillMaxSize()
                    .padding(14.dp),
                verticalArrangement = Arrangement.SpaceBetween
            ) {
                Column {
                    Text("PC CLOCK", fontSize = 11.sp, color = DeckPalette.TextMuted, fontWeight = FontWeight.Bold)
                    Spacer(Modifier.height(4.dp))
                    Text(
                        text = uiState.clockHhmm,
                        fontSize = 38.sp,
                        fontWeight = FontWeight.Bold,
                        color = DeckPalette.TextPrimary,
                        fontFamily = FontFamily.Monospace
                    )
                    Text(text = uiState.clockDate, fontSize = 13.sp, color = DeckPalette.Accent)
                }

                Column(verticalArrangement = Arrangement.spacedBy(8.dp)) {
                    InfoRow("Network Down", "${sys.netRxMbps} MB/s")
                    InfoRow("Network Up", "${sys.netTxMbps} MB/s")
                    InfoRow("Processes", "${sys.procs}")
                    InfoRow("USB Packets", "RX ${uiState.rxCount} / TX ${uiState.txCount}")
                }
            }
        }
    }
}

@Composable
private fun StatBarCard(
    title: String,
    valueText: String,
    progress: Float,
    accent: Color,
    radius: androidx.compose.ui.unit.Dp,
    modifier: Modifier = Modifier
) {
    Surface(
        color = MaterialTheme.colorScheme.surface,
        shape = RoundedCornerShape(radius),
        border = BorderStroke(1.dp, DeckPalette.Border),
        modifier = modifier.fillMaxHeight()
    ) {
        Column(
            modifier = Modifier
                .fillMaxSize()
                .padding(14.dp),
            verticalArrangement = Arrangement.SpaceBetween
        ) {
            Text(title, fontSize = 12.sp, color = DeckPalette.TextMuted)
            Text(
                text = valueText,
                fontSize = 26.sp,
                fontWeight = FontWeight.Bold,
                color = DeckPalette.TextPrimary,
                fontFamily = FontFamily.Monospace
            )
            LinearProgressIndicator(
                progress = { progress.coerceIn(0f, 1f) },
                color = accent,
                trackColor = DeckPalette.Border,
                modifier = Modifier
                    .fillMaxWidth()
                    .height(8.dp)
                    .clip(RoundedCornerShape(999.dp))
            )
        }
    }
}

@Composable
private fun InfoRow(label: String, value: String) {
    Row(
        modifier = Modifier.fillMaxWidth(),
        horizontalArrangement = Arrangement.SpaceBetween
    ) {
        Text(label, fontSize = 12.sp, color = DeckPalette.TextMuted)
        Text(value, fontSize = 12.sp, color = DeckPalette.TextPrimary, fontFamily = FontFamily.Monospace)
    }
}

@Composable
private fun AudioMediaScreen(
    uiState: DeckUiState,
    radius: Dp,
    onMixerChange: (MixerChannel, Int, Boolean) -> Unit,
    onMediaCmd: (String) -> Unit
) {
    var livePosMs by remember(uiState.track.posMs, uiState.track.updatedAtMs) {
        mutableLongStateOf(uiState.track.posMs)
    }
    LaunchedEffect(uiState.track.playing, uiState.track.posMs, uiState.track.durMs, uiState.track.updatedAtMs) {
        livePosMs = uiState.track.posMs
        if (uiState.track.playing && uiState.track.durMs > 0L) {
            while (isActive) {
                delay(250L)
                val elapsed = (System.currentTimeMillis() - uiState.track.updatedAtMs).coerceAtLeast(0L)
                livePosMs = (uiState.track.posMs + elapsed).coerceAtMost(uiState.track.durMs)
            }
        }
    }
    val progressFrac = if (uiState.track.durMs > 0L) {
        (livePosMs.toFloat() / uiState.track.durMs.toFloat()).coerceIn(0f, 1f)
    } else {
        (uiState.track.pct / 100f).coerceIn(0f, 1f)
    }

    Row(
        modifier = Modifier.fillMaxSize(),
        horizontalArrangement = Arrangement.spacedBy(10.dp)
    ) {
        // Dynamic PC Mixer (only connected/active channels)
        Surface(
            color = MaterialTheme.colorScheme.surface,
            shape = RoundedCornerShape(radius),
            border = BorderStroke(1.dp, DeckPalette.Border),
            modifier = Modifier
                .weight(1.25f)
                .fillMaxHeight()
        ) {
            Column(
                modifier = Modifier
                    .fillMaxSize()
                    .padding(12.dp)
            ) {
                Text(
                    "Active PC Mixer (${uiState.mixer.size})",
                    fontSize = 13.sp,
                    fontWeight = FontWeight.Bold,
                    color = DeckPalette.TextPrimary
                )
                Spacer(Modifier.height(6.dp))
                if (uiState.mixer.isEmpty()) {
                    Box(Modifier.fillMaxSize(), contentAlignment = Alignment.Center) {
                        Text(
                            text = "No active audio channels detected on PC",
                            fontSize = 12.sp,
                            color = DeckPalette.TextMuted
                        )
                    }
                } else {
                    LazyColumn(
                        modifier = Modifier.fillMaxSize(),
                        verticalArrangement = Arrangement.spacedBy(4.dp)
                    ) {
                        items(uiState.mixer, key = { it.id }) { ch ->
                            Row(
                                modifier = Modifier.fillMaxWidth(),
                                verticalAlignment = Alignment.CenterVertically
                            ) {
                                Text(
                                    text = ch.name,
                                    fontSize = 12.sp,
                                    color = DeckPalette.TextPrimary,
                                    maxLines = 1,
                                    overflow = TextOverflow.Ellipsis,
                                    modifier = Modifier.width(74.dp)
                                )
                                Slider(
                                    value = ch.vol.toFloat(),
                                    onValueChange = { onMixerChange(ch, it.toInt(), ch.muted) },
                                    valueRange = 0f..100f,
                                    colors = SliderDefaults.colors(
                                        thumbColor = DeckPalette.Accent,
                                        activeTrackColor = if (ch.muted) DeckPalette.Red else DeckPalette.Accent
                                    ),
                                    modifier = Modifier.weight(1f)
                                )
                                Text(
                                    text = "${ch.vol}%",
                                    fontSize = 11.sp,
                                    fontFamily = FontFamily.Monospace,
                                    color = DeckPalette.TextMuted,
                                    modifier = Modifier.width(38.dp)
                                )
                                IconButton(onClick = { onMixerChange(ch, ch.vol, !ch.muted) }) {
                                    val icon = when {
                                        ch.kind == "in" && ch.muted -> Icons.Rounded.MicOff
                                        ch.kind == "in" -> Icons.Rounded.Mic
                                        ch.kind == "app" && ch.muted -> Icons.Rounded.VolumeOff
                                        ch.kind == "app" -> Icons.Rounded.MusicNote
                                        ch.muted -> Icons.Rounded.VolumeOff
                                        else -> Icons.Rounded.VolumeUp
                                    }
                                    Icon(
                                        imageVector = icon,
                                        contentDescription = "Mute ${ch.name}",
                                        tint = if (ch.muted) DeckPalette.Red else DeckPalette.Accent
                                    )
                                }
                            }
                        }
                    }
                }
            }
        }

        // Now Playing & Transport
        Surface(
            color = MaterialTheme.colorScheme.surface,
            shape = RoundedCornerShape(radius),
            border = BorderStroke(1.dp, DeckPalette.Border),
            modifier = Modifier
                .weight(0.95f)
                .fillMaxHeight()
        ) {
            Column(
                modifier = Modifier
                    .fillMaxSize()
                    .padding(16.dp),
                verticalArrangement = Arrangement.SpaceBetween,
                horizontalAlignment = Alignment.CenterHorizontally
            ) {
                Column(horizontalAlignment = Alignment.CenterHorizontally) {
                    Text("NOW PLAYING", fontSize = 11.sp, fontWeight = FontWeight.Bold, color = DeckPalette.Accent)
                    Spacer(Modifier.height(10.dp))
                    Text(
                        text = uiState.track.title,
                        fontSize = 18.sp,
                        fontWeight = FontWeight.Bold,
                        color = DeckPalette.TextPrimary,
                        maxLines = 2,
                        overflow = TextOverflow.Ellipsis
                    )
                    Spacer(Modifier.height(4.dp))
                    Text(
                        text = uiState.track.artist,
                        fontSize = 13.sp,
                        color = DeckPalette.TextMuted,
                        maxLines = 1,
                        overflow = TextOverflow.Ellipsis
                    )
                }

                Column(modifier = Modifier.fillMaxWidth()) {
                    LinearProgressIndicator(
                        progress = { progressFrac },
                        color = DeckPalette.Cyan,
                        trackColor = DeckPalette.Border,
                        modifier = Modifier
                            .fillMaxWidth()
                            .height(7.dp)
                            .clip(RoundedCornerShape(999.dp))
                    )
                    if (uiState.track.durMs > 0L) {
                        Spacer(Modifier.height(4.dp))
                        Row(
                            modifier = Modifier.fillMaxWidth(),
                            horizontalArrangement = Arrangement.SpaceBetween
                        ) {
                            Text(
                                text = formatDurationMs(livePosMs),
                                fontSize = 10.sp,
                                fontFamily = FontFamily.Monospace,
                                color = DeckPalette.TextMuted
                            )
                            Text(
                                text = formatDurationMs(uiState.track.durMs),
                                fontSize = 10.sp,
                                fontFamily = FontFamily.Monospace,
                                color = DeckPalette.TextMuted
                            )
                        }
                    }
                }

                Row(
                    horizontalArrangement = Arrangement.spacedBy(16.dp),
                    verticalAlignment = Alignment.CenterVertically
                ) {
                    OutlinedButton(onClick = { onMediaCmd("prev") }) {
                        Icon(Icons.Rounded.SkipPrevious, contentDescription = "Previous")
                    }
                    Button(
                        onClick = { onMediaCmd("play") },
                        colors = ButtonDefaults.buttonColors(containerColor = DeckPalette.Accent)
                    ) {
                        Icon(
                            imageVector = if (uiState.track.playing) Icons.Rounded.Pause else Icons.Rounded.PlayArrow,
                            contentDescription = "Play/Pause",
                            tint = Color(0xFF052E16)
                        )
                    }
                    OutlinedButton(onClick = { onMediaCmd("next") }) {
                        Icon(Icons.Rounded.SkipNext, contentDescription = "Next")
                    }
                }
            }
        }
    }
}

private fun formatDurationMs(ms: Long): String {
    val totalSec = (ms / 1000L).coerceAtLeast(0L)
    val mins = totalSec / 60L
    val secs = totalSec % 60L
    return "%d:%02d".format(mins, secs)
}

@Composable
private fun AgentsScreen(
    uiState: DeckUiState,
    radius: Dp,
    onAgentRespond: (String, Boolean) -> Unit
) {
    val termBg = Color(0xFF080C10)
    val termHeader = Color(0xFF10161D)

    // Terminal-style AI Agents Console (full width)
    Surface(
        color = termBg,
        shape = RoundedCornerShape(radius),
        border = BorderStroke(1.dp, DeckPalette.Border),
        modifier = Modifier.fillMaxSize()
    ) {
        Column(modifier = Modifier.fillMaxSize()) {
            Row(
                modifier = Modifier
                    .fillMaxWidth()
                    .background(termHeader)
                    .border(1.dp, DeckPalette.Border)
                    .padding(horizontal = 12.dp, vertical = 7.dp),
                verticalAlignment = Alignment.CenterVertically,
                horizontalArrangement = Arrangement.SpaceBetween
            ) {
                Text(
                    text = "● ● ●  enderdeck@agents:~",
                    fontFamily = FontFamily.Monospace,
                    fontSize = 11.sp,
                    fontWeight = FontWeight.Bold,
                    color = DeckPalette.Accent
                )
                Text(
                    text = "active=${uiState.agents.size}",
                    fontFamily = FontFamily.Monospace,
                    fontSize = 11.sp,
                    color = DeckPalette.TextMuted
                )
            }

            if (uiState.agents.isEmpty()) {
                Box(
                    modifier = Modifier.fillMaxSize().padding(14.dp),
                    contentAlignment = Alignment.CenterStart
                ) {
                    Text(
                        text = "$ tail -f /var/log/enderdeck/agents.log\n[IDLE] waiting for agent hooks...",
                        fontFamily = FontFamily.Monospace,
                        fontSize = 12.sp,
                        color = DeckPalette.TextMuted
                    )
                }
            } else {
                LazyColumn(
                    modifier = Modifier.fillMaxSize().padding(10.dp),
                    verticalArrangement = Arrangement.spacedBy(8.dp)
                ) {
                    items(uiState.agents, key = { it.id }) { ag ->
                        val logs = uiState.agentLogs.filter { it.agentId == ag.id }.takeLast(6)
                        AgentTerminalCard(ag = ag, logs = logs, onAgentRespond = onAgentRespond)
                    }
                }
            }
        }
    }
}

@Composable
private fun AgentTerminalCard(
    ag: AgentInfo,
    logs: List<AgentLogLine>,
    onAgentRespond: (String, Boolean) -> Unit
) {
    val waiting = ag.state == "wait"
    val tagColor = when (ag.state) {
        "wait" -> DeckPalette.Amber
        "err" -> DeckPalette.Red
        "done" -> DeckPalette.Accent
        else -> DeckPalette.Cyan
    }

    Column(
        modifier = Modifier
            .fillMaxWidth()
            .background(Color(0xFF0D1218), RoundedCornerShape(8.dp))
            .border(1.dp, if (waiting) DeckPalette.Amber else DeckPalette.Border, RoundedCornerShape(8.dp))
            .padding(10.dp)
    ) {
        Row(
            modifier = Modifier.fillMaxWidth(),
            horizontalArrangement = Arrangement.SpaceBetween,
            verticalAlignment = Alignment.CenterVertically
        ) {
            Text(
                text = "$ ${ag.name} --model=${ag.model}",
                fontFamily = FontFamily.Monospace,
                fontSize = 12.sp,
                fontWeight = FontWeight.Bold,
                color = DeckPalette.TextPrimary,
                maxLines = 1,
                overflow = TextOverflow.Ellipsis,
                modifier = Modifier.weight(1f)
            )
            Text(
                text = "[${ag.state.uppercase()}]",
                fontFamily = FontFamily.Monospace,
                fontSize = 11.sp,
                fontWeight = FontWeight.Bold,
                color = tagColor
            )
        }

        if (logs.isNotEmpty()) {
            Spacer(Modifier.height(6.dp))
            logs.forEach { entry ->
                Text(
                    text = "${entry.ts} ${entry.text}",
                    fontFamily = FontFamily.Monospace,
                    fontSize = 11.sp,
                    color = DeckPalette.TextMuted,
                    maxLines = 2,
                    overflow = TextOverflow.Ellipsis
                )
            }
        } else if (ag.msg.isNotEmpty()) {
            Spacer(Modifier.height(6.dp))
            Text(
                text = "> ${ag.msg}",
                fontFamily = FontFamily.Monospace,
                fontSize = 11.sp,
                color = DeckPalette.TextMuted
            )
        }

        if (waiting) {
            Spacer(Modifier.height(8.dp))
            Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                Surface(
                    onClick = { onAgentRespond(ag.id, true) },
                    shape = RoundedCornerShape(6.dp),
                    color = DeckPalette.Accent.copy(alpha = 0.18f),
                    border = BorderStroke(1.dp, DeckPalette.Accent),
                    modifier = Modifier.weight(1f)
                ) {
                    Box(
                        modifier = Modifier.padding(vertical = 7.dp),
                        contentAlignment = Alignment.Center
                    ) {
                        Text(
                            text = "[Y] CONFIRM",
                            fontFamily = FontFamily.Monospace,
                            fontSize = 11.sp,
                            fontWeight = FontWeight.Bold,
                            color = DeckPalette.Accent
                        )
                    }
                }
                Surface(
                    onClick = { onAgentRespond(ag.id, false) },
                    shape = RoundedCornerShape(6.dp),
                    color = DeckPalette.Red.copy(alpha = 0.14f),
                    border = BorderStroke(1.dp, DeckPalette.Red),
                    modifier = Modifier.weight(1f)
                ) {
                    Box(
                        modifier = Modifier.padding(vertical = 7.dp),
                        contentAlignment = Alignment.Center
                    ) {
                        Text(
                            text = "[N] DENY",
                            fontFamily = FontFamily.Monospace,
                            fontSize = 11.sp,
                            fontWeight = FontWeight.Bold,
                            color = DeckPalette.Red
                        )
                    }
                }
            }
        }
    }
}

@Composable
private fun SettingsScreen(
    uiState: DeckUiState,
    settings: MobileSettings,
    radius: Dp,
    onUpdateSettings: ((MobileSettings) -> MobileSettings) -> Unit,
    onReconnect: () -> Unit,
    onTriggerEasterEgg: () -> Unit
) {
    val context = LocalContext.current
    val scope = rememberCoroutineScope()
    var portText by remember(settings.usbPort) { mutableStateOf(settings.usbPort.toString()) }
    var updateInfo by remember { mutableStateOf<MobileUpdateInfo?>(null) }
    var updateStatusText by remember { mutableStateOf("Tap Check Updates to fetch latest APK") }
    var checkingUpdate by remember { mutableStateOf(false) }
    var installingUpdate by remember { mutableStateOf(false) }
    var downloadPct by remember { mutableIntStateOf(0) }

    Row(
        modifier = Modifier.fillMaxSize(),
        horizontalArrangement = Arrangement.spacedBy(10.dp)
    ) {
        // Left Column: Display & Hardware
        Surface(
            color = MaterialTheme.colorScheme.surface,
            shape = RoundedCornerShape(radius),
            border = BorderStroke(1.dp, DeckPalette.Border),
            modifier = Modifier
                .weight(1f)
                .fillMaxHeight()
        ) {
            Column(
                modifier = Modifier
                    .fillMaxSize()
                    .verticalScroll(rememberScrollState())
                    .padding(14.dp),
                verticalArrangement = Arrangement.spacedBy(10.dp)
            ) {
                Text("Display & Hardware", fontSize = 14.sp, fontWeight = FontWeight.Bold, color = DeckPalette.Accent)

                Text("Screen Brightness: ${settings.brightness}%", fontSize = 12.sp, color = DeckPalette.TextPrimary)
                Slider(
                    value = settings.brightness.toFloat(),
                    onValueChange = { v -> onUpdateSettings { it.copy(brightness = v.toInt()) } },
                    valueRange = 10f..100f,
                    colors = SliderDefaults.colors(thumbColor = DeckPalette.Accent, activeTrackColor = DeckPalette.Accent)
                )

                SettingSwitch("Keep Screen Awake", "Prevent sleep while docked via USB", settings.keepScreenOn) { on ->
                    onUpdateSettings { it.copy(keepScreenOn = on) }
                }
                SettingSwitch("Immersive Fullscreen", "Hide Android status & nav bars", settings.immersiveFullscreen) { on ->
                    onUpdateSettings { it.copy(immersiveFullscreen = on) }
                }
                SettingSwitch("AMOLED Pure Black", "True #000000 background for OLED", settings.amoledBlack) { on ->
                    onUpdateSettings { it.copy(amoledBlack = on) }
                }
                SettingSwitch("Haptic Tap Feedback", "Vibrate on deck button press", settings.hapticsEnabled) { on ->
                    onUpdateSettings { it.copy(hapticsEnabled = on) }
                }
                SettingSwitch("Alert Chimes", "Play subtle sound on agent alerts", settings.soundsEnabled) { on ->
                    onUpdateSettings { it.copy(soundsEnabled = on) }
                }

                Text("UI Card Style", fontSize = 12.sp, color = DeckPalette.TextMuted)
                SegmentedRow(
                    options = listOf(0 to "Rounded", 1 to "Flat", 2 to "Minimal"),
                    selected = settings.uiStyle,
                    onSelect = { v -> onUpdateSettings { it.copy(uiStyle = v) } }
                )

                Text("Auto-Dim Timeout", fontSize = 12.sp, color = DeckPalette.TextMuted)
                SegmentedRow(
                    options = listOf(0 to "Off", 1 to "60s", 2 to "180s", 3 to "300s"),
                    selected = settings.dimTimeoutIdx,
                    onSelect = { v -> onUpdateSettings { it.copy(dimTimeoutIdx = v) } }
                )
            }
        }

        // Right Column: Controls, Orientation & USB Setup
        Surface(
            color = MaterialTheme.colorScheme.surface,
            shape = RoundedCornerShape(radius),
            border = BorderStroke(1.dp, DeckPalette.Border),
            modifier = Modifier
                .weight(1f)
                .fillMaxHeight()
        ) {
            Column(
                modifier = Modifier
                    .fillMaxSize()
                    .verticalScroll(rememberScrollState())
                    .padding(14.dp),
                verticalArrangement = Arrangement.spacedBy(10.dp)
            ) {
                Text("Controls & USB Cable", fontSize = 14.sp, fontWeight = FontWeight.Bold, color = DeckPalette.Cyan)

                Text("Hardware Volume Keys Mode", fontSize = 12.sp, color = DeckPalette.TextMuted)
                SegmentedRow(
                    options = VolumeKeysMode.entries.map { it.id to it.label.replace(" System ", " ") },
                    selected = settings.volumeKeysMode.id,
                    onSelect = { v -> onUpdateSettings { it.copy(volumeKeysMode = VolumeKeysMode.fromId(v)) } }
                )

                Text("Landscape Orientation", fontSize = 12.sp, color = DeckPalette.TextMuted)
                SegmentedRow(
                    options = RotationLockMode.entries.map { it.id to it.label },
                    selected = settings.rotationLock.id,
                    onSelect = { v -> onUpdateSettings { it.copy(rotationLock = RotationLockMode.fromId(v)) } }
                )

                Text("Startup Page", fontSize = 12.sp, color = DeckPalette.TextMuted)
                SegmentedRow(
                    options = MobileTab.entries.map { it.index to it.label },
                    selected = settings.startupTab,
                    onSelect = { v -> onUpdateSettings { it.copy(startupTab = v) } }
                )

                Row(
                    verticalAlignment = Alignment.CenterVertically,
                    horizontalArrangement = Arrangement.spacedBy(8.dp)
                ) {
                    OutlinedTextField(
                        value = portText,
                        onValueChange = { txt ->
                            portText = txt.filter { it.isDigit() }.take(5)
                            portText.toIntOrNull()?.takeIf { it in 1024..65535 }?.let { p ->
                                onUpdateSettings { it.copy(usbPort = p) }
                            }
                        },
                        label = { Text("USB Tunnel Port") },
                        singleLine = true,
                        modifier = Modifier.weight(1f)
                    )
                    Button(
                        onClick = onReconnect,
                        colors = ButtonDefaults.buttonColors(containerColor = DeckPalette.Accent)
                    ) {
                        Text("Reconnect", color = Color(0xFF052E16), fontWeight = FontWeight.Bold)
                    }
                }

                Surface(
                    color = DeckPalette.SurfaceElevated,
                    shape = RoundedCornerShape(10.dp),
                    modifier = Modifier.fillMaxWidth()
                ) {
                    Column(modifier = Modifier.padding(10.dp), verticalArrangement = Arrangement.spacedBy(4.dp)) {
                        Text("USB Cable Setup (No Wi-Fi)", fontSize = 12.sp, fontWeight = FontWeight.Bold, color = DeckPalette.TextPrimary)
                        Text("1. Enable Developer Options → USB Debugging on Android.", fontSize = 11.sp, color = DeckPalette.TextMuted)
                        Text("2. Connect phone to PC via USB cable & accept RSA prompt.", fontSize = 11.sp, color = DeckPalette.TextMuted)
                        Text("3. Run EnderDeck Companion on PC (auto-runs adb reverse tcp:${settings.usbPort}).", fontSize = 11.sp, color = DeckPalette.TextMuted)
                        Text(
                            text = "App v${BuildConfig.VERSION_NAME} · RX ${uiState.rxCount} / TX ${uiState.txCount}",
                            fontSize = 11.sp,
                            color = DeckPalette.Accent,
                            fontFamily = FontFamily.Monospace,
                            modifier = Modifier.clickable { onTriggerEasterEgg() }
                        )
                    }
                }

                Surface(
                    color = DeckPalette.SurfaceElevated,
                    shape = RoundedCornerShape(10.dp),
                    modifier = Modifier.fillMaxWidth()
                ) {
                    Column(modifier = Modifier.padding(10.dp), verticalArrangement = Arrangement.spacedBy(6.dp)) {
                        Text("App Updates", fontSize = 12.sp, fontWeight = FontWeight.Bold, color = DeckPalette.TextPrimary)
                        Text(updateStatusText, fontSize = 11.sp, color = DeckPalette.TextMuted)
                        if (installingUpdate && downloadPct > 0) {
                            LinearProgressIndicator(
                                progress = { downloadPct / 100f },
                                color = DeckPalette.Accent,
                                trackColor = DeckPalette.Border,
                                modifier = Modifier
                                    .fillMaxWidth()
                                    .height(6.dp)
                                    .clip(RoundedCornerShape(999.dp))
                            )
                        }
                        Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                            OutlinedButton(
                                enabled = !checkingUpdate && !installingUpdate,
                                onClick = {
                                    checkingUpdate = true
                                    updateStatusText = "Checking GitHub Releases..."
                                    scope.launch {
                                        checkForMobileUpdate(BuildConfig.VERSION_NAME)
                                            .onSuccess { info ->
                                                updateInfo = info
                                                updateStatusText = if (info.isNewer) {
                                                    "Available: ${info.latestTag}"
                                                } else {
                                                    "Up to date (${info.latestTag})"
                                                }
                                            }
                                            .onFailure { err ->
                                                updateStatusText = "Check failed: ${err.message ?: "offline"}"
                                            }
                                        checkingUpdate = false
                                    }
                                }
                            ) {
                                Text(if (checkingUpdate) "Checking..." else "Check Updates", fontSize = 11.sp)
                            }
                            if (updateInfo != null) {
                                Button(
                                    enabled = !installingUpdate,
                                    colors = ButtonDefaults.buttonColors(containerColor = DeckPalette.Accent),
                                    onClick = {
                                        val url = updateInfo?.downloadUrl ?: return@Button
                                        installingUpdate = true
                                        downloadPct = 0
                                        updateStatusText = "Downloading APK..."
                                        scope.launch {
                                            downloadAndInstallApk(context, url) { pct ->
                                                downloadPct = pct
                                            }.onSuccess { msg ->
                                                updateStatusText = msg
                                            }.onFailure { err ->
                                                updateStatusText = "Install failed: ${err.message}"
                                            }
                                            installingUpdate = false
                                        }
                                    }
                                ) {
                                    Text(
                                        text = if (installingUpdate) "Downloading $downloadPct%" else "Install Latest APK",
                                        color = Color(0xFF052E16),
                                        fontWeight = FontWeight.Bold,
                                        fontSize = 11.sp
                                    )
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}

@Composable
private fun SettingSwitch(
    title: String,
    subtitle: String,
    checked: Boolean,
    onCheckedChange: (Boolean) -> Unit
) {
    Row(
        modifier = Modifier.fillMaxWidth(),
        verticalAlignment = Alignment.CenterVertically,
        horizontalArrangement = Arrangement.SpaceBetween
    ) {
        Column(modifier = Modifier.weight(1f)) {
            Text(title, fontSize = 12.sp, fontWeight = FontWeight.SemiBold, color = DeckPalette.TextPrimary)
            Text(subtitle, fontSize = 11.sp, color = DeckPalette.TextMuted)
        }
        Switch(
            checked = checked,
            onCheckedChange = onCheckedChange,
            colors = SwitchDefaults.colors(checkedThumbColor = Color(0xFF052E16), checkedTrackColor = DeckPalette.Accent)
        )
    }
}

@Composable
private fun SegmentedRow(
    options: List<Pair<Int, String>>,
    selected: Int,
    onSelect: (Int) -> Unit
) {
    Row(
        modifier = Modifier.fillMaxWidth(),
        horizontalArrangement = Arrangement.spacedBy(6.dp)
    ) {
        options.forEach { (id, label) ->
            val isSel = selected == id
            Surface(
                onClick = { onSelect(id) },
                shape = RoundedCornerShape(8.dp),
                color = if (isSel) DeckPalette.Accent.copy(alpha = 0.18f) else DeckPalette.SurfaceElevated,
                border = BorderStroke(1.dp, if (isSel) DeckPalette.Accent else DeckPalette.Border),
                modifier = Modifier.weight(1f)
            ) {
                Box(
                    modifier = Modifier.padding(vertical = 7.dp, horizontal = 4.dp),
                    contentAlignment = Alignment.Center
                ) {
                    Text(
                        text = label,
                        fontSize = 10.sp,
                        fontWeight = if (isSel) FontWeight.Bold else FontWeight.Normal,
                        color = if (isSel) DeckPalette.Accent else DeckPalette.TextMuted,
                        maxLines = 1,
                        overflow = TextOverflow.Ellipsis
                    )
                }
            }
        }
    }
}

private fun deckIconForId(id: String): ImageVector = when (id.lowercase()) {
    "browser" -> Icons.Rounded.Public
    "terminal" -> Icons.Rounded.Terminal
    "files" -> Icons.Rounded.Folder
    "editor" -> Icons.Rounded.Code
    "mail" -> Icons.Rounded.Email
    "music" -> Icons.Rounded.MusicNote
    "calc" -> Icons.Rounded.Calculate
    "settings" -> Icons.Rounded.Settings
    "git_sync" -> Icons.Rounded.Sync
    "docker" -> Icons.Rounded.Apps
    "build" -> Icons.Rounded.Build
    "tests" -> Icons.Rounded.Science
    "obs_rec" -> Icons.Rounded.Videocam
    "mic_mute" -> Icons.Rounded.MicOff
    "screenshot" -> Icons.Rounded.ContentCut
    "lock_pc" -> Icons.Rounded.Lock
    else -> Icons.Rounded.GridView
}
