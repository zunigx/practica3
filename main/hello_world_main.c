/*

- Ejemplo: Servidor Web en modo Access Point (AP)
- Autor: ChatGPT
- Descripción:
- Este programa configura el ESP32 para que cree su propia red Wi-Fi
- (sin necesidad de router). Luego levanta un servidor web simple
- que responde a peticiones HTTP con un mensaje.
*/

#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_log.h"
#include "nvs_flash.h"
#include "esp_netif.h"
#include "esp_http_server.h"

// ----------------------------------------------------------
// CONFIGURACIÓN DE RED DEL ACCESS POINT
// ----------------------------------------------------------
#define WIFI_SSID "ESP32_APUCHP"     // Nombre de la red Wi-Fi
#define WIFI_PASS "12345678"         // Contraseña (mínimo 8 caracteres)
#define MAX_CLIENTS 4                // Máximo número de dispositivos conectados

// Tag para logs
static const char *TAG = "WebServer_AP";

// ----------------------------------------------------------
// MANEJADOR HTTP - RESPONDE AL CLIENTE
// ----------------------------------------------------------
// Esta función se ejecuta cada vez que alguien accede a la URL "/"
esp_err_t root_get_handler(httpd_req_t *req)
{
const char resp[] =
"<html>"
"<head><title>ESP32 WebServer</title></head>"
"<body>"
"<h1>¡Hola! Estás conectado al ESP32 directamente.</h1>"
"<p>Modo Access Point activo.</p>"
"</body></html>";

// Envía la respuesta HTTP al navegador
httpd_resp_send(req, resp, HTTPD_RESP_USE_STRLEN);
return ESP_OK;


}

// ----------------------------------------------------------
// INICIALIZAR Y ARRANCAR EL SERVIDOR WEB
// ----------------------------------------------------------
httpd_handle_t start_webserver(void)
{
// Usa la configuración por defecto del servidor HTTP
httpd_config_t config = HTTPD_DEFAULT_CONFIG();

// Variable que contendrá el handle del servidor
httpd_handle_t server = NULL;

ESP_LOGI(TAG, "Iniciando servidor HTTP...");

// Inicia el servidor web
if (httpd_start(&server, &config) == ESP_OK) {

    // Define la ruta raíz ("/") y la función que la atenderá
    httpd_uri_t root = {
        .uri       = "/",          // URL raíz
        .method    = HTTP_GET,     // Método GET
        .handler   = root_get_handler, // Función que maneja la solicitud
        .user_ctx  = NULL
    };

    // Registra la ruta en el servidor
    httpd_register_uri_handler(server, &root);

    ESP_LOGI(TAG, "Servidor web iniciado correctamente.");
} else {
    ESP_LOGE(TAG, "Error al iniciar el servidor web.");
}

return server;


}

// ----------------------------------------------------------
// CONFIGURACIÓN DEL MODO ACCESS POINT (Wi-Fi)
// ----------------------------------------------------------
void wifi_init_softap(void)
{
// Crea la interfaz de red en modo AP
esp_netif_create_default_wifi_ap();

// Carga la configuración por defecto del Wi-Fi
wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
ESP_ERROR_CHECK(esp_wifi_init(&cfg));

// Configura los parámetros del punto de acceso
wifi_config_t wifi_config = {
    .ap = {
        .ssid = WIFI_SSID,
        .ssid_len = strlen(WIFI_SSID),
        .channel = 1,                     // Canal de transmisión
        .password = WIFI_PASS,
        .max_connection = MAX_CLIENTS,
        .authmode = WIFI_AUTH_WPA_WPA2_PSK // Autenticación segura
    },
};

// Si no se define contraseña, se deja la red abierta
if (strlen(WIFI_PASS) == 0) {
    wifi_config.ap.authmode = WIFI_AUTH_OPEN;
}

// Establece el modo de Wi-Fi como Access Point
ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_AP));

// Aplica la configuración
ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_AP, &wifi_config));

// Inicia el Wi-Fi
ESP_ERROR_CHECK(esp_wifi_start());

ESP_LOGI(TAG, "--------------------------------------------");
ESP_LOGI(TAG, "Punto de acceso iniciado correctamente");
ESP_LOGI(TAG, "SSID: %s", WIFI_SSID);
ESP_LOGI(TAG, "Contraseña: %s", WIFI_PASS);
ESP_LOGI(TAG, "IP por defecto: 192.168.4.1");
ESP_LOGI(TAG, "--------------------------------------------");


}

// ----------------------------------------------------------
// FUNCIÓN PRINCIPAL DEL PROGRAMA
// ----------------------------------------------------------
void app_main(void)
{
// Inicializa la memoria no volátil (requerido por Wi-Fi)
ESP_ERROR_CHECK(nvs_flash_init());

// Inicializa la interfaz de red y el bucle de eventos
ESP_ERROR_CHECK(esp_netif_init());
ESP_ERROR_CHECK(esp_event_loop_create_default());

// Inicia el Wi-Fi en modo Access Point
wifi_init_softap();

// Inicia el servidor web
start_webserver();

// Bucle principal opcional (el servidor corre en tareas internas)
while (true) {
    vTaskDelay(pdMS_TO_TICKS(1000));
}

}