#define _POSIX_C_SOURCE 200809L
#include "core_server.h"
#include "android_hal.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <math.h>
#include <time.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#ifdef __ANDROID__
#include <android/log.h>
#define SRV_LOGI(...) __android_log_print(ANDROID_LOG_INFO, "UGV_SERVER", __VA_ARGS__)
#define SRV_LOGE(...) __android_log_print(ANDROID_LOG_ERROR, "UGV_SERVER", __VA_ARGS__)
#else
#define SRV_LOGI(...) ((void)0)
#define SRV_LOGE(...) ((void)0)
#endif

typedef struct {
    CoreServer* server;
    int client_fd;
} ClientTask;

static void send_all(int fd, const void* data, size_t len) {
    const uint8_t* p = (const uint8_t*)data;
    size_t sent = 0;
    while (sent < len) {
        ssize_t n = send(fd, p + sent, len - sent, MSG_NOSIGNAL);
        if (n <= 0) break;
        sent += (size_t)n;
    }
}

static void send_http_response(int fd, int status, const char* status_text,
                               const char* content_type, const void* body, size_t body_len) {
    char header[512];
    int hlen = snprintf(header, sizeof(header),
        "HTTP/1.1 %d %s\r\n"
        "Content-Type: %s\r\n"
        "Content-Length: %zu\r\n"
        "Access-Control-Allow-Origin: *\r\n"
        "Access-Control-Allow-Methods: GET, POST, OPTIONS\r\n"
        "Access-Control-Allow-Headers: Content-Type\r\n"
        "Cache-Control: no-store\r\n"
        "Connection: close\r\n\r\n",
        status, status_text, content_type, body_len);
    if (hlen > 0) send_all(fd, header, (size_t)hlen);
    if (body && body_len > 0) send_all(fd, body, body_len);
}

static const char* guess_mime(const char* path) {
    const char* ext = strrchr(path, '.');
    if (!ext) return "application/octet-stream";
    if (strcmp(ext, ".html") == 0) return "text/html; charset=utf-8";
    if (strcmp(ext, ".js") == 0)   return "application/javascript; charset=utf-8";
    if (strcmp(ext, ".css") == 0)  return "text/css; charset=utf-8";
    if (strcmp(ext, ".json") == 0) return "application/json; charset=utf-8";
    return "text/plain; charset=utf-8";
}

static void serve_static_file(CoreServer* srv, int fd, const char* rel_path) {
    if (strstr(rel_path, "..") != NULL) {
        const char* msg = "Forbidden";
        send_http_response(fd, 403, "Forbidden", "text/plain", msg, strlen(msg));
        return;
    }

    char full_path[768];
    snprintf(full_path, sizeof(full_path), "%s/%s", srv->web_root, rel_path);

    FILE* fp = fopen(full_path, "rb");
    if (!fp) {
        const char* msg = "Not Found";
        send_http_response(fd, 404, "Not Found", "text/plain", msg, strlen(msg));
        return;
    }

    fseek(fp, 0, SEEK_END);
    long fsize = ftell(fp);
    fseek(fp, 0, SEEK_SET);
    if (fsize <= 0 || fsize > 4 * 1024 * 1024) {
        fclose(fp);
        const char* msg = "Empty or oversized file";
        send_http_response(fd, 500, "Internal Server Error", "text/plain", msg, strlen(msg));
        return;
    }

    uint8_t* buf = (uint8_t*)malloc((size_t)fsize);
    if (!buf) {
        fclose(fp);
        return;
    }
    size_t nread = fread(buf, 1, (size_t)fsize, fp);
    fclose(fp);

    send_http_response(fd, 200, "OK", guess_mime(rel_path), buf, nread);
    free(buf);
}

static bool parse_json_double(const char* json, const char* key, double* out_val) {
    char pat[64];
    snprintf(pat, sizeof(pat), "\"%s\"", key);
    const char* p = strstr(json, pat);
    if (!p) return false;
    p = strchr(p + strlen(pat), ':');
    if (!p) return false;
    char* endp = NULL;
    double v = strtod(p + 1, &endp);
    if (endp == p + 1) return false;
    *out_val = v;
    return true;
}

static bool parse_json_int64(const char* json, const char* key, int64_t* out_val) {
    double v = 0.0;
    if (!parse_json_double(json, key, &v)) return false;
    *out_val = (int64_t)llround(v);
    return true;
}

