// wifi_manager.cpp
#include "wifi_manager.hpp"
#include "lwip/dns.h"

esp_ip4_addr_t WiFiManager::ip;
bool WiFiManager::connected = false;
WiFiManager *WiFiManager::instance = nullptr;

WiFiManager::WiFiManager()
{

    instance = this;
    this->connected = false;
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());

    netif = esp_netif_create_default_wifi_sta();
    if (netif == nullptr)
    {
        ESP_LOGE("WiFiManager", "Falha ao criar a interface de rede!");
        return;
    }

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    // Certifique-se de configurar o modo Wi-Fi como STA aqui
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));

    // Configurar o hostname
    const char *hostname = "Smart Padlock";
    ESP_ERROR_CHECK(esp_netif_set_hostname(netif, hostname));
    ESP_LOGI("WiFiManager", "Hostname configurado para: %s", hostname);

    // Configurar o DNS estático enquanto mantém DHCP para IP, máscara e gateway
    esp_netif_dns_info_t dns_info;
    ip_addr_t dns_primary, dns_secondary;

    // Configurar Google DNS como primário
    IP4_ADDR(&dns_primary.u_addr.ip4, 8, 8, 8, 8);
    dns_primary.type = IPADDR_TYPE_V4;

    // Configurar Cloudflare DNS como secundário
    IP4_ADDR(&dns_secondary.u_addr.ip4, 1, 1, 1, 1);
    dns_secondary.type = IPADDR_TYPE_V4;

    // Configurar o DNS principal
    dns_info.ip.u_addr.ip4.addr = dns_primary.u_addr.ip4.addr;
    dns_info.ip.type = IPADDR_TYPE_V4;
    ESP_ERROR_CHECK(esp_netif_set_dns_info(netif, ESP_NETIF_DNS_MAIN, &dns_info));

    // Configurar o DNS secundário (opcional)
    dns_info.ip.u_addr.ip4.addr = dns_secondary.u_addr.ip4.addr;
    ESP_ERROR_CHECK(esp_netif_set_dns_info(netif, ESP_NETIF_DNS_BACKUP, &dns_info));

    ESP_LOGI("WiFiManager", "DNS estático configurado: Google (8.8.8.8), Cloudflare (1.1.1.1)");

    ESP_ERROR_CHECK(esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, &eventHandler, NULL));
    ESP_ERROR_CHECK(esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, &eventHandler, NULL));
    ESP_LOGI("WiFiManager", "Constructor");

    esp_err_t ret = esp_wifi_set_ps(WIFI_PS_NONE);
    if (ret == ESP_OK)
    {
        ESP_LOGI("WiFiManager", "Wi-Fi power save mode set to WIFI_PS_NONE.\n");
    }
    else
    {
        ESP_LOGI("WiFiManager", "Failed to set Wi-Fi power save mode.\n");
    }

    memset(currentSSID, 0, sizeof(currentSSID));
}

bool WiFiManager::isConnected()
{
    return connected;
}

