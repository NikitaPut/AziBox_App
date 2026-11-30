package ru.azibox.controller

import android.content.Context
import android.net.ConnectivityManager
import android.net.NetworkCapabilities
import com.facebook.react.bridge.*
import com.facebook.react.ReactPackage
import com.facebook.react.uimanager.ViewManager
import java.net.HttpURLConnection
import java.net.Proxy
import java.net.URL
import java.net.SocketTimeoutException
import java.util.concurrent.Executors

/** Prefer box Wi-Fi; use the normal system route if Android denies explicit socket binding. */
class AziBoxNetworkModule(private val context: ReactApplicationContext) : ReactContextBaseJavaModule(context) {
    private val executor = Executors.newSingleThreadExecutor()
    private val routePolicy = NetworkRoutePolicy()
    override fun getName() = "AziBoxNetwork"
    override fun invalidate() { executor.shutdownNow(); super.invalidate() }

    @ReactMethod
    fun request(path: String, key: String, body: String?, promise: Promise) {
        // The bridge is deliberately limited to the local AziBox API; no arbitrary URLs or redirects.
        if (!path.matches(Regex("[a-z]+(?:/[a-z]+)?(?:\\?[a-z0-9=&]+)?")) || !key.matches(Regex("[a-f0-9]{24}")) || (body?.length ?: 0) > 5200) {
            promise.reject("invalid_request", "Некорректная команда бокса"); return
        }
        executor.execute {
            var connection: HttpURLConnection? = null
            var stage = "network"
            var routeInfo = ""
            try {
                val manager = context.getSystemService(Context.CONNECTIVITY_SERVICE) as ConnectivityManager
                val bound = manager.boundNetworkForProcess
                val current = manager.activeNetwork
                val capabilities = manager.getNetworkCapabilities(current)
                val transports = listOf(
                    NetworkCapabilities.TRANSPORT_WIFI to "WIFI",
                    NetworkCapabilities.TRANSPORT_CELLULAR to "CELLULAR",
                    NetworkCapabilities.TRANSPORT_VPN to "VPN"
                ).filter { capabilities?.hasTransport(it.first) == true }.joinToString("+") { it.second }
                // The Wi-Fi library binds the Network returned to this app after joining.
                // Prefer it over an arbitrary first Wi-Fi entry (concurrent networks can coexist).
                val candidates = (listOfNotNull(bound) + manager.allNetworks.toList()).distinct()
                val network = candidates.firstOrNull { candidate ->
                    val capabilities = manager.getNetworkCapabilities(candidate)
                    val links = manager.getLinkProperties(candidate)
                    capabilities?.hasTransport(NetworkCapabilities.TRANSPORT_WIFI) == true &&
                        links?.linkAddresses?.any { it.address.hostAddress?.startsWith("192.168.4.") == true } == true
                }
                routeInfo = "default=${transports.ifEmpty { "none" }},wifi=$network,bound=$bound"
                if (network == null) {
                    promise.reject("box_network_missing", "Телефон не получил адрес в сети бокса. Повторите подключение к Wi-Fi AziBox и подтвердите работу без интернета.")
                    return@execute
                }
                fun exchange(mode: String, opener: () -> HttpURLConnection): WritableMap {
                    stage = "$mode/open"
                    val active = opener()
                    connection = active
                    try {
                        active.connectTimeout = 3500
                        active.readTimeout = 4500
                        active.instanceFollowRedirects = false
                        active.useCaches = false
                        active.requestMethod = if (body == null) "GET" else "POST"
                        active.setRequestProperty("X-AziBox-Key", key)
                        active.setRequestProperty("Content-Type", "text/plain; charset=utf-8")
                        active.setRequestProperty("Connection", "close")
                        if (body != null) {
                            stage = "$mode/send"
                            val bytes = body.toByteArray(Charsets.UTF_8)
                            active.doOutput = true
                            active.setFixedLengthStreamingMode(bytes.size)
                            active.outputStream.use { it.write(bytes) }
                        }
                        stage = "$mode/response"
                        val status = active.responseCode
                        val stream = if (status in 200..299) active.inputStream else active.errorStream
                        stage = "$mode/body"
                        val responseBody = stream?.use { input ->
                            val output = java.io.ByteArrayOutputStream()
                            val buffer = ByteArray(1024)
                            while (true) {
                                val count = input.read(buffer)
                                if (count < 0) break
                                check(output.size() + count <= 8192) { "response_limit" }
                                output.write(buffer, 0, count)
                            }
                            output.toString("UTF-8")
                        } ?: ""

                        return Arguments.createMap().apply { putInt("status",status); putString("body",responseBody) }
                    } finally { active.disconnect(); connection = null }
                }
                val url = URL("http://192.168.4.1/v1/$path")
                val result = routePolicy.execute(
                    direct = { exchange("wifi") { network.openConnection(url, Proxy.NO_PROXY) as HttpURLConnection } },
                    system = {
                        stage = "system/reset"
                        // Undo only our process binding, including the Wi-Fi library's automatic binding.
                        // Ordinary URL.openConnection respects the device's VPN, proxy and access policies.
                        check(manager.bindProcessToNetwork(null)) { "Could not restore system routing" }
                        exchange("system") { url.openConnection() as HttpURLConnection }
                    }
                )
                promise.resolve(result)
            } catch (error: Exception) {
                val vpnActive = runCatching {
                    val manager = context.getSystemService(Context.CONNECTIVITY_SERVICE) as ConnectivityManager
                    manager.getNetworkCapabilities(manager.activeNetwork)?.hasTransport(NetworkCapabilities.TRANSPORT_VPN) == true
                }.getOrDefault(false)
                if (vpnActive && (error is java.net.SocketException || error is SocketTimeoutException || error is SecurityException)) {
                    promise.reject("box_vpn_active", "Отключите VPN и попробуйте заново")
                    return@execute
                }
                // No headers, pairing keys or request bodies enter this diagnostic.
                val detail = generateSequence(error as Throwable?) { it.cause }.take(4)
                    .joinToString(" → ") { "${it.javaClass.simpleName}: ${it.message.orEmpty().replace(key, "[hidden]").take(180)}" }
                val message = when {
                    error is SocketTimeoutException -> "Бокс не отвечает. Проверьте питание и повторите подключение."
                    error is SecurityException || detail.contains("EACCES") || detail.contains("EPERM") -> "Разрешите AziBox доступ к локальной сети в настройках телефона."
                    detail.contains("ECONNREFUSED") -> "Не удалось связаться с боксом. Перезапустите его и подключитесь повторно."
                    else -> "Не удалось связаться с боксом. Проверьте Wi-Fi и повторите подключение."
                }
                promise.reject("box_network_error", message)
            } finally { connection?.disconnect() }
        }
    }
}
class AziBoxNetworkPackage : ReactPackage {
    override fun createNativeModules(context: ReactApplicationContext): List<NativeModule> = listOf(AziBoxNetworkModule(context))
    override fun createViewManagers(context: ReactApplicationContext): List<ViewManager<*, *>> = emptyList()
}