static void handle_telemetry_json(CoreServer* srv, int fd) {
    UgvImuSensorData accel, gyro, mag;
    UgvGpsData gps;
    UgvBatteryData bat;
    int32_t ts_ms = UGV_DEFAULT_SAMPLING_MS;
    sensor_telemetry_read(srv->sensors, &accel, &gyro, &mag, &gps, &bat, &ts_ms);

    UgvPingMetrics ping;
    UgvControlCommand cmd;
    core_server_get_ping(srv, &ping);
    core_server_get_control(srv, &cmd);

    char ip[64];
    usb_ethernet_get_ip(srv->net, ip, sizeof(ip));
    int64_t now_ms = ugv_time_epoch_ms();

    char json[2048];
    int n = snprintf(json, sizeof(json),
        "{"
        "\"timestamp_ms\":%lld,"
        "\"sampling_time_ms\":%d,"
        "\"ip\":\"%s\","
        "\"port\":%d,"
        "\"usb_connected\":%s,"
        "\"lan_connected\":%s,"
        "\"accel\":{\"x\":%.4f,\"y\":%.4f,\"z\":%.4f,\"pitch\":%.3f,\"roll\":%.3f,\"yaw\":%.3f},"
        "\"gyro\":{\"x\":%.4f,\"y\":%.4f,\"z\":%.4f,\"pitch\":%.4f,\"roll\":%.4f,\"yaw\":%.4f},"
        "\"mag\":{\"x\":%.4f,\"y\":%.4f,\"z\":%.4f,\"pitch\":%.3f,\"roll\":%.3f,\"yaw\":%.3f},"
        "\"gps\":{\"lat\":%.7f,\"lon\":%.7f,\"alt\":%.2f,\"has_fix\":%d},"
        "\"battery\":{\"soc_percent\":%.1f,\"voltage_mv\":%.1f,\"temperature_c\":%.1f},"
        "\"ping\":{\"rx_ping_ms\":%.2f,\"tx_ping_ms\":%.2f,\"rtt_ms\":%.2f},"
        "\"control\":{\"mode\":%d,\"throttle\":%.4f,\"steering\":%.4f,\"estop\":%d},"
        "\"cameras\":{\"front_active\":%s,\"back_active\":%s}"
        "}",
        (long long)now_ms,
        ts_ms,
        ip,
        srv->port,
        usb_ethernet_is_usb_open(srv->net) ? "true" : "false",
        usb_ethernet_is_lan_open(srv->net) ? "true" : "false",
        accel.x, accel.y, accel.z, accel.pitch, accel.roll, accel.yaw,
        gyro.x, gyro.y, gyro.z, gyro.pitch, gyro.roll, gyro.yaw,
        mag.x, mag.y, mag.z, mag.pitch, mag.roll, mag.yaw,
        gps.latitude, gps.longitude, gps.altitude, gps.has_fix,
        bat.soc_percent, bat.voltage_mv, bat.temperature_c,
        ping.rx_ping_ms, ping.tx_ping_ms, ping.rtt_ms,
        cmd.mode, cmd.throttle, cmd.steering, cmd.emergency_stop,
        dual_camera_is_front_active(srv->cameras) ? "true" : "false",
        dual_camera_is_back_active(srv->cameras) ? "true" : "false"
    );
    if (n > 0) {
        send_http_response(fd, 200, "OK", "application/json", json, (size_t)n);
    }
}

static void handle_telemetry_binary(CoreServer* srv, int fd) {
    UgvTelemetrySnapshot snap;
    memset(&snap, 0, sizeof(snap));
    sensor_telemetry_read(srv->sensors, &snap.accel, &snap.gyro, &snap.mag,
                          &snap.gps, &snap.battery, &snap.sampling_time_ms);
    core_server_get_ping(srv, &snap.ping);
    core_server_get_control(srv, &snap.control);
    snap.usb_connected = usb_ethernet_is_usb_open(srv->net) ? 1 : 0;
    snap.lan_connected = usb_ethernet_is_lan_open(srv->net) ? 1 : 0;
    snap.server_running = srv->running ? 1 : 0;
    snap.server_port = srv->port;
    snap.front_cam_active = dual_camera_is_front_active(srv->cameras) ? 1 : 0;
    snap.back_cam_active = dual_camera_is_back_active(srv->cameras) ? 1 : 0;
    snap.timestamp_ms = ugv_time_epoch_ms();
    usb_ethernet_get_ip(srv->net, snap.ip_address, sizeof(snap.ip_address));

    send_http_response(fd, 200, "OK", "application/octet-stream", &snap, sizeof(snap));
}

