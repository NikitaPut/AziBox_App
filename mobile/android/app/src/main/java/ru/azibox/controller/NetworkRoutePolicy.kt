package ru.azibox.controller

/** Re-evaluate Wi-Fi for every request: VPN/network permissions may change while the app is open. */
internal class NetworkRoutePolicy {
    fun <T> execute(direct: () -> T, system: () -> T): T {
        try { return direct() }
        catch (error: Exception) {
            val bindingDenied = generateSequence(error as Throwable?) { it.cause }.take(4).any {
                val message = it.message.orEmpty()
                message.contains("Binding socket to network", ignoreCase = true) &&
                    (message.contains("EPERM") || message.contains("EACCES"))
            }
            if (!bindingDenied) throw error
            return system()
        }
    }
}