WiFiManager::~WiFiManager()
{
    ESP_ERROR_CHECK(esp_event_handler_unregister(IP_EVENT, IP_EVENT_STA_GOT_IP, &eventHandler));
    ESP_ERROR_CHECK(esp_event_handler_unregister(WIFI_EVENT, ESP_EVENT_ANY_ID, &eventHandler));
    esp_wifi_stop();
    esp_wifi_deinit();
    ESP_LOGI("WiFiManager", "Destructor");
}
void WiFiManager::connect(const char *ssid, const char *password)
{
    // Parar Wi-Fi antes de configurar
    ESP_ERROR_CHECK(esp_wifi_stop());
    vTaskDelay(100 / portTICK_PERIOD_MS);

    wifi_config_t wifi_config = {};
    strncpy((char *)wifi_config.sta.ssid, ssid, sizeof(wifi_config.sta.ssid) - 1);
    strncpy((char *)wifi_config.sta.password, password, sizeof(wifi_config.sta.password) - 1);

    // Certifique-se de que a string está terminada em \0
    wifi_config.sta.ssid[sizeof(wifi_config.sta.ssid) - 1] = '\0';
    wifi_config.sta.password[sizeof(wifi_config.sta.password) - 1] = '\0';
    wifi_config.sta.scan_method = WIFI_ALL_CHANNEL_SCAN;         // varre todos os canais
    wifi_config.sta.sort_method = WIFI_CONNECT_AP_BY_SIGNAL;     // escolhe o mais forte
    wifi_config.sta.threshold.rssi = -80;                        // não aceita AP mais fraco que -80 dBm
    wifi_config.sta.threshold.authmode = WIFI_AUTH_WPA_WPA2_PSK; // ajuste conforme sua rede (WPA2/WPA3 etc.)

    ESP_LOGI("WiFiManager", "Configurando Wi-Fi para conectar ao SSID: %s", wifi_config.sta.ssid);
    ESP_LOGI("WiFiManager", "Senha: %s", wifi_config.sta.password);

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));
    ESP_ERROR_CHECK(esp_wifi_start());
    esp_err_t ret_protocol = esp_wifi_set_protocol(WIFI_IF_STA, WIFI_PROTOCOL_11B | WIFI_PROTOCOL_11G | WIFI_PROTOCOL_11N);
    if (ret_protocol == ESP_OK)
    {
        ESP_LOGI("WiFiManager", "Protocolo Wi-Fi limitado a 11b/g (somente 2.4 GHz).");
    }
    else
    {
        ESP_LOGE("WiFiManager", "Falha ao definir protocolo Wi-Fi. Erro: %d", ret_protocol);
    }

    esp_err_t ret = esp_wifi_set_ps(WIFI_PS_NONE);
    if (ret == ESP_OK)
    {
        ESP_LOGI("WiFiManager", "Wi-Fi power save mode set to WIFI_PS_NONE.");
    }
    else
    {
        ESP_LOGE("WiFiManager", "Failed to set Wi-Fi power save mode.");
    }

    ret = esp_wifi_set_max_tx_power(80);
    if (ret == ESP_OK)
    {
        ESP_LOGI("WiFiManager", "Potência de transmissão ajustada para o máximo (20 dBm).");
    }
    else
    {
        ESP_LOGE("WiFiManager", "Falha ao definir potência máxima. Código de erro: %d", ret);
    }
    // Checar estado de conexão antes de tentar conectar
    wifi_ap_record_t ap_info;
    esp_err_t ap_status = esp_wifi_sta_get_ap_info(&ap_info);

    if (ap_status == ESP_ERR_WIFI_NOT_CONNECT || ap_status == ESP_ERR_WIFI_CONN)
    {
        ESP_LOGW("WiFiManager", "Não há um AP Conectado. Iniciando tentativa de conexão ao SSID: %s", ssid);

        esp_err_t ret = esp_wifi_connect();
        // ssid not found

        if (ret == ESP_OK)
        {
            ESP_LOGI("WiFiManager", "Tentando conectar ao AP: %s", ssid);
        }
        else if (ret == ESP_ERR_WIFI_CONN)
        {
            ESP_LOGW("WiFiManager", "Já existe uma tentativa de conexão em andamento ao AP: %s", ssid);
        }
        else
        {
            ESP_LOGE("WiFiManager", "Erro inesperado ao tentar conectar ao SSID: %s, erro: 0x%x", ssid, ret);
            // connection Failed
        }
    }
    else
    {
        ESP_LOGI("WiFiManager", "Já conectado a um AP ou conexão em andamento.");
    }
}

void WiFiManager::disconnect()
{
    ESP_LOGI("WiFiManager", "Disconnect");
    esp_wifi_disconnect();
    ESP_LOGI("WiFiManager", "Disconnected");
}

char *WiFiManager::getSSID()
{
    return currentSSID;
}

esp_ip4_addr_t WiFiManager::getIP()
{
    return ip;
}