static void handle_ping_post(CoreServer* srv, int fd, const char* body) {
    int64_t t1_server = ugv_time_epoch_ms();
    int64_t t0_client = 0;
    double last_rx_ping = -1.0;
    double last_rtt = -1.0;
    double client_offset = 0.0;
    bool has_offset = parse_json_double(body, "clock_offset_ms", &client_offset);

    parse_json_int64(body, "t0_client_ms", &t0_client);
    parse_json_double(body, "rx_ping_ms", &last_rx_ping);
    parse_json_double(body, "rtt_ms", &last_rtt);

    pthread_mutex_lock(&srv->lock);
    if (has_offset) {
        srv->ping.clock_offset_ms = client_offset;
    }
    if (last_rx_ping >= 0.0) {
        srv->ping.rx_ping_ms = last_rx_ping;
    }
    if (last_rtt >= 0.0) {
        srv->ping.rtt_ms = last_rtt;
    }
    if (t0_client > 0) {
        double raw_tx = (double)(t1_server - t0_client) - srv->ping.clock_offset_ms;
        if (raw_tx < 0.0 || (last_rtt > 0.0 && raw_tx > last_rtt * 1.5)) {
            raw_tx = (last_rtt > 0.0) ? (last_rtt * 0.5) : 0.0;
        }
        srv->ping.tx_ping_ms = raw_tx;
    }
    srv->ping.last_sync_ms = ugv_time_monotonic_ms();
    double out_rx = srv->ping.rx_ping_ms;
    double out_tx = srv->ping.tx_ping_ms;
    pthread_mutex_unlock(&srv->lock);

    int64_t t2_server = ugv_time_epoch_ms();
    char resp[384];
    int n = snprintf(resp, sizeof(resp),
        "{\"t0_client_ms\":%lld,\"t1_server_ms\":%lld,\"t2_server_ms\":%lld,"
        "\"rx_ping_ms\":%.2f,\"tx_ping_ms\":%.2f}",
        (long long)t0_client, (long long)t1_server, (long long)t2_server,
        out_rx, out_tx);
    send_http_response(fd, 200, "OK", "application/json", resp, (size_t)n);
}

static void handle_sampling_post(CoreServer* srv, int fd, const char* body) {
    double ts_val = 0.0;
    if (!parse_json_double(body, "sampling_time_ms", &ts_val)) {
        const char* err = "{\"ok\":false,\"error\":\"missing sampling_time_ms\"}";
        send_http_response(fd, 400, "Bad Request", "application/json", err, strlen(err));
        return;
    }
    sensor_telemetry_set_sampling_ms(srv->sensors, (int32_t)llround(ts_val));
    int32_t applied = sensor_telemetry_get_sampling_ms(srv->sensors);

    char resp[128];
    int n = snprintf(resp, sizeof(resp), "{\"ok\":true,\"sampling_time_ms\":%d}", applied);
    send_http_response(fd, 200, "OK", "application/json", resp, (size_t)n);
}

static void handle_control_post(CoreServer* srv, int fd, const char* body) {
    double mode_d = 0.0, throttle = 0.0, steering = 0.0, estop_d = 0.0;
    pthread_mutex_lock(&srv->lock);
    if (parse_json_double(body, "mode", &mode_d)) {
        srv->control.mode = ((int32_t)llround(mode_d) == UGV_MODE_AUTO_DDPG) ? UGV_MODE_AUTO_DDPG : UGV_MODE_MANUAL;
    }
    if (parse_json_double(body, "throttle", &throttle)) {
        if (throttle > 1.0) throttle = 1.0;
        if (throttle < -1.0) throttle = -1.0;
        srv->control.throttle = throttle;
    }
    if (parse_json_double(body, "steering", &steering)) {
        if (steering > 1.0) steering = 1.0;
        if (steering < -1.0) steering = -1.0;
        srv->control.steering = steering;
    }
    if (parse_json_double(body, "estop", &estop_d)) {
        srv->control.emergency_stop = (estop_d != 0.0) ? 1 : 0;
        if (srv->control.emergency_stop) {
            srv->control.throttle = 0.0;
            srv->control.steering = 0.0;
        }
    }
    srv->control.command_seq++;
    UgvControlCommand c = srv->control;
    pthread_mutex_unlock(&srv->lock);

    char resp[192];
    int n = snprintf(resp, sizeof(resp),
        "{\"ok\":true,\"mode\":%d,\"throttle\":%.4f,\"steering\":%.4f,\"estop\":%d,\"seq\":%lld}",
        c.mode, c.throttle, c.steering, c.emergency_stop, (long long)c.command_seq);
    send_http_response(fd, 200, "OK", "application/json", resp, (size_t)n);
}

