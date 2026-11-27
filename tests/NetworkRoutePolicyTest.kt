package ru.azibox.controller

import java.net.SocketException
import java.net.SocketTimeoutException

fun main() {
    val denied = SocketException("Binding socket to network 140 failed: EPERM (Operation not permitted)")
    val policy = NetworkRoutePolicy()
    var attempts = 0
    check(policy.execute({ attempts++; throw denied }, { "system response" }) == "system response")
    check(policy.execute({ attempts++; "wifi restored" }, { error("Stale fallback after network recovery") }) == "wifi restored")
    check(attempts == 2) { "Wi-Fi must be retried after a previous denial" }

    check(NetworkRoutePolicy().execute({ "wifi response" }, { error("Unnecessary fallback") }) == "wifi response")
    val nested = SocketException("Binding socket to network 141 failed: EACCES").apply { initCause(SecurityException("EACCES")) }
    check(NetworkRoutePolicy().execute({ throw nested }, { "fallback" }) == "fallback")

    for (failure in listOf(SocketTimeoutException("timeout"), SecurityException("App network access denied"), SocketException("socket failed: EPERM"), IllegalArgumentException("HTTP 401"))) {
        try {
            NetworkRoutePolicy().execute({ throw failure }, { error("Must not fall back for unrelated failures") })
            error("Expected original failure")
        } catch (actual: Exception) { check(actual === failure) }
    }
    val systemFailure = SocketException("system route also denied")
    try {
        NetworkRoutePolicy().execute({ throw denied }, { throw systemFailure })
        error("System errors must remain visible")
    } catch (actual: Exception) { check(actual === systemFailure) }
    var writes = 0
    NetworkRoutePolicy().execute({ throw denied }, { writes++; "POST accepted" })
    check(writes == 1)
    println("Network routing regression: passed (binding denial, route recovery, unrelated errors, POST)")
}
