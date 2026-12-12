package dev.enderdeck.mobile.net

import android.content.Context
import android.content.Intent
import android.net.Uri
import android.os.Build
import android.provider.Settings
import androidx.core.content.FileProvider
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.withContext
import org.json.JSONArray
import java.io.File
import java.io.FileOutputStream
import java.net.HttpURLConnection
import java.net.URL

private const val GITHUB_RELEASES_API =
    "https://api.github.com/repos/lraton/enderdeck/releases?per_page=10"

data class MobileUpdateInfo(
    val latestTag: String,
    val downloadUrl: String,
    val isNewer: Boolean
)

suspend fun checkForMobileUpdate(currentVersion: String): Result<MobileUpdateInfo> =
    withContext(Dispatchers.IO) {
        runCatching {
            val conn = (URL(GITHUB_RELEASES_API).openConnection() as HttpURLConnection).apply {
                requestMethod = "GET"
                connectTimeout = 8000
                readTimeout = 8000
                setRequestProperty("Accept", "application/vnd.github+json")
                setRequestProperty("User-Agent", "EnderDeck-Mobile/$currentVersion")
            }
            val code = conn.responseCode
            if (code !in 200..299) {
                error("GitHub API HTTP $code")
            }
            val body = conn.inputStream.bufferedReader().use { it.readText() }
            conn.disconnect()

            val arr = JSONArray(body)
            var chosenTag: String? = null
            var chosenApk: String? = null

            for (i in 0 until arr.length()) {
                val rel = arr.optJSONObject(i) ?: continue
                if (rel.optBoolean("draft", false)) continue
                val tag = rel.optString("tag_name", "").trim()
                val assets = rel.optJSONArray("assets") ?: continue
                var apkUrl: String? = null
                for (j in 0 until assets.length()) {
                    val asset = assets.optJSONObject(j) ?: continue
                    val name = asset.optString("name", "")
                    if (name.endsWith(".apk", ignoreCase = true)) {
                        apkUrl = asset.optString("browser_download_url", "")
                        if (apkUrl.isNotEmpty()) break
                    }
                }
                if (!apkUrl.isNullOrEmpty()) {
                    if (chosenApk == null) {
                        chosenTag = tag
                        chosenApk = apkUrl
                    }
                    if (tag != "latest") {
                        chosenTag = tag
                        chosenApk = apkUrl
                        break
                    }
                }
            }

            val url = chosenApk ?: error("No APK asset found in GitHub Releases")
            val tag = chosenTag ?: "latest"
            val isNewer = if (tag == "latest") {
                true
            } else {
                compareSemverSimple(tag.removePrefix("v"), currentVersion.removePrefix("v")) > 0
            }
            MobileUpdateInfo(latestTag = tag, downloadUrl = url, isNewer = isNewer)
        }
    }

suspend fun downloadAndInstallApk(
    context: Context,
    url: String,
    onProgress: (Int) -> Unit
): Result<String> = withContext(Dispatchers.IO) {
    runCatching {
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.O &&
            !context.packageManager.canRequestPackageInstalls()
        ) {
            withContext(Dispatchers.Main) {
                val intent = Intent(
                    Settings.ACTION_MANAGE_UNKNOWN_APP_SOURCES,
                    Uri.parse("package:${context.packageName}")
                ).addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)
                context.startActivity(intent)
            }
            return@runCatching "Allow 'Install unknown apps' in Android settings, then tap Install again."
        }

        val updatesDir = File(context.cacheDir, "updates").apply { mkdirs() }
        val apkFile = File(updatesDir, "EnderDeck-Mobile.apk")

        val conn = (URL(url).openConnection() as HttpURLConnection).apply {
            instanceFollowRedirects = true
            connectTimeout = 15000
            readTimeout = 30000
            setRequestProperty("User-Agent", "EnderDeck-Mobile")
        }
        val code = conn.responseCode
        if (code !in 200..299) {
            error("Download failed (HTTP $code)")
        }
        val total = conn.contentLength.toLong()
        var downloaded = 0L
        val buf = ByteArray(16 * 1024)

        conn.inputStream.use { input ->
            FileOutputStream(apkFile).use { output ->
                while (true) {
                    val read = input.read(buf)
                    if (read <= 0) break
                    output.write(buf, 0, read)
                    downloaded += read
                    if (total > 0) {
                        onProgress(((downloaded * 100L) / total).toInt().coerceIn(0, 100))
                    }
                }
            }
        }
        conn.disconnect()
        onProgress(100)

        val uri = FileProvider.getUriForFile(
            context,
            "${context.packageName}.fileprovider",
            apkFile
        )
        val installIntent = Intent(Intent.ACTION_VIEW).apply {
            setDataAndType(uri, "application/vnd.android.package-archive")
            addFlags(Intent.FLAG_ACTIVITY_NEW_TASK or Intent.FLAG_GRANT_READ_URI_PERMISSION)
        }
        withContext(Dispatchers.Main) {
            context.startActivity(installIntent)
        }
        "Installer opened"
    }
}

private fun compareSemverSimple(a: String, b: String): Int {
    val pa = a.split("-", limit = 2)[0].split(".").map { it.toIntOrNull() ?: 0 }
    val pb = b.split("-", limit = 2)[0].split(".").map { it.toIntOrNull() ?: 0 }
    val len = maxOf(pa.size, pb.size, 3)
    for (i in 0 until len) {
        val da = pa.getOrElse(i) { 0 }
        val db = pb.getOrElse(i) { 0 }
        if (da != db) return da.compareTo(db)
    }
    return 0
}