static void handle_single_frame(CoreServer* srv, int fd, int is_front) {
    uint8_t* frame = (uint8_t*)malloc(UGV_MAX_JPEG_BYTES);
    if (!frame) return;
    int64_t seq = 0;
    int32_t len = dual_camera_get_frame(srv->cameras, is_front, frame, UGV_MAX_JPEG_BYTES, &seq);
    if (len > 0) {
        send_http_response(fd, 200, "OK", "image/jpeg", frame, (size_t)len);
    } else {
        const char* msg = "Camera frame unavailable";
        send_http_response(fd, 503, "Service Unavailable", "text/plain", msg, strlen(msg));
    }
    free(frame);
}

static void handle_mjpeg_stream(CoreServer* srv, int fd, int is_front) {
    const char* header =
        "HTTP/1.1 200 OK\r\n"
        "Content-Type: multipart/x-mixed-replace; boundary=ugvframe\r\n"
        "Access-Control-Allow-Origin: *\r\n"
        "Cache-Control: no-store\r\n"
        "Connection: close\r\n\r\n";
    send_all(fd, header, strlen(header));

    uint8_t* frame = (uint8_t*)malloc(UGV_MAX_JPEG_BYTES);
    if (!frame) return;

    int64_t last_seq = -1;
    while (srv->running) {
        int64_t seq = 0;
        int32_t len = dual_camera_get_frame(srv->cameras, is_front, frame, UGV_MAX_JPEG_BYTES, &seq);
        if (len > 0 && seq != last_seq) {
            last_seq = seq;
            char part_hdr[128];
            int plen = snprintf(part_hdr, sizeof(part_hdr),
                "--ugvframe\r\nContent-Type: image/jpeg\r\nContent-Length: %d\r\n\r\n", len);
            if (send(fd, part_hdr, (size_t)plen, MSG_NOSIGNAL) <= 0) break;
            if (send(fd, frame, (size_t)len, MSG_NOSIGNAL) <= 0) break;
            if (send(fd, "\r\n", 2, MSG_NOSIGNAL) <= 0) break;
        }
        struct timespec req = {0, 33000000L};
        nanosleep(&req, NULL);
    }
    free(frame);
}

static void* client_worker(void* arg) {
    ClientTask* task = (ClientTask*)arg;
    CoreServer* srv = task->server;
    int fd = task->client_fd;
    free(task);

    struct timeval tv = {5, 0};
    setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));

    char req[8192];
    ssize_t n = recv(fd, req, sizeof(req) - 1, 0);
    if (n <= 0) {
        close(fd);
        return NULL;
    }
    req[n] = '\0';

    char method[16] = {0};
    char path[256] = {0};
    if (sscanf(req, "%15s %255s", method, path) != 2) {
        close(fd);
        return NULL;
    }

    char* q = strchr(path, '?');
    if (q) *q = '\0';

    const char* body = strstr(req, "\r\n\r\n");
    body = body ? (body + 4) : "";

    if (strcmp(method, "OPTIONS") == 0) {
        send_http_response(fd, 204, "No Content", "text/plain", "", 0);
    } else if (strcmp(path, "/") == 0 || strcmp(path, "/index.html") == 0) {
        serve_static_file(srv, fd, "index.html");
    } else if (strcmp(path, "/control") == 0 || strcmp(path, "/control.html") == 0) {
        serve_static_file(srv, fd, "control.html");
    } else if (strcmp(path, "/telemetry") == 0 || strcmp(path, "/telemetry.html") == 0) {
        serve_static_file(srv, fd, "telemetry.html");
    } else if (strncmp(path, "/css/", 5) == 0 || strncmp(path, "/js/", 4) == 0) {
        serve_static_file(srv, fd, path + 1);
    } else if (strcmp(path, "/api/telemetry") == 0) {
        handle_telemetry_json(srv, fd);
    } else if (strcmp(path, "/api/telemetry/binary") == 0) {
        handle_telemetry_binary(srv, fd);
    } else if (strcmp(path, "/api/ping") == 0 && strcmp(method, "POST") == 0) {
        handle_ping_post(srv, fd, body);
    } else if (strcmp(path, "/api/config/sampling") == 0 && strcmp(method, "POST") == 0) {
        handle_sampling_post(srv, fd, body);
    } else if (strcmp(path, "/api/control") == 0 && strcmp(method, "POST") == 0) {
        handle_control_post(srv, fd, body);
    } else if (strcmp(path, "/api/frame/front") == 0) {
        handle_single_frame(srv, fd, 1);
    } else if (strcmp(path, "/api/frame/back") == 0) {
        handle_single_frame(srv, fd, 0);
    } else if (strcmp(path, "/stream/front") == 0) {
        handle_mjpeg_stream(srv, fd, 1);
    } else if (strcmp(path, "/stream/back") == 0) {
        handle_mjpeg_stream(srv, fd, 0);
    } else {
        const char* msg = "Endpoint Not Found";
        send_http_response(fd, 404, "Not Found", "text/plain", msg, strlen(msg));
    }

    close(fd);
    return NULL;
}

