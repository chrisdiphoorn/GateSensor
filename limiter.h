// Network Limiter Settings
const unsigned long REQUEST_COOLDOWN_MS = 50;     // Min time between requests
const unsigned long PING_COOLDOWN_MS = 7;         // Min time between Ping / Pong requests
const size_t MAX_TRACKED_IPS = 48;                // Prevent RAM overflow

class ThreadSafeRateLimiter {
private:
    std::unordered_map<std::string, unsigned long> clients;
    std::list<std::string> lru_list;
    std::unordered_map<std::string, std::list<std::string>::iterator> lru_map;

    std::vector<uint32_t> whitelistedIPs;

    SemaphoreHandle_t mutex;

    bool isWhitelistedInternal(IPAddress ip) {
        uint32_t targetIP = (uint32_t)ip;
        for (uint32_t trusted : whitelistedIPs) {
            if (trusted == targetIP) {
                return true;
            }
        }
        return false;
    }

    bool checkAndStore(const std::string& ipKey, unsigned long now, unsigned long cooldown) {
        auto it = clients.find(ipKey);

        if (it != clients.end()) {
            if (now - it->second < cooldown) {
                return true;
            }
            it->second = now;
            refreshLRU(ipKey);
        } else {
            if (clients.size() >= MAX_TRACKED_IPS) {
                evictOldest();
            }
            clients[ipKey] = now;
            insertLRU(ipKey);
        }
        return false;
    }

    void refreshLRU(const std::string& ipKey) {
        lru_list.erase(lru_map[ipKey]);
        lru_list.push_front(ipKey);
        lru_map[ipKey] = lru_list.begin();
    }

    void insertLRU(const std::string& ipKey) {
        lru_list.push_front(ipKey);
        lru_map[ipKey] = lru_list.begin();
    }

    void evictOldest() {
        if (lru_list.empty()) return;
        std::string oldest = lru_list.back();
        lru_list.pop_back();
        clients.erase(oldest);
        lru_map.erase(oldest);
    }

public:
    ThreadSafeRateLimiter() {
        mutex = xSemaphoreCreateMutex();
    }

    bool addTrustedIP(IPAddress ip) {
        if (xSemaphoreTake(mutex, pdMS_TO_TICKS(20)) == pdTRUE) {
            if (!isWhitelistedInternal(ip)) {
                whitelistedIPs.push_back((uint32_t)ip);
            }
            xSemaphoreGive(mutex);
            return true;
        }
        return false;
    }

    bool removeTrustedIP(IPAddress ip) {
        uint32_t targetIP = (uint32_t)ip;
        bool removed = false;

        if (xSemaphoreTake(mutex, pdMS_TO_TICKS(20)) == pdTRUE) {
            for (auto it = whitelistedIPs.begin(); it != whitelistedIPs.end(); ++it) {
                if (*it == targetIP) {
                    whitelistedIPs.erase(it);
                    removed = true;
                    break;
                }
            }
            xSemaphoreGive(mutex);
        }
        return removed;
    }

    void clearWhitelist() {
        if (xSemaphoreTake(mutex, pdMS_TO_TICKS(20)) == pdTRUE) {
            whitelistedIPs.clear();
            xSemaphoreGive(mutex);
        }
    }

    bool shouldBlock(IPAddress ip, unsigned long cooldown) {
        bool block = false;

        if (xSemaphoreTake(mutex, pdMS_TO_TICKS(10)) == pdTRUE) {
            if (isWhitelistedInternal(ip)) {
                xSemaphoreGive(mutex);
                return false;
            }

            std::string ipKey = ip.toString().c_str();
            block = checkAndStore(ipKey, millis(), cooldown);

            xSemaphoreGive(mutex);
        } else {
            return true; // Fail secure under heavy thread contention
        }
        return block;
    }
};
ThreadSafeRateLimiter limiter;


// FireWallLimiter must be declared BEFORE RateLimitFilter, since canHandle()
// and handleRequest() below reference the global 'firewall' instance.
class FireWallLimiter {
    private:
        std::map<std::string, uint8_t> clients;        // blocked IPs
        std::map<std::string, uint8_t> failureCounts;  // pre-block failure tally
        SemaphoreHandle_t mutex;

        void evictOldestBlock() {
            if (clients.empty()) return;
            clients.erase(clients.begin());
        }

        void evictOldestFailure() {
            if (failureCounts.empty()) return;
            failureCounts.erase(failureCounts.begin());
        }

    public:
        FireWallLimiter() {
            mutex = xSemaphoreCreateMutex();
        }