void WiFiManager::eventHandler(void *arg, esp_event_base_t event_base, int32_t event_id, void *event_data)
{
    ESP_LOGI("WiFiManager", "eventHandler called with event_base=%s, event_id=%ld", event_base, event_id);
    if (event_base == WIFI_EVENT && instance)
    {
        switch (event_id)
        {
        case WIFI_EVENT_WIFI_READY:
            ESP_LOGI("WiFiManager-WIFI_EVENT", "WIFI_EVENT_WIFI_READY");
            break;

        case WIFI_EVENT_SCAN_DONE:
            ESP_LOGI("WiFiManager-WIFI_EVENT", "WIFI_EVENT_SCAN_DONE");
            break;

        case WIFI_EVENT_STA_START:
            ESP_LOGI("WiFiManager-WIFI_EVENT", "WIFI_EVENT_STA_START");
            instance->connected = false;
            esp_wifi_connect();
            ESP_LOGI("WiFiManager-WIFI_EVENT", "retry to connect to the AP");
            break;

        case WIFI_EVENT_STA_CONNECTED:
        {
            ESP_LOGI("WiFiManager-WIFI_EVENT", "WIFI_EVENT_STA_CONNECTED");
            auto *event = reinterpret_cast<wifi_event_sta_connected_t *>(event_data);

            // Guarda SSID
            strncpy(instance->currentSSID, reinterpret_cast<const char *>(event->ssid),
                    sizeof(instance->currentSSID) - 1);
            instance->currentSSID[sizeof(instance->currentSSID) - 1] = '\0';
            instance->connected = true;

            // --- LOCK BSSID: impede roaming para outro AP do mesmo SSID ---
            wifi_config_t cfg{};
            if (esp_wifi_get_config(WIFI_IF_STA, &cfg) == ESP_OK)
            {
                cfg.sta.bssid_set = true;
                memcpy(cfg.sta.bssid, event->bssid, 6);
                esp_wifi_set_config(WIFI_IF_STA, &cfg);

                ESP_LOGI("WiFiManager",
                         "BSSID locked to %02X:%02X:%02X:%02X:%02X:%02X (ch=%d)",
                         event->bssid[0], event->bssid[1], event->bssid[2],
                         event->bssid[3], event->bssid[4], event->bssid[5],
                         event->channel);
            }
            else
            {
                ESP_LOGW("WiFiManager", "Falha ao ler cfg p/ lock BSSID");
            }

            break;
        }

        case WIFI_EVENT_STA_DISCONNECTED:
        {
            auto *disconn_event = (wifi_event_sta_disconnected_t *)event_data;
            ESP_LOGW("WiFiManager", "Motivo da desconexão: %d", disconn_event->reason);

            // solta o lock p/ próxima tentativa escolher o melhor BSSID de novo
            wifi_config_t cfg{};
            if (esp_wifi_get_config(WIFI_IF_STA, &cfg) == ESP_OK)
            {
                cfg.sta.bssid_set = false;
                memset(cfg.sta.bssid, 0, sizeof(cfg.sta.bssid));
                esp_wifi_set_config(WIFI_IF_STA, &cfg);
            }

            instance->connected = false;
            memset(instance->currentSSID, 0, sizeof(instance->currentSSID));
            connected = false;
            esp_wifi_connect();
            ESP_LOGI("WiFiManager-WIFI_EVENT", "retry to connect to the AP");
            break;
        }

        case WIFI_EVENT_AP_START:
            ESP_LOGI("WiFiManager-WIFI_EVENT", "WIFI_EVENT_AP_START");
            break;

        case WIFI_EVENT_AP_STOP:
            ESP_LOGI("WiFiManager-WIFI_EVENT", "WIFI_EVENT_AP_STOP");
            break;

        case WIFI_EVENT_STA_WPS_ER_FAILED:
            ESP_LOGI("WiFiManager-WIFI_EVENT", "WIFI_EVENT_STA_WPS_ER_FAILED");
            break;

        case WIFI_EVENT_AP_STACONNECTED:
            ESP_LOGI("WiFiManager-WIFI_EVENT", "WIFI_EVENT_AP_STACONNECTED");
            break;

        case WIFI_EVENT_AP_STADISCONNECTED:
            ESP_LOGI("WiFiManager-WIFI_EVENT", "WIFI_EVENT_AP_STADISCONNECTED");
            break;

        case WIFI_EVENT_AP_PROBEREQRECVED:
            ESP_LOGI("WiFiManager-WIFI_EVENT", "WIFI_EVENT_AP_PROBEREQRECVED");
            break;

        case WIFI_EVENT_FTM_REPORT:
            ESP_LOGI("WiFiManager-WIFI_EVENT", "WIFI_EVENT_FTM_REPORT");
            break;

        default:
            ESP_LOGI("WiFiManager-WIFI_EVENT", "%d", (int)event_base);
            break;
        }
    }
    else if (event_base == IP_EVENT && instance)
    {
        switch (event_id)
        {
        case IP_EVENT_STA_GOT_IP:
        {
            ESP_LOGI("WiFiManager", "IP_EVENT_STA_GOT_IP");
            connected = true;
            ip_event_got_ip_t *event = (ip_event_got_ip_t *)event_data;
            ip = event->ip_info.ip;
            ESP_LOGI("WiFiManager-IP_EVENT", "got ip:" IPSTR, IP2STR(&ip));
            esp_netif_dns_info_t dns_info;
            if (WiFiManager::instance && WiFiManager::instance->netif)
            {
                if (esp_netif_get_dns_info(WiFiManager::instance->netif, ESP_NETIF_DNS_MAIN, &dns_info) == ESP_OK)
                {
                    ip_addr_t ip_addr;
                    ip_addr.u_addr.ip4.addr = dns_info.ip.u_addr.ip4.addr; // Copia o endereço IPv4 diretamente
                    ip_addr.type = IPADDR_TYPE_V4;                         // Define como IPv4

                    ESP_LOGI("WiFiManager", "DNS antes da alteração: %s", ipaddr_ntoa(&ip_addr));
                }
                else
                {
                    ESP_LOGW("WiFiManager", "Falha ao obter o DNS configurado antes.");
                }

                // Configurar DNS manualmente
                ip_addr_t dns_primary, dns_secondary;

                IP4_ADDR(&dns_primary.u_addr.ip4, 8, 8, 8, 8); // Google DNS
                dns_primary.type = IPADDR_TYPE_V4;

                IP4_ADDR(&dns_secondary.u_addr.ip4, 1, 1, 1, 1); // Cloudflare DNS
                dns_secondary.type = IPADDR_TYPE_V4;

                // Configurar DNS principal
                dns_info.ip.u_addr.ip4.addr = dns_primary.u_addr.ip4.addr;
                dns_info.ip.type = IPADDR_TYPE_V4;
                ESP_ERROR_CHECK(esp_netif_set_dns_info(WiFiManager::instance->netif, ESP_NETIF_DNS_MAIN, &dns_info));

                // Configurar DNS secundário
                dns_info.ip.u_addr.ip4.addr = dns_secondary.u_addr.ip4.addr;
                ESP_ERROR_CHECK(esp_netif_set_dns_info(WiFiManager::instance->netif, ESP_NETIF_DNS_BACKUP, &dns_info));

                ESP_LOGI("WiFiManager", "DNS alterado para Google (8.8.8.8) e Cloudflare (1.1.1.1)");

                // Ler o DNS atual após a alteração
                if (esp_netif_get_dns_info(WiFiManager::instance->netif, ESP_NETIF_DNS_MAIN, &dns_info) == ESP_OK)
                {
                    ip_addr_t ip_addr;
                    ip_addr.u_addr.ip4.addr = dns_info.ip.u_addr.ip4.addr; // Copia o endereço IPv4 novamente
                    ip_addr.type = IPADDR_TYPE_V4;                         // Define como IPv4

                    ESP_LOGI("WiFiManager", "DNS apos a alteração: %s", ipaddr_ntoa(&ip_addr));
                }
                else
                {
                    ESP_LOGW("WiFiManager", "Falha ao obter o DNS configurado após.");
                }
            }
            else
            {
                ESP_LOGE("WiFiManager", "Erro: netif não está inicializado.");
            }
        }
        break;

        case IP_EVENT_STA_LOST_IP:
            ESP_LOGI("WiFiManager-IP_EVENT", "IP_EVENT_STA_LOST_IP");
            instance->connected = false;
            break;

        case IP_EVENT_AP_STAIPASSIGNED:
            ESP_LOGI("WiFiManager-IP_EVENT", "IP_EVENT_AP_STAIPASSIGNED");
            break;

        case IP_EVENT_GOT_IP6:
            ESP_LOGI("WiFiManager-IP_EVENT", "IP_EVENT_GOT_IP6");
            break;

        case IP_EVENT_ETH_GOT_IP:
            ESP_LOGI("WiFiManager-IP_EVENT", "IP_EVENT_ETH_GOT_IP");
            break;

        case IP_EVENT_ETH_LOST_IP:
            ESP_LOGI("WiFiManager-IP_EVENT", "IP_EVENT_ETH_LOST_IP");
            break;

        case IP_EVENT_PPP_GOT_IP:
            ESP_LOGI("WiFiManager-IP_EVENT", "IP_EVENT_PPP_GOT_IP");
            break;

        case IP_EVENT_PPP_LOST_IP:
            ESP_LOGI("WiFiManager-IP_EVENT", "IP_EVENT_PPP_LOST_IP");
            break;

        default:
            ESP_LOGI("WiFiManager-IP_EVENT", "%d", (int)event_base);
            break;
        }
    }
}