static void* server_accept_loop(void* arg) {
    CoreServer* srv = (CoreServer*)arg;
    SRV_LOGI("C CoreServer listening on port %d", srv->port);

    while (srv->running) {
        struct sockaddr_in cli_addr;
        socklen_t cli_len = sizeof(cli_addr);
        int cfd = accept(srv->listen_fd, (struct sockaddr*)&cli_addr, &cli_len);
        if (cfd < 0) {
            if (!srv->running) break;
            continue;
        }
        ClientTask* task = (ClientTask*)malloc(sizeof(ClientTask));
        if (!task) {
            close(cfd);
            continue;
        }
        task->server = srv;
        task->client_fd = cfd;

        pthread_t tid;
        pthread_attr_t attr;
        pthread_attr_init(&attr);
        pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);
        if (pthread_create(&tid, &attr, client_worker, task) != 0) {
            free(task);
            close(cfd);
        }
        pthread_attr_destroy(&attr);
    }
    return NULL;
}

void core_server_init(CoreServer* self,
                      SensorTelemetry* sensors,
                      DualCameraManager* cameras,
                      UsbEthernetManager* net) {
    if (!self) return;
    memset(self, 0, sizeof(*self));
    pthread_mutex_init(&self->lock, NULL);
    self->listen_fd = -1;
    self->port = UGV_DEFAULT_PORT;
    self->sensors = sensors;
    self->cameras = cameras;
    self->net = net;
}

void core_server_set_web_root(CoreServer* self, const char* path) {
    if (!self || !path) return;
    pthread_mutex_lock(&self->lock);
    strncpy(self->web_root, path, sizeof(self->web_root) - 1);
    self->web_root[sizeof(self->web_root) - 1] = '\0';
    pthread_mutex_unlock(&self->lock);
}

bool core_server_start(CoreServer* self, int32_t port) {
    if (!self) return false;
    if (port < 1000 || port > 9999) return false;
    if (self->running) core_server_stop(self);

    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) return false;

    int opt = 1;
    setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons((uint16_t)port);

    if (bind(fd, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
        SRV_LOGE("bind(%d) failed: errno=%d", port, errno);
        close(fd);
        return false;
    }

    if (listen(fd, 16) < 0) {
        close(fd);
        return false;
    }

    self->listen_fd = fd;
    self->port = port;
    self->running = 1;

    if (pthread_create(&self->accept_thread, NULL, server_accept_loop, self) != 0) {
        self->running = 0;
        close(fd);
        self->listen_fd = -1;
        return false;
    }
    return true;
}

void core_server_stop(CoreServer* self) {
    if (!self || !self->running) return;
    self->running = 0;
    if (self->listen_fd >= 0) {
        shutdown(self->listen_fd, SHUT_RDWR);
        close(self->listen_fd);
        self->listen_fd = -1;
    }
    pthread_join(self->accept_thread, NULL);
}

bool core_server_is_running(const CoreServer* self) {
    return (self && self->running != 0);
}

int32_t core_server_get_port(const CoreServer* self) {
    return self ? self->port : UGV_DEFAULT_PORT;
}

void core_server_get_ping(CoreServer* self, UgvPingMetrics* out_ping) {
    if (!self || !out_ping) return;
    pthread_mutex_lock(&self->lock);
    *out_ping = self->ping;
    pthread_mutex_unlock(&self->lock);
}

void core_server_get_control(CoreServer* self, UgvControlCommand* out_cmd) {
    if (!self || !out_cmd) return;
    pthread_mutex_lock(&self->lock);
    *out_cmd = self->control;
    pthread_mutex_unlock(&self->lock);
}

void core_server_set_control(CoreServer* self, int32_t mode, double throttle, double steering, int32_t estop) {
    if (!self) return;
    pthread_mutex_lock(&self->lock);
    self->control.mode = mode;
    self->control.throttle = throttle;
    self->control.steering = steering;
    self->control.emergency_stop = estop;
    self->control.command_seq++;
    pthread_mutex_unlock(&self->lock);
}