        bool shouldBlock(IPAddress ip) {
            if (ip == local_IP || !enableFirewall) return false;
            if (mutex == NULL) return false;

            if (xSemaphoreTake(mutex, pdMS_TO_TICKS(10)) == pdTRUE) {
                std::string ipKey = ip.toString().c_str();
                auto it = clients.find(ipKey);
                bool blocked = (it != clients.end() && it->second > 0);
                xSemaphoreGive(mutex);
                return blocked;
            }

            return true; // fail secure under contention
        }

        void blockAddress(IPAddress ip) {
            if (mutex == NULL) return;

            if (xSemaphoreTake(mutex, pdMS_TO_TICKS(20)) == pdTRUE) {
                std::string ipKey = ip.toString().c_str();

                if (clients.size() >= MAX_TRACKED_IPS) {
                    evictOldestBlock();
                }

                if (clients[ipKey] < 255) {
                    clients[ipKey]++;
                }

                failureCounts.erase(ipKey);

                xSemaphoreGive(mutex);
            }
        }

        void unblockAddress(IPAddress ip) {
            if (mutex == NULL) return;

            if (xSemaphoreTake(mutex, pdMS_TO_TICKS(20)) == pdTRUE) {
                std::string ipKey = ip.toString().c_str();
                auto it = clients.find(ipKey);
                if (it != clients.end()) {
                    clients.erase(it);
                }
                xSemaphoreGive(mutex);
            }
        }

        // Increments the failure count for an IP and returns the new count.
        // Returns 0 if the mutex couldn't be acquired (fails safe — won't trigger a block).
        uint8_t incrementFailure(const std::string& ipKey) {
            if (mutex == NULL) return 0;
            uint8_t newCount = 0;

            if (xSemaphoreTake(mutex, pdMS_TO_TICKS(20)) == pdTRUE) {
                if (failureCounts.size() >= MAX_TRACKED_IPS) {
                    evictOldestFailure();
                }

                if (failureCounts[ipKey] < 255) {
                    failureCounts[ipKey]++;
                }
                newCount = failureCounts[ipKey];

                xSemaphoreGive(mutex);
            }

            return newCount;
        }

        // Call periodically (e.g. once per hour) to reset failure tallies so
        // transient issues don't accumulate toward a block forever
        void resetFailures() {
            if (mutex == NULL) return;
            if (xSemaphoreTake(mutex, pdMS_TO_TICKS(20)) == pdTRUE) {
                failureCounts.clear();
                xSemaphoreGive(mutex);
            }
        }
};
FireWallLimiter firewall;


class RateLimitFilter : public AsyncWebHandler {
private:
    const char* whitelistedURLs[9] = {
        "/register",
        "/events",
        "/logs",
        "/logmessages",
        "/ssidlist",
        "/sync",
        "/admin",
        "/save",
        "/timezones"
    };
    const size_t whitelistSize = 9;

    bool isStaticAsset(const char* url) const {
        if (url == nullptr) return false;
        size_t len = strlen(url);
        if (len < 4) return false;

        const char* ext3 = &url[len - 3];
        const char* ext4 = &url[len - 4];

        return (strcmp(ext4, ".ico") == 0 ||
                strcmp(ext4, ".png") == 0 ||
                strcmp(ext4, ".jpg") == 0 ||
                strcmp(ext4, ".css") == 0 ||
                strcmp(ext3, ".js")  == 0);
    }

    bool isWhitelistedURL(const char* url) const {
        if (url == nullptr) return false;
        for (size_t i = 0; i < whitelistSize; i++) {
            if (strcmp(url, whitelistedURLs[i]) == 0) {
                return true;
            }
        }
        return false;
    }

public:
    bool canHandle(AsyncWebServerRequest *request) const override {

        if (enableThrash == false) return false;

        AsyncClient* client = request->client();
        if (client == nullptr) return false;

        IPAddress clientIP = client->remoteIP();

        // Check the firewall first — a blocked IP never reaches rate-limit logic
        if (firewall.shouldBlock(clientIP)) {
            return true;
        }

        String urlStr = request->url();
        const char* currentURL = urlStr.c_str();

        if (isStaticAsset(currentURL)) {
            return false;
        }

        if (isWhitelistedURL(currentURL)) {
            return false;
        }

        if (limiter.shouldBlock(clientIP, REQUEST_COOLDOWN_MS)) {
            return true;
        }

        return false;
    }

    void handleRequest(AsyncWebServerRequest *request) override {
        AsyncClient* client = request->client();
        if (client != nullptr && firewall.shouldBlock(client->remoteIP())) {
            request->send(403, "text/plain", "Forbidden - IP Blocked");
            return;
        }
        request->send(429, "text/plain", "Too Many Requests (Rate Limited)");
    }

    void handleUpload(AsyncWebServerRequest *request, const String& filename, size_t index, uint8_t *data, size_t len, bool final) override {}
    void handleBody(AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index, size_t total) override {}
};
